"""Attribute everything a Windows package ships and stage its licence texts; fail closed.

Read the actual toolchain's MSYS2 package database, including the statically
linked MinGW-w64 CRT and the always-linked libgcc/libgcc_eh. Third-party code
statically inside the game program is found from its bytes and COFF symbols
(static_notices.py). External redistributions have explicit file identities,
including executables and native members of their archives. Fonts and images
need a licence or credit entry. No unknown or unreadable file is omitted.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import shutil
import subprocess
import zipfile

import static_notices


STATIC_RUNTIME = ('crt2.o', 'libmingw32.a', 'libmingwex.a')
DATABASE = Path('var/lib/pacman/local')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def fields(path):
    result, key = {}, None
    for line in path.read_text(encoding='utf-8').splitlines():
        if re.fullmatch(r'%[A-Z0-9]+%', line):
            key = line.strip('%')
            result[key] = []
        elif not line:
            key = None
        elif key:
            result[key].append(line)
    return result


def relative_path(value):
    path = Path(value)
    if path.is_absolute() or path.drive or '..' in path.parts:
        raise ValueError('External runtime metadata path')
    return path


class InstalledPackages:
    def __init__(self, compiler):
        compiler = Path(compiler).resolve(strict=True)
        self.root = next((p for p in compiler.parents if (p / DATABASE).is_dir()), None)
        if self.root is None:
            raise ValueError('Windows packages require the build toolchain MSYS2 package database')
        self.by_name, self.by_path, self.all = {}, {}, []
        for entry in sorted((self.root / DATABASE).iterdir()):
            if not (entry / 'desc').is_file() or not (entry / 'files').is_file():
                continue
            info = fields(entry / 'desc')
            files = [p for p in fields(entry / 'files').get('FILES', []) if not p.endswith('/')]
            package = dict(name=info['NAME'][0], version=info['VERSION'][0],
                           source=(info.get('BASE') or info['NAME'])[0],
                           license=' '.join(info.get('LICENSE', [])),
                           url=(info.get('URL') or [''])[0], files=files)
            self.all.append(package)
            for name in files:
                self.by_path[name.casefold()] = package
                if Path(name).suffix.lower() in ('.dll', '.pyd'):
                    self.by_name.setdefault(Path(name).name.casefold(), []).append((package, name))

    def copied_owner(self, path):
        checksum = digest(path)
        for package, name in self.by_name.get(path.name.casefold(), []):
            source = self.root / name
            if source.is_file() and digest(source) == checksum:
                return package
        raise ValueError('No licence attribution for bundled Windows runtime: ' + path.name)

    def static_owners(self, compiler):
        owners = {}
        prefix = Path(compiler).resolve().parent.parent
        for name in STATIC_RUNTIME:
            path = prefix / 'lib' / name
            package = self.by_path.get(path.relative_to(self.root).as_posix().casefold())
            if package is None or not path.is_file():
                raise ValueError('Cannot attribute static MinGW-w64 runtime: ' + name)
            owners[package['name']] = package
        return owners.values()

    def notices(self, package):
        result = self.own_notices(package)
        if not result:
            # Split packages (gcc, gcc-libs) ship the texts of their common source once.
            for other in self.all:
                if other is not package and other['source'] == package['source']:
                    result = self.own_notices(other)
                    if result:
                        break
        if not result:
            raise ValueError('No licence texts in installed runtime package: ' + package['name'])
        return result

    def own_notices(self, package):
        result = []
        for value in package['files']:
            parts = relative_path(value).parts
            if len(parts) >= 5 and parts[1:3] == ('share', 'licenses'):
                source = self.root / value
                if not source.is_file() or source.is_symlink():
                    raise ValueError('Missing runtime licence text: ' + source.name)
                result.append((source, Path(*parts[3:])))
        return result


NATIVE_SUFFIXES = ('.dll', '.pyd', '.exe', '.so')
FONT_SUFFIXES = ('.ttf', '.otf')
IMAGE_SUFFIXES = ('.png', '.tga', '.jpg', '.jpeg', '.bmp', '.gif')
PROGRAMS = ('gbcllr-run.exe',)  # Engine-built programs: static code is scanned.
ENGINE = Path(__file__).resolve().parents[1]
NOTICES = Path(__file__).resolve().parent / 'notices'


def archive_members(data, name):
    """(member, bytes) of a ZIP; a damaged archive refuses packaging."""
    try:
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            return [(member, archive.read(member)) for member in archive.namelist() if not member.endswith('/')]
    except (zipfile.BadZipFile, OSError, ValueError, NotImplementedError) as error:
        raise ValueError(f'Refusing packaging, cannot read archive {name}: {error}')


def native(name, data):
    return Path(name).suffix.lower() in NATIVE_SUFFIXES or data[:2] == b'MZ'


def stage_notices(stage, cache, destination=None, engine=ENGINE, notices_root=NOTICES, programs=None):
    """Attribute every native file, archive member, font and image of a Windows stage.

    Refuses packaging for anything it cannot attribute or read. Licence texts
    are copied as bytes; the manifests are written as UTF-8.
    """
    stage = Path(stage).resolve()
    programs=tuple(PROGRAMS if programs is None else programs)
    if not programs or len(programs)!=len(set(programs)) or any(
            relative_path(name).as_posix()!=name or '/' in name or not name.lower().endswith('.exe') for name in programs):
        raise ValueError('Runtime attribution requires explicit program filenames at the package root')
    compiler = cache.get('CMAKE_C_COMPILER')
    if not compiler:
        raise ValueError('Windows runtime attribution requires the recorded C compiler')
    packages = InstalledPackages(compiler)
    metadata = json.loads(Path(__file__).with_name('windows-redistributions.json').read_text(encoding='utf-8'))
    assets = json.loads((Path(notices_root) / 'assets.json').read_text(encoding='utf-8'))
    static_root = Path(notices_root) / 'static'
    static_catalog = static_notices.load_catalog(static_root)
    destination = Path(destination) if destination else stage / 'licenses/windows'
    rows, notices, static_records = [], {}, {}
    ui_artwork = {digest(p) for p in (Path(engine) / 'third_party/recomp-ui/assets').rglob('*')
                  if p.is_file() and p.suffix.lower() in IMAGE_SUFFIXES}

    def add_notice(source, name, expected=None):
        checksum = digest(source)
        if expected and checksum != expected:
            raise ValueError('Redistribution licence identity differs: ' + source.name)
        name = relative_path(name).as_posix()
        if name in notices and digest(notices[name]) != checksum:
            raise ValueError('Conflicting Windows runtime licence: ' + name)
        notices[name] = source
        return name

    def add_package(component, package):
        names = [add_notice(source, name) for source, name in packages.notices(package)]
        rows.append(dict(component=component, package=package['name'], version=package['version'],
                         source=package['source'], license=package['license'], url=package['url']))
        return names

    def catalog_text(root, catalog, name, prefix):
        meta = catalog['texts'].get(name)
        source = Path(root) / name
        if meta is None or not source.is_file() or digest(source) != meta['sha256']:
            raise ValueError('Refusing packaging, licence text differs from its recorded upstream: ' + name)
        return add_notice(source, prefix + '/' + name)

    def owner_of(library):
        # The file the compiler driver actually links, attributed by the package database.
        linked = subprocess.run([compiler, '-print-file-name=' + Path(library).name], capture_output=True,
                                text=True, check=True).stdout.strip()
        path = Path(linked).resolve()
        package = packages.by_path.get(path.relative_to(packages.root).as_posix().casefold())             if path.is_file() and path.is_relative_to(packages.root) else None
        if package is None:
            raise ValueError('Cannot attribute statically linked toolchain library: ' + library)
        return package

    def program(path, relative, data):
        record = dict(sha256=hashlib.sha256(data).hexdigest(), components=[], toolchain={}, notices=[])
        for name, entry, evidence in static_notices.third_party(data, relative, engine, static_catalog, static_root, program_key='gbcllr-run.exe'):
            texts = []
            for notice in entry['notices']:
                if 'file' in notice:
                    texts.append(catalog_text(static_root, static_catalog, notice['file'], 'static'))
                    continue
                staged = stage / notice['staged']
                if not staged.is_file():
                    raise ValueError(f'Refusing packaging, {relative}: {name} notice is not staged: {notice["staged"]}')
                if 'sha256_lf' in notice and static_notices.lf_sha256(staged) != notice['sha256_lf']:
                    raise ValueError(f'Refusing packaging, {relative}: {name} notice differs from its upstream text: {notice["staged"]}')
                texts.append('../../' + notice['staged'])
            record['components'].append(dict(name=name, license=entry['license'], url=entry['url'],
                                             evidence=evidence, notices=texts))
            rows.append(dict(component=relative + ' (static: ' + name + ')', package=name, version=entry['version'],
                             source=entry['url'], license=entry['license'], url=entry['url']))
            record['notices'] += texts
        # libgcc and libgcc_eh are linked into every MinGW program; others on evidence.
        for library in static_notices.ALWAYS_LINKED_GCC:
            record['toolchain'][library] = ['always linked by the GCC driver']
            record['notices'] += add_package(relative + ' (static: ' + library + ')', owner_of(library))
        for library, evidence in static_notices.toolchain_evidence(data).items():
            archive = next(a for name, a, _, _ in static_notices.STATIC_LIBRARIES if name == library)
            record['toolchain'][library] = evidence
            record['notices'] += add_package(relative + ' (static: ' + library + ')', owner_of(archive))
        record['notices'] = list(dict.fromkeys(record['notices']))
        static_records[relative] = record

    for path in sorted(stage.rglob('*')):
        if not path.is_file() or path.resolve().is_relative_to(destination.resolve()):
            continue
        if path.is_symlink():
            raise ValueError('Linked Windows runtime: ' + path.name)
        component = path.relative_to(stage).as_posix()
        suffix = path.suffix.lower()
        try:
            data = path.read_bytes()
        except OSError as error:
            raise ValueError(f'Refusing packaging, cannot read {component}: {error}')
        distribution = next((d for d in metadata if component.startswith(d['prefix'] + '/')), None)
        if distribution is not None:
            name = path.relative_to(stage / distribution['prefix']).as_posix()
            checksum = hashlib.sha256(data).hexdigest()
            generated = distribution.get('generated_files', {}).get(name)
            if generated is not None:
                if checksum not in generated['sha256']:
                    raise ValueError('Unknown or modified Windows redistribution member: ' + component)
                continue
            if name in distribution.get('other_files', {}):
                if checksum != distribution['other_files'][name]:
                    raise ValueError('Unknown or modified Windows redistribution member: ' + component)
                continue
            if checksum != distribution['files'].get(name):
                raise ValueError('Unknown or modified Windows redistribution member: ' + component)
            if name in distribution.get('archives', {}):
                listed = distribution['archives'][name]['native_members']
                for member, inner in archive_members(data, component):
                    if native(member, inner) and listed.get(member) != hashlib.sha256(inner).hexdigest():
                        raise ValueError(f'Refusing packaging, native archive member with no attribution: {component}!{member}')
            for notice, checksum in distribution['notices'].items():
                add_notice(stage / distribution['prefix'] / relative_path(notice),
                           Path(distribution['id']) / relative_path(notice), checksum)
            for notice in distribution.get('source_notices', []):
                add_notice(Path(__file__).parent / relative_path(notice['path']),
                           Path(distribution['id']) / relative_path(notice['name']), notice['sha256'])
            rows.append(dict(component=component, package=distribution['id'], version=distribution['version'],
                             source=distribution['source'], license=distribution['license'], url=distribution['url']))
        elif native(path.name, data):
            if path.name in programs and path.parent == stage:
                program(path, component, data)
            elif suffix in ('.dll', '.pyd'):
                add_package(component, packages.copied_owner(path))
            else:
                raise ValueError('Refusing packaging, binary has no licence attribution: ' + component)
        elif suffix == '.zip' or data[:4] == b'PK\x03\x04':
            for member, inner in archive_members(data, component):
                if native(member, inner):
                    raise ValueError(f'Refusing packaging, native archive member with no attribution: {component}!{member}')
        elif suffix in FONT_SUFFIXES or suffix in IMAGE_SUFFIXES:
            checksum = hashlib.sha256(data).hexdigest()
            entry = assets['fonts' if suffix in FONT_SUFFIXES else 'images'].get(path.name)
            if entry is not None and entry['sha256'] == checksum:
                for name in entry['texts']:
                    catalog_text(notices_root, assets, name, 'assets')
                rows.append(dict(component=component, package=entry['family'], version=entry.get('version', ''),
                                 source=entry['source'], license=entry['license'], url=entry['source']))
            elif suffix in IMAGE_SUFFIXES and checksum in ui_artwork:
                rows.append(dict(component=component, package='recomp-ui artwork', version='',
                                 source='third_party/recomp-ui/assets', license='MIT (licenses/recomp-ui.txt)',
                                 url='https://github.com/RetroPortingToolKit/recomp-ui'))
            elif suffix in IMAGE_SUFFIXES and component.startswith('assets/boxart/'):
                rows.append(dict(component=component, package='title cover art', version='',
                                 source='declared by the title manifest (boxart)', license='credited cover art',
                                 url=''))
            else:
                raise ValueError('Refusing packaging, asset has no licence or credit entry: ' + component)
    for package in packages.static_owners(compiler):
        add_package('MinGW-w64 runtime (static: ' + ', '.join(STATIC_RUNTIME) + ')', package)
    for name in programs:
        if (stage / name).is_file() and name not in static_records:
            raise ValueError('Refusing packaging, program was not scanned: ' + name)
    destination.mkdir(parents=True, exist_ok=True)
    for name, source in notices.items():
        target = destination / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)  # Bytes, unchanged.
    keys = ('component', 'package', 'version', 'source', 'license', 'url')
    (destination / 'packages.tsv').write_text('\t'.join(keys) + '\n' +
        '\n'.join('\t'.join(row[key] for key in keys) for row in rows) + '\n', encoding='utf-8', newline='\n')
    (destination / 'static-code.json').write_text(json.dumps(static_records, indent=2, ensure_ascii=False) + '\n',
                                                   encoding='utf-8', newline='\n')
    (destination / 'README.txt').write_text(
        'Bundled Windows DLLs, Python files, statically linked code, fonts and images are attributed in\n'
        'packages.tsv. static-code.json lists the third-party and toolchain code found inside each\n'
        'program and the licence texts that cover it; this folder holds those texts.\n'
        'MSYS2 corresponding source packages are identified by source and version at\n'
        'https://github.com/msys2/MINGW-packages and https://repo.msys2.org/mingw/sources/.\n'
        'Other components have their original source URL in packages.tsv. libjuice (MPL-2.0) source\n'
        'is available at the URL listed for it.\n', encoding='utf-8', newline='\n')
    return rows


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stage', type=Path, required=True)
    parser.add_argument('--build-dir', type=Path, required=True)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--program',action='append',help='Engine-built program filename at the stage root; repeat for multiple programs')
    args = parser.parse_args()
    cache = dict(re.findall(r'^([^/#:\n]+):[^=\n]+=(.*)$',
                            (args.build_dir / 'CMakeCache.txt').read_text(), re.MULTILINE))
    rows = stage_notices(args.stage, cache, args.output, programs=args.program)
    print(json.dumps(dict(attributed_components=len(rows))))
