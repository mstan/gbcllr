"""Data codecs for importing owned cartridge pictures into native species mods.

These functions read graphics, not guest instructions. They need no external
image library or installed command-line tool in a player's application.
"""

def crystal_picture(image,offset,limit=16384):
    """Decode the Crystal picture LZ stream, with bounded backward references."""
    out=bytearray();at=offset
    def byte():
        nonlocal at
        if not 0<=at<len(image):raise ValueError('Truncated Crystal picture')
        value=image[at];at+=1;return value
    while True:
        control=byte()
        if control==255:return bytes(out)
        command=control>>5;count=(control&31)+1
        if command==7:
            command=(control>>2)&7;count=((control&3)<<8|byte())+1
        if command>6 or count>limit-len(out):raise ValueError('Invalid Crystal picture extent')
        if command==0:out.extend(byte() for _ in range(count))
        elif command==1:out.extend(bytes([byte()])*count)
        elif command==2:
            first,second=byte(),byte();out.extend(first if n%2==0 else second for n in range(count))
        elif command==3:out.extend(bytes(count))
        else:
            source=byte()
            source=len(out)-(source&127)-1 if source&128 else source*256+byte()
            for n in range(count):
                index=source-n if command==6 else source+n
                if not 0<=index<len(out):raise ValueError('Invalid Crystal picture reference')
                value=out[index]
                if command==5:value=int(format(value,'08b')[::-1],2)
                out.append(value)

def gen1_picture(tiles,width):
    """Pack a square, row-major 2bpp picture using the original Gen1 codec.

    Mode zero with high plane first retains both independent pixel planes.
    Horizontal differences and alternating literal/zero packets are the
    cartridge's data format; the original native decoder consumes this stream.
    """
    if not 1<=width<=7 or len(tiles)!=width*width*16:raise ValueError('Invalid Gen1 picture dimensions')
    height=width*8;planes=[bytearray(width*height),bytearray(width*height)]
    for x in range(width):
        for y in range(width):
            tile=tiles[(y*width+x)*16:(y*width+x+1)*16]
            for row in range(8):
                for plane in range(2):planes[plane][x*height+y*8+row]=tile[row*2+plane]
    for plane in planes:
        for row in range(height):
            previous=0
            for x in range(width):
                at=x*height+row;value=plane[at];encoded=0
                for shift in (4,0):
                    nibble=(value>>shift)&15
                    encoded|=((nibble^(nibble>>1))^(8 if previous else 0))<<shift
                    previous=nibble&1
                plane[at]=encoded
    bits=[1] # Plane order: high then low; no XOR mode.
    def number(value,width):bits.extend((value>>shift)&1 for shift in range(width-1,-1,-1))
    for index,plane in enumerate((planes[1],planes[0])):
        groups=[(plane[x*height+y]>>shift)&3 for x in range(width) for shift in (6,4,2,0) for y in range(height)]
        at=0;bits.append(int(groups[0]!=0))
        while at<len(groups):
            zero=groups[at]==0;end=at+1
            while end<len(groups) and (groups[end]==0)==zero:end+=1
            if zero:
                count=end-at;digits=(count+1).bit_length()-1
                bits.extend([1]*(digits-1));bits.append(0);number(count-((1<<digits)-1),digits)
            else:
                for value in groups[at:end]:number(value,2)
                if end<len(groups):bits.extend((0,0))
            at=end
        if index==0:bits.append(0) # Decompression mode zero.
    result=bytearray([(width<<4)|width])
    for at in range(0,len(bits),8):
        packet=bits[at:at+8]+[0]*max(0,at+8-len(bits));result.append(sum(bit<<(7-n) for n,bit in enumerate(packet)))
    return bytes(result)

def centered_picture(tiles,width,height):
    if not 1<=width<=7 or not 1<=height<=7 or len(tiles)!=width*height*16:raise ValueError('Invalid species picture size')
    out=bytearray(7*7*16)
    for y in range(height):
        for x in range(width):
            target=((x+(8-width)//2)*7+y+7-height)*16
            out[target:target+16]=tiles[(y*width+x)*16:(y*width+x+1)*16]
    return bytes(out)
