#!/usr/bin/env python3
"""Verify a user's original Zuma IPG without extracting or redistributing assets."""
import math
import struct
import sys
import zipfile


def resources(z, name):
    data = z.read(name)
    assert data[60:68] == b'RESOpRES', name
    count = struct.unpack_from('>H', data, 76)[0]
    entries = [struct.unpack_from('>4sHI', data, 78 + i * 10) for i in range(count)]
    offsets = sorted({o for _, _, o in entries} | {len(data)})
    assert all(78 + 10 * count <= o < len(data) for _, _, o in entries), name
    return {(k, i): data[o:offsets[offsets.index(o) + 1]] for k, i, o in entries}


def sprites(bank):
    count, depth = struct.unpack_from('>HH', bank, 10)
    assert depth in (0x800, 0x1000)
    stride = depth // 0x800
    off = 528 + 12 * count
    result = {}
    for j in range(count):
        ident, w, h, flags, rs, ps = struct.unpack_from('>6H', bank, 528 + 12 * j)
        assert flags == 256 and w and h and off + rs + ps <= len(bank)
        rows = bank[off:off + rs]
        ri = pi = 0
        for _ in range(h):
            x = 0
            while x < w:
                assert ri + 2 <= rs, ident
                skip, run = rows[ri:ri + 2]
                ri += 2
                x += skip + run
                pi += run * stride
                assert x <= w and pi <= ps, ident
        result[ident] = (w, h)
        off += rs + ps
    return result


def main(path):
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None, 'ZIP CRC mismatch'
        g = resources(z, 'zuma_game.ro')
        title = resources(z, 'zuma_title.ro')
        ui = resources(z, 'zuma_graphictext_enUS.ro')
        rows = list(struct.iter_unpack('<17H', g[b'aSET', 3550]))[1:]
        assert len(rows) == 76
        assert len({r[0] for r in rows}) == 76
        assert all(0 <= r[1] < 22 and 4 <= r[6] <= 6 and 1 <= r[2] <= 30 and 100 <= r[3] <= 10000 and 1 <= r[4] <= 100 for r in rows)
        maps = [(0,5),(0,2),(2,2),(1,6),(2,7),(0,7),(1,4),(2,6),(0,3),(2,5),(1,5),(1,7),(0,1),(2,3),(0,4),(1,1),(2,1),(2,4),(0,6),(1,2),(1,3),(3,1)]
        archives = [resources(z, f'zuma_levels_{i}a.ro') for i in range(3)] + [resources(z, 'zuma_levels_final.ro')]
        dual = 0
        for i, (file, plane) in enumerate(maps):
            art = archives[file][b'aPLN', plane]
            w, h = struct.unpack_from('>HH', art, 10)
            assert (w, h) in ((306,221),(320,240)) and len(art) == 532 + w * h
            assert struct.unpack_from('>H', art, 16)[0] == 8
            track = list(struct.iter_unpack('<hh', g[b'aLLL', 3500 + i]))
            split = struct.unpack_from('<I', g[b'aLLL', 3522 + i])[0]
            assert 0 < split <= len(track)
            dual += split < len(track)
            counts = [0, 0]
            for j, ((ax, ay), (bx, by)) in enumerate(zip(track, track[1:])):
                if j + 1 == split:
                    continue
                if i == 6:
                    ax += 65536 if ax < -30000 else 0
                    bx += 65536 if bx < -30000 else 0
                step = int(math.hypot(bx - ax, by - ay) * 3 / 256 * 1.1 + .5)
                assert step <= 12, (i, j, step)
                counts[j >= split] += step
            assert all(300 <= n <= 4096 for n in counts[:1 + (split < len(track))]), (i, counts)
            assert len(g[b'aLLL', 3551 + i]) >= 164
        assert dual == 3
        total = 0
        for archive in (g, title, ui):
            for (kind, _), bank in archive.items():
                if kind == b'aBST':
                    total += len(sprites(bank))
        marbles = sprites(g[b'aBST', 9])
        for base in (100,125,200,150,175,225):
            assert all(marbles[base + i] == (17,17) for i in range(14))
        for ident, dims in ((417,(76,68)),(456,(240,21)),(505,(240,40))):
            assert sprites(ui[b'aBST',1])[ident] == dims
        splash = z.read('Zuma.raw.lcd5')
        assert len(splash) == 16 + 320*216*2 and struct.unpack_from('<III4s', splash) == (320,216,640,b'565L')
        print(f'PASS: ZIP CRCs; {len(rows)} stages; {len(maps)} maps ({dual} dual); {total} sprite descriptors and row runs; LCD5')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit('usage: audit_ipg.py /path/to/Zuma.ipg')
    main(sys.argv[1])
