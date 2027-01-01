"""Read title-owned metadata and generate build metadata, never game assets."""
import argparse
import json
import sys
from pathlib import Path
import re
import hashlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "external/shared-cores/recomp-platform-core"))
from recomp_project import read_manifest

from native_data_registry import KINDS as NATIVE_DATA, inputs as native_data_inputs

def title_file(root,relative):
    path=(root/relative).resolve()
    if not path.is_relative_to(root) or not path.is_file():
        raise ValueError(f'Missing or external title input: {relative}')
    return path

def mod_file(root,value):
    if not isinstance(value,str):raise ValueError('mod must be a path or builtin:name')
    if value.startswith('builtin:'):
        name=value.removeprefix('builtin:')
        if not re.fullmatch(r'[a-z0-9][a-z0-9-]*',name):raise ValueError('Invalid built-in mod name')
        return title_file(Path(__file__).resolve().parents[1]/'mods',name+'.gbmod')
    return title_file(root,value)

def load_title(path):
    path=Path(path).resolve()
    data=read_manifest(path, format='json')
    if data.get('format',1) not in (1,2):raise ValueError('Unsupported title manifest format')
    identity=data.get('id')
    if not isinstance(identity,str) or not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_-]*',identity):
        raise ValueError('Title manifest requires a stable id using letters, digits, hyphens or underscores')
    if not isinstance(data.get('legacy_preferences',False),bool):raise ValueError('legacy_preferences must be a boolean')
    features=data.get('features',[])
    if not isinstance(features,list) or any(item not in ('oracle-native-data','oracle-owner-cache') for item in features):
        raise ValueError('Unsupported title feature')
    games=data.get('games',{})
    if not games or data.get('default') not in games:raise ValueError('Title has no valid default variant')
    for key,game in games.items():
        if not re.fullmatch(r'[a-z0-9][a-z0-9_-]*',key):raise ValueError('Invalid variant key')
        if game.get('model') not in ('dmg','cgb'):raise ValueError('Invalid hardware model')
        if not re.fullmatch(r'[0-9a-f]{64}',game.get('sha256','')):raise ValueError('Invalid cartridge identity')
        if not game.get('title'):raise ValueError('Missing game title')
        legacy=game.get('legacy_save','')
        if not isinstance(legacy,str) or (legacy and not re.fullmatch(r'[A-Za-z0-9_.-]+',legacy)):
            raise ValueError('legacy_save must be the old save id')
        extended=game.get('legacy_extended_save','')
        if not isinstance(extended,str) or (extended and not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_.-]*',extended)):
            raise ValueError('legacy_extended_save must be the old Extended save id')
        dx_save=game.get('legacy_dx_save','')
        if not isinstance(dx_save,str) or (dx_save and not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_.-]*',dx_save)):
            raise ValueError('legacy_dx_save must be the old DX save id')
        regions=game.get('copied_code',[])
        if not isinstance(regions,list):raise ValueError('copied_code must be a list')
        for region in regions:
            if not isinstance(region,dict) or set(region)!={'source','end','destination'} or any(type(region[k]) is not int for k in region):
                raise ValueError('copied_code requires integer source, end and destination')
            start,end,destination=(region[k] for k in ('source','end','destination'))
            if not 0<=start<end or not (0xc000<=destination<0xe000 or 0xff80<=destination<0xffff) or destination+end-start>(0xe000 if destination<0xe000 else 0xffff):
                raise ValueError('copied_code must map an original ROM range into writable code memory')
        title_file(path.parent,game['boxart'])
        if game.get('mod'):mod_file(path.parent,game['mod'])
        if not isinstance(game.get('mod_author',''),str):raise ValueError('mod_author must be a string')
        if game.get('native_data') and game['native_data'] not in NATIVE_DATA:raise ValueError('Unsupported native data provider')
        sources=game.get('content_sources',[])
        if not isinstance(sources,list) or len(sources)>1:raise ValueError('A native reader supports at most one source cartridge')
        source_ids=set()
        for source in sources:
            if not isinstance(source,dict) or set(source)!={'id','name','sha256'}:
                raise ValueError('content_sources requires id, name and sha256')
            if not re.fullmatch(r'[a-z0-9][a-z0-9_.-]*',source['id']) or source['id'] in source_ids:
                raise ValueError('Invalid or duplicate content source id')
            if not source['name'] or not re.fullmatch(r'[0-9a-f]{64}',source['sha256']):
                raise ValueError('Invalid source cartridge identity')
            source_ids.add(source['id'])
        hooks=game.get('native_hooks',{})
        if not isinstance(hooks,dict):raise ValueError('native_hooks must name lists of bank, address and optional argument')
        for group,sites in hooks.items():
            if not re.fullmatch(r'[a-z0-9][a-z0-9_-]*',group) or not isinstance(sites,list) or not sites:
                raise ValueError('Invalid native hook group')
            for site in sites:
                if not isinstance(site,list) or len(site) not in (2,3) or any(type(n) is not int or not 0<=n<=65535 for n in site):
                    raise ValueError('Native hook sites require uint16 bank, address and optional argument')
        if game.get('native_checkpoint','') not in ('','direct','frame-picture'):
            raise ValueError('Unsupported native checkpoint format')
        if game.get('dx_mod'):mod_file(path.parent,game['dx_mod'])
    for source in data.get('hooks',[]):title_file(path.parent,source)
    return path,data

def cmake_quote(text):
    marker='='
    while ']'+marker+']' in text:marker+='='
    return '['+marker+'['+text+']'+marker+']'

def write_changed(path,text):
    if not path.is_file() or path.read_text(encoding='utf-8')!=text:
        path.write_text(text,encoding='utf-8')

def emit(manifest,output):
    path,data=load_title(manifest)
    output=Path(output);output.mkdir(parents=True,exist_ok=True)
    strings=lambda value:json.dumps(str(value),ensure_ascii=False)
    variants=[];covers=[];mods=[];declarations=[]
    for key,game in data['games'].items():
        sources=game.get('content_sources',[])
        source_array='{}'
        if sources:
            source_array='title_sources_'+str(len(variants))
            declarations.append('constexpr gbcllr::TitleContentSource '+source_array+'[] = {'+
                ','.join('{'+','.join(strings(source[k]) for k in ('id','name','sha256'))+'}' for source in sources)+'};')
        hook_groups=[]
        for index,(group,sites) in enumerate(game.get('native_hooks',{}).items()):
            name='title_hooks_'+str(len(variants))+'_'+str(index)
            declarations.append('constexpr gbcllr::TitleHookSite '+name+'[] = {'+
                ','.join('{'+','.join(str(n) for n in site)+'}' for site in sites)+'};')
            hook_groups.append('{'+strings(group)+','+name+'}')
        hook_array='{}'
        if hook_groups:
            hook_array='title_hook_groups_'+str(len(variants))
            declarations.append('constexpr gbcllr::TitleHookGroup '+hook_array+'[] = {'+','.join(hook_groups)+'};')
        art='assets/boxart/'+key+Path(game['boxart']).suffix
        mod=game.get('mod','')
        package=('assets/mods/'+mod.removeprefix('builtin:')+'.gbmod' if mod.startswith('builtin:') else 'assets/mods/'+key+'.gbmod') if mod else ''
        kind=game.get('native_data','');revision='';dx=game.get('dx_mod','')
        dx_package=('assets/mods/'+dx.removeprefix('builtin:')+'.gbmod' if dx.startswith('builtin:') else 'assets/mods/'+key+'-dx.gbmod') if dx else ''
        if kind:
            engine=Path(__file__).resolve().parents[1]
            sources=native_data_inputs(engine,kind)
            revision=hashlib.sha256(b''.join(source.read_bytes() for source in sources)).hexdigest()
        variants.append('    {'+','.join(strings(item) for item in [key,game['title'],game['sha256'],art,package])+','+('true' if game['model']=='cgb' else 'false')+','+','.join(strings(item) for item in [game.get('legacy_save',''),game.get('mod_author',''),kind,revision,dx_package,game.get('legacy_extended_save',''),game.get('legacy_dx_save','')])+','+source_array+','+hook_array+','+strings(game.get('native_checkpoint',''))+'},')
        covers.append((str(title_file(path.parent,game['boxart'])),art))
        if mod:mods.append((str(mod_file(path.parent,mod)),package))
        if dx:mods.append((str(mod_file(path.parent,dx)),dx_package))
    identity=data['id']
    title=data.get('name',data['games'][data['default']]['title'])
    text=['namespace {',*declarations,'constexpr gbcllr::TitleVariant title_variants[] = {',*variants,'};']
    text+=['const gbcllr::TitleDefinition compiled_title{'+','.join(strings(item) for item in [identity,title,data['default']])+',title_variants,'+('true' if data.get('legacy_preferences',False) else 'false')+'};','}']
    write_changed(output/'title_config.inc','\n'.join(text)+'\n')
    lines=['# Generated title metadata. Do not commit.']
    lines.append('set(GBCLLR_TITLE_NATIVE_DATA '+ ' '.join(cmake_quote(item) for item in sorted({game['native_data'] for game in data['games'].values() if game.get('native_data')}))+')')
    for feature,option in [('oracle-native-data','GBCLLR_ORACLE_GFX_DATA'),('oracle-owner-cache','GBCLLR_ORACLE_SHARED_OWNER')]:
        lines.append('set('+option+' '+('ON' if feature in data.get('features',[]) else 'OFF')+' CACHE BOOL "Declared title service" FORCE)')
    for name,values in [('GBCLLR_TITLE_HOOKS',[str(title_file(path.parent,item)) for item in data.get('hooks',[])]),
                        ('GBCLLR_TITLE_ASSET_SOURCES',[item[0] for item in covers+mods]),
                        ('GBCLLR_TITLE_ASSET_DESTINATIONS',[item[1] for item in covers+mods])]:
        lines.append('set('+name+' '+ ' '.join(cmake_quote(item) for item in values)+')')
    lines.append('set(GBCLLR_TITLE_ROOT '+cmake_quote(str(path.parent))+')')
    write_changed(output/'title.cmake','\n'.join(lines)+'\n')
    return data

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();emit(args.manifest,args.output)
