#!/usr/bin/env python3
"""Validate the exact card ZIP before artifact upload or release."""
import pathlib
import struct
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as z:
    assert z.testzip() is None
    expected = {".zuma/" + n for n in ("q2-zuma", "q2app", "icon.png", "icon-40.png",
                "pane.png", "README.txt", "LICENSE", "LICENSE-ChallengerDeep.txt")}
    tables = {p.stem for p in (pathlib.Path(__file__).parent.parent/"lang").glob("*.tsv")}
    assert len(tables) == 33
    expected |= {f".zuma/lang/{n}.q2l" for n in tables | {"ascii"}}
    assert set(z.namelist()) == expected and len(z.namelist()) == len(expected)
    manifest = z.read(".zuma/q2app").decode().splitlines()
    assert dict(line.split("=",1) for line in manifest) == {
        "name":"Zuma", "game":"1", "audio":"1", "needs":"devices", "relocatable":"1"}
    for name, side in (("icon.png",52),("icon-40.png",40),("pane.png",96)):
        png = z.read(".zuma/"+name)
        assert png[:8] == b"\x89PNG\r\n\x1a\n"
        assert struct.unpack_from(">II",png,16) == (side,side)
    elf = z.read(".zuma/q2-zuma")
    assert elf[:7] == b"\x7fELF\x01\x01\x01"
    assert struct.unpack_from("<H",elf,18)[0] == 8  # EM_MIPS
    flags = struct.unpack_from("<I",elf,36)[0]
    assert flags & 0x400  # EF_MIPS_NAN2008
    assert flags & 0x1000  # EF_MIPS_ABI_O32
    assert b"/lib/ld-linux-mipsn8.so.1\0" in elf
print("Card ZIP validated: MIPS32 little-endian, NaN2008/o32, icons, manifest, no IPG assets")
