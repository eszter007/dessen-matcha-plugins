#!/usr/bin/env python3
"""Pack Ticket's fonts and stamps into fonts.bin and stamps.bin. `make` runs this; ticket.c reads
them a letter and a few rows at a time.

usage: pack_ticket.py <plugin folder> <out folder>

fonts.bin, little endian:
  "TKF1", per face (FACES, as in ticket.c) 256 bits: which blocks (codepoint >> 8) it has
  per face 256 x u32: where a block starts, 0 when the face lacks it
  a block: u16 count, count x u8 low byte of the codepoint (sorted), count x u16 where the glyph
  starts, from the end of this list; then the glyphs: u8 w, u8 h, i8 left, i8 top, u16 advance (12.4),
  1-bit rows without padding
stamps.bin: the files of STAMPS one after the other, all of one size.
"""
import os
import struct
import sys

FACES = ('s', 'b10', 'b12', 'j8', 'j12', 'c8', 'c12', 'd16')
STAMPS = ('ja', 'zh-hans', 'zh-hant', 'yue')
GLYPH_MAX = 176  # GLYPH_MAX in ticket.c


def block(d):
    n = struct.unpack_from('<H', d)[0]
    lows, starts, glyphs = b'', b'', b''
    for i in range(n):
        low, w, h, adv, left, top, off = struct.unpack_from('<HBBHhhI', d, 2 + 14 * i)
        bits = d[2 + 14 * n + off:][:(w * h + 7) // 8]
        assert len(bits) == (w * h + 7) // 8 and 6 + len(bits) <= GLYPH_MAX
        lows += bytes([low])
        starts += struct.pack('<H', len(glyphs))
        glyphs += struct.pack('<BBbbH', w, h, left, top, adv) + bits
    assert list(lows) == sorted(set(lows)) and len(glyphs) < 65536
    return struct.pack('<H', n) + lows + starts + glyphs


def main():
    plugin, out = sys.argv[1:]
    have, where, blocks = b'', b'', b''
    base = 4 + 32 * len(FACES) + 1024 * len(FACES)
    for face in FACES:
        folder = os.path.join(plugin, 'fonts', face)
        found = {int(f[:-4], 16): os.path.join(folder, f) for f in os.listdir(folder) if f.endswith('.bin')}
        bits = bytearray(32)
        for b in range(256):
            where += struct.pack('<I', base + len(blocks) if b in found else 0)
            if b in found:
                bits[b >> 3] |= 1 << (b & 7)
                blocks += block(open(found[b], 'rb').read())
        have += bits
    with open(os.path.join(out, 'fonts.bin'), 'wb') as f:
        f.write(b'TKF1' + have + where + blocks)
    stamps = [open(os.path.join(plugin, 'stamps', s + '.bin'), 'rb').read() for s in STAMPS]
    assert len({len(s) for s in stamps}) == 1
    with open(os.path.join(out, 'stamps.bin'), 'wb') as f:
        f.write(b''.join(stamps))


if __name__ == '__main__':
    main()
