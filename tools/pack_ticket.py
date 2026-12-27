#!/usr/bin/env python3
"""Pack Ticket's fonts and stamps into fonts.bin and stamps.bin. `make` runs this; ticket.c reads
them. Every read opens the file again, so what a ticket needs lies together.

usage: pack_ticket.py <plugin folder> <out folder>

A glyph, in both parts of fonts.bin: u8 w, u8 h, i8 left, i8 top, u16 advance (12.4), then 1-bit rows
of whole bytes, set bit = ink.

fonts.bin, little endian, starts with the plain letters. The flight ticket reads LETTERS_FLIGHT bytes
from 0, the torn one LETTERS_TORN bytes from HEAD_AT:
  letters of d16, then at HEAD_AT the head, then the letters of s, b12 and b10
  the head: "TKF2", per face (FACES, as in ticket.c) u32 where its blocks are, per face u32 where its
  letters are (0: none), per face 256 bits: which 256 codepoints have a glyph at all
  letters: 96 x u16 for the codepoints 32 to 127, where the glyph starts from here, 0 = not here; glyphs
then all glyphs, per face: 2048 x u16: where the block of 32 codepoints starts, in 32 bytes from here,
0 = none; the blocks: u32 which codepoints it has, for each of those u16 where the glyph starts from
the block's start, then the glyphs.

stamps.bin: per stamp (STAMPS) the ink, then its halo: STAMP_BOX x STAMP_BOX 1-bit rows, set bit = ink.
"""
import os
import struct
import sys

FACES = ('s', 'b10', 'b12', 'j8', 'j12', 'c8', 'c12', 'd16')
STAMPS = ('ja', 'zh-hans', 'zh-hant', 'yue')
# As in ticket.c.
GLYPH_MAX, HEAD_AT, LETTERS_FLIGHT, LETTERS_TORN, STAMP_BOX = 192, 2560, 9240, 7264, 224
HEAD_BYTES = 4 + (4 + 4 + 32) * len(FACES)
PLAIN = ''.join(map(chr, range(32, 127)))
# b10 and d16 only write dates.
LETTERS = (('d16', ' 0123456789ABCDEFGJLMNOPRSTUVY'), ('s', PLAIN), ('b12', PLAIN), ('b10', ' /0123456789'))


def read_face(folder):
    glyphs = {}
    for name in os.listdir(folder):
        if not name.endswith('.bin'):
            continue
        d, high = open(os.path.join(folder, name), 'rb').read(), int(name[:-4], 16) << 8
        n = struct.unpack_from('<H', d)[0]
        for i in range(n):
            low, w, h, adv, left, top, off = struct.unpack_from('<HBBHhhI', d, 2 + 14 * i)
            bits = int.from_bytes(d[2 + 14 * n + off:][:(w * h + 7) // 8], 'big') >> (-w * h % 8)
            bw = (w + 7) // 8
            rows = b''.join(((bits >> w * (h - 1 - y) & (1 << w) - 1) << 8 * bw - w).to_bytes(bw, 'big') for y in range(h))
            glyphs[high | low] = struct.pack('<BBbbH', w, h, left, top, adv) + rows
            assert len(glyphs[high | low]) <= GLYPH_MAX
    return glyphs


def letters(glyphs, wanted):
    starts, out = [0] * 96, b''
    for c in map(ord, wanted):
        if c in glyphs:
            starts[c - 32] = 192 + len(out)
            out += glyphs[c]
    return struct.pack('<96H', *starts) + out


def face_blocks(glyphs):
    where, out = [0] * 2048, b''
    for b in sorted({c >> 5 for c in glyphs}):
        have = [c for c in range(b << 5, (b + 1) << 5) if c in glyphs]
        out += bytes(-len(out) % 32)
        where[b] = (4096 + len(out)) // 32
        at, starts, body = 4 + 2 * len(have), b'', b''
        for c in have:
            starts += struct.pack('<H', at + len(body))
            body += glyphs[c]
        out += struct.pack('<I', sum(1 << (c & 31) for c in have)) + starts + body
    return struct.pack('<2048H', *where) + out


def stamp(path):
    d = open(path, 'rb').read()
    w, h = struct.unpack_from('<II', d)
    n = (w + 31) // 32
    x0, y0, out = w // 2 - STAMP_BOX // 2, h // 2 - STAMP_BOX // 2, b''
    assert len(d) == 8 + 8 * n * h
    for part in range(2):
        for y in range(h):
            v = int.from_bytes(struct.pack('>%dI' % n, *struct.unpack_from('<%dI' % n, d, 8 + 4 * n * (part * h + y))), 'big')
            row = v >> (32 * n - x0 - STAMP_BOX) & (1 << STAMP_BOX) - 1
            inside = y0 <= y < y0 + STAMP_BOX
            assert v == row << (32 * n - x0 - STAMP_BOX) and (inside or not v)  # nothing is cut off
            if inside:
                out += row.to_bytes(STAMP_BOX // 8, 'big')
    return out


def main():
    plugin, out = sys.argv[1:]
    fonts = {face: read_face(os.path.join(plugin, 'fonts', face)) for face in FACES}
    parts = {face: letters(fonts[face], wanted) for face, wanted in LETTERS}
    assert len(parts['d16']) <= HEAD_AT
    at = {'d16': 0}
    front = HEAD_AT + HEAD_BYTES
    for face in ('s', 'b12', 'b10'):
        front += front & 1
        at[face] = front
        front += len(parts[face])
    assert at['b10'] <= LETTERS_FLIGHT and front <= HEAD_AT + LETTERS_TORN
    base, blocks = {}, b''
    body_at = (HEAD_AT + LETTERS_TORN + 31) // 32 * 32
    for face in FACES:
        blocks += bytes(-len(blocks) % 32)
        base[face] = body_at + len(blocks)
        blocks += face_blocks(fonts[face])
    has = b''.join(sum(1 << b for b in {c >> 8 for c in fonts[f]}).to_bytes(32, 'little') for f in FACES)
    # d16's letters are at 0, which would read as "none": ticket.c counts from 1.
    head = b'TKF2' + struct.pack('<8I', *(base[f] for f in FACES)) + struct.pack('<8I', *(at[f] + 1 if f in at else 0 for f in FACES)) + has
    data = bytearray(body_at)
    data[HEAD_AT:HEAD_AT + len(head)] = head
    for face, start in at.items():
        data[start:start + len(parts[face])] = parts[face]
    with open(os.path.join(out, 'fonts.bin'), 'wb') as f:
        f.write(bytes(data) + blocks + bytes(GLYPH_MAX))
    with open(os.path.join(out, 'stamps.bin'), 'wb') as f:
        f.write(b''.join(stamp(os.path.join(plugin, 'stamps', s + '.bin')) for s in STAMPS))


if __name__ == '__main__':
    main()
