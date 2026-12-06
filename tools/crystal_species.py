"""Read optional Gen2 species data from an owned, original Crystal cartridge.

The original Yellow image supplies its IDs and move vocabulary. No donor code
is executed and no expanded or patched game image is generated.
"""
from pathlib import Path
import hashlib,json
from native_data import write_data
from species_graphics import crystal_picture,gen1_picture,centered_picture

def read_species(yellow_path,crystal_path,metadata_path,output):
    yellow=Path(yellow_path).read_bytes();crystal=Path(crystal_path).read_bytes()
    metadata=json.loads(Path(metadata_path).read_text(encoding='utf-8'))
    if hashlib.sha256(yellow).hexdigest()!=metadata['yellow_sha256'] or hashlib.sha256(crystal).hexdigest()!=metadata['crystal_sha256']:
        raise ValueError('Select the supported original Yellow and Crystal cartridges')
    def location(pair):
        bank,address=pair
        if not 0<=bank<128 or not 0<=address<0x8000 or bank and address<0x4000:raise ValueError('Invalid species source address')
        return bank*0x4000+(address-0x4000 if bank else address)
    def source(game,key):return location(metadata[game][key])
    def word(data,at):return int.from_bytes(data[at:at+2],'little')
    order=yellow[source('yellow','PokedexOrder'):source('yellow','PokedexOrder')+190]
    indexes={national:index+1 for index,national in enumerate(order) if 1<=national<=151}
    new_ids=list(range(0xbf,0xff))+metadata['internal_gaps']
    if len(new_ids)!=100 or len(set(new_ids))!=100 or any(v in indexes.values() for v in new_ids):raise ValueError('Invalid Extended species allocation')
    indexes.update({national:species for national,species in zip(range(152,252),new_ids)})
    yellow_tms=yellow[source('yellow','TechnicalMachines'):source('yellow','TechnicalMachines')+55]
    crystal_tms=crystal[source('crystal','TMHMMoves'):source('crystal','TMHMMoves')+57]
    arrays={name:[] for name in ['species','headers','names','front_expected','back_expected','sprite_bytes','dex_bytes','evolution_bytes','cry','icons']}
    # Match the retail loader: one grass rate/list, then one water rate/list.
    # These original records guard optional encounters against other live mods.
    arrays['wild_encounters']=[]
    table=source('yellow','WildDataPointers');bank=metadata['yellow']['WildDataPointers'][0]
    for map_id in range(metadata['wild_map_count']):
        at=location([bank,word(yellow,table+map_id*2)])
        for _ in range(2):
            rate=yellow[at];at+=1;record=list(yellow[at:at+20]) if rate else [0]*20
            if len(record)!=20:raise ValueError('Incomplete original encounter record')
            arrays['wild_encounters'].extend([rate,*record])
            if rate:at+=20
    pictures=[];dex_ranges=[];evo_ranges=[]
    pic_table=source('crystal','PokemonPicPointers')
    first_bank=crystal[pic_table+151*6];pic_fix=metadata['crystal']['ChikoritaFrontpic'][0]-first_bank
    def picture(national,back,dimensions):
        at=(source('crystal','UnownPicPointers') if national==201 else pic_table+(national-1)*6)+3*back
        bank=crystal[at]+pic_fix;pointer=word(crystal,at+1)
        if not 0x4000<=pointer<0x8000:raise ValueError('Invalid species picture pointer: '+str(national))
        raw=crystal_picture(crystal,bank*0x4000+pointer-0x4000)
        width,height=(6,6) if back else (dimensions>>4,dimensions&15)
        if not 1<=width<=7 or width!=height or len(raw)<width*height*16:raise ValueError('Unsupported species picture dimensions')
        # Crystal's picture stream is in column-major tile order. Feed the
        # original Gen1 packer a row-major square; retain native back size.
        tiles=b''.join(raw[(x*height+y)*16:(x*height+y+1)*16] for y in range(height) for x in range(width))
        packed=gen1_picture(tiles,width);offset=len(arrays['sprite_bytes']);arrays['sprite_bytes'].extend(packed)
        arrays['back_expected' if back else 'front_expected'].extend(centered_picture(tiles,width,height))
        return [offset,len(packed)]
    type_map={9:5,27:8}
    icon_by_type={22:7,7:6,3:8,21:5,25:5,2:4,4:9,5:2,8:0,24:3,0:9,26:8}
    for national in range(152,252):
        species=indexes[national];at=source('crystal','BaseData')+(national-1)*32;stats=crystal[at:at+32]
        if len(stats)!=32 or stats[0]!=national:raise ValueError('Crystal base data differs')
        arrays['species'].append(species)
        name=crystal[source('crystal','PokemonNames')+(national-1)*10:source('crystal','PokemonNames')+national*10]
        arrays['names'].extend(name+bytes([0x50]))
        front,back=picture(national,False,stats[17]),picture(national,True,stats[17]);pictures.extend(front+back)
        evo_ptr=word(crystal,source('crystal','EvosAttacksPointers')+(national-1)*2)
        cursor=0x10*0x4000+evo_ptr-0x4000;evos=[]
        for _ in range(16):
            method=crystal[cursor];cursor+=1
            if not method:break
            size=3 if method==5 else 2
            arguments=crystal[cursor:cursor+size];cursor+=size;target=indexes.get(arguments[-1])
            if not target:continue
            if method==1:evos.extend((1,arguments[0],target))
            elif method==2:
                # Original Gen1 stones; other Gen2 held-item methods retain
                # the existing Yellow enhancement's level30 approximation.
                stone={8:10,22:32,23:33,24:34,34:47}.get(arguments[0])
                evos.extend((2,stone,1,target) if stone else (1,30,target))
            elif method==3:evos.extend((3,1,target))
            elif method==4:evos.extend((1,20,target))
            elif method==5:evos.extend((1,arguments[0],target))
            else:raise ValueError('Unsupported Crystal evolution method')
        else:raise ValueError('Unterminated evolution record')
        learn=[]
        for _ in range(128):
            level=crystal[cursor];cursor+=1
            if not level:break
            move=crystal[cursor];cursor+=1
            if 1<=move<=165:learn.append((level,move))
        else:raise ValueError('Unterminated learnset')
        initial=[move for level,move in learn if level==1][:4] or ([learn[0][1]] if learn else [33])
        initial=(initial+[0]*4)[:4]
        evo=evos+[0]+[v for level,move in learn if level>1 for v in (level,move)]+[0]
        evo_ranges.extend((len(arrays['evolution_bytes']),len(evo)));arrays['evolution_bytes'].extend(evo)
        tm_flags=[0]*7
        for i,move in enumerate(yellow_tms):
            for j,crystal_move in enumerate(crystal_tms):
                if move==crystal_move and stats[24+j//8]&(1<<(j&7)):tm_flags[i//8]|=1<<(i&7)
        header=[species,*stats[1:5],stats[5],type_map.get(stats[7],stats[7]),type_map.get(stats[8],stats[8]),stats[9],stats[10],stats[17],0,0x40,0,0x60,*initial,stats[22],*tm_flags,0]
        if len(header)!=28:raise ValueError('Invalid native species header')
        arrays['headers'].extend(header)
        dex_at=location(metadata['dex_entries'][national-152]);end=crystal.index(0x50,dex_at,dex_at+14)
        category=crystal[dex_at:end+1];height=word(crystal,end+1);weight=word(crystal,end+3);start=end+5
        stop=crystal.index(0x50,start,start+512)
        text=crystal[start:stop]
        if any(v<0x40 for v in text):raise ValueError('Dex text needs an explicit native control conversion')
        dex=category+bytes([height//100,height%100])+weight.to_bytes(2,'little')+bytes([0])+text+bytes([0x5f,0x50,0x50])
        dex_ranges.extend((len(arrays['dex_bytes']),len(dex)));arrays['dex_bytes'].extend(dex)
        i=national-152;arrays['cry'].extend((0x25,(0x40+i*5)&255,((0x60+i*3)&255)|1));arrays['icons'].append(icon_by_type.get(header[6],0))
    typed={name:('uint8_t',values) for name,values in arrays.items()}
    typed.update(pictures=('uint32_t',pictures),dex_ranges=('uint32_t',dex_ranges),evo_ranges=('uint32_t',evo_ranges))
    typed['hook_guards']=('uint8_t',[v for pair in metadata['hooks'] for v in yellow[location(pair):location(pair)+16]])
    checksum=write_data(output,metadata['yellow_sha256'],metadata['crystal_sha256'],typed)
    return typed,checksum
