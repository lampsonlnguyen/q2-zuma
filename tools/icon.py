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
    write_png(path,n,pixels)

def write_png(path,n,pixels):
    def chunk(kind,data):
        return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",n,n,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(pixels))+chunk(b"IEND",b""))

def pane_mask(x,y):
    """Original frog shooter and an arc of three marbles, drawn in 96px space.
    Holes are transparent; firmware tints the alpha mask for its own theme."""
    def ellipse(cx,cy,rx,ry):
        return ((x-cx)/rx)**2+((y-cy)/ry)**2 <= 1
    # Three separate incoming marbles, with a small inset crescent on each.
    for cx,cy,rad in ((15,20,10),(39,12,10),(64,16,10)):
        if ellipse(cx,cy,rad,rad):
            return not ellipse(cx-2.5,cy-3,2.6,2.2)
    # Rounded frog face, raised eyes and splayed feet.
    frog=(ellipse(52,60,29,21) or ellipse(34,43,12,12)
          or ellipse(70,43,12,12) or ellipse(27,71,13,8)
          or ellipse(77,71,13,8))
    if frog:
        # Open eye rings and mouth give a readable silhouette in every theme.
        if ellipse(34,43,5,5) or ellipse(70,43,5,5):
            return False
        if ellipse(52,65,16,6):
            return False
        return True
    # Loaded marble, distinct from the frog's mouth.
    return ellipse(52,89,6,6)

def pane(path,n=96):
    """White on clear, RGBA8888, supersampled with no external dependencies."""
    samples=4
    pixels=bytearray()
    for y in range(n):
        pixels.append(0)
        for x in range(n):
            covered=sum(pane_mask((x+(sx+.5)/samples)*96/n,
                                  (y+(sy+.5)/samples)*96/n)
                        for sy in range(samples) for sx in range(samples))
            alpha=(covered*255+samples*samples//2)//(samples*samples)
            pixels.extend((255,255,255,alpha))
    write_png(path,n,pixels)

def generate(out):
    out.mkdir(parents=True,exist_ok=True)
    for name,size in (("icon.png",52),("icon-40.png",40)):
        png(out/name,size)
    pane(out/"pane.png")

if __name__=="__main__":
    generate(Path(sys.argv[1]))
