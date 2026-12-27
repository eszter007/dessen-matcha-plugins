//! The plugin's data packs (fonts/*.bin, translations.bin, hyphenation.bin), written and described
//! by tools/pack_data.py. The directory of a pack in use stays in memory (6 KB at most); everything
//! else is read where it is needed.
use crate::{dsn, store};
use alloc::vec::Vec;

/// The packs used so far, by file name, and their entries and directories; empty when missing.
static mut PACKS: Vec<(&'static str, Vec<u8>)> = Vec::new();
const DIRS_MAX: usize = 8192; // as in pack_data.py

fn u32_at(b: &[u8], i: usize) -> usize { u32::from_le_bytes([b[i], b[i + 1], b[i + 2], b[i + 3]]) as usize }

/// Up to `len` bytes of a pack from `off` on, fewer at its end.
pub fn read(file: &str, off: usize, len: usize) -> Option<Vec<u8>> {
    let mut d = store::uninit(len);
    let n = dsn::fs_read_at(&store::path(file), off, &mut d);
    if n <= 0 {
        return None;
    }
    d.truncate(n as usize);
    Some(d)
}

fn load(file: &str) -> Option<Vec<u8>> {
    let mut d = read(file, 0, DIRS_MAX).filter(|d| d.len() >= 8 && &d[..4] == b"DPK1")?;
    let entries = u32_at(&d, 4);
    let blocks: usize = d.get(8..8 + 16 * entries)?.chunks_exact(16).map(|e| u32_at(e, 12)).sum();
    let len = 8 + 16 * entries + 12 * blocks;
    if d.len() < len {
        return None;
    }
    d.truncate(len);
    d.shrink_to_fit();
    Some(d)
}

/// Where block `blk` of `entry` lies in the pack: its offset and length.
pub fn find(file: &'static str, entry: &str, blk: u32) -> Option<(usize, usize)> {
    // Single-threaded app: the packs' directories are only touched from here.
    let packs = unsafe { &mut *core::ptr::addr_of_mut!(PACKS) };
    let i = match packs.iter().position(|p| p.0 == file) {
        Some(i) => i,
        None => {
            packs.push((file, load(file).unwrap_or_default()));
            packs.len() - 1
        }
    };
    let d = &packs[i].1;
    let mut key = [0u8; 8];
    key.get_mut(..entry.len())?.copy_from_slice(entry.as_bytes());
    let entries = 8 + 16 * d.get(4..8).map_or(0, |n| u32_at(n, 0));
    let e = d.get(8..entries)?.chunks_exact(16).find(|e| e[..8] == key)?;
    let b = d.get(u32_at(e, 8)..u32_at(e, 8) + 12 * u32_at(e, 12))?;
    let (mut lo, mut hi) = (0, b.len() / 12);
    while lo < hi {
        let mid = (lo + hi) / 2;
        let have = u32_at(b, mid * 12) as u32;
        if have == blk {
            return Some((u32_at(b, mid * 12 + 4), u32_at(b, mid * 12 + 8)));
        }
        if have < blk { lo = mid + 1 } else { hi = mid }
    }
    None
}

/// A whole block, or None when the pack has no such block or it could not be read in full.
pub fn block(file: &'static str, entry: &str, blk: u32) -> Option<Vec<u8>> {
    let (off, len) = find(file, entry, blk)?;
    read(file, off, len).filter(|d| d.len() == len)
}

/// Undoes pack_data.py's squeeze(): a bitmap of `len` bytes, in rows of `w` (8 or more) bits.
pub fn unsqueeze(src: &[u8], w: usize, len: usize) -> Vec<u8> {
    let mut out = alloc::vec![0u8; len];
    let nibble = |i: usize| src.get(i >> 1).map_or(0, |b| if i & 1 == 0 { b >> 4 } else { b & 15 }) as usize;
    let (mut i, mut o) = (0, 0);
    while o < len * 2 && i < src.len() * 2 {
        let v = nibble(i);
        i += 1;
        if v != 0 {
            out[o >> 1] |= (if o & 1 == 0 { v << 4 } else { v }) as u8;
            o += 1;
            continue;
        }
        let mut run = nibble(i);
        i += 1;
        if run == 0 {
            run = 16 + nibble(i) * 16 + nibble(i + 1);
            i += 2;
        }
        o += run;
    }
    // Each row still is the difference from the one above.
    let (first, r) = (w >> 3, w & 7);
    if r == 0 {
        for k in first..len {
            out[k] ^= out[k - first];
        }
    } else if first < len {
        out[first] ^= out[0] >> r;
        for k in first + 1..len {
            let s = k - first - 1;
            out[k] ^= out[s] << (8 - r) | out[s + 1] >> r;
        }
    }
    out
}
