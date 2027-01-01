"""Build a data-only Game Boy title through the shared engine.

Example: python engine/tools/title.py --manifest games.json --rom red=/owned/red.gb
         --rom blue=/owned/blue.gb --build-dir build --quality quick
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "external/shared-cores/recomp-platform-core"))
from recomp_build import build_command, build_environment, configure_command, job_count
from recomp_toolchain import cmake_compilers, executable as find_tool

from title_manifest import load_title

ENGINE = Path(__file__).resolve().parents[1]


def run(argv, **kwargs):
    return subprocess.run([str(item) for item in argv], check=True, **kwargs)


def git(root, *args):
    return subprocess.check_output(['git', '-C', str(root), *args], text=True).strip()


def on_default(root):
    """Release source must be clean and reachable from its fetched default."""
    if git(root, 'status', '--porcelain', '--untracked-files=normal'):
        raise ValueError(f'Release source has uncommitted changes: {root.name}')
    refs = git(root, 'ls-remote', '--symref', 'origin', 'HEAD')
    default = next((line.split()[1] for line in refs.splitlines() if line.startswith('ref: ')), None)
    if not default:
        raise ValueError(f'Cannot resolve the default branch: {root.name}')
    run(['git', '-C', root, 'fetch', 'origin', default])
    run(['git', '-C', root, 'merge-base', '--is-ancestor', 'HEAD', 'FETCH_HEAD'])


def executable(name, windows_name=None):
    return str(find_tool(windows_name if os.name == 'nt' and windows_name else name))


def cartridge_inputs(data, bindings):
    supplied = {}
    for binding in bindings:
        key, separator, value = binding.partition('=')
        if not separator or key not in data['games'] or key in supplied:
            raise ValueError('Each --rom must be a distinct manifest key=original-cartridge-path')
        path = Path(value).resolve(strict=True)
        if hashlib.sha256(path.read_bytes()).hexdigest() != data['games'][key]['sha256']:
            raise ValueError(f'The original cartridge does not match {key}')
        supplied[key] = path
    missing = data['games'].keys() - supplied.keys()
    if missing:
        raise ValueError('Provide the original cartridge for each included variant: ' + ', '.join(sorted(missing)))
    return supplied


def build(args):
    purpose = getattr(args, 'purpose', None) or (
        'developer' if args.quality == 'quick' or getattr(args, 'review', False) else 'player')
    if getattr(args, 'review', False) and purpose != 'developer':
        raise ValueError('Private review requires developer purpose')
    if getattr(args, 'review_costs', False) and (
            args.quality != 'optimized' or not getattr(args, 'review', False)):
        raise ValueError('Host cost collection requires an optimized private review build')
    manifest, data = load_title(args.manifest)
    inputs = cartridge_inputs(data, args.rom)
    actual = git(ENGINE, 'rev-parse', 'HEAD')
    if data.get('engine_revision') != actual and not args.allow_different_engine:
        raise ValueError('The title engine pin differs from this engine checkout')
    if args.quality == 'optimized' and purpose == 'player':
        if args.allow_different_engine:
            raise ValueError('Release builds use the exact committed engine pin')
        on_default(manifest.parent)
        on_default(ENGINE)
        submodules = git(ENGINE, 'submodule', 'status', '--recursive')
        if any(line[:1] in ('-', '+', 'U') for line in submodules.splitlines()):
            raise ValueError('Release dependencies must match their committed pins')
    build_dir = args.build_dir.resolve()
    build_dir.mkdir(parents=True, exist_ok=True)
    cmake = executable('cmake', 'cmake.exe')
    argv = [
            '-DPython3_EXECUTABLE=' + sys.executable,
            '-DBUILD_TESTING=OFF', '-DGBCLLR_SDL=ON', '-DGBCLLR_RECOMP_UI=ON',
            '-DGBCLLR_TITLE_MANIFEST=' + str(manifest),
            '-DGBCLLR_BUILD_QUALITY=' + args.quality,
            '-DGBCLLR_BUILD_PURPOSE=' + purpose,
            '-DGBCLLR_STANDARD_REVIEW=' + ('ON' if purpose == 'developer' else 'OFF'),
            '-DGBCLLR_DESKTOP_REVIEW=' + ('ON' if purpose == 'developer' else 'OFF'),
            '-DGBCLLR_REVIEW_COSTS=' + ('ON' if getattr(args, 'review_costs', False) else 'OFF'),
            '-DGBCLLR_EXECUTION_MODE=' + args.execution,
            '-DGBCLLR_ROM=' + str(inputs[data['default']]),
            '-DGBCLLR_ADDITIONAL_ROMS=' + ';'.join(str(path) for key, path in inputs.items() if key != data['default']),
            # Preserve the existing shared connected-console implementation.
            '-DGBCLLR_NETPLAY=ON', '-DGBCLLR_CABLE_BUS_BATCHES=ON',
            '-DGBCLLR_FCONTEXT_CABLE=ON', '-DGBCLLR_QUALIFIED_X64_NET=ON']
    # Reusing a measurement tree must not leak its last A-on selection into
    # an ordinary build. Re-read these defaults from the engine, in one place.
    argv += ['-UGBCLLR_CABLE_ACTIVE_HORIZONS', '-UGBCLLR_CABLE_BYTE_OPERATIONS']
    for definition in getattr(args, 'cmake_definition', []):
        if not definition.startswith(('GBCLLR_CABLE_ACTIVE_HORIZONS=', 'GBCLLR_CABLE_BYTE_OPERATIONS=')) or definition.split('=', 1)[1] not in ('ON', 'OFF'):
            raise ValueError('Cable measurement definitions accept ACTIVE_HORIZONS or BYTE_OPERATIONS as ON/OFF')
        if not getattr(args, 'review_costs', False):
            raise ValueError('Cable measurement definitions require --review-costs')
        argv.append('-D' + definition)
    windows = os.name == 'nt'
    argv += cmake_compilers(cc='gcc.exe' if windows else None,
                            cxx='g++.exe' if windows else None,
                            ninja='ninja.exe' if windows else 'ninja', build=build_dir)
    jobs = args.jobs if args.jobs is not None else min(8, job_count(default=3))
    env = build_environment(jobs)
    run(configure_command(cmake, ENGINE, build_dir, argv, env=env), env=env)
    run(build_command(cmake, build_dir, 'gbcllr-run', jobs=jobs), env=env)
    record = dict(title=data['id'], quality=args.quality, purpose=purpose,
                  review_costs=getattr(args, 'review_costs', False),
                  execution=args.execution, engine=actual,
                  engine_dirty=bool(git(ENGINE, 'status', '--porcelain', '--untracked-files=normal')),
                  title_source=git(manifest.parent, 'rev-parse', 'HEAD'),
                  title_dirty=bool(git(manifest.parent, 'status', '--porcelain', '--untracked-files=normal')),
                  cartridges={key: data['games'][key]['sha256'] for key in inputs})
    (build_dir / 'title-build.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
    return build_dir, data, inputs, record


def arguments(parser):
    parser.add_argument('--manifest', type=Path, required=True)
    parser.add_argument('--rom', action='append', default=[], metavar='KEY=PATH')
    parser.add_argument('--build-dir', type=Path, required=True)
    parser.add_argument('--quality', choices=['quick', 'optimized'], default='quick')
    parser.add_argument('--purpose', choices=['player', 'developer'], help='Developer controls are separate from optimized/quick quality')
    parser.add_argument('--review-costs', action='store_true', help='Bounded host costs; requires optimized --review packaging')
    parser.add_argument('--cmake-definition', action='append', default=[], help='Private cable cost comparisons: GBCLLR_CABLE_ACTIVE_HORIZONS=ON|OFF or GBCLLR_CABLE_BYTE_OPERATIONS=ON|OFF')
    parser.add_argument('--execution', choices=['HLE', 'LLE', 'QA_STOP_ON_MISS'], default='HLE')
    parser.add_argument('--jobs', type=int, choices=range(1, 9))
    parser.add_argument('--allow-different-engine', action='store_true', help='Engine development and prepared reviews only')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    arguments(parser)
    build(parser.parse_args())
