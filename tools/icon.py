"""Generate original, neutral marble-themed app icons (no IPG art distributed)."""
import math
import struct
import sys
import zlib
from pathlib import Path

def png(path,n):
    pixels=bytearray()
    for y in range(n):
        pixels.append(0)
        for x in range(n):
            u=(x+.5)/n*2-1
            v=(y+.5)/n*2-1
            r,g,b,a=24,34,24,255
            if abs(u)>.96 or abs(v)>.96:
                a=0
            for i,(cr,cg,cb) in enumerate(((222,62,46),(239,190,47),(59,154,77),(53,127,218),(155,74,182))):
                angle=2*math.pi*i/5-math.pi/2
                dx=u-.48*math.cos(angle)
                dy=v-.48*math.sin(angle)
                d=math.hypot(dx,dy)
                if d<.24:
                    shade=max(.38,min(1.25,1.03-(dx+dy)*1.6-d*.8))
                    r,g,b=(min(255,int(c*shade)) for c in (cr,cg,cb))
                    a=255
            pixels.extend((r,g,b,a))
    def chunk(kind,data):
        return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",n,n,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(pixels))+chunk(b"IEND",b""))

out=Path(sys.argv[1])
for name,size in (("icon.png",52),("icon-40.png",40),("pane.png",96)):
    png(out/name,size)
