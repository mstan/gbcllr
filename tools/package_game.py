"""Build and package one title; players supply their original cartridge in the launcher.

Default: build optimized source from default branches and create one release ZIP.
--review stages a candidate directory for owner review, without a release ZIP.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import zipfile

import title
from windows_notices import stage_notices


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def mingw_dependencies(executable, destination):
    tool = title.executable('objdump', 'objdump.exe')
    compiler = Path(title.executable('gcc', 'gcc.exe')).parent
    pending = [executable]
    copied = set()
    while pending:
        output = subprocess.check_output([tool, '-p', str(pending.pop())], text=True)
        for name in re.findall(r'DLL Name:\s*(\S+)', output):
            if name.lower() in copied:
                continue
            copied.add(name.lower())
            local = compiler / name
            if local.is_file():
                target = destination / name
                shutil.copy2(local, target)
                pending.append(target)
            elif not (Path(os.environ['WINDIR']) / 'System32' / name).is_file() and not name.lower().startswith(('api-ms-', 'ext-ms-')):
                raise ValueError('Missing runtime dependency: ' + name)


# The engine's own third-party licence texts. Every listed text must exist:
# a missing one refuses the package instead of shipping without it.
ENGINE_LICENCES = (('LICENSE', 'gbcllr.txt'), ('third_party/sameboy/LICENSE', 'SameBoy.txt'),
                   ('third_party/recomp-ui/LICENSE', 'recomp-ui.txt'),
                   ('third_party/rbengine/LICENSE', 'rbengine.txt'),
                   ('third_party/gbarecomp-renderer/LICENSE', 'gbarecomp-renderer.txt'))
ENGINE_LICENCE_FOLDERS = ('third_party/recomp-net', 'third_party/boost-context',
                          'external/shared-cores/recomp-mod-core',
                          'external/shared-cores/recomp-persistence-core',
                          'external/shared-cores/recomp-diagnostics-core',
                          'external/shared-cores/recomp-input-core',
                          'external/shared-cores/recomp-audio-core',
                          'external/shared-cores/recomp-presentation-core',
                          'third_party/recomp-ui/assets/common/fonts',
                          'third_party/recomp-ui/assets/common/img')
# Donor notices retained by the shared cores: every file is a licence text.
ENGINE_DONOR_NOTICES = ('external/shared-cores/recomp-mod-core/LICENSES',
                        'external/shared-cores/recomp-persistence-core/LICENSES',
                        'external/shared-cores/recomp-diagnostics-core/LICENSES',
                        'external/shared-cores/recomp-input-core/licenses',
                        'external/shared-cores/recomp-audio-core/licenses',
                        'external/shared-cores/recomp-presentation-core/LICENSES')


def copy_engine_licences(engine, licenses):
    for relative, name in ENGINE_LICENCES:
        source = Path(engine) / relative
        if not source.is_file():
            raise ValueError('Refusing packaging, missing licence text: ' + relative)
        shutil.copyfile(source, licenses / name)
    for relative in ENGINE_LICENCE_FOLDERS:
        folder = Path(engine) / relative
        texts = [source for source in sorted(folder.iterdir()) if source.is_file() and any(
            word in source.name.upper() for word in ('LICENSE', 'COPYING', 'OFL', 'NOTICE'))] if folder.is_dir() else []
        if not texts:
            raise ValueError('Refusing packaging, missing licence text in ' + relative)
        for source in texts:
            shutil.copyfile(source, licenses / (folder.name + '-' + source.name))
    for relative in ENGINE_DONOR_NOTICES:
        folder = Path(engine) / relative
        texts = [source for source in sorted(folder.iterdir()) if source.is_file()] if folder.is_dir() else []
        if not texts:
            raise ValueError('Refusing packaging, missing licence text in ' + relative)
        for source in texts:
            shutil.copyfile(source, licenses / (folder.parent.name + '-LICENSES-' + source.name))


def copy_launcher_file(manifest, root):
    """Ship the title's optional RecompLauncher setup file beside the program."""
    source = Path(manifest).resolve().parent / 'recomplauncher.json'
    if source.is_file():
        shutil.copyfile(source, root / source.name)


def package(args):
    if args.execution != 'HLE':
        raise ValueError('Player packages use the HLE build selection')
    if args.quality != 'optimized':
        raise ValueError('Player and review packages require the optimized build setting')
    if not args.review and getattr(args, 'purpose', None) == 'developer':
        raise ValueError('Developer packages must use --review; player packages exclude review controls')
    build_dir, data, inputs, record = title.build(args)
    cache = dict(re.findall(r'^([^/#:\n]+):[^=\n]+=(.*)$', (build_dir / 'CMakeCache.txt').read_text(), re.MULTILINE))
    if cache.get('CMAKE_BUILD_TYPE') != 'Release':
        raise ValueError('Release packaging refuses a quick or instrumented build tree')
    if cache.get('GBCLLR_HEADROOM_COUNTERS') != 'OFF' and not (
            args.review and getattr(args, 'review_costs', False) and cache.get('GBCLLR_REVIEW_COSTS') == 'ON'):
        raise ValueError('Host costs can be packaged only as an explicit optimized private review')
    if not args.review and cache.get('GBCLLR_DESKTOP_REVIEW') != 'OFF':
        raise ValueError('Release packaging refuses development review controls')
    if any(cache.get(key) for key in ('GBCLLR_SML2_COLOR_DATA', 'GBCLLR_MM12_DX_DATA',
                                    'GBCLLR_MM34_DX_DATA', 'GBCLLR_MM5_DX_DATA', 'GBCLLR_GEN1_EXTENDED_DATA')):
        raise ValueError('Frozen cartridge-derived asset headers cannot be shipped; use runtime extraction')
    suffix = '.exe' if os.name == 'nt' else ''
    exe = build_dir / ('gbcllr-run' + suffix)
    root = args.output.resolve() / (data['id'] + ('-review' if args.review else ''))
    root.mkdir(parents=True, exist_ok=False)
    shutil.copy2(exe, root / exe.name)
    if os.name == 'nt':
        mingw_dependencies(exe, root)
        # The SHA provider is loaded dynamically and therefore has no PE import.
        crypto = build_dir / 'libcrypto-3-x64.dll'
        if crypto.is_file():
            shutil.copy2(crypto, root / crypto.name)
            mingw_dependencies(crypto, root)
    # Only staged presentation assets and textual native mod plans are shipped.
    asset_root = build_dir / 'assets'
    if any(game.get('native_data') for game in data['games'].values()):
        if not (build_dir/'native-data').is_dir():raise ValueError('Missing application game-data preparation runtime')
        staged=build_dir/'native-data'
        inventory=json.loads((staged/'files.json').read_text(encoding='utf-8'))
        for relative,expected in inventory.items():
            source=(staged/relative).resolve()
            if not source.is_relative_to(staged.resolve()) or digest(source)!=expected:raise ValueError('Application data runtime differs: '+relative)
            target=root/'native-data'/relative;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,target)
    if asset_root.exists():
        for path in sorted(asset_root.rglob('*')):
            if path.is_file() and path.suffix.lower() in ('.tga', '.png', '.jpg', '.gbmod', '.ttf', '.otf', '.ini', '.txt'):
                destination = root / path.relative_to(build_dir)
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(path, destination)
    licenses = root / 'licenses'
    licenses.mkdir()
    copy_engine_licences(title.ENGINE, licenses)
    staged_licenses = build_dir / 'licenses'
    if staged_licenses.exists():
        shutil.copytree(staged_licenses, licenses, dirs_exist_ok=True)
    if os.name == 'nt':
        stage_notices(root, cache, programs=(exe.name,))
    else:
        from linux_notices import stage_notices as stage_linux_notices
        provenance=build_dir/'native-data/origins.json'
        origins=json.loads(provenance.read_text(encoding='utf-8')) if provenance.is_file() else {}
        stage_linux_notices(root,cache,programs=(exe.name,),
            origins={'native-data/'+name:path for name,path in origins.items()},engine=title.ENGINE)
    (root / 'README.txt').write_text(
        data.get('name', data['games'][data['default']]['title']) + '\n\n'
        + (f'Review build ({args.quality} quality).\n\n' if args.review else '')
        +
        'Open ' + exe.name + '. Select your original cartridge when asked, then choose Play.\n'
        'The launcher remembers your cartridge and keeps game progress in your user profile.\n'
        'This package contains no cartridge, boot ROM, saves or personal settings.\n'
        'Mods and input settings are available in the launcher.\n'
        'Save states belong to this build; native in-game saves remain supported.\n', encoding='utf-8')
    copy_launcher_file(args.manifest, root)
    # Catch accidental source paths before archiving.
    private_paths = [str(path) for path in [title.ENGINE, build_dir, args.manifest.resolve().parent, *inputs.values()]]
    needles = {spelling.encode(encoding) for path in private_paths for spelling in (path, path.replace('\\', '/'))
               for encoding in ('utf-8', 'utf-16le')}
    for path in root.rglob('*'):
        if path.is_file():
            content = path.read_bytes()
            if any(needle in content for needle in needles):
                raise ValueError('Build-machine path found in package: ' + path.name)
    files = {p.relative_to(root).as_posix(): digest(p) for p in sorted(root.rglob('*')) if p.is_file()}
    record.update(executable_sha256=digest(exe), files=files)
    (root / 'build.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
    if args.review:
        print(json.dumps(dict(review_directory=str(root), executable_sha256=record['executable_sha256'])))
        return
    archive = root.with_suffix('.zip')
    with zipfile.ZipFile(archive, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=1) as output:
        for path in sorted(root.rglob('*')):
            if path.is_file():
                output.write(path, (Path(root.name) / path.relative_to(root)).as_posix())
    with zipfile.ZipFile(archive) as output:
        if output.testzip() is not None:
            raise ValueError('Release archive is damaged')
        for name, expected in files.items():
            if hashlib.sha256(output.read(root.name + '/' + name)).hexdigest() != expected:
                raise ValueError('Archived file differs: ' + name)
    print(json.dumps(dict(archive=str(archive), sha256=digest(archive))))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    title.arguments(parser)
    parser.set_defaults(quality='optimized')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--review', action='store_true')
    package(parser.parse_args())
