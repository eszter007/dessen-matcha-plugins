//! Drawing: pictures and letters come out of art.bin a strip at a time, in the design's 480 x 800
//! coordinates. Wider screens get wider rows and frames, up to 600.
use crate::art::*;
use dessen::*;

pub const BLACK: i32 = DSN_BLACK;
pub const WHITE: i32 = DSN_WHITE;
pub const BUF: usize = 4096;
const ARENA: usize = 3336; // with BUF as much as a full stamp book takes to save
pub const MEM: usize = BUF + ARENA;
const CACHED: usize = 64;
const FACES: usize = 8;

#[derive(Clone, Copy, PartialEq)]
pub enum Align {
    Left,
    Center,
    Right,
}
pub use Align::{Center, Left, Right};

pub struct Path {
    bytes: [u8; 160],
    len: usize,
}
impl Path {
    pub const fn new() -> Path {
        Path { bytes: [0; 160], len: 0 }
    }
    /// A file in the app's folder.
    pub fn set(&mut self, name: &[u8]) {
        let n = dsn_fs_app_dir(&mut self.bytes[..128]).max(0) as usize;
        self.len = n;
        for &b in b"/".iter().chain(name) {
            if let Some(s) = self.bytes.get_mut(self.len) {
                *s = b;
                self.len += 1;
            }
        }
    }
    pub fn get(&self) -> &[u8] {
        self.bytes.get(..self.len).unwrap_or(b"")
    }
}

pub struct Draw {
    art: Path,
    pub ox: i32,
    /// How wide the layout is, and how much that is more than 480.
    pub lw: i32,
    pub ex: i32,
    pub oy: i32,
    pub w: i32,
    pub h: i32,
    pub hint: i32,
    keys: [u32; CACHED],
    places: [u16; CACHED],
    cached: usize,
    used: usize,
    /// The first BUF bytes: pictures on their way to the screen, and files. Then the letters.
    pub mem: [u8; MEM],
}

impl Draw {
    pub const fn new() -> Draw {
        Draw {
            art: Path::new(),
            ox: 0,
            lw: 0,
            ex: 0,
            oy: 0,
            w: 0,
            h: 0,
            hint: 0,
            keys: [0; CACHED],
            places: [0; CACHED],
            cached: 0,
            used: 0,
            mem: [0; MEM],
        }
    }

    /// False when art.bin is missing or another version's.
    pub fn open(&mut self) -> bool {
        self.art.set(b"art.bin");
        let mut magic = [0u8; 4];
        dsn_fs_read_at(self.art.get(), 0, &mut magic) == 4 && magic == *b"RGA2"
    }

    pub fn buf(&mut self) -> &mut [u8] {
        &mut self.mem[..BUF]
    }
    /// All of the memory, for loading and saving. The letters are read again after it.
    pub fn work(&mut self) -> &mut [u8] {
        self.cached = 0;
        self.used = 0;
        &mut self.mem
    }

    pub fn read_art(&self, at: u32, out: &mut [u8]) -> bool {
        dsn_fs_read_at(self.art.get(), at, out) == out.len() as i32
    }

    /// Picture `i` of a row of pictures, at screen position x, y.
    pub fn pic_at(&mut self, p: &Pic, i: usize, x: i32, y: i32, color: i32) {
        self.wide_at(p, i, (x, y, p.w, p.w), &[], color);
    }

    /// The picture made `at.2` wide, of which `at.3` are shown: at each cut the piece before it comes twice.
    fn wide_at(&mut self, p: &Pic, i: usize, at: (i32, i32, i32, i32), cuts: &[i32], color: i32) {
        let (x, y, extra) = (at.0, at.1, at.2 - p.w);
        let stride = (p.w as usize + 7) / 8;
        let rows = BUF / stride;
        let start = p.at + (i * stride * p.h as usize) as u32;
        let mut row = 0;
        while row < p.h as usize {
            let n = rows.min(p.h as usize - row);
            let top = y + row as i32;
            if top < self.h && top + n as i32 > 0 {
                let bytes = n * stride;
                let from = start + (row * stride) as u32;
                if dsn_fs_read_at(self.art.get(), from, &mut self.mem[..bytes]) != bytes as i32 {
                    break;
                }
                let mut left = 0;
                for k in 0..=cuts.len() {
                    let off = extra * k as i32 / cuts.len().max(1) as i32;
                    if !cuts.is_empty() {
                        let end = (cuts.get(k).map_or(at.2, |c| c + off)).min(at.3);
                        if end <= left {
                            break;
                        }
                        dsn_set_clip(x + left, top, end - left, n as i32);
                        left = end;
                    }
                    dsn_bitmap(x + off, top, p.w, n as i32, &self.mem[..bytes], p.w, n as i32, DSN_BITMAP_BW, DSN_BITMAP_CENTER, color, 0);
                }
            }
            row += n;
        }
        if !cuts.is_empty() {
            dsn_set_clip(0, 0, -1, -1);
        }
    }

    #[inline(never)]
    pub fn wide(&mut self, p: &Pic, x: i32, y: i32, cuts: &[i32], color: i32) {
        let w = p.w + self.ex;
        self.wide_at(p, 0, (x + self.ox, y + self.oy, w, w), cuts, color);
    }

    #[inline(never)]
    pub fn pic(&mut self, p: &Pic, i: usize, x: i32, y: i32) {
        self.pic_at(p, i, x + self.ox, y + self.oy, BLACK);
    }

    /// Only the part of the picture inside x, y, w, h.
    pub fn pic_in(&mut self, p: &Pic, i: usize, x: i32, y: i32, clip: (i32, i32, i32, i32)) {
        if clip.2 > 0 && clip.3 > 0 {
            dsn_set_clip(clip.0 + self.ox, clip.1 + self.oy, clip.2, clip.3);
            self.pic(p, i, x, y);
            dsn_set_clip(0, 0, -1, -1);
        }
    }

    /// Where the letter lies in the arena: w, h, left, top, advance, then its rows.
    fn glyph(&mut self, face: u8, c: char) -> Option<usize> {
        let cp = c as u32;
        if cp > 0xffff {
            return None;
        }
        let key = (face as u32 + 1) << 24 | cp;
        if let Some(i) = self.keys[..self.cached].iter().position(|&k| k == key) {
            return Some(self.places[i] as usize);
        }
        let at = if (32..127).contains(&cp) {
            let (from, size) = ASCII[face as usize & 7];
            from + (cp - 32) * size
        } else {
            let mut four = [0u8; 4];
            if !self.read_art(GLYPH_TABLES + face as u32 * 262_144 + cp * 4, &mut four) {
                return None;
            }
            le32(&four)
        };
        if at == 0 {
            return None;
        }
        if self.cached == CACHED || self.used + GLYPH_MAX > ARENA {
            self.cached = 0;
            self.used = 0;
        }
        let place = BUF + self.used;
        let got = dsn_fs_read_at(self.art.get(), at, &mut self.mem[place..place + GLYPH_MAX]);
        if got < 5 {
            return None;
        }
        self.used += 5 + (self.mem[place] as usize + 7) / 8 * self.mem[place + 1] as usize;
        self.keys[self.cached] = key;
        self.places[self.cached] = place as u16;
        self.cached += 1;
        Some(place)
    }

    /// None when the font lacks a letter of it.
    pub fn width(&mut self, s: &str, face: u8) -> Option<i32> {
        let mut w = 0;
        for c in s.chars() {
            let at = self.glyph(face, c)?;
            w += self.mem[at + 4] as i32;
        }
        Some(w)
    }

    #[inline(never)]
    fn run(&mut self, mut x: i32, y: i32, s: &str, face: u8, color: i32) -> i32 {
        for c in s.chars() {
            let Some(at) = self.glyph(face, c) else { continue };
            let g = &self.mem[at..];
            let (w, h) = (g[0] as i32, g[1] as i32);
            if w > 0 {
                let bytes = (w as usize + 7) / 8 * h as usize;
                let (left, top) = (g[2] as i8 as i32, g[3] as i8 as i32);
                dsn_bitmap(x + left, y + top, w, h, &g[5..5 + bytes], w, h, DSN_BITMAP_BW, DSN_BITMAP_CENTER, color, 0);
            }
            x += g[4] as i32;
        }
        x
    }

    /// One line with its baseline at y, cut with "…" when it is wider than `max`.
    pub fn text_in(&mut self, x: i32, y: i32, s: &str, face: u8, align: Align, max: i32, color: i32) {
        if s.is_empty() {
            return;
        }
        let (x, y) = (x + self.ox, y + self.oy);
        let start = |w: i32| match align {
            Left => x,
            Center => x - w / 2,
            Right => x - w,
        };
        let size = SIZES[face as usize];
        let Some(w) = self.width(s, face) else {
            // A letter these fonts lack: the reader's own font has more of them.
            let font = if size >= 24 { DSN_FONT_BODY } else { DSN_FONT_SMALL };
            let lh = dsn_line_height(font);
            let a = match align {
                Left => DSN_ALIGN_LEFT,
                Center => DSN_ALIGN_CENTER,
                Right => DSN_ALIGN_RIGHT,
            };
            let flags = DSN_TEXT_BOLD | if color == WHITE { DSN_TEXT_INVERTED } else { 0 };
            dsn_text_box(start(max), y - size * 3 / 8 - lh / 2, max, lh, s.as_bytes(), font, a, 1, flags);
            return;
        };
        if w <= max {
            self.run(start(w), y, s, face, color);
            describe(start(w), y - size, w, size + size / 4, s);
            return;
        }
        let room = max - self.width("…", face).unwrap_or(0);
        let (mut w, mut end) = (0, 0);
        for (i, c) in s.char_indices() {
            let Some(at) = self.glyph(face, c) else { break };
            let a = self.mem[at + 4] as i32;
            if w + a > room {
                break;
            }
            w += a;
            end = i + c.len_utf8();
        }
        let s = s.get(..end).unwrap_or("").trim_end_matches(' ');
        let from = start(max);
        let x = self.run(from, y, s, face, color);
        self.run(x, y, "…", face, color);
        describe(from, y - size, max, size + size / 4, s);
    }

    #[inline(never)]
    pub fn text(&mut self, x: i32, y: i32, s: &str, face: u8, align: Align) {
        self.text_in(x, y, s, face, align, self.lw - 64, BLACK);
    }

    /// A line in the middle of the screen.
    #[inline(never)]
    pub fn mid(&mut self, y: i32, s: &str, face: u8) {
        self.text(self.lw / 2, y, s, face, Center);
    }

    /// The first of these faces that fits. Titles in Latin letters are not brushed.
    pub fn fit(&mut self, x: i32, y: i32, s: &str, max: i32, faces: &[u8]) {
        let mut face = faces[0];
        for &f in faces {
            face = f;
            if self.width(s, f).is_some_and(|w| w <= max) {
                break;
            }
        }
        self.text_in(x, y, s, face, Center, max, BLACK);
    }

    pub fn button(&mut self, y: i32, label: &str) {
        let x = self.lw / 2;
        self.pic(&BUTTON, 0, x - 148, y);
        self.text_in(x, y + 47, label, T24, Center, 250, WHITE);
        describe(x - 140 + self.ox, y + 8 + self.oy, 280, 60, label);
    }

    /// The progress line, `bp` of 10000 of it thick.
    pub fn bar(&mut self, x: i32, y: i32, bp: i32) {
        let w = THICK.w + self.ex;
        self.wide(&THIN, x, y - 6, &[208], BLACK);
        self.wide_at(&THICK, 0, (x + self.ox, y - 10 + self.oy, w, (w * bp / 10_000).clamp(10, w)), &[208], BLACK);
    }
}

const SIZES: [i32; FACES] = [44, 32, 24, 20, 16, 60, 40, 28];

/// Tells the screen tests what stands where: a thing to tap, and its words in a text box that is
/// clipped away, as the tests look for words only there.
#[cfg(feature = "screens")]
pub fn describe(x: i32, y: i32, w: i32, h: i32, label: &str) {
    let mut b = [0u8; 160];
    b[..7].copy_from_slice(b"button\n");
    let s = crate::data::cut(label.as_bytes(), 150);
    b[7..7 + s.len()].copy_from_slice(s);
    dsn_describe(x, y, w, h, &b[..7 + s.len()]);
    dsn_set_clip(x, y, 1, 1);
    dsn_text_box(x, y, w, dsn_line_height(DSN_FONT_SMALL), s, DSN_FONT_SMALL, DSN_ALIGN_LEFT, 1, 0);
    dsn_set_clip(0, 0, -1, -1);
}
#[cfg(not(feature = "screens"))]
pub fn describe(_: i32, _: i32, _: i32, _: i32, _: &str) {}

pub fn le32(b: &[u8]) -> u32 {
    u32::from_le_bytes([b[0], b[1], b[2], b[3]])
}
pub fn le16(b: &[u8]) -> u32 {
    b[0] as u32 | (b[1] as u32) << 8
}

/// A short text put together in place.
pub struct Line {
    b: [u8; 96],
    n: usize,
}
impl Line {
    pub const fn new() -> Line {
        Line { b: [0; 96], n: 0 }
    }
    #[inline(never)]
    pub fn s(&mut self, s: &str) -> &mut Line {
        let s = crate::data::cut(s.as_bytes(), self.b.len() - self.n);
        self.b[self.n..self.n + s.len()].copy_from_slice(s);
        self.n += s.len();
        self
    }
    #[inline(never)]
    pub fn n(&mut self, v: i32) -> &mut Line {
        let mut v = v.max(0) as u32;
        let mut d = [0u8; 10];
        let mut i = 10;
        loop {
            i -= 1;
            d[i] = b'0' + (v % 10) as u8;
            v /= 10;
            if v == 0 || i == 0 {
                break;
            }
        }
        self.s(crate::data::text(&d[i..]))
    }
    pub fn get(&self) -> &str {
        crate::data::text(&self.b[..self.n])
    }
}
