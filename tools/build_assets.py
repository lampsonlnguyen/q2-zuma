#!/usr/bin/env python3
"""Build local Zuma assets from a user-supplied IPG. No executable extraction."""
import argparse
import math
import struct
import zipfile
from pathlib import Path
from import_ipg import ro_entries

W, H = 306, 221
# Visually matched single-path levels from the first artwork archive.
LEVELS = ((1, 3512), (2, 3518), (3, 3508))

def load(ipg):
    with zipfile.ZipFile(ipg) as z:
        art = {(k, i): b for k, i, b in ro_entries(z.read("zuma_levels_0a.ro"))}
        game = {(k, i): b for k, i, b in ro_entries(z.read("zuma_game.ro"))}
    for image_id, path_id in LEVELS:
        data = art[b"aPLN", image_id]
        if len(data) != 532 + W*H or struct.unpack_from(">HH", data, 10) != (W,H):
            raise ValueError("unexpected background geometry")
        palette = struct.unpack_from(">256H", data, 20)
        # ARGB4444: opaque backgrounds, retain RGB nibbles.
        rgb = [0xff000000 | ((p>>8)&15)*17<<16 | ((p>>4)&15)*17<<8 | (p&15)*17 for p in palette]
        coords = [(round(x*3/256*1.2)+4, round(y*3/256*1.2)+43)
                  for x,y in struct.iter_unpack("<hh",game[b"aLLL",path_id])]
        frog = struct.unpack_from("<hh",game[b"aLLL",path_id+51])
        frog = (round(frog[0]*1.2)+4,round(frog[1]*1.2)+43)
        if len(coords)<100 or any(math.hypot(b[0]-a[0],b[1]-a[1])>10 for a,b in zip(coords,coords[1:])):
            raise ValueError("unsupported discontinuous track")
        yield rgb, data[532:], coords, frog

def fixture():
    for _ in LEVELS:
        yield [0xff303030]*256, bytes(W*H), [(x,100) for x in range(4,370)], (187,190)

def emit(levels, output):
    output.parent.mkdir(parents=True,exist_ok=True)
    with output.open("w") as f:
        f.write("/* Generated locally; do not commit. */\n")
        def array(typ, name, values, per=16):
            f.write(f"static const {typ} {name}[] = {{\n")
            for i in range(0,len(values),per):
                f.write(",".join(values[i:i+per])+",\n")
            f.write("};\n")
        for n,(pal,pix,path,frog) in enumerate(levels):
            array("u32",f"palette{n}",[hex(p)+"u" for p in pal])
            array("unsigned char",f"image{n}",[str(p) for p in pix])
            array("Point",f"track{n}",["{%d,%d}"%p for p in path],8)
        f.write("static const struct level_asset { const u32 *palette; const unsigned char *image; const Point *track; int count; Point frog; } levels[] = {\n")
        for n,(_,_,path,frog) in enumerate(levels):
            f.write("{palette%d,image%d,track%d,%d,{%d,%d}},\n"%(n,n,n,len(path),*frog))
        f.write("};\n#define LEVEL_COUNT ((int)(sizeof(levels)/sizeof(levels[0])))\n")

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--ipg",type=Path)
    p.add_argument("--fixture",action="store_true")
    p.add_argument("output",type=Path)
    a=p.parse_args()
    if bool(a.ipg)==a.fixture:
        p.error("provide either --ipg or --fixture")
    emit(list(fixture() if a.fixture else load(a.ipg)),a.output)

if __name__=="__main__":
    main()
