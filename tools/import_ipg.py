#!/usr/bin/env python3
"""Extract supported original game artwork locally; never copy executables."""
import argparse
import json
import struct
import zipfile
from pathlib import Path

def ro_entries(data):
    if len(data) < 78 or data[60:68] != b"RESOpRES":
        raise ValueError("unsupported RO header")
    count = struct.unpack_from(">H", data, 76)[0]
    end = 78 + 10 * count
    if end > len(data):
        raise ValueError("truncated directory")
    entries = [struct.unpack_from(">4sHI", data, 78 + i * 10) for i in range(count)]
    offsets = sorted({o for _, _, o in entries} | {len(data)})
    if offsets[0] < end or offsets[-1] != len(data) or any(o >= len(data) for _, _, o in entries):
        raise ValueError("invalid resource offset")
    for kind, ident, offset in entries:
        yield kind, ident, data[offset:offsets[offsets.index(offset)+1]]

def plane(data):
    if len(data) < 532:
        raise ValueError("truncated plane")
    header, _, _, _, _, w, h, _, depth, _ = struct.unpack_from(">10H", data)
    if header != 20 or depth != 8 or not (0 < w <= 1024 and 0 < h <= 1024) or len(data) != 532 + w*h:
        raise ValueError("unsupported plane")
    pal = struct.unpack_from(">256H", data, 20)
    rgb = [bytes(((p >> 12)*17, ((p >> 4)&15)*17, (p&15)*17)) for p in pal]
    return w, h, b"".join(rgb[i] for i in data[532:])

def lcd5(data):
    if len(data) < 16:
        raise ValueError("truncated lcd5")
    w,h,stride,magic = struct.unpack_from("<III4s",data)
    if magic != b"565L" or not (0<w<=1024 and 0<h<=1024) or stride < w*2 or len(data) != 16+stride*h:
        raise ValueError("unsupported lcd5")
    pixels = bytearray()
    for y in range(h):
        for x in range(w):
            p = struct.unpack_from("<H",data,16+y*stride+x*2)[0]
            pixels.extend(((p>>11)*255//31,((p>>5)&63)*255//63,(p&31)*255//31))
    return w,h,bytes(pixels)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("ipg",type=Path)
    p.add_argument("output",type=Path)
    args=p.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    index=[]
    with zipfile.ZipFile(args.ipg) as z:
        for entry in z.infolist():
            name=entry.filename
            if entry.file_size > 16*1024*1024 or "/" in name or "\\" in name:
                continue
            if name.endswith(".ro"):
                candidates=((f"{Path(name).stem}_{ident}.ppm",plane,body) for kind,ident,body in ro_entries(z.read(entry)) if kind==b"aPLN")
            elif name.endswith(".lcd5"):
                candidates=[(Path(name).stem+".ppm",lcd5,z.read(entry))]
            else:
                continue
            for filename,decode,body in candidates:
                try:
                    w,h,rgb=decode(body)
                except ValueError as e:
                    print(f"Skipping {filename}: {e}")
                    continue
                (args.output/filename).write_bytes(f"P6\n{w} {h}\n255\n".encode()+rgb)
                index.append({"source":name,"file":filename,"width":w,"height":h})
    (args.output/"index.json").write_text(json.dumps(index,indent=2)+"\n")
    print(f"Exported {len(index)} images")

if __name__=="__main__":
    main()
