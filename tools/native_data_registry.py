"""Shared native presentation formats, reader recipes and runtime bindings."""
from dataclasses import dataclass
from pathlib import Path
import argparse
import importlib
import json


@dataclass(frozen=True)
class Kind:
    readers: tuple[str, ...]
    resource: str
    checksum: str
    binder: str
    recipe: str
    source_identity: str = '{}'
    required_plugin: str = ''
    legacy_battery: str = 'nullptr'


KINDS = {
    'yellow-gen2': Kind(('crystal_species.py', 'species_graphics.py'), 'gen1',
        'yellow_species_tables::checksum', 'yellow_species_tables::bind', 'species',
        required_plugin='gbcllr.gen1.extended',
        legacy_battery='Gen1NativeMods::import_legacy_battery'),
    'mm1-dx': Kind(('mm1_dx_data.py',), 'mm1', 'mm12_dx::checksumMm1', 'mm12_dx::bindMm1', 'mm'),
    'mm2-dx': Kind(('mm1_dx_data.py',), 'mm2', 'mm12_dx::checksumMm2', 'mm12_dx::bindMm2', 'mm'),
    'mm3-dx': Kind(('mm3_dx_data.py', 'mm5_dx_data.py'), 'mm3', 'mm34_dx::checksumMm3', 'mm34_dx::bindMm3', 'mm'),
    'mm4-dx': Kind(('mm3_dx_data.py', 'mm5_dx_data.py'), 'mm4', 'mm34_dx::checksumMm4', 'mm34_dx::bindMm4', 'mm'),
    'mm5-dx': Kind(('mm5_dx_data.py',), 'mm5', 'mm5_dx::checksum', 'mm5_dx::bind', 'mm5'),
    'sml2-dx': Kind(('sml2_presentation.py', 'mm5_dx_data.py'), 'sml2',
        'sml2_color::data_identity', 'sml2_color::bind', 'sml2',
        source_identity='sml2_color::source_identity'),
}


def inputs(engine, kind):
    entry = KINDS[kind]
    return ([engine / 'tools' / name for name in
             ('native_data_registry.py', 'native_data.py', 'prepare_native_data.py',
              'rom_reference.py', *entry.readers)]
            + sorted((engine / 'mods/data' / entry.resource).glob('*')))


def prepare(kind, original, resources, output, source=None):
    entry = KINDS[kind]
    reader = importlib.import_module(entry.readers[0].removesuffix('.py'))
    root = resources / entry.resource
    if entry.recipe == 'species':
        if source is None:
            raise ValueError('Select the original source cartridge for the added Pokemon')
        reader.read_species(original, source, root / 'yellow-species.json', output)
    elif entry.recipe == 'sml2':
        reader.freeze(original, root / 'sml2dx_v181.gbpatch', output)
    elif entry.recipe == 'mm5':
        reader.freeze(original, root / 'mmw5dx_v1_6_2.zip', output.parent, native_output=output)
    elif entry.recipe == 'mm':
        title = int(entry.resource.removeprefix('mm'))
        names = {1: 'mm1.gbpatch', 2: 'mm2.gbpatch', 3: 'mmw3dx_v1_2b.zip', 4: 'mmw4dx_v1_1.zip'}
        args = argparse.Namespace(title=title, output=output.parent, native_output=output)
        setattr(args, 'original' + str(title), original)
        setattr(args, 'patch' + str(title), root / names[title])
        reader.freeze(args)
    else:
        raise ValueError('Unsupported native presentation recipe: ' + entry.recipe)


def emit_cpp(path):
    rows = ['// Generated native presentation registry. Do not commit.',
            'const NativeDataKind native_data_kinds[] = {']
    for name, entry in KINDS.items():
        rows.append('    {' + ','.join((json.dumps(name), entry.checksum,
            entry.source_identity, entry.binder, json.dumps(entry.required_plugin),
            entry.legacy_battery)) + '},')
    rows.append('};')
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    text = '\n'.join(rows) + '\n'
    if not path.is_file() or path.read_text(encoding='utf-8') != text:
        path.write_text(text, encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cpp', type=Path, required=True)
    emit_cpp(parser.parse_args().cpp)
