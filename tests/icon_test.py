"""Verify the actual PNG bytes and theme-compatible alpha, without Pillow."""
import importlib.util
import struct
import tempfile
import zlib
from pathlib import Path

spec=importlib.util.spec_from_file_location("zuma_icon",Path(__file__).resolve().parents[1]/"tools/icon.py")
icon=importlib.util.module_from_spec(spec)
spec.loader.exec_module(icon)

def read_png(path,n):
    data=path.read_bytes()
    assert data[:8]==b"\x89PNG\r\n\x1a\n"
    pos=8
    chunks=[]
    compressed=bytearray()
    while pos<len(data):
        size=struct.unpack_from(">I",data,pos)[0]
        kind=data[pos+4:pos+8]
        payload=data[pos+8:pos+8+size]
        crc=struct.unpack_from(">I",data,pos+8+size)[0]
        assert zlib.crc32(kind+payload)&0xffffffff==crc
        chunks.append(kind)
        if kind==b"IHDR":
            assert struct.unpack(">IIBBBBB",payload)==(n,n,8,6,0,0,0)
        if kind==b"IDAT":
            compressed.extend(payload)
        pos+=size+12
    assert pos==len(data) and chunks[0]==b"IHDR" and chunks[-1]==b"IEND"
    raw=zlib.decompress(compressed)
    assert len(raw)==n*(4*n+1)
    rows=[]
    for y in range(n):
        start=y*(4*n+1)
        assert raw[start]==0
        rows.append([tuple(raw[start+1+4*x:start+5+4*x]) for x in range(n)])
    return rows

def check(out):
    for name,size in (("icon.png",52),("icon-40.png",40)):
        read_png(out/name,size)
    rows=read_png(out/"pane.png",96)
    pixels=[p for row in rows for p in row]
    assert all(p[:3]==(255,255,255) for p in pixels)
    assert rows[0][0][3]==0 and rows[95][95][3]==0
    assert rows[43][34][3]==0 and rows[43][70][3]==0
    assert rows[65][52][3]==0
    assert rows[60][30][3]==255
    assert any(0<p[3]<255 for p in pixels)
    assert 0.15 < sum(p[3] for p in pixels)/(96*96*255) < 0.65

if __name__=="__main__":
    import sys
    if len(sys.argv)>1:
        check(Path(sys.argv[1]))
    else:
        with tempfile.TemporaryDirectory() as tmp:
            out=Path(tmp)
            icon.generate(out)
            check(out)
            before=(out/"pane.png").read_bytes()
            icon.generate(out)
            assert (out/"pane.png").read_bytes()==before
    print("Q2 shortcut and list PNG icons validated")
