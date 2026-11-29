#!/usr/bin/env python3
"""Generate disposable, nonproprietary ZIP fixtures for the native reader."""
import pathlib
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib

def archive():
    data = bytearray()
    directory = bytearray()
    entries = [
        (b"fixed.bin", bytes(i % 17 for i in range(4096)), 8, zlib.Z_FIXED),
        (b"stored.bin", b"abc", 0, None),
        (b"dynamic.bin", bytes(i % 23 for i in range(8192)), 8, zlib.Z_DEFAULT_STRATEGY),
        (b"empty.bin", b"", 0, None),
    ]
    for name, payload, method, strategy in entries:
        if method:
            enc = zlib.compressobj(6, zlib.DEFLATED, -15, 8, strategy)
            compressed = enc.compress(payload) + enc.flush()
        else:
            compressed = payload
        crc = zlib.crc32(payload)
        offset = len(data)
        data += struct.pack("<I5H3I2H", 0x04034B50, 20, 0, method, 0, 0,
                            crc, len(compressed), len(payload), len(name), 0)
        data += name + compressed
        directory += struct.pack("<I6H3I5H2I", 0x02014B50, 20, 20, 0, method, 0, 0,
                                 crc, len(compressed), len(payload), len(name), 0, 0,
                                 0, 0, 0, offset) + name
    doff = len(data)
    data += directory
    data += struct.pack("<I4H2IH", 0x06054B50, 0, 0, len(entries), len(entries),
                        len(directory), doff, 0)
    return data, doff

def main():
    with tempfile.TemporaryDirectory(prefix="zuma-zip-") as tmp:
        root = pathlib.Path(tmp)
        data, doff = archive()
        valid = root / "valid.zip"
        valid.write_bytes(data)
        with zipfile.ZipFile(valid) as z:
            assert z.testzip() is None
            off = z.getinfo("stored.bin").header_offset
        central = doff + 46 + len(b"fixed.bin")
        files = [valid]
        def write(name, content):
            p = root / name
            p.write_bytes(content)
            files.append(p)
        bad = bytearray(data)
        bad[off+30+len(b"stored.bin")] ^= 1
        write("crc.zip", bad)
        bad = bytearray(data)
        struct.pack_into("<I", bad, off+22, 4)
        struct.pack_into("<I", bad, central+24, 4)
        write("stored-size.zip", bad)
        bad = bytearray(data)
        struct.pack_into("<I", bad, off+18, 0xFFFFFFFF)
        struct.pack_into("<I", bad, central+20, 0xFFFFFFFF)
        write("oversized.zip", bad)
        bad = bytearray(data)
        bad[off+30] ^= 1
        write("wrong-local-name.zip", bad)
        bad = bytearray(data)
        struct.pack_into("<I", bad, len(bad)-6, 0xFFFFFFFF)
        write("bad-directory.zip", bad)
        write("truncated.zip", data[:-10])
        write("not-zip.zip", b"not a ZIP")
        subprocess.run([sys.argv[1], *map(str,files)], check=True)
    print("Native ZIP regression passed")

if __name__ == "__main__":
    main()
