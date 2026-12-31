#!/usr/bin/env python3
"""Pack Flashcards' data files into a few big ones, so that the SD card holds about 20 files
where the sources are 2,900. `make` runs this; the app reads the packs with src/pack.rs.

usage: pack_data.py <plugin folder> <out folder>

  fonts/<face>/<block>.bin -> fonts/<group>.bin, a face per entry (GROUPS below)
  i18n/<CODE>.json         -> translations.bin, a language per entry
  hyph/<lang>.bin          -> hyphenation.bin, a language per entry

A pack, little endian:
  "DPK1", u32 entry count, then per entry: char name[8], u32 directory offset, u32 block count
  a directory: per block, sorted by number: u32 number, u32 offset, u32 length
A block is stored as it was, except in the faces read glyph by glyph (by_glyph below). Those keep
only the glyph table; each glyph's u32 offset there is a place in the pack, and a bitmap that
several faces have is in the pack once. Bit 31 of the offset marks a squeezed bitmap: see squeeze().
"""
import os
import re
import struct
import sys
from concurrent.futures import ProcessPoolExecutor

GROUPS = [
    ('cjk-14', r'k14.?'), ('cjk-20', r'k20.?'), ('cjk-32', r'k32.?'), ('cjk-serif', r'sp(k.?|mj)'),
    ('serif', r'cs\d.*'), ('sans', r'cn\d.*'), ('arabic', r'ar\d.*'), ('hebrew', r'he\d.*'),
    ('symbols', r'sy\d.*'), ('ui', r'.*'),
]
SQUEEZED = ('cjk-32', 'cjk-serif', 'symbols')
ENTRY = 14
DIRS_MAX = 8192  # pack.rs reads a pack's entries and directories in one go of this size


def by_glyph(group, blk):
    """The big CJK faces and the symbols: a card needs a glyph or two of a block. The text sizes' kana are read
    whole, as a Japanese card needs most of them."""
    return group in SQUEEZED or group in ('cjk-14', 'cjk-20') and blk != 0x30


def squeeze(w, bits):
    """The bitmap (rows of w bits, no padding) with each row XORed with the one above, then runs of
    zero nibbles as 0 n (n 1-15), or 0 0 and two nibbles for 16-271."""
    v = int.from_bytes(bits, 'big')
    digits = (v ^ v >> w).to_bytes(len(bits), 'big').hex()
    out = re.sub('0{1,271}', lambda m: '0%x' % len(m[0]) if len(m[0]) < 16 else '00%02x' % (len(m[0]) - 16), digits)
    return bytes.fromhex(out + '0' * (len(out) & 1))


def write_pack(path, entries):
    """entries: name -> {block number: bytes}"""
    names = sorted(entries)
    head = 8 + 16 * len(names)
    dirs, blob, at = b'', [], head + sum(12 * len(b) for b in entries.values())
    out = bytearray(b'DPK1' + struct.pack('<I', len(names)))
    for name in names:
        assert len(name) <= 8, name
        out += struct.pack('<8sII', name.encode(), head + len(dirs), len(entries[name]))
        for blk, data in sorted(entries[name].items()):
            dirs += struct.pack('<III', blk, at, len(data))
            blob.append(data)
            at += len(data)
    assert head + len(dirs) <= DIRS_MAX, path
    with open(path, 'wb') as f:
        f.write(out + dirs + b''.join(blob))


def pack_fonts(job):
    group, src, faces, out = job
    entries, shared, bitmaps = {}, {}, []
    for face in faces:
        entries[face] = {int(f[:-4], 16): open(os.path.join(src, face, f), 'rb').read()
                         for f in os.listdir(os.path.join(src, face)) if f.endswith('.bin')}
    tables = sum(2 + ENTRY * struct.unpack_from('<H', d)[0] if by_glyph(group, b) else len(d)
                 for blocks in entries.values() for b, d in blocks.items())
    at = 8 + sum(16 + 12 * len(b) for b in entries.values()) + tables  # the bitmaps follow the blocks
    for blocks in entries.values():
        for blk, d in blocks.items():
            if not by_glyph(group, blk):
                continue
            n = struct.unpack_from('<H', d)[0]
            table = bytearray(d[:2 + ENTRY * n])
            for i in range(n):
                p = 2 + ENTRY * i
                w, h, off = d[p + 2], d[p + 3], struct.unpack_from('<I', d, p + 10)[0]
                bits = d[len(table) + off:len(table) + off + (w * h + 7) // 8]
                if (w, bits) not in shared:
                    small = squeeze(w, bits) if group in SQUEEZED and w >= 8 else bits
                    flag = len(small) < len(bits)
                    shared[w, bits] = at | flag << 31
                    bitmaps.append(small if flag else bits)
                    at += len(bitmaps[-1])
                struct.pack_into('<I', table, p + 10, shared[w, bits])
            blocks[blk] = bytes(table)
    assert at < 1 << 31
    path = os.path.join(out, group + '.bin')
    write_pack(path, entries)
    with open(path, 'ab') as f:
        f.write(b''.join(bitmaps))
        assert f.tell() == at


def folder(src, ext):
    return {f[:-len(ext)]: {0: open(os.path.join(src, f), 'rb').read()} for f in os.listdir(src) if f.endswith(ext)}


def main():
    plugin, out = sys.argv[1:]
    fonts, fonts_out = os.path.join(plugin, 'fonts'), os.path.join(out, 'fonts')
    os.makedirs(fonts_out, exist_ok=True)
    groups = {g: [] for g, _ in GROUPS}
    for name in sorted(os.listdir(fonts)):
        path = os.path.join(fonts, name)
        if os.path.isdir(path):
            groups[next(g for g, rx in GROUPS if re.fullmatch(rx, name))].append(name)
        elif not name.startswith('.'):  # tc.bin and the licence
            with open(path, 'rb') as a, open(os.path.join(fonts_out, name), 'wb') as b:
                b.write(a.read())
    with ProcessPoolExecutor(4) as pool:
        list(pool.map(pack_fonts, [(g, fonts, faces, fonts_out) for g, faces in groups.items()]))
    write_pack(os.path.join(out, 'translations.bin'), folder(os.path.join(plugin, 'i18n'), '.json'))
    write_pack(os.path.join(out, 'hyphenation.bin'), folder(os.path.join(plugin, 'hyph'), '.bin'))


if __name__ == '__main__':
    main()
