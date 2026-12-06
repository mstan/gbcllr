"""Stage engine-owned readers, authored patch data and an application-local Python.

This is build plumbing. None of these steps are presented to players.
"""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shutil
import sys
import urllib.request
import zipfile

ROOT=Path(__file__).resolve().parents[1]
PROVIDERS={
    'yellow-gen2':(['crystal_species.py','species_graphics.py'],['gen1']),
    'mm1-dx':(['mm1_dx_data.py'],['mm1']),
    'mm2-dx':(['mm1_dx_data.py'],['mm2']),
    'mm3-dx':(['mm3_dx_data.py','mm5_dx_data.py'],['mm3']),
    'mm4-dx':(['mm3_dx_data.py','mm5_dx_data.py'],['mm4']),
    'mm5-dx':(['mm5_dx_data.py'],['mm5']),
    'sml2-dx':(['sml2_presentation.py','mm5_dx_data.py'],['sml2'])}

def stage(destination,kinds):
    destination=Path(destination);destination.mkdir(parents=True,exist_ok=True)
    previous_file=destination/'files.json'
    previous=json.loads(previous_file.read_text(encoding='utf-8')) if previous_file.is_file() else {}
    scripts=destination/'readers';scripts.mkdir(exist_ok=True);staged=[]
    files={'prepare_native_data.py','native_data.py','rom_reference.py'};data=set()
    for kind in kinds:
        readers,resources=PROVIDERS[kind];files.update(readers);data.update(resources)
    for name in files:
        shutil.copy2(ROOT/'tools'/name,scripts/name);staged.append(scripts/name)
    for name in data:
        source=ROOT/'mods/data'/name;target=destination/'resources'/name;target.mkdir(parents=True,exist_ok=True)
        for file in source.iterdir():
            if file.is_file():shutil.copy2(file,target/file.name);staged.append(target/file.name)
    runtime=destination/'python';runtime.mkdir(exist_ok=True)
    if os.name=='nt':
        metadata=json.loads((ROOT/'tools/python-embed-windows.json').read_text(encoding='utf-8'))
        cache=Path(os.environ.get('XDG_CACHE_HOME',destination/'downloads'))/'gbcllr-tools';cache.mkdir(parents=True,exist_ok=True)
        archive=cache/Path(metadata['url']).name
        if not archive.is_file() or hashlib.sha256(archive.read_bytes()).hexdigest()!=metadata['sha256']:
            temporary=archive.with_suffix('.tmp')
            try:
                with urllib.request.urlopen(metadata['url']) as source,temporary.open('wb') as output:shutil.copyfileobj(source,output)
                if hashlib.sha256(temporary.read_bytes()).hexdigest()!=metadata['sha256']:raise ValueError('Python runtime download identity differs')
                temporary.replace(archive)
            finally:
                if temporary.exists():temporary.unlink()
        with zipfile.ZipFile(archive) as zipped:
            for entry in zipped.infolist():
                path=Path(entry.filename)
                if path.is_absolute() or '..' in path.parts:raise ValueError('External runtime member')
            zipped.extractall(runtime)
            staged.extend(runtime/entry.filename for entry in zipped.infolist() if not entry.is_dir())
        # Keep isolation and no site imports, while permitting the owned readers.
        (runtime/'python312._pth').write_text('python312.zip\n.\n../readers\n',encoding='utf-8')
        staged.append(runtime/'python312._pth')
    else:
        # A source build already declares Python. Package its interpreter and
        # standard library locally; the player does not run or select it.
        import sysconfig
        binary=runtime/'bin';binary.mkdir(exist_ok=True);shutil.copy2(sys.executable,binary/'python3')
        library=runtime/'lib'/('python'+sysconfig.get_python_version())
        shutil.copytree(sysconfig.get_path('stdlib'),library,dirs_exist_ok=True,ignore=shutil.ignore_patterns('site-packages','__pycache__','test','tests','idlelib','tkinter','ensurepip'))
        shared=Path(sysconfig.get_config_var('LIBDIR') or '')/(sysconfig.get_config_var('LDLIBRARY') or '')
        if shared.is_file():shutil.copy2(shared,runtime/'lib'/shared.name)
        staged.extend(file for file in runtime.rglob('*') if file.is_file())
    (destination/'README.txt').write_text('Python runtime: Python Software Foundation; see python/LICENSE.txt.\nNative readers: gbcllr.\nDX authors and original patch notices are retained under resources.\n',encoding='utf-8')
    staged.append(destination/'README.txt')
    inventory={file.relative_to(destination).as_posix():hashlib.sha256(file.read_bytes()).hexdigest() for file in staged}
    # An incremental build may replace an authored input with original-image
    # references. Remove only unchanged files from our preceding inventory;
    # stale resource bytes must never survive into the packaged application.
    for name,checksum in previous.items():
        if name in inventory:continue
        file=destination/name
        if not file.resolve().is_relative_to(destination.resolve()) or file.is_symlink():
            raise ValueError('External previous native-data resource')
        if file.is_file():
            if hashlib.sha256(file.read_bytes()).hexdigest()!=checksum:
                raise ValueError('Previous native-data resource was modified: '+name)
            file.unlink()
    (destination/'files.json').write_text(json.dumps(inventory,indent=2)+'\n',encoding='utf-8')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--kind',action='append',required=True,choices=PROVIDERS)
    args=parser.parse_args();stage(args.output,args.kind)
