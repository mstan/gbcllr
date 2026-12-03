"""Read title-owned metadata and generate build metadata, never game assets."""
import argparse
import json
from pathlib import Path
import re

def title_file(root,relative):
    path=(root/relative).resolve()
    if not path.is_relative_to(root) or not path.is_file():
        raise ValueError(f'Missing or external title input: {relative}')
    return path

def load_title(path):
    path=Path(path).resolve()
    data=json.loads(path.read_text(encoding='utf-8-sig'))
    if data.get('format',1) not in (1,2):raise ValueError('Unsupported title manifest format')
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_-]*',data.get('id',path.parent.name)):
        raise ValueError('Invalid title identity')
    games=data.get('games',{})
    if not games or data.get('default') not in games:raise ValueError('Title has no valid default variant')
    for key,game in games.items():
        if not re.fullmatch(r'[a-z0-9][a-z0-9_-]*',key):raise ValueError('Invalid variant key')
        if game.get('model') not in ('dmg','cgb'):raise ValueError('Invalid hardware model')
        if not re.fullmatch(r'[0-9a-f]{64}',game.get('sha256','')):raise ValueError('Invalid cartridge identity')
        if not game.get('title'):raise ValueError('Missing game title')
        title_file(path.parent,game['boxart'])
        if game.get('mod'):title_file(path.parent,game['mod'])
    for source in data.get('hooks',[]):title_file(path.parent,source)
    for name in data.get('legacy_saves',[]):
        if Path(name).name!=name or '/' in name or '\\' in name:raise ValueError('Legacy save names must be filenames')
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
    variants=[];covers=[];mods=[]
    for key,game in data['games'].items():
        art='assets/boxart/'+key+Path(game['boxart']).suffix
        package='assets/mods/'+key+'.gbmod' if game.get('mod') else ''
        variants.append('    {'+','.join(strings(item) for item in [key,game['title'],game['sha256'],art,package])+','+('true' if game['model']=='cgb' else 'false')+'},')
        covers.append((str(title_file(path.parent,game['boxart'])),art))
        if game.get('mod'):mods.append((str(title_file(path.parent,game['mod'])),package))
    identity=data.get('id',path.parent.name)
    title=data.get('name',data['games'][data['default']]['title'])
    text=['namespace {','constexpr gbcllr::TitleVariant title_variants[] = {',*variants,'};']
    if data.get('legacy_saves'):
        text+=['constexpr std::string_view title_legacy_saves[] = {',
               *['    '+strings(name)+',' for name in data['legacy_saves']],'};']
    text+=['const gbcllr::TitleDefinition compiled_title{'+','.join(strings(item) for item in [identity,title,data['default']])+',title_variants,'+
           ('std::span<const std::string_view>(title_legacy_saves)' if data.get('legacy_saves') else '{}')+'};','}']
    write_changed(output/'title_config.inc','\n'.join(text)+'\n')
    lines=['# Generated title metadata. Do not commit.']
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
