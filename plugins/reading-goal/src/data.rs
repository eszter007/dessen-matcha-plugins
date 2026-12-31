//! Goals, stamps and the reading log.
use crate::draw::{le16, le32, Path};
use dessen::*;

pub const GOALS: usize = 6;
pub const RECS: usize = 250;
pub const DAYS: usize = 1024;
const WINDOW: usize = 16;
const MAGIC: u32 = 0x3147_4452; // "RDG1"
const LOG: &[u8] = b"/.crosspoint/reading_sessions.jsonl";
/// From here a book counts as read: the last page's top can stand a little below 100%.
pub const FINISHED: u32 = 9950;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Goal {
    pub since: u32,   // Unix time it was made: earlier sessions do not count
    pub created: u32, // days since 1970, as all days here
    pub finish: u32,
    pub base: u16,  // progress at the start of the first day not settled yet, of 10000
    pub pages: u16, // the book's, estimated; 0: not known
    pub mask: u8,   // reading days, bit 0 = Monday
    path_len: u8,
    title_len: u8,
    _pad: u8,
    path: [u8; 256],
    title: [u8; 80],
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Rec {
    pub stamp: u8,
    pub title_len: u8,
    pub day: u16,
}
/// The titles of the finished books stay on the card, behind the rest.
pub const TITLE: usize = 16;

/// Saved as it lies in memory.
#[repr(C)]
pub struct State {
    magic: u32,
    seq: u32,
    sum: u32,
    settled: u32,    // every day up to this one is decided
    offset: u32,     // of the log: lines before it are of settled days
    day0: u32,       // the first day of the two maps
    pub celebrated: u32, // the day "Goal reached!" was last shown
    day_start: u32,  // minutes after midnight, from the log
    pub goal_count: u32,
    pub rec_count: u32,
    earned: [u8; DAYS / 8],
    missed: [u8; DAYS / 8],
    pub goals: [Goal; GOALS],
    pub recs: [Rec; RECS],
}

pub const NO_GOAL: Goal =
    Goal { since: 0, created: 0, finish: 0, base: 0, pages: 0, mask: 0, path_len: 0, title_len: 0, _pad: 0, path: [0; 256], title: [0; 80] };
const NO_REC: Rec = Rec { stamp: 0, title_len: 0, day: 0 };

/// The longest start of `s` that fits, at a letter's end.
pub fn cut(s: &[u8], max: usize) -> &[u8] {
    let mut n = s.len().min(max);
    while n > 0 && n < s.len() && s[n] & 0xc0 == 0x80 {
        n -= 1;
    }
    &s[..n]
}
#[inline(never)]
pub fn text(b: &[u8]) -> &str {
    core::str::from_utf8(b).unwrap_or("")
}

impl Goal {
    pub fn path(&self) -> &[u8] {
        &self.path[..self.path_len as usize]
    }
    pub fn title(&self) -> &str {
        text(&self.title[..(self.title_len as usize).min(80)])
    }
    pub fn set_book(&mut self, path: &[u8], title: &[u8]) {
        let (p, t) = (&path[..path.len().min(255)], cut(title, 80));
        self.path[..p.len()].copy_from_slice(p);
        self.path_len = p.len() as u8;
        self.title[..t.len()].copy_from_slice(t);
        self.title_len = t.len() as u8;
    }
    pub fn reads_on(&self, day: u32) -> bool {
        self.mask >> weekday(day) & 1 != 0
    }
    /// Reading days from `day` to the finish date, at least one.
    pub fn days_from(&self, day: u32) -> u32 {
        if self.finish < day {
            return 1;
        }
        let n = self.finish - day + 1;
        let mut c = n / 7 * self.mask.count_ones();
        for d in 0..n % 7 {
            c += self.reads_on(day + d) as u32;
        }
        c.max(1)
    }
    /// Where the book should stand at the end of `day`.
    pub fn target(&self, day: u32) -> u32 {
        let left = 10_000 - (self.base as u32).min(10_000);
        self.base as u32 + left.div_ceil(self.days_from(day))
    }
}
pub fn weekday(day: u32) -> u32 {
    (day + 3) % 7
}
pub fn day_of(y: i32, m: i32, d: i32) -> u32 {
    let y = if m <= 2 { y - 1 } else { y };
    let (era, yoe) = (y / 400, y % 400);
    let doy = (153 * ((m + 9) % 12) + 2) / 5 + d - 1;
    (era * 146_097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719_468) as u32
}
/// Year, month 1 to 12, day.
pub fn date_of(day: u32) -> (i32, i32, i32) {
    let z = day as i32 + 719_468;
    let (era, doe) = (z / 146_097, z % 146_097);
    let yoe = (doe - doe / 1460 + doe / 36_524 - doe / 146_096) / 365;
    let doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    let mp = (5 * doy + 2) / 153;
    let m = if mp < 10 { mp + 3 } else { mp - 9 };
    (yoe + era * 400 + (m <= 2) as i32, m, doy - (153 * mp + 2) / 5 + 1)
}

pub struct Data {
    pub st: State,
    file: Path,
    pub today: u32,
    pub now: u32,
    pub cur: [u16; GOALS], // progress now
    prog: [[u16; WINDOW]; GOALS],
}

impl Data {
    pub const fn new() -> Data {
        Data {
            st: State {
                magic: 0,
                seq: 0,
                sum: 0,
                settled: 0,
                offset: 0,
                day0: 0,
                celebrated: 0,
                day_start: 0,
                goal_count: 0,
                rec_count: 0,
                earned: [0; DAYS / 8],
                missed: [0; DAYS / 8],
                goals: [NO_GOAL; GOALS],
                recs: [NO_REC; RECS],
            },
            file: Path::new(),
            today: 0,
            now: 0,
            cur: [0; GOALS],
            prog: [[0; WINDOW]; GOALS],
        }
    }

    fn bytes(&mut self) -> &mut [u8] {
        // SAFETY: State is repr(C) and made of integers and arrays of them, without gaps, so every
        // byte pattern is a State. load() checks the counts, and the lengths are cut where used.
        unsafe { core::slice::from_raw_parts_mut(&mut self.st as *mut State as *mut u8, STATE) }
    }
    /// The newer of the two files that is whole. False: there were files, and neither is.
    pub fn load(&mut self, work: &mut [u8]) -> bool {
        let mut best = 0;
        let mut any = false;
        for i in [0, 1, 0] {
            self.file.set(NAMES[i]);
            let n = dsn_fs_read_at(self.file.get(), 0, work).max(0) as usize;
            any |= n > 0;
            if n < STATE || le32(work) != MAGIC || le32(&work[8..]) != sum(&work[12..n]) || le32(&work[4..]) <= best {
                continue;
            }
            best = le32(&work[4..]);
            self.bytes().copy_from_slice(&work[..STATE]);
        }
        self.st.goal_count = self.st.goal_count.min(GOALS as u32);
        self.st.rec_count = self.st.rec_count.min(RECS as u32);
        best > 0 || !any
    }
    /// Writes the older file, so a power loss leaves the other one. `title`: the newest stamp's book.
    pub fn save(&mut self, title: Option<&[u8]>, work: &mut [u8]) -> bool {
        let end = STATE + self.st.rec_count as usize * TITLE;
        self.file.set(NAMES[(self.st.seq & 1) as usize]);
        work[STATE..end].fill(0);
        if end > STATE {
            dsn_fs_read_at(self.file.get(), STATE as u32, &mut work[STATE..end]);
        }
        if let Some(t) = title {
            work[end - TITLE..end].fill(0);
            work[end - TITLE..end - TITLE + t.len()].copy_from_slice(t);
        }
        self.st.magic = MAGIC;
        self.st.seq += 1;
        work[..STATE].copy_from_slice(self.bytes());
        let s = sum(&work[12..end]);
        work[8..12].copy_from_slice(&s.to_le_bytes());
        self.file.set(NAMES[(self.st.seq & 1) as usize]);
        let ok = dsn_fs_write(self.file.get(), &work[..end]) >= 0;
        if !ok {
            self.st.seq -= 1; // the other file is still the newest
        }
        ok
    }
    /// The book of stamp `i`.
    pub fn title(&mut self, i: usize, out: &mut [u8; TITLE]) {
        self.file.set(NAMES[(self.st.seq & 1) as usize]);
        dsn_fs_read_at(self.file.get(), (STATE + i * TITLE) as u32, out);
    }

    fn bit(&self, day: u32) -> Option<(usize, u8)> {
        let i = day.checked_sub(self.st.day0)? as usize;
        (i < DAYS).then_some((i / 8, 1 << (i % 8)))
    }
    pub fn earned(&self, day: u32) -> bool {
        self.bit(day).is_some_and(|(i, m)| self.st.earned[i] & m != 0)
    }
    pub fn missed(&self, day: u32) -> bool {
        self.bit(day).is_some_and(|(i, m)| self.st.missed[i] & m != 0)
    }
    fn mark(&mut self, day: u32, earned: bool) {
        while day >= self.st.day0 + DAYS as u32 {
            // The maps are full: the older half goes.
            self.st.earned.copy_within(DAYS / 16.., 0);
            self.st.missed.copy_within(DAYS / 16.., 0);
            self.st.earned[DAYS / 16..].fill(0);
            self.st.missed[DAYS / 16..].fill(0);
            self.st.day0 += DAYS as u32 / 2;
        }
        if let Some((i, m)) = self.bit(day) {
            if earned {
                self.st.earned[i] |= m;
                self.st.missed[i] &= !m;
            } else if self.st.earned[i] & m == 0 {
                self.st.missed[i] |= m;
            }
        }
    }

    /// The first day the maps know.
    pub fn first_day(&self) -> u32 {
        let first = (0..DAYS / 8).find(|&i| self.st.earned[i] | self.st.missed[i] != 0);
        self.st.day0 + first.map_or(self.today - self.st.day0, |i| i as u32 * 8)
    }

    /// False while the clock is not set.
    pub fn read_clock(&mut self) -> bool {
        let mut c = [0u8; 8];
        self.now = dsn_time();
        if dsn_clock(&mut c) != 0 || le16(&c) < 2025 {
            return false;
        }
        self.today = day_of(le16(&c) as i32, c[2] as i32, c[3] as i32);
        if (c[4] as u32 * 60 + c[5] as u32) < self.st.day_start {
            self.today -= 1;
        }
        true
    }

    /// Reads the log on from the settled days, decides the days that are over, and finds today's progress.
    /// True when something changed that must be saved.
    pub fn update(&mut self, buf: &mut [u8]) -> bool {
        let mut changed = false;
        if self.st.day0 == 0 {
            self.st.day0 = self.today - weekday(self.today);
            self.st.settled = self.today - 1;
        }
        if self.st.settled >= self.today {
            self.st.settled = self.today - 1; // the clock was set back
        }
        loop {
            let first = self.st.settled + 1;
            let days = (self.today - first + 1).min(WINDOW as u32);
            self.scan(first, days, buf);
            let last = first + days - 1 == self.today;
            for k in 0..days {
                let day = first + k;
                if day == self.today {
                    break;
                }
                let (due, all) = self.day_done(day, k as usize);
                if due {
                    self.mark(day, all);
                }
                for g in 0..self.st.goal_count as usize {
                    let p = self.prog[g][k as usize];
                    self.st.goals[g].base = self.st.goals[g].base.max(p);
                }
                self.st.settled = day;
                changed = true;
            }
            if last {
                let k = days as usize - 1;
                for g in 0..self.st.goal_count as usize {
                    self.cur[g] = self.st.goals[g].base.max(self.prog[g][k]);
                    if dsn_book_progress(self.st.goals[g].path()) >= 100 {
                        self.cur[g] = 10_000;
                    }
                }
                return self.mark_today() || changed;
            }
        }
    }

    /// Is any book due that day, and are all of them where they should be?
    fn day_done(&self, day: u32, k: usize) -> (bool, bool) {
        let (mut due, mut all) = (false, true);
        for (goal, prog) in self.st.goals.iter().zip(&self.prog).take(self.st.goal_count as usize) {
            if goal.created <= day && goal.reads_on(day) && (goal.base as u32) < FINISHED {
                due = true;
                all &= (goal.base.max(prog[k]) as u32) >= goal.target(day).min(FINISHED);
            }
        }
        (due, all)
    }
    pub fn due_today(&self, g: usize) -> bool {
        self.st.goals[g].reads_on(self.today)
    }
    pub fn met_today(&self, g: usize) -> bool {
        self.cur[g] as u32 >= self.st.goals[g].target(self.today).min(FINISHED)
    }
    /// Gives today's stamp once every book due today is where it should be.
    pub fn mark_today(&mut self) -> bool {
        let n = self.st.goal_count as usize;
        let due = (0..n).any(|g| self.due_today(g));
        if due && (0..n).all(|g| !self.due_today(g) || self.met_today(g)) && !self.earned(self.today) {
            self.mark(self.today, true);
            return true;
        }
        false
    }

    fn scan(&mut self, first: u32, days: u32, buf: &mut [u8]) {
        self.prog = [[0; WINDOW]; GOALS];
        let mut at = self.st.offset;
        let mut keep: Option<u32> = None; // the first line of a day this pass does not settle
        let mut skip = false;
        loop {
            let got = dsn_fs_read_at(LOG, at, buf);
            if got <= 0 {
                if at == self.st.offset && at > 0 && got <= 0 && dsn_fs_read_at(LOG, at - 1, &mut buf[..1]) != 1 {
                    self.st.offset = 0; // the log was deleted and began again
                    at = 0;
                    if dsn_fs_read_at(LOG, 0, &mut buf[..1]) == 1 {
                        continue;
                    }
                }
                break;
            }
            let n = got as usize;
            let mut start = 0;
            while let Some(len) = buf[start..n].iter().position(|&b| b == b'\n') {
                let line = &buf[start..start + len];
                if !core::mem::take(&mut skip) {
                    if let Some(day) = self.session(line, first, days) {
                        if day >= self.today || day >= first + days {
                            keep.get_or_insert(at + start as u32);
                        }
                    }
                }
                start += len + 1;
            }
            if start == 0 {
                if n < buf.len() {
                    break; // a line still being written
                }
                skip = true; // longer than any line the firmware writes
                start = n;
            }
            at += start as u32;
        }
        self.st.offset = keep.unwrap_or(at);
    }

    fn session(&mut self, line: &[u8], first: u32, days: u32) -> Option<u32> {
        let start = number(line, b"\"start\":")?;
        let to = number(line, b"\"to\":")?.clamp(0, 10_000);
        let zone = number(line, b"\"tz\":").unwrap_or(0);
        let shift = number(line, b"\"day\":").unwrap_or(0).clamp(0, 1439);
        self.st.day_start = shift as u32;
        let day = (start as u32).wrapping_add(((zone - shift) * 60) as u32) / 86_400;
        if day >= first && day < first + days {
            let path = string(line, b"\"path\":\"");
            let title = string(line, b"\"title\":\"");
            for g in 0..self.st.goal_count as usize {
                let goal = &self.st.goals[g];
                let same = path.is_some_and(|p| same(p, goal.path()))
                    || goal.title_len > 0 && title.is_some_and(|t| same(t, goal.title().as_bytes()));
                if same && start as u32 >= goal.since {
                    let p = &mut self.prog[g][(day - first) as usize];
                    *p = (*p).max(to as u16);
                }
            }
        }
        Some(day)
    }

    pub fn add_goal(&mut self, mut goal: Goal) {
        let n = self.st.goal_count as usize;
        if n < GOALS {
            goal.since = self.now;
            goal.created = self.today;
            self.st.goals[n] = goal;
            self.cur[n] = goal.base;
            self.st.goal_count += 1;
        }
    }
    pub fn remove_goal(&mut self, g: usize) {
        let n = self.st.goal_count as usize;
        self.st.goals.copy_within(g + 1..n, g);
        self.cur.copy_within(g + 1..n, g);
        self.st.goal_count -= 1;
    }
    /// The book of goal `g` is read and gets this stamp. The goal is still to be removed.
    pub fn collect(&mut self, g: usize, stamp: u8) -> usize {
        let n = (self.st.rec_count as usize).min(RECS - 1);
        let rec = Rec { stamp, title_len: cut(self.st.goals[g].title().as_bytes(), TITLE).len() as u8, day: self.today as u16 };
        self.st.recs[n] = rec;
        self.st.rec_count = n as u32 + 1;
        n
    }
    pub fn has(&self, stamp: u8) -> Option<usize> {
        self.st.recs[..self.st.rec_count as usize].iter().position(|r| r.stamp == stamp)
    }
    pub fn finished(&self) -> Option<usize> {
        (0..self.st.goal_count as usize).find(|&g| self.cur[g] as u32 >= FINISHED && (self.st.rec_count as usize) < RECS)
    }
    /// Three stamps not collected yet, the same three until one is taken.
    pub fn three(&self, g: usize) -> [u8; 3] {
        let mut h = 0x9e37_79b9u32 ^ self.st.rec_count.wrapping_mul(0x85eb_ca6b);
        for &b in self.st.goals[g].path() {
            h = (h ^ b as u32).wrapping_mul(0x0100_0193);
        }
        let mut out = [255u8; 3];
        let left = RECS - self.st.rec_count as usize;
        for k in 0..left.min(3) {
            h = h.wrapping_mul(1_664_525).wrapping_add(1_013_904_223);
            let mut s = ((h >> 8) % RECS as u32) as u8;
            while self.has(s).is_some() || out.contains(&s) {
                s = if s as usize == RECS - 1 { 0 } else { s + 1 };
            }
            out[k] = s;
        }
        out
    }
}
const STATE: usize = size_of::<State>();
const _: () = assert!(STATE + RECS * TITLE <= crate::draw::MEM);
fn sum(b: &[u8]) -> u32 {
    b.iter().fold(0x811c_9dc5u32, |h, &b| (h ^ b as u32).wrapping_mul(0x0100_0193))
}
const NAMES: [&[u8]; 2] = [b"save-a.bin", b"save-b.bin"];

fn find(line: &[u8], key: &[u8]) -> Option<usize> {
    line.windows(key.len()).position(|w| w == key).map(|i| i + key.len())
}
/// Up to 32 bits: a time after 2038 comes out negative and is right again as u32.
fn number(line: &[u8], key: &[u8]) -> Option<i32> {
    let rest = &line[find(line, key)?..];
    let minus = rest.first() == Some(&b'-');
    let mut v: Option<u32> = None;
    for &d in rest.iter().skip(minus as usize).take_while(|b| b.is_ascii_digit()) {
        v = Some(v.unwrap_or(0).wrapping_mul(10).wrapping_add((d - b'0') as u32));
    }
    v.map(|v| if minus { -(v as i32) } else { v as i32 })
}
/// The raw text between the quotes.
fn string<'a>(line: &'a [u8], key: &[u8]) -> Option<&'a [u8]> {
    let rest = &line[find(line, key)?..];
    let mut i = 0;
    while *rest.get(i)? != b'"' {
        i += if rest[i] == b'\\' { 2 } else { 1 };
    }
    Some(&rest[..i])
}
fn same(raw: &[u8], text: &[u8]) -> bool {
    let (mut i, mut k) = (0, 0);
    while i < raw.len() {
        let mut c = raw[i];
        if c == b'\\' && i + 1 < raw.len() {
            i += 1;
            c = match raw[i] {
                b'n' => b'\n',
                b't' => b'\t',
                other => other,
            };
        }
        if text.get(k) != Some(&c) {
            return false;
        }
        i += 1;
        k += 1;
    }
    k == text.len()
}

/// About how many pages the book has, 0 when that cannot be told. An EPUB's text takes about 1500
/// bytes a page, in Japanese and in Latin letters: the letters are longer, but a page holds fewer.
pub fn pages_of(path: &[u8], buf: &mut [u8]) -> u16 {
    let ext = |e: &[u8]| ends(path, e);
    let pages = if ext(b".epub") || ext(b".cbz") {
        zip_pages(path, buf, ext(b".cbz")).unwrap_or(0)
    } else if ext(b".xtc") || ext(b".xtch") {
        if dsn_fs_read_at(path, 0, &mut buf[..8]) == 8 { le16(&buf[6..]) } else { 0 }
    } else if ext(b".txt") || ext(b".md") {
        size_of_file(path, buf) / 1300
    } else {
        0
    };
    pages.min(65_535) as u16
}
fn ends(name: &[u8], ext: &[u8]) -> bool {
    name.len() > ext.len() && name[name.len() - ext.len()..].eq_ignore_ascii_case(ext)
}
/// No call tells a file's size, so it is found by reading single bytes.
fn size_of_file(path: &[u8], buf: &mut [u8]) -> u32 {
    let mut has = |at: u32| dsn_fs_read_at(path, at, &mut buf[..1]) == 1;
    if !has(0) {
        return 0;
    }
    let mut step = 4096u32;
    while step < 1 << 30 && has(step) {
        step *= 2;
    }
    let (mut low, mut high) = (step / 2 * (step > 4096) as u32, step);
    while high - low > 1 {
        let mid = low + (high - low) / 2;
        if has(mid) { low = mid } else { high = mid }
    }
    low + 1
}
fn zip_pages(path: &[u8], buf: &mut [u8], comic: bool) -> Option<u32> {
    let size = size_of_file(path, buf);
    let from = size.saturating_sub(4096);
    let n = usize::try_from(dsn_fs_read_at(path, from, &mut buf[..4096])).ok()?;
    let end = (0..n.checked_sub(21)?).rev().find(|&i| buf[i..].starts_with(b"PK\x05\x06"))?;
    let (mut left, mut at) = (le16(&buf[end + 10..]), le32(&buf[end + 16..]));
    let (mut bytes, mut pictures) = (0u32, 0u32);
    while left > 0 {
        let n = usize::try_from(dsn_fs_read_at(path, at, buf)).ok()?;
        let mut i = 0;
        while left > 0 && i + 46 <= n {
            let e = &buf[i..n];
            if !e.starts_with(b"PK\x01\x02") {
                return None;
            }
            let name = le16(&e[28..]) as usize;
            let all = 46 + name + le16(&e[30..]) as usize + le16(&e[32..]) as usize;
            if 46 + name > e.len() {
                break;
            }
            let name = &e[46..46 + name];
            if [&b".xhtml"[..], b".html", b".htm"].iter().any(|x| ends(name, x)) {
                bytes = bytes.saturating_add(le32(&e[24..]));
            }
            pictures += [&b".jpg"[..], b".jpeg", b".png", b".webp"].iter().any(|x| ends(name, x)) as u32;
            i += all;
            left -= 1;
        }
        if i == 0 {
            return None;
        }
        at += i as u32;
    }
    Some(if comic { pictures } else { bytes.div_ceil(1500) })
}
