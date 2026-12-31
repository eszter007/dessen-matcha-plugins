//! Decks that come as files, without a server: /flashcards/<deck>.deck, written by the Anki add-on
//! "Sync with Flashcards Plugin" or by the tools page. The format of both files is described in
//! matcha-anki-server, addon/flashcards_plugin_sync/deck_file.py.
//!
//! A file is taken in when the list opens and the file is new. The deck's key is "f<Anki deck id>".
//! For a deck from Anki, the review log is /flashcards/<deck>.reviews, beside the deck, where the
//! add-on finds it. A deck from the tools page has no Anki to go back to and keeps no log.
use crate::store::{self, CardRecord, CardState, DeckInfo, LogEntry};
use crate::dsn;
use alloc::{format, string::String, vec, vec::Vec};
use serde_json::{json, Value};

pub const DIR: &str = "/flashcards";
const LOG_HEAD: usize = 24;

fn u32_at(b: &[u8], i: usize) -> usize { u32::from_le_bytes(b[i..i + 4].try_into().unwrap()) as usize }
fn u64_at(b: &[u8], i: usize) -> u64 { u64::from_le_bytes(b[i..i + 8].try_into().unwrap()) }

/// The sections of a deck file, read one at a time.
struct Sections {
    path: String,
    at: usize,
}
impl Sections {
    fn open(path: &str) -> Option<Sections> {
        let mut magic = [0u8; 4];
        (dsn::fs_read_at(path, 0, &mut magic) == 4 && &magic == b"FCD1").then(|| Sections { path: String::from(path), at: 4 })
    }
    /// The next section's kind and data; None when the file ends early.
    fn next(&mut self) -> Option<(u8, Vec<u8>)> {
        let mut head = [0u8; 5];
        if dsn::fs_read_at(&self.path, self.at, &mut head) != 5 {
            return None;
        }
        let len = u32_at(&head, 1);
        if len > 8 << 20 {
            return None;
        }
        let mut data = store::uninit(len);
        // The firmware reads at most what the file has: a short read is a cut file.
        if len > 0 && dsn::fs_read_at(&self.path, self.at + 5, &mut data) != len as i32 {
            return None;
        }
        self.at += 5 + len;
        Some((head[0], data))
    }
}

/// What is known of a deck taken in: its file's name and stamp, and where it came from.
struct Source {
    stem: String,
    created: u64,
    page: bool,
}
fn source(key: &str) -> Option<Source> {
    if !key.starts_with('f') {
        return None;
    }
    let v = store::read_json(&format!("{}.src", key))?;
    Some(Source { stem: String::from(v["file"].as_str()?), created: v["created"].as_u64()?, page: v["page"].as_bool()? })
}
/// Whether the deck comes from a file.
pub fn is_file_deck(key: &str) -> bool { key.starts_with('f') }

// ---------------------------------------------------------------- the review file

fn parse_log(b: &[u8]) -> Option<Vec<LogEntry>> {
    if b.len() < LOG_HEAD || &b[..4] != b"FCR1" {
        return None;
    }
    let n = u32_at(b, 12);
    Some(store::log_entries(b.get(LOG_HEAD..LOG_HEAD + n.checked_mul(24)?)?))
}
fn reviews_path(stem: &str) -> String { format!("{}/{}.reviews", DIR, stem) }

pub fn read_log(key: &str) -> Vec<LogEntry> {
    source(key).filter(|s| !s.page).and_then(|s| store::read(&reviews_path(&s.stem))).and_then(|b| parse_log(&b)).unwrap_or_default()
}
pub fn write_log(key: &str, log: &[LogEntry]) -> bool {
    write_reviews(key, log, &store::load_states(key).0)
}
/// Writes the reviews with the progress they led to and the leeches: all the add-on needs.
pub fn write_reviews(key: &str, log: &[LogEntry], all: &[CardState]) -> bool {
    let Some(src) = source(key) else { return false };
    if src.page {
        return true;
    }
    let path = reviews_path(&src.stem);
    if log.is_empty() {
        dsn::fs_delete(&path);
        return true;
    }
    let mut ids: Vec<u64> = log.iter().map(|e| e.id).collect();
    ids.sort_unstable();
    let states: Vec<CardState> = all.iter().copied().filter(|s| ids.binary_search(&s.id).is_ok()).collect();
    let leeches = store::read_leech_records(key);
    let mut b = Vec::with_capacity(LOG_HEAD + (log.len() + states.len()) * 24 + leeches.len() * 16);
    b.extend_from_slice(b"FCR1");
    b.extend_from_slice(&key[1..].parse::<u64>().unwrap_or(0).to_le_bytes());
    for n in [log.len(), states.len(), leeches.len()] {
        b.extend_from_slice(&(n as u32).to_le_bytes());
    }
    b.extend_from_slice(&store::log_bytes(log));
    b.extend_from_slice(&store::state_bytes(&states));
    for (card, note) in leeches {
        b.extend_from_slice(&card.to_le_bytes());
        b.extend_from_slice(&note.to_le_bytes());
    }
    store::write(&path, &b)
}

// ---------------------------------------------------------------- taking a file in

/// Brings in the deck files that are new, and leaves out decks whose file is gone (their progress
/// stays for when it is back). `show` gets the deck's name and the cards done and in all.
pub fn import(show: &mut dyn FnMut(&str, usize, usize)) {
    let mut keys = store::deck_keys();
    let before = keys.clone();
    let mut list = vec![0u8; 16 * 1024];
    let n = dsn::fs_list(DIR, &mut list);
    if n < 0 && !keys.iter().any(|k| is_file_deck(k)) {
        return;
    }
    let names = core::str::from_utf8(&list[..n.max(0) as usize]).unwrap_or("");
    // The newest file of each deck.
    let mut found: Vec<(String, u64, String, Value)> = Vec::new();
    // A Mac leaves "._<name>" beside every file.
    for stem in names.lines().filter(|l| !l.starts_with('.')).filter_map(|l| l.strip_suffix(".deck")) {
        let Some((1, head)) = Sections::open(&format!("{}/{}.deck", DIR, stem)).and_then(|mut s| s.next()) else { continue };
        let Ok(head) = serde_json::from_slice::<Value>(&head) else { continue };
        let Some(id) = head["id"].as_str().and_then(|i| i.parse::<u64>().ok()) else { continue };
        let created = head["created"].as_u64().unwrap_or(0);
        let key = format!("f{}", id);
        match found.iter_mut().find(|f| f.0 == key) {
            Some(f) if f.1 >= created => {}
            Some(f) => *f = (key, created, String::from(stem), head),
            None => found.push((key, created, String::from(stem), head)),
        }
    }
    keys.retain(|k| !is_file_deck(k) || found.iter().any(|f| f.0 == *k));
    for (key, created, stem, head) in found {
        let known = source(&key);
        let same = known.as_ref().is_some_and(|s| s.created == created && s.stem == stem);
        if (same || take_in(&key, created, &stem, &head, known, show)) && !keys.contains(&key) {
            keys.push(key);
        }
    }
    if keys != before {
        store::write_json("decks.json", &json!(keys));
    }
}

fn take_in(key: &str, created: u64, stem: &str, head: &Value, known: Option<Source>, show: &mut dyn FnMut(&str, usize, usize)) -> bool {
    let name = head["name"].as_str().unwrap_or(stem);
    let page = head["source"].as_str() != Some("anki");
    let taken = head["taken"].as_i64().unwrap_or(0);
    let total = head["cards"].as_u64().unwrap_or(0) as usize;
    show(name, 0, total);
    let path = format!("{}/{}.deck", DIR, stem);
    // First whether the file is whole: the old cards go before the new ones are written.
    if !whole(&path) {
        return false;
    }
    let Some(mut file) = Sections::open(&path) else { return false };
    // Marked as not taken in until all is written: a cut-off import starts again.
    let log = read_log(key);
    let mut sides = store::Sides::open(key);
    let _ = store::delete_file(&format!("{}.ids", key));
    if !sides.replace_all(Vec::new()) {
        return false;
    }
    sides.defer_index();
    let mut ids: Vec<CardRecord> = Vec::new();
    let mut states: Vec<CardState> = Vec::new();
    let mut done = 0;
    let mut ok = true;
    loop {
        let Some((kind, data)) = file.next() else { return false };
        match kind {
            0 => break,
            2 => {
                let cards = crate::sync::chunk_ids(&data);
                done += cards.len();
                ok &= sides.add_chunk(&cards, &data);
                show(name, done, total);
            }
            3 => ids = data.chunks_exact(17).map(|c| CardRecord { id: u64_at(c, 0), note: u64_at(c, 8), flags: c[16] }).collect(),
            4 => states = store::state_records(&data),
            5 => {
                let styles: Value = serde_json::from_slice(&data).unwrap_or(Value::Null);
                for (file, css) in styles.as_object().into_iter().flatten() {
                    ok &= store::write_file(&format!("{}.css", file), css.as_str().unwrap_or("").as_bytes());
                }
            }
            6 => {
                let len = data.get(..2).map_or(0, |b| u16::from_le_bytes([b[0], b[1]]) as usize);
                if let (Some(Ok(name)), Some(bits)) = (data.get(2..2 + len).map(core::str::from_utf8), data.get(2 + len..)) {
                    let file = crate::sync::image_file(name);
                    // Kept when it is there already with the same size: several decks share pictures.
                    ok &= store::read_file(&file).is_some_and(|old| old == bits) || store::write_file(&file, bits);
                }
            }
            7 => {
                let rows: Value = serde_json::from_slice(&data).unwrap_or(Value::Null);
                let mined: Vec<(u64, String, String)> = rows.as_array().into_iter().flatten()
                    .filter_map(|r| Some((r["id"].as_str()?.parse().ok()?, store::encode_mined(&r["fields"]), String::new()))).collect();
                done += mined.len();
                ok &= sides.add(mined);
            }
            _ => {} // a newer add-on's extra
        }
        if !ok {
            return false;
        }
    }
    if !sides.flush_index() {
        return false;
    }
    // Reviews this file does not count yet stay in the log, and their cards keep their progress.
    let unsent: Vec<LogEntry> = log.iter().copied().filter(|e| e.time_ms > taken).collect();
    let mut waiting: Vec<u64> = unsent.iter().map(|e| e.id).collect();
    waiting.sort_unstable();
    let (local, day, new_today) = store::load_states(key);
    let states = merge(states, &local, &waiting, page || known.as_ref().is_some_and(|s| s.page), page, &ids);
    let mut info = DeckInfo::new(key, name, false, "");
    if head["settings"].is_object() {
        info.apply_preset(&head["settings"]);
        info.preset = true;
    }
    info.lang = crate::sync::deck_language(name, &sides.sample(80));
    info.last_sync = store::today();
    info.last_sync_at = store::now();
    drop(sides);
    if !store::write_states(key, &states, day, new_today) || !info.write() || !store::write_ids(key, &ids) {
        return false;
    }
    if unsent.is_empty() && !log.is_empty() {
        store::delete_file(&format!("{}.leeches", key)); // tagged in Anki with those reviews
    }
    if !store::write_json(&format!("{}.src", key), &json!({"file": stem, "created": created, "page": page}))
        || !write_reviews(key, &unsent, &states) {
        return false;
    }
    // Last: until the new file holds the reviews, the add-on finds them in the old one.
    if let Some(old) = known.filter(|s| !page && !s.page && s.stem != stem) {
        dsn::fs_delete(&reviews_path(&old.stem));
    }
    true
}

/// Whether the file goes on to its end mark, from the section heads alone.
fn whole(path: &str) -> bool {
    let mut at = 4;
    let mut head = [0u8; 5];
    while dsn::fs_read_at(path, at, &mut head) == 5 {
        if head[0] == 0 {
            return true;
        }
        at += 5 + u32_at(&head, 1);
    }
    false
}

/// The progress after a new file. The file's (Anki's) counts, except for cards in `waiting`. A deck
/// from the tools page (`local_newer`) has its progress only here: whichever is newer counts, and
/// `keep` keeps what the file knows nothing of.
fn merge(file: Vec<CardState>, local: &[CardState], waiting: &[u64], local_newer: bool, keep: bool, ids: &[CardRecord]) -> Vec<CardState> {
    let mut in_deck: Vec<u64> = ids.iter().map(|c| c.id).collect();
    in_deck.sort_unstable();
    let mut out = file;
    out.sort_by_key(|s| s.id);
    for l in local {
        if in_deck.binary_search(&l.id).is_err() {
            continue;
        }
        let here = waiting.binary_search(&l.id).is_ok();
        match out.binary_search_by_key(&l.id, |s| s.id) {
            Ok(i) => {
                if here || local_newer && (l.last_review > out[i].last_review || keep && l.last_review == out[i].last_review) {
                    out[i] = *l;
                }
            }
            Err(i) => {
                if here || local_newer {
                    out.insert(i, *l);
                }
            }
        }
    }
    out
}
