"""Store unchanged cartridge material as original-image references, not asset bytes.

Only literal data and bounded reads from the exact original image are supported.
The reconstructed authored input is hash checked before an existing data reader
uses it. This format never applies or executes a patched cartridge.
"""
import hashlib
import struct

MAGIC=b'GBCREF01'
def encode(original,payload):
    block=32;index={}
    for at in range(0,len(original)-block+1,block):index.setdefault(original[at:at+block],at)
    records=[];literals=bytearray();at=0
    def flush():
        if literals:records.append(b'\0'+struct.pack('<I',len(literals))+bytes(literals));literals.clear()
    while at<len(payload):
        source=index.get(payload[at:at+block]) if at+block<=len(payload) else None
        if source is None:literals.append(payload[at]);at+=1;continue
        flush();count=block
        while at+count+block<=len(payload) and source+count+block<=len(original) and payload[at+count:at+count+block]==original[source+count:source+count+block]:count+=block
        records.append(b'\1'+struct.pack('<II',count,source));at+=count
    flush()
    return MAGIC+hashlib.sha256(original).digest()+hashlib.sha256(payload).digest()+struct.pack('<II',len(payload),len(records))+b''.join(records)

def decode(data,original):
    if not data.startswith(MAGIC):return data
    if len(data)<80 or data[8:40]!=hashlib.sha256(original).digest():raise ValueError('Presentation reference belongs to another original cartridge')
    length,count=struct.unpack_from('<II',data,72)
    if length>8*1024*1024 or count>1024*1024:raise ValueError('Presentation reference allocation exceeds its bound')
    out=bytearray();at=80
    for _ in range(count):
        if at+5>len(data):raise ValueError('Truncated presentation reference')
        kind=data[at];size=struct.unpack_from('<I',data,at+1)[0];at+=5
        if not size or size>length-len(out):raise ValueError('Invalid presentation reference length')
        if kind==0:
            if size>len(data)-at:raise ValueError('Truncated authored presentation data')
            out+=data[at:at+size];at+=size
        elif kind==1:
            if at+4>len(data):raise ValueError('Truncated original-image reference')
            source=struct.unpack_from('<I',data,at)[0];at+=4
            if source>len(original) or size>len(original)-source:raise ValueError('Original-image reference out of range')
            out+=original[source:source+size]
        else:raise ValueError('Unknown presentation reference operation')
    if at!=len(data) or len(out)!=length or hashlib.sha256(out).digest()!=data[40:72]:raise ValueError('Presentation input identity differs')
    return bytes(out)
