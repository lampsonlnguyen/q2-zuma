"""Protect the user-approved legacy icons from unintended regeneration."""
import hashlib
import struct
import sys
import zlib
from pathlib import Path

EXPECTED = {
    "icon.png": (52, "4a45eab1cc9e406320c8dd93f0b35e779698c981"),
    "icon-40.png": (40, "faddfd180879d040781d4675ad97eeaa4e667454"),
    "pane.png": (96, "fe66eb0835d833ab2bb1588a5d1a99fc65e7a92d"),
}

def check(root):
    for name,(size,sha) in EXPECTED.items():
        data=(root/name).read_bytes()
        actual=hashlib.sha1(("blob %d\0"%len(data)).encode()+data).hexdigest()
        assert actual==sha,(name,actual)
        assert data[:8]==b"\x89PNG\r\n\x1a\n"
        pos=8
        chunks=[]
        while pos<len(data):
            length=struct.unpack_from(">I",data,pos)[0]
            kind=data[pos+4:pos+8]
            payload=data[pos+8:pos+8+length]
            crc=struct.unpack_from(">I",data,pos+8+length)[0]
            assert zlib.crc32(kind+payload)&0xffffffff==crc
            if kind==b"IHDR":
                w,h,depth,color,compression,filtering,interlace=struct.unpack(">IIBBBBB",payload)
                assert (w,h)==(size,size)
                print(f"{name}: {w}x{h}, depth={depth}, PNG color type={color}")
            chunks.append(kind)
            pos+=length+12
        assert pos==len(data) and chunks[0]==b"IHDR" and chunks[-1]==b"IEND"
    print("Original icon set verified byte-for-byte")

if __name__=="__main__":
    check(Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[1])
