"""Versioned native presentation tables derived from a player's original image.

This container contains data only. It cannot load code, paths or symbols.
"""
from pathlib import Path
import hashlib
import os
import struct

KINDS={'uint8_t':('B',1),'uint16_t':('H',2),'uint32_t':('I',4),'uint64_t':('Q',8)}

def write_data(path,rom_identity,asset_identity,arrays):
    body=bytearray()
    for name,(kind,values) in arrays.items():
        label=name.encode('ascii');code,width=KINDS[kind]
        if not label or len(label)>128 or len(values)>16*1024*1024//width:
            raise ValueError('Invalid native data section')
        body+=struct.pack('<HBBIQ',len(label),width,0,len(values),len(values)*width)+label
        body+=bytes((-len(body))%8)
        body+=struct.pack('<'+str(len(values))+code,*values)
        body+=bytes((-len(body))%8)
    if len(body)>32*1024*1024:raise ValueError('Native data exceeds its allocation bound')
    header=b'GBCDAT01'+bytes.fromhex(rom_identity)+bytes.fromhex(asset_identity)+hashlib.sha256(body).digest()+struct.pack('<I',len(arrays))
    path=Path(path);path.parent.mkdir(parents=True,exist_ok=True)
    # Cache replacement is atomic; original cartridges and native saves are read-only here.
    temporary=path.with_name(path.name+'.'+str(os.getpid())+'.tmp')
    try:
        with temporary.open('xb') as output:output.write(header+body)
        temporary.replace(path)
    finally:
        if temporary.exists():temporary.unlink()
    return hashlib.sha256(body).hexdigest()

def write_bindings(path,namespace,arrays,checksum,suffix=''):
    """Developer output: names, types and bounds only; no cartridge-derived bytes."""
    table='Tables'+suffix
    lines=['#pragma once','#include "native_data.hpp"','namespace gbcllr::'+namespace+' {','struct '+table+' {']
    for name,(kind,values) in arrays.items():lines.append(' NativeDataArray<'+kind+'> '+name+';')
    lines+=['};','inline '+table+' tables'+suffix+';']
    for name in arrays:lines.append('inline auto& '+name+'=tables'+suffix+'.'+name+';')
    lines+=['inline constexpr std::string_view checksum'+suffix+'="'+checksum+'";','inline void bind'+suffix+'(const NativeData& data) {',' if(data.checksum()!=checksum'+suffix+')throw std::runtime_error("Native presentation content differs");',' '+table+' next{']
    for name,(kind,values) in arrays.items():lines.append('  data.array<'+kind+'>("'+name+'",'+str(len(values))+'),')
    lines+=[' };',' tables'+suffix+'=next;','}','}']
    Path(path).write_text('\n'.join(lines)+'\n',encoding='utf-8')
