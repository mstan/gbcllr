"""Read SML2 presentation records through the original game's data tables.

No donor instructions execute. The BPS reader supplies individual data slices;
the source cartridge remains unchanged. The shared launcher prepares these
tables automatically from the player-selected original cartridge.
"""

import hashlib
from pathlib import Path
import re

from mm5_dx_data import PresentationSlices

ORIGINAL = '5450dce1bd0c073964c374b5b5b5729dce8d00f2e807892c34af32b8bce1392e'
COLOR = '1dd604a91b9ee99ef381cc795da3ae28c72d04ba9de78b355df829e56ce49c46'
PATCH = '6413a8cd1b669b25b55b8095a0f660f8c0f606d4933ea5eeb0c571317591d22d'
BOSS_STAGE_ORDER = (5,13,9,19,23,16,24)


class CartridgeData:
    def __init__(self, data):
        self.data = data

    def read(self, bank, pointer, size):
        if size < 0 or not 0 <= bank < 64:
            raise ValueError('Invalid presentation record')
        low, high = (0, 0x4000) if bank == 0 else (0x4000, 0x8000)
        if pointer < low or pointer + size > high:
            raise ValueError('Presentation record crosses its cartridge bank')
        start = bank * 0x4000 + pointer - low
        result = (bytes(self.data.byte(start + i) for i in range(size))
                  if isinstance(self.data, PresentationSlices) else self.data[start:start + size])
        if len(result) != size:
            raise ValueError('Truncated presentation record')
        return result

    def word(self, bank, pointer):
        return int.from_bytes(self.read(bank, pointer, 2), 'little')


def open_cartridges(original, patch):
    data = Path(original).read_bytes()
    if hashlib.sha256(data).hexdigest() != ORIGINAL:
        raise ValueError('SML2 color requires the original English V1.0 cartridge')
    from rom_reference import decode
    patch_data = decode(Path(patch).read_bytes(),data)
    if hashlib.sha256(patch_data).hexdigest() != PATCH:
        raise ValueError('SML2 presentation patch identity differs')
    return CartridgeData(data), CartridgeData(PresentationSlices(data, patch_data))


def level_header(cartridge, stage):
    if not 0 <= stage < 32:
        raise ValueError('Invalid SML2 stage')
    # The stage selector copies this twenty-byte record into A800..A813.
    pointer = cartridge.word(1, 0x55cb + stage * 2)
    return cartridge.read(1, pointer, 20)


def level_geometry(cartridge, stage):
    header = level_header(cartridge, stage)
    bank, sublevel = header[13], header[18] & 15
    return geometry_stream(cartridge, bank, sublevel)


def geometry_stream(cartridge, bank, sublevel):
    if not 0<=sublevel<16:raise ValueError('Invalid level-data stream')
    pointer = cartridge.word(bank, 0x42f0 + sublevel * 2)
    output = bytearray()
    # Home 0386 writes B000..DFFF. Runs stop at each 256-byte page;
    # when the first byte ends a page, its following byte is a new token.
    while len(output) < 0x3000:
        value = cartridge.read(bank, pointer, 1)[0]
        pointer += 1
        output.append(value & 127)
        if value & 128 and len(output) % 256:
            count = cartridge.read(bank, pointer, 1)[0] or 256
            pointer += 1
            output.extend(bytes([value & 127]) * min(count, 256 - len(output) % 256))
    return bytes(output)


def level_blocks(cartridge, stage):
    header = level_header(cartridge, stage)
    # Home 03F7..0410 copies exactly 512 bytes from bank8 to A600.
    return cartridge.read(8, int.from_bytes(header[11:13], 'little'), 512)


def level_graphics(cartridge, stage, *, color=False):
    """Return loader-owned base graphics, before Mario's power-form upload."""
    if not 0 <= stage < 32:
        raise ValueError('Invalid SML2 stage')
    output = bytearray(0x1800)
    prop = cartridge.read(0, 0x360a + stage, 1)[0]
    environment, group = prop & 15, prop >> 4

    def copy(bank, pointer, destination, size):
        start = destination - 0x8000
        if start < 0 or start + size > len(output):
            raise ValueError('Invalid graphics destination')
        output[start:start + size] = cartridge.read(bank, pointer, size)

    # Home0669 skips this initial upload in DX; a separate power-form
    # producer owns DX Mario's graphics and will be read independently.
    if not color:
        copy(6, 0x4000 + min(environment, 2) * 0x800, 0x8000, 0x800)
    copy(7, cartridge.word(0, 0x0763 + group * 2), 0x8e80, 0x380)
    copy(27, 0x7000 + group * 0x300, 0x8800, 0x300)
    for table, destination, size in ((0x362a, 0x8b00, 0x380), (0x36aa, 0x9200, 0x600)):
        record = cartridge.read(0, table + stage * 4, 4)
        copy(record[0], int.from_bytes(record[2:4], 'little'), destination, size)
    return bytes(output)


def color_graphics(cartridge, stage, *, fire=False, luigi=False):
    """Replay declarative graphics copies, without executing DX guest code."""
    output = bytearray(0x4000)
    output[:0x1800] = level_graphics(cartridge, stage, color=True)

    def copy(bank, pointer, vram_bank, destination, size):
        start = vram_bank * 0x2000 + destination - 0x8000
        if not 0 <= start < start + size <= len(output):
            raise ValueError('Invalid color graphics destination')
        output[start:start + size] = cartridge.read(bank, pointer, size)

    # File-loader20:6AA3 installs the shared second-bank atlas. Stage HUD
    # setup24:7912 then replaces its upper portion using actual stage records.
    copy(0x20, 0x5d00, 1, 0x8800, 0x300)
    copy(0x20, 0x5000, 1, 0x8b00, 0xd00)
    special = {9:0x4d00, 12:0x5a00, 13:0x6700}
    copy(0x24, special.get(stage, 0x4000), 1, 0x8b00, 0xd00)
    # 24:7884 selects Mario's graphics from A21A, then home1952 uploads
    # the constant companion bank too. Power0/1 share these textures.
    environment = cartridge.read(0, 0x360a + stage, 1)[0] & 15
    source = (0x5a00 if environment >= 2 else 0x4200) + (0x800 if fire else 0)
    bank = 0x2b if luigi else 0x2a
    copy(bank, source, 0, 0x8000, 0x800)
    copy(bank, 0x4a00, 1, 0x8000, 0x800)
    return bytes(output)


def hud_attributes(cartridge, stage):
    # 24:7923 selects a pointer by stage and copies the visible twenty cells.
    pointer = cartridge.word(0x24, 0x6000 + stage * 2)
    return cartridge.read(0x24, pointer, 20)


def title_presentation(original, color):
    """Home2ABE / 05:4043 and DX20:6A40 title-loader records."""
    old = bytearray(0x2000)
    old[0x1800:] = bytes([255]) * 0x800  # BlankBGMap1, home0327.
    old[:0x1800] = original.read(5, 0x41e5, 0x1800)
    old[0x1800:0x1c00] = original.read(5, 0x59e5, 0x400)
    colored = bytearray(0x4000)
    colored[0x1800:0x2000] = bytes([255]) * 0x800
    colored[:0x800] = color.read(0x2a, 0x4200, 0x800)
    colored[0x800:0x1800] = color.read(0x20, 0x4000, 0x1000)
    colored[0x1800:0x1c00] = color.read(5, 0x59e5, 0x400)
    colored[0x2000:0x2800] = color.read(0x2a, 0x4a00, 0x800)
    colored[0x2800:0x2b00] = color.read(0x20, 0x5d00, 0x300)
    colored[0x2b00:0x3800] = color.read(0x20, 0x5000, 0xd00)
    colored[0x3800:0x3a40] = color.read(0x20, 0x6800, 0x240)
    #20:6A8A stores the actual high/low BG and OBJ pointer registers.
    return old, colored, color.read(0x26, 0x7870, 64), color.read(0x26, 0x78b0, 64)


def file_presentation(original, color):
    """Home2B8B and native0C:4000 file-selector data copies."""
    old, colored, _, _ = title_presentation(original, color)
    for cartridge, output in ((original, old), (color, colored)):
        for bank, pointer, destination, size in (
            (7,0x5e00,0x9200,0x600), (7,0x6a00,0x8e80,0x380),
            (6,0x4000,0x8000,0x800), (27,0x7000,0x8800,0x300),
            (12,0x6aca,0x8b00,0x380), (12,0x4a52,0x9800,0x400)):
            start = destination - 0x8000
            output[start:start+size] = cartridge.read(bank,pointer,size)
    # DX25:4234 publishes its BG pointer and a 0x234-byte attribute rectangle.
    colored[0x3800:0x3a34] = color.read(0x25,0x4000,0x234)
    return old, colored, color.read(0x26,0x7d17,64), color.read(0x26,0x78b0,64)


def gameover_presentation(original, color):
    """Home27B2 copies bank0C data; DX27:4505 supplies cell attributes."""
    old = bytearray(0x2000)
    old[:0x1800] = original.read(12, 0x4c92, 0x1800)
    old[0x1800:0x1b00] = original.read(12, 0x6492, 0x300)
    colored = bytearray(0x4000)
    colored[:0x1800] = color.read(12, 0x4c92, 0x1800)
    colored[0x1800:0x1b00] = color.read(12, 0x6492, 0x300)
    if old[0x1800:0x1b00] != colored[0x1800:0x1b00]:
        raise ValueError('Game Over map geometry changed')
    colored[0x3800:0x3a40] = color.read(0x27, 0x4000, 0x240)
    return old, colored, color.read(0x26, 0x7c39, 64), color.read(0x26, 0x7c51, 64)


def sprite_records(cartridge, bank, table, count, *, marker=0x80, marker_offset=0, sparse=False):
    """Walk bounded sprite pointer tables and their four-byte data records."""
    records = []
    for frame in range(count):
        pointer = cartridge.word(bank, table + frame * 2)
        pieces = bytearray()
        for _ in range(64):
            if not 0x4000<=pointer<=0x7ffc:
                if sparse:pieces.clear();break
                raise ValueError('SML2 sprite pointer is outside its bank')
            piece = cartridge.read(bank, pointer, 4)
            if piece[marker_offset] == marker:
                break
            pieces.extend(piece)
            pointer += 4
        else:
            if sparse:pieces.clear()
            else:raise ValueError('Unterminated SML2 sprite record')
        records.append(bytes(pieces))
    return records


def world_map(cartridge):
    #0F:7174..71AB copies four32x32 source quadrants, with64-cell output
    # stride, through6AE5 and home3E22 into bank0 SRAM B000..BFFF.
    output = bytearray(4096)
    for quadrant in range(4):
        source = cartridge.read(13,0x7000 + quadrant*1024,1024)
        top,left = (quadrant//2)*32,(quadrant%2)*32
        for row in range(32):
            start = (top+row)*64 + left
            output[start:start+32] = source[row*32:(row+1)*32]
    return bytes(output)


def world_presentation(original, color):
    old,colored,_,_=file_presentation(original,color)
    for cartridge,output in ((original,old),(color,colored)):
        output[:0x1800]=cartridge.read(13,0x4000,0x1800)
        layout=world_map(cartridge)
        for row in range(32):output[0x1800+row*32:0x1820+row*32]=layout[row*64:row*64+32]
        # Native0F:7245 initializes the first two Window rows to blank E1.
        output[0x1c00:0x1c40]=bytes([0xe1])*64
    colored[:0x200]=color.read(0x24,0x7400,0x200)
    attributes=color.read(0x29,0x6542,256)
    for cell,tile in enumerate(colored[0x1800:0x1c00]):colored[0x3800+cell]=attributes[tile]
    return old,colored,color.read(0x26,0x6380,64),color.read(0x26,0x6400,64)


def castle_gate_presentation(original, color):
    old,colored,_,_=gameover_presentation(original,color)
    # DX27:44C0 selects the gate's own palette pointers over the shared
    # native bank0C six-coin panel graphics/map and27:4000 attributes.
    declaration=color.read(0x27,0x44c0,10)
    if declaration!=bytes.fromhex('3e70eadca13e42eadda1') or color.read(0x27,0x4486,10)!=bytes.fromhex('3e70eadea13e5aeadfa1'):
        raise ValueError('Castle gate palette declaration changed')
    colored[0x3800:0x3a40]=color.read(0x27,0x4240,0x240)
    return old,colored,color.read(0x26,0x7042,64),color.read(0x26,0x705a,64)


def copy_record(cartridge, code_bank, address):
    """Read one fixed FarCopyMem declaration (bank,size,source,destination)."""
    record = cartridge.read(code_bank,address,14)
    if record[0]!=0x3e or record[2]!=1 or record[8]!=0x11 or record[11:]!=bytes.fromhex('cdfb2b'):
        raise ValueError('SML2 presentation copy declaration changed')
    bank,size = record[1],int.from_bytes(record[3:5],'little')
    if record[5]==0x21:
        pointer=int.from_bytes(record[6:8],'little')
    elif record[5:8]==bytes.fromhex('cd0979'):
        bank,pointer=0x24,0x7400  # Exact DX0F:7909 Mario selector.
    else:
        raise ValueError('Unsupported presentation copy source')
    return bank,pointer,int.from_bytes(record[9:11],'little'),size


def apply_copy(cartridge, output, bank, pointer, destination, size):
    if not 0x8000<=destination<destination+size<=0xa000:
        raise ValueError('Presentation copy destination is outside VRAM')
    for offset in range(size):
        source=pointer+offset
        if source<0x8000:
            value=cartridge.read(bank,source,1)[0]
        elif source<0xa000:
            # The castle map's final, invisible rows cross7FFF into its
            # already-loaded VRAM. Preserve that actual bus copy behavior.
            value=output[source-0x8000]
        else:
            raise ValueError('Presentation copy source is outside data/VRAM')
        output[destination-0x8000+offset]=value


def map_background_props(cartridge, pointer):
    #15:62A2 has two sentinel-terminated three-byte lists: sprites first,
    # then background props. Preserve the data format rather than OAM captures.
    for group in range(2):
        records=[]
        for _ in range(16):
            record=cartridge.read(15,pointer,3);pointer+=3
            if record[0]==255:break
            records.append(tuple(record))
        else:
            # The producer permits a full sixteen entries. Its first list
            # still advances across the following three-byte separator.
            if group==0:pointer+=3
    return records[:15]  #18:5147 draws the fifteen live background slots.


def draw_background_prop(cartridge, output, x, y, frame):
    if frame==255:return
    pointer=cartridge.word(24,0x63ea+frame*2)
    #18:5147 adds each three-byte command to its live prop origin.
    for _ in range(512):
        dx=cartridge.read(24,pointer,1)[0]
        if dx==255:return
        _,dy,tile=cartridge.read(24,pointer,3);pointer+=3
        output[0x1800+((y+dy)&31)*32+((x+dx)&31)]=tile
    raise ValueError('Unterminated SML2 background prop')


def submap_presentation(original, color, submode):
    loaders={1:0x5208,2:0x50ff,3:0x5371,4:0x549f,5:0x561f,6:0x579a,7:0x56eb,8:0x5880}
    if submode not in loaders:
        raise ValueError('Invalid SML2 submap')
    start=loaders[submode]
    old,colored,_,_=title_presentation(original,color)
    for cartridge,output in ((original,old),(color,colored)):
        for record in range(3):
            apply_copy(cartridge,output,*copy_record(cartridge,15,start+3+record*14))
        if submode==4:
            #0F:54CC clears the following background rows for the space view.
            output[0x1b00:0x1bff]=bytes([0x7e])*255
        props={1:0x65de,2:0x65ba,3:0x6626,4:0x65ff,5:0x6686,6:0x664d,7:0x66aa,8:0x66bc}
        if submode==6:
            for x,y,frame in map_background_props(cartridge,props[submode]):
                draw_background_prop(cartridge,output,x,y,frame)
    # DX replaces the scroll-clear tail with one typed palette setup call.
    tail=color.read(15,start+45,0x40)
    setups=list(re.finditer(bytes.fromhex('3e')+b'[\x26\x29]'+bytes.fromhex('21')+b'..'+bytes.fromhex('c31a19'),tail,re.S))
    if len(setups)!=1:
        raise ValueError('SML2 submap color setup changed')
    setup=setups[0][0]
    if setup[1]==0x29:
        if submode!=7 or setup!=bytes.fromhex('3e29212968c31a19'):
            raise ValueError('Unknown submap graphics producer')
        # Castle29:6829 adds its explicit second-bank graphics before the
        # ordinary palette/attribute setup. These are data-copy declarations.
        for at in (0x682e,0x683a):
            record=color.read(0x29,at,12)
            if record[0]!=0x21 or record[3]!=1 or record[6]!=0x11 or record[9:]!=bytes.fromhex('cd3603'):
                raise ValueError('Castle color graphics declaration changed')
            source=int.from_bytes(record[1:3],'little');size=int.from_bytes(record[4:6],'little');destination=int.from_bytes(record[7:9],'little')
            start_vram=0x2000+destination-0x8000
            colored[start_vram:start_vram+size]=color.read(0x29,source,size)
        setup=color.read(0x29,0x684b,8)
        if setup[:3]!=bytes.fromhex('3e2621') or setup[5:]!=bytes.fromhex('c31a19'):
            raise ValueError('Castle color setup changed')
    pointer=int.from_bytes(setup[3:5],'little')
    code=color.read(0x26,pointer,min(0x100,0x8000-pointer))
    end=code.find(bytes.fromhex('c31a19'))
    if end<0:raise ValueError('Unterminated submap palette declaration')
    code=code[:end+3]
    bg=re.search(bytes.fromhex('3e')+b'(.)'+bytes.fromhex('eadca13e')+b'(.)'+bytes.fromhex('eadda1'),code,re.S)
    obj=re.search(bytes.fromhex('3e')+b'(.)'+bytes.fromhex('eadea13e')+b'(.)'+bytes.fromhex('eadfa1'),code,re.S)
    if bg is None or obj is None:
        raise ValueError('SML2 submap palette pointer is missing')
    address=lambda match:(match[1][0]<<8)|match[2][0]
    #29:6642's B selector maps each actual submap to its eighteen-row data.
    selector=re.search(bytes.fromhex('06')+b'(.)'+re.escape(bytes.fromhex('3e29214266c31a19')),code,re.S)
    attrs={1:0x4000,2:0x4480,3:0x4240,4:0x46c0,5:0x4d80,6:0x4b40,7:0x4fc0,8:0x5200}
    if selector is None or selector[1][0] not in attrs:
        raise ValueError('Invalid submap attribute selector')
    colored[0x3800:0x3a40]=color.read(0x29,attrs[selector[1][0]],0x240)
    return old,colored,color.read(0x26,address(bg),64),color.read(0x26,address(obj),64)


def bonus_presentation(original, color, submode):
    if not 9<=submode<=14:raise ValueError('Invalid SML2 bonus course')
    old,colored,_,_=title_presentation(original,color)
    for cartridge,output in ((original,old),(color,colored)):
        # Native0F:7307,74B1,75A4 share Mario plus a full bank19 atlas.
        output[:0x800]=cartridge.read(6,0x4000,0x800)
        output[0x800:0x1800]=cartridge.read(25,0x4000 if submode<=12 else 0x5000,0x1000)
        map_record={9:0x73c6,10:0x73fd,11:0x7434,12:0x746b,13:0x7524,14:0x75fd}[submode]
        apply_copy(cartridge,output,*copy_record(cartridge,15,map_record))
        props={9:0x66d4,10:0x671c,11:0x6704,12:0x66ec,13:0x6734,14:0x6761}
        for x,y,frame in map_background_props(cartridge,props[submode]):
            draw_background_prop(cartridge,output,x,y,frame)
    if submode<=12:
        #26:765A selects four paid-course records from native Mario's X.
        course=12-submode  # Original0F:6BD5 uses12 minus the paid submode.
        bg=color.read(0x26,0x751a+course*64,64)
        obj=color.read(0x26,0x761a,64)
        attrs=0x6c80+course*0x240
    else:
        #26:7C91 and78F0 publish these direct palette records.
        # Their graphics transfer starts at8800. Bank0's lower sprite atlas
        # remains the world-map13:4000 source installed by0F:71C2.
        colored[:0x800]=color.read(13,0x4000,0x800)
        bg=color.read(0x26,0x745a if submode==13 else 0x749a,64)
        obj=color.read(0x26,0x74da,64)
        attrs=0x6800 if submode==13 else 0x6a40
    #26:7D57 delegates its attribute copy to37:7580 (home1A76).
    colored[0x3800:0x3a40]=color.read(0x37,attrs,0x240)
    return old,colored,bg,obj


def boss_graphics(original, color, stage, *, fire=False, phase=0):
    # Home25AF reads the door's graphics-id nibble, not AFC0's battle id.
    #268B/2699 order follows the named original graphics banks: Tree,
    # Mario(1B), Pumpkin(1F), Space(1E), Macro(1C), Turtle(1D), Wario(1E).
    stages=BOSS_STAGE_ORDER
    if stage not in stages:raise ValueError('Invalid SML2 boss stage')
    index=stages.index(stage)
    old=bytearray(0x2000);old[:0x1800]=level_graphics(original,stage)
    colored=bytearray(color_graphics(color,stage,fire=fire))
    for cartridge,output in ((original,old),(color,colored)):
        apply_copy(cartridge,output,7,0x7800,0x8e80,0x50)
        banks=cartridge.read(0,0x268b+index*2,2)
        bg=cartridge.word(0,0x2699+index*4)
        obj=cartridge.word(0,0x269b+index*4)
        apply_copy(cartridge,output,banks[0],bg,0x9000 if stage==24 else 0x9200,0x800 if stage==24 else 0x600)
        apply_copy(cartridge,output,banks[1],obj,0x8900 if stage==24 else 0x8b00,0x700 if stage==24 else 0x400)
    declarations={5:0x767b,9:0x771d,13:0x76e7,16:0x7696,19:0x76cc,23:0x76b1,24:0x7702}
    record=color.read(0x36,declarations[stage],12)
    if record[0]!=0x21 or record[3]!=1 or record[6]!=0x11 or record[9:]!=bytes.fromhex('cd3603'):
        raise ValueError('Boss sprite atlas declaration changed')
    pointer=int.from_bytes(record[1:3],'little');size=int.from_bytes(record[4:6],'little');destination=int.from_bytes(record[7:9],'little')
    start=0x2000+destination-0x8000;colored[start:start+size]=color.read(0x36,pointer,size)
    if stage==24 and phase==2:
        #36:74A4/74CE decrement C once per eight-byte unrolled transfer.
        colored[0x900:0xd00]=color.read(0x36,0x6c06,0x400)
        colored[0xd00:0x1000]=color.read(0x36,0x7006,0x300)
    return old,colored


def boss_blocks(cartridge, stage):
    stages=BOSS_STAGE_ORDER
    if stage not in stages:raise ValueError('Invalid SML2 boss stage')
    pointer=cartridge.word(0,0x26b5+stages.index(stage)*2)
    return cartridge.read(8,pointer,512)


def project_boss_map(cartridge, stage, page_x=0, page_y=0):
    """Canonical data projection; the runtime selects the live camera page."""
    if not 0<=page_x<16 or not 0<=page_y<3:raise ValueError('Invalid boss map page')
    geometry=geometry_stream(cartridge,19,3);blocks=boss_blocks(cartridge,stage)
    result=bytearray(1024)
    for row in range(32):
        for col in range(32):
            cell=(page_y*16+row//2)*256+page_x*16+col//2
            result[row*32+col]=blocks[geometry[cell]*4+(row&1)*2+(col&1)]
    return result


def boss_presentation(original, color, stage, phase=0):
    old,colored=boss_graphics(original,color,stage,phase=phase)
    old[0x1800:0x1c00]=project_boss_map(original,stage)
    colored[0x1800:0x1c00]=project_boss_map(color,stage)
    #36:7306 selects these explicit palette/attribute declarations by stage.
    entries={5:0x732c,9:0x73d6,13:0x7400,16:0x73ac,19:0x7382,23:0x7357,24:0x7443}
    entry=entries[stage];declaration=color.read(0x36,entry,9)
    if declaration[0]!=0x21 or declaration[3]!=0x11 or declaration[6:]!=bytes.fromhex('cdba77'):
        raise ValueError('Boss color cell declaration changed')
    source=int.from_bytes(declaration[1:3],'little');destination=int.from_bytes(declaration[4:6],'little')
    start=0x2000+destination-0x8000;colored[start:start+0x240]=color.read(0x36,source,0x240)
    if stage==24:
        colored[0x3940:0x39c0]=bytes([3])*0x80  #36:7451..7463.
        palette_code=0x746a
    else:palette_code=entry+9
    code=color.read(0x36,palette_code,48)
    if code[0]!=0x21:raise ValueError('Boss background palette declaration changed')
    bg=bytearray(color.read(0x26,int.from_bytes(code[1:3],'little'),64))
    obj=re.search(bytes.fromhex('3e')+b'(.)'+bytes.fromhex('eadea13e')+b'(.)'+bytes.fromhex('eadfa1'),code,re.S)
    if obj is None:raise ValueError('Boss object palette declaration changed')
    objects=bytearray(color.read(0x26,(obj[1][0]<<8)|obj[2][0],64))
    if stage==24 and phase==2:
        # Literal RGB writes from36:74FE..754B, read from their immediate data.
        objects[0x1c:0x1e]=bytes([color.read(0x36,0x7503,1)[0],color.read(0x36,0x7507,1)[0]])
        objects[0x3a:0x3e]=bytes(color.read(0x36,p,1)[0] for p in (0x750f,0x7513,0x7517,0x751b))
        bg[0x22:0x26]=bytes(color.read(0x36,p,1)[0] for p in (0x7529,0x752d,0x7531,0x7535))
    return old,colored,bytes(bg),bytes(objects)


def ending_presentation(original, color, phase):
    if phase==0:
        old,colored,bg,obj=boss_presentation(original,color,24,2)
        # Native boss defeat clears Mario's form and reloads the Small atlas.
        old[:0x800]=original.read(6,0x4000,0x800)
        return old,colored,bg,obj
    if phase not in (6,7,8,9,10,12,15,17,18,19):
        raise ValueError('Invalid ending presentation phase')
    old=bytearray(0x2000)
    _,colored=boss_graphics(original,color,24)
    # Home29DD performs this full native copy and publishes the castle map.
    # Target data already contains DX's blank bank0 sprite region; its native
    # sprite records select the retained second-bank artwork instead.
    old[:0x1800]=original.read(17,0x5800,0x1800)
    colored[:0x1800]=color.read(17,0x5800,0x1800)
    old[0x1800:0x1c00]=original.read(26,0x548e,0x400)
    colored[0x1800:0x1c00]=color.read(26,0x548e,0x400)
    #1A:43BD queues this native map copy before phase8. Phase8 is its
    # in-flight interval; phase9 onward owns the completed replacement.
    if phase>=9:
        old[0x1800:0x1c00]=original.read(26,0x5096,0x400)
        colored[0x1800:0x1c00]=color.read(26,0x5096,0x400)
    #1A:4149 schedules the restored castle. During phase9 its incremental
    # native writes remain authoritative when a source texture is in flight.
    if phase>=10:
        old[0x800:0x1800]=original.read(16,0x6000,0x1000)
        colored[0x800:0x1800]=color.read(16,0x6000,0x1000)
    if phase>=15:
        old[:0x800]=original.read(26,0x4656,0x800)
        colored[:0x800]=color.read(26,0x4656,0x800)
    #1A:4528 publishes the six logo cells after the native phase11 request.
    if phase>=12:
        for address,tile in ((0x9948,0x89),(0x9949,0x8a),(0x994a,0x8b),
                             (0x9968,0x99),(0x9969,0x9a),(0x996a,0x9b)):
            old[address-0x8000]=colored[address-0x8000]=tile
    if phase<8:
        bg,obj=color.read(0x26,0x69c0,64),color.read(0x26,0x6a80,64)
        colored[0x3800:0x3a40]=color.read(0x29,0x5200,0x240)
    else:
        # The native phase hooks1A:5E00/5E3E use these own-table RGB records;
        #5E99 copies the matching attribute rectangle from1A:5FC1.
        bg=color.read(26,0x5ec1 if phase==8 else 0x5f01 if phase==9 else 0x5f41,64)
        obj=color.read(26,0x5f81,64)
        colored[0x3800:0x3aa0]=color.read(26,0x5fc1,0x2a0)
    return old,colored,bg,obj


def freeze(original_path, patch_path, output, bindings=None):
    """Prepare the complete native data interface from cartridge tables only."""
    from native_data import write_data,write_bindings
    original,color=open_cartridges(original_path,patch_path)
    arrays={}
    def put(name,values,kind='uint8_t'):arrays[name]=(kind,list(values))
    patterns=[];pattern_index={}
    def intern(pattern):
        pattern=bytes(pattern)
        if len(pattern)!=16:raise ValueError('Incomplete SML2 tile')
        if pattern not in pattern_index:
            pattern_index[pattern]=len(patterns);patterns.append(pattern)
        return pattern_index[pattern]
    def tiles(data):return [intern(data[at:at+16]) for at in range(0,0x1800,16)]
    put('bg_attributes',color.read(33,0x4000,8192))
    put('bg_palettes',color.read(0x26,0x4000,2048));put('obj_palettes',color.read(0x26,0x5000,2048))
    put('block_tiles',b''.join(level_blocks(color,stage) for stage in range(32)))
    put('hud_attributes',b''.join(hud_attributes(color,stage)+bytes(12) for stage in range(32)))
    rows=[];geometry=[];geometry_index={};old_tiles=[];color_tiles=[]
    for stage in range(32):
        a,b=level_geometry(original,stage),level_geometry(color,stage)
        old=level_graphics(original,stage);colored=color_graphics(color,stage)
        for power in (0,1):
            old_tiles.extend(tiles(old))
            for bank in (0,1):color_tiles.extend(tiles(colored[bank*0x2000:]))
            for row in range(48):
                pair=a[row*256:(row+1)*256]+b[row*256:(row+1)*256]
                if pair not in geometry_index:
                    geometry_index[pair]=len(geometry);geometry.append(pair)
                rows.append(geometry_index[pair])
    put('geometry_rows',rows,'uint16_t');put('geometry_cells',b''.join(geometry))
    put('original_tiles',old_tiles,'uint16_t');put('color_tiles',color_tiles,'uint16_t')
    fire=color_graphics(color,0,fire=True)
    put('fire_tiles',[intern(fire[at:at+16])for at in range(0,0x400,16)],'uint16_t')
    sequences=[b''];sequence_index={b'':0}
    def sequence(value):
        if value not in sequence_index:
            sequence_index[value]=len(sequences);sequences.append(value)
        return sequence_index[value]
    presentations=[]
    for bank,table in ((35,0x40b1),(35,0x4f11),(40,0x40b1),(40,0x4f11),(58,0x40b1),(58,0x4f11),(44,0x4000),(45,0x4000)):
        presentations.extend(sequence(value)for value in sprite_records(color,bank,table,256,sparse=True))
    put('presentation_index',presentations,'uint16_t')
    put('bonus_presentation_index',[sequence(value)for value in sprite_records(color,24,0x51b1,49,marker=255,marker_offset=2)],'uint16_t')
    offsets=[];lengths=[];position=0
    for value in sequences:offsets.append(position);lengths.append(len(value)//4);position+=len(value)//4
    if position>65535:raise ValueError('SML2 sprite atlas exceeds its native index')
    put('presentation_offset',offsets,'uint16_t');put('presentation_length',lengths);put('piece_bytes',b''.join(sequences))
    paid=[]
    for course in range(4):
        a=original.read(16,original.word(15,0x6c75+course*2),228)
        b=color.read(16,color.word(15,0x6c75+course*2),228)
        if a!=b:raise ValueError('SML2 paid panel geometry changed')
        paid.extend(a)
    put('paid_bonus_tiles',paid)
    fixed=[]
    def add(mode,submode=-1,boss=0,stage=255,phase=-1,reader=None):
        fixed.append((mode,submode,boss,stage,phase,reader(original,color)))
    add(1,reader=title_presentation);add(26,reader=file_presentation);add(12,0,reader=world_presentation)
    for sub in (2,1,3,4,5,6,7,8):add(12,sub,reader=lambda a,b,sub=sub:submap_presentation(a,b,sub))
    add(28,reader=castle_gate_presentation)
    for phase in (0,1,2):add(4,boss=7+phase,stage=24,reader=lambda a,b,phase=phase:boss_presentation(a,b,24,phase))
    for phase in (6,7,10,12,17,18,19):add(19,phase=phase,reader=lambda a,b,phase=phase:ending_presentation(a,b,phase))
    for boss,stage in enumerate((5,9,13,16,19,23),1):add(4,boss=boss,stage=stage,reader=lambda a,b,stage=stage:boss_presentation(a,b,stage))
    add(19,boss=9,stage=24,phase=0,reader=lambda a,b:ending_presentation(a,b,0))
    for phase in (8,9,15):add(19,phase=phase,reader=lambda a,b,phase=phase:ending_presentation(a,b,phase))
    for sub in range(9,15):add(12,sub,reader=lambda a,b,sub=sub:bonus_presentation(a,b,sub))
    add(7,reader=gameover_presentation)
    if len(fixed)!=39:raise ValueError('Incomplete SML2 scene interface')
    put('fixed_modes',[q[0]for q in fixed]);put('fixed_submode_bytes',[q[1]&255 for q in fixed]);put('fixed_bosses',[q[2]for q in fixed]);put('fixed_stages',[q[3]for q in fixed]);put('fixed_phase_bytes',[q[4]&255 for q in fixed])
    old_ppu=[];color_ppu=[]
    for mode,sub,boss,stage,phase,_ in fixed:
        # Only LCDC, BGP and Window coordinates are consumed by this interface.
        # These are the native loader modes, header BGP and map HUD contracts;
        # no captured PPU image is a preparation input.
        lcdc=0xe3 if boss or (mode==12 and sub==0) else 0x83 if mode==26 else 0xd3 if phase>=18 else 0xc3
        bgp=level_header(original,stage)[15] if boss and phase<0 else 0 if phase==0 else 0xe1 if phase>=0 or sub==7 or 9<=sub<=12 else 0xe4
        wy,wx=(0,0)if mode==7 else (136,80 if mode==12 and sub!=7 else 7)
        old=bytearray(16);old[0]=lcdc;old[7]=bgp;old[10]=wy;old[11]=wx
        colored=bytearray(old)
        if mode==12 and sub!=7:colored[10]=135;colored[11]=84
        if boss or phase>=0:colored[7]=0;colored[11]=7
        old_ppu.extend(old);color_ppu.extend(colored)
    put('fixed_old_ppu',old_ppu);put('fixed_color_ppu',color_ppu)
    for name,values in (
        ('fixed_old_map',b''.join(q[5][0][0x1800:0x2000]for q in fixed)),
        ('fixed_color_map',b''.join(q[5][1][0x1800:0x2000]for q in fixed)),
        ('fixed_attributes',b''.join(q[5][1][0x3800:0x4000]for q in fixed)),
        ('fixed_bg_palettes',b''.join(q[5][2]for q in fixed)),
        ('fixed_obj_palettes',b''.join(q[5][3]for q in fixed))):put(name,values)
    put('fixed_original_tiles',[i for q in fixed for i in tiles(q[5][0])],'uint16_t')
    put('fixed_color_tiles',[i for q in fixed for bank in (0,1)for i in tiles(q[5][1][bank*0x2000:])],'uint16_t')
    variants=[];variant_offsets=[]
    for scene,q in enumerate(fixed):
        variant_offsets.append(len(variants)//3)
        if q[0]!=12 or q[1]!=6:continue
        old,colored=q[5][:2];records=set()
        for x,y,frame in map_background_props(original,0x664d):
            if frame not in (0,3):continue
            for alternate in range(frame,frame+3):
                a,b=bytearray(old),bytearray(colored)
                draw_background_prop(original,a,x,y,alternate);draw_background_prop(color,b,x,y,alternate)
                for cell in range(1024):
                    if a[0x1800+cell]!=old[0x1800+cell] or b[0x1800+cell]!=colored[0x1800+cell]:
                        records.add((cell,a[0x1800+cell],b[0x1800+cell]))
        for record in sorted(records):variants.extend(record)
    variant_offsets.append(len(variants)//3)
    put('fixed_variant_offsets',variant_offsets,'uint16_t');put('fixed_variant_records',variants,'uint16_t')
    put('world_old_map',world_map(original));put('world_color_map',world_map(color));put('world_attributes',color.read(0x29,0x6542,256))
    animation=(0x8e0,0x8f0,0x9e0,0x9f0,0xce0,0xcf0,0xde0,0xdf0)
    put('world_animation_original',b''.join(original.read(13,0x4000+at,16)for at in animation));put('world_animation_color',b''.join(color.read(13,0x4000+at,16)for at in animation))
    put('castle_flash_palette',color.read(0x26,0x6a00,64))
    put('boss_geometry_original',geometry_stream(original,19,3));put('boss_geometry_color',geometry_stream(color,19,3))
    put('boss_blocks_original',b''.join(boss_blocks(original,stage)for stage in BOSS_STAGE_ORDER));put('boss_blocks_color',b''.join(boss_blocks(color,stage)for stage in BOSS_STAGE_ORDER))
    # Native sprite emitters retain the frame identity. Palette inference is
    # used only for fallback OAM; ambiguous tile keys remain native.
    def attributes(bank,table,frames,keyed=False,marker=255,marker_offset=2,other_bank=None):
        result=[set()for _ in range(1024 if keyed else 256)]
        count=max(frames)+1
        a=sprite_records(original,bank,table,count,marker=marker,marker_offset=marker_offset,sparse=marker==128)
        b=sprite_records(color,other_bank or bank,table,count,marker=marker,marker_offset=marker_offset,sparse=marker==128)
        for frame in frames:
            left,right=a[frame],b[frame]
            if len(left)!=len(right):continue
            for at in range(0,len(left),4):
                old,new=left[at:at+4],right[at:at+4]
                if old[:3]!=new[:3] or (old[3]^new[3])&0x60:continue
                key=old[2]+(256*(((old[3]>>4)&1)|((old[3]>>6)&2))if keyed else 0)
                result[key].add(new[3]&0x9f)
        return [next(iter(value))if len(value)==1 else 255 for value in result]
    put('world_object_attributes',attributes(15,0x4c4d,range(17)))
    put('castle_object_attributes',attributes(24,0x62e6,range(53,67),keyed=True))
    fallback=attributes(1,0x4000,range(256),marker=128,marker_offset=0,other_bank=44)
    object_attributes=[fallback[:]for _ in fixed]
    frames=[original.read(12,p,1)[0]for p in (0x49ba,0x49be,0x49c2,0x49c5,0x49c8,0x49cc)]+list(range(0xde,0xe2))+[0xe3,0xe4]
    object_attributes[-1]=attributes(1,0x4000,frames,marker=128,marker_offset=0,other_bank=44)
    put('fixed_object_attributes',[v for row in object_attributes for v in row])
    put('texture_patterns',b''.join(patterns))
    checksum=write_data(output,ORIGINAL,COLOR,arrays)
    if bindings:write_bindings(bindings,'sml2_color_data',arrays,checksum)
    return checksum
