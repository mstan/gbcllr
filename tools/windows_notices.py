"""Attribute Windows runtimes and stage their distribution licence texts.

Read the actual toolchain's MSYS2 package database, including the statically
linked MinGW-w64 CRT. External redistributions have explicit file identities.
No unknown DLL or extension module is silently omitted.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil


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
        self.by_name, self.by_path = {}, {}
        for entry in sorted((self.root / DATABASE).iterdir()):
            if not (entry / 'desc').is_file() or not (entry / 'files').is_file():
                continue
            info = fields(entry / 'desc')
            files = [p for p in fields(entry / 'files').get('FILES', []) if not p.endswith('/')]
            package = dict(name=info['NAME'][0], version=info['VERSION'][0],
                           source=(info.get('BASE') or info['NAME'])[0],
                           license=' '.join(info.get('LICENSE', [])),
                           url=(info.get('URL') or [''])[0], files=files)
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
        result = []
        for value in package['files']:
            parts = relative_path(value).parts
            if len(parts) >= 5 and parts[1:3] == ('share', 'licenses'):
                source = self.root / value
                if not source.is_file() or source.is_symlink():
                    raise ValueError('Missing runtime licence text: ' + source.name)
                result.append((source, Path(*parts[3:])))
        if not result:
            raise ValueError('No licence texts in installed runtime package: ' + package['name'])
        return result


def stage_notices(stage, cache, destination=None):
    stage = Path(stage).resolve()
    compiler = cache.get('CMAKE_C_COMPILER')
    if not compiler:
        raise ValueError('Windows runtime attribution requires the recorded C compiler')
    packages = InstalledPackages(compiler)
    metadata = json.loads(Path(__file__).with_name('windows-redistributions.json').read_text())
    rows, notices = [], {}

    def add_notice(source, name, expected=None):
        checksum = digest(source)
        if expected and checksum != expected:
            raise ValueError('Redistribution licence identity differs: ' + source.name)
        name = relative_path(name).as_posix()
        if name in notices and digest(notices[name]) != checksum:
            raise ValueError('Conflicting Windows runtime licence: ' + name)
        notices[name] = source

    def add_package(component, package):
        for source, name in packages.notices(package):
            add_notice(source, name)
        rows.append(dict(component=component, package=package['name'], version=package['version'],
                         source=package['source'], license=package['license'], url=package['url']))

    for path in sorted(stage.rglob('*')):
        if path.suffix.lower() not in ('.dll', '.pyd') or not path.is_file():
            continue
        if path.is_symlink():
            raise ValueError('Linked Windows runtime: ' + path.name)
        component = path.relative_to(stage).as_posix()
        distribution = next((d for d in metadata if component.startswith(d['prefix'] + '/')), None)
        if distribution is None:
            add_package(component, packages.copied_owner(path))
            continue
        name = path.relative_to(stage / distribution['prefix']).as_posix()
        if digest(path) != distribution['files'].get(name):
            raise ValueError('Unknown or modified Windows redistribution member: ' + component)
        for name, checksum in distribution['notices'].items():
            add_notice(stage / distribution['prefix'] / relative_path(name),
                       Path(distribution['id']) / relative_path(name), checksum)
        for notice in distribution.get('source_notices', []):
            add_notice(Path(__file__).parent / relative_path(notice['path']),
                       Path(distribution['id']) / relative_path(notice['name']), notice['sha256'])
        rows.append(dict(component=component, package=distribution['id'], version=distribution['version'],
                         source=distribution['source'], license=distribution['license'], url=distribution['url']))
    for package in packages.static_owners(compiler):
        add_package('MinGW-w64 runtime (static: ' + ', '.join(STATIC_RUNTIME) + ')', package)
    destination = Path(destination) if destination else stage / 'licenses/windows'
    destination.mkdir(parents=True, exist_ok=True)
    for name, source in notices.items():
        target = destination / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
    keys = ('component', 'package', 'version', 'source', 'license', 'url')
    (destination / 'packages.tsv').write_text('\t'.join(keys) + '\n' +
        '\n'.join('\t'.join(row[key] for key in keys) for row in rows) + '\n', encoding='utf-8')
    (destination / 'README.txt').write_text(
        'Bundled Windows DLLs, Python extension modules and the statically linked MinGW-w64 runtime\n'
        'are attributed in packages.tsv. Each folder contains its redistribution licence texts.\n'
        'MSYS2 corresponding source packages are identified by source and version at\n'
        'https://github.com/msys2/MINGW-packages and https://repo.msys2.org/mingw/sources/.\n'
        'Other redistributions have their original source URL in packages.tsv.\n', encoding='utf-8')
    return rows


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stage', type=Path, required=True)
    parser.add_argument('--build-dir', type=Path, required=True)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    cache = dict(re.findall(r'^([^/#:\n]+):[^=\n]+=(.*)$',
                            (args.build_dir / 'CMakeCache.txt').read_text(), re.MULTILINE))
    rows = stage_notices(args.stage, cache, args.output)
    print(json.dumps(dict(attributed_components=len(rows))))
