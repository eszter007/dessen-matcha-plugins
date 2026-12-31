#![no_std]
#![no_main]
//! Reading Goal: finish a book by a date. A day with its pages read gives a weekday stamp, a finished
//! book a real station stamp. Progress comes from the reader's own reading log.
#[rustfmt::skip]
mod art;
mod data;
mod draw;

use art::*;
use data::*;
use dessen::*;
use draw::*;

dessen::stack!(3328);
dessen::main!(run);

static DRAW: ConstStaticCell<Draw> = ConstStaticCell::new(Draw::new());
static DATA: ConstStaticCell<Data> = ConstStaticCell::new(Data::new());

const DAYNAMES: [&str; 7] = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"];
const KANJI: [&str; 7] = ["月", "火", "水", "木", "金", "土", "日"];
const MONTHS: [&str; 12] = [
    "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December",
];
const COVER: [&str; 6] = ["駅", "ス", "タ", "ン", "プ", "帖"];
const ROWS: usize = 4;

#[derive(Clone, Copy, PartialEq)]
enum Screen {
    Card,
    Books(u8),
    Pick(u8),
    Setup,
    Reached,
    Calendar(i32), // months back
    Choose,
    One(u8, bool), // a stamp collected; true: just now
    Cover,
    Route,
    Album(u8, u8),
}
use Screen::*;

#[derive(Clone, Copy, PartialEq)]
enum Act {
    Go(Screen),
    Back,
    Edit(u8),
    Take(u8), // the shelf's book
    Date(i32),
    Day(u8),
    Save,
    Remove,
    Three(u8),
    Stamp,
    Home,
}

#[derive(Clone, Copy)]
struct Target {
    x: i32,
    y: i32,
    w: i32,
    h: i32,
    act: Act,
    mark: Mark,
}
#[derive(Clone, Copy, PartialEq)]
enum Mark {
    Dot(i32, i32),
    Under(i32, i32),
    Row(i32),
    Pill,
    None,
}
const NOWHERE: Target = Target { x: 0, y: 0, w: 0, h: 0, act: Act::Home, mark: Mark::None };

struct App {
    d: &'static mut Draw,
    data: &'static mut Data,
    screen: Screen,
    targets: [Target; 16],
    count: usize,
    focus: usize,
    keys: bool, // show where the keys stand
    edit: Goal,
    editing: Option<usize>,
    sure: bool, // "Remove goal" was pressed once
    steps: i32, // date changes in a row, + later, - earlier
    region: usize,
    pick: usize,
    three: [u8; 3],
    choosing: usize,
}

fn run() -> i32 {
    let (Some(d), Some(data)) = (DRAW.take(), DATA.take()) else { return 1 };
    let mut info = [0u8; 24];
    dsn_device(&mut info);
    let keys = info[18] == 0;
    d.hint = le16(&info[22..]) as i32;
    d.w = le16(&info) as i32;
    d.h = le16(&info[2..]) as i32;
    // The X4 leaves 474 x 748 between its bezel and the row of key names.
    let room = d.h - d.hint;
    if d.w < 460 || room < 720 {
        return message(d, "Reading Goal needs the reader upright. Turn it, then open the plugin again.", false);
    }
    d.ox = (d.w - 480) / 2;
    d.oy = if room < 800 { (room - 800) / 3 } else { (room - 800) / 2 };
    if !d.open() {
        return message(d, "art.bin is missing or from another version. Copy the whole reading-goal folder to the card again.", false);
    }
    if !data.load(d.work()) && message(d, "Your saved goals and stamps can't be read. Press Confirm or tap to start with an empty book, or Back to leave.", true) != 1 {
        return 0;
    }
    if !data.read_clock() {
        return message(d, "The reader's clock is not set. Connect to Wi-Fi once so it gets the time, then open the plugin again.", false);
    }
    let mut a = App {
        d,
        data,
        screen: Card,
        targets: [NOWHERE; 16],
        count: 0,
        focus: 0,
        keys,
        edit: NO_GOAL,
        editing: None,
        sure: false,
        steps: 0,
        region: 0,
        pick: 0,
        three: [255; 3],
        choosing: 0,
    };
    if a.data.update(a.d.buf()) {
        a.save();
    }
    a.home();
    a.draw();
    loop {
        let e = dsn_wait_event();
        let (x, y) = ((e >> 8 & 0xfff) as i32, (e >> 20 & 0xfff) as i32);
        let act = match (e & 0xff) as i32 {
            DSN_EV_BACK => Some(Act::Back),
            DSN_EV_CONFIRM => a.targets[..a.count].get(a.focus).map(|t| t.act),
            DSN_EV_PREV => {
                a.step(-1);
                None
            }
            DSN_EV_NEXT => {
                a.step(1);
                None
            }
            DSN_EV_TAP | DSN_EV_LONG_PRESS => a.hit(x, y),
            DSN_EV_SWIPE_LEFT | DSN_EV_SWIPE_UP => a.page(1),
            DSN_EV_SWIPE_RIGHT | DSN_EV_SWIPE_DOWN => a.page(-1),
            _ => None,
        };
        if let Some(act) = act {
            if a.act(act) {
                return 0;
            }
        }
    }
}

/// A message on its own screen. 1: confirmed, 0: left.
fn message(d: &Draw, s: &str, ask: bool) -> i32 {
    dsn_clear();
    let w = d.w.min(600) - 64;
    dsn_text_box((d.w - w) / 2, d.h / 2 - 130, w, 260, s.as_bytes(), DSN_FONT_BODY, DSN_ALIGN_CENTER, 8, 0);
    dsn_button_hints(if ask { b"Back\nConfirm" } else { b"Back" });
    dsn_refresh();
    loop {
        match (dsn_wait_event() & 0xff) as i32 {
            DSN_EV_BACK => return 0,
            DSN_EV_CONFIRM | DSN_EV_TAP => return ask as i32,
            _ => {}
        }
    }
}

fn long_date(day: u32) -> Line {
    let (_, m, d) = date_of(day);
    let mut l = Line::new();
    l.n(d).s(" ").s(MONTHS[m as usize - 1]);
    l
}
fn count(n: i32, one: &str, many: &str) -> Line {
    let mut l = Line::new();
    l.n(n).s(if n == 1 { one } else { many });
    l
}
fn up(a: u32, b: u32) -> u32 {
    a.div_ceil(b.max(1))
}
/// So much of a book, in pages or, when its length is not known, in percent.
fn amount(g: &Goal, bp: u32) -> Line {
    if g.pages > 0 {
        count(up(g.pages as u32 * bp, 10_000) as i32, " page", " pages")
    } else {
        count(up(bp, 100) as i32, "%", "%")
    }
}

fn left(g: &Goal, today: u32) -> Line {
    let n = g.finish as i32 - today as i32;
    if n > 0 {
        return count(n, " day left", " days left");
    }
    let mut l = Line::new();
    l.s(if n < 0 { "Date passed" } else { "Last day" });
    l
}

impl App {
    // --- what happens

    fn save(&mut self) {
        self.save_with(None);
    }
    fn save_with(&mut self, title: Option<&[u8]>) {
        if !self.data.save(title, self.d.work()) {
            message(self.d, "The card could not be written. Your last change is not saved.", false);
        }
    }
    /// The first screen: news first.
    fn home(&mut self) {
        let today = self.data.today;
        self.screen = if let Some(g) = self.data.finished() {
            self.choose(g);
            Choose
        } else if self.data.earned(today) && self.data.st.celebrated != today {
            self.data.st.celebrated = today;
            self.save();
            Reached
        } else {
            Card
        };
    }
    fn choose(&mut self, g: usize) {
        self.choosing = g;
        self.three = self.data.three(g);
        self.pick = 0;
    }
    fn hit(&self, x: i32, y: i32) -> Option<Act> {
        let (x, y) = (x - self.d.ox, y - self.d.oy);
        let inside = |t: &&Target| x >= t.x && x < t.x + t.w && y >= t.y && y < t.y + t.h;
        self.targets[..self.count].iter().find(inside).map(|t| t.act)
    }
    fn step(&mut self, by: i32) {
        if self.count == 0 {
            return;
        }
        let old = self.focus;
        if self.keys {
            self.focus = (self.focus as i32 + by).rem_euclid(self.count as i32) as usize;
        }
        let was = self.keys;
        self.keys = true;
        if matches!(self.targets[self.focus].mark, Mark::Pill) || matches!(self.targets[old].mark, Mark::Pill) {
            self.draw_keeping();
            return;
        }
        if was {
            self.mark(old, WHITE);
        }
        self.mark(self.focus, BLACK);
        dsn_refresh();
    }
    fn mark(&mut self, i: usize, color: i32) {
        match self.targets[i].mark {
            Mark::Dot(x, y) => self.d.pic_at(&BULLET, 0, x - 8 + self.d.ox, y - 8 + self.d.oy, color),
            Mark::Under(x, y) => self.d.pic_at(&UNDER, 0, x - 40 + self.d.ox, y - 7 + self.d.oy, color),
            Mark::Row(y) => self.d.pic_at(&ROW, 0, 8 + self.d.ox, y + self.d.oy, color),
            _ => {}
        }
    }
    fn page(&mut self, by: i32) -> Option<Act> {
        let to = match self.screen {
            Books(p) => Books(turn(p, by, self.pages_of_books())?),
            Pick(p) => Pick(if by > 0 && self.count < ROWS + 1 { return None } else { turn(p, by, 250)? }),
            Album(r, p) => Album(r, turn(p, by, album_pages(r))?),
            Calendar(m) => Calendar((m - by >= 0 && m - by <= self.months()).then_some(m - by)?),
            _ => return None,
        };
        Some(Act::Go(to))
    }
    fn pages_of_books(&self) -> u8 {
        up(self.data.st.goal_count, ROWS as u32).max(1) as u8
    }
    /// How many months back the first stamp can be.
    fn months(&self) -> i32 {
        let ((y, m, _), (a, b, _)) = (date_of(self.data.today), date_of(self.data.first_day()));
        (y * 12 + m) - (a * 12 + b)
    }

    /// True: leave the app.
    fn act(&mut self, act: Act) -> bool {
        let before = self.screen;
        let sure = core::mem::take(&mut self.sure);
        if !matches!(act, Act::Date(_)) {
            self.steps = 0;
        }
        match act {
            Act::Go(s) => {
                if let Album(r, _) = s {
                    self.region = r as usize;
                }
                self.screen = s;
            }
            Act::Back => {
                self.screen = match self.screen {
                    Card => return true,
                    Books(_) | Calendar(_) | Choose | Cover | Reached => Card,
                    Pick(_) if self.data.st.goal_count == 0 => Card,
                    Pick(_) => Books(0),
                    Setup if self.editing.is_none() => Pick(0),
                    Setup => Books(0),
                    Route => Cover,
                    Album(..) => Route,
                    One(_, true) => {
                        self.home();
                        self.screen
                    }
                    One(r, false) => self.album_of(r),
                }
            }
            Act::Home => self.home(),
            Act::Edit(g) => {
                let g = g as usize;
                if self.data.cur[g] as u32 >= FINISHED && self.data.finished().is_some() {
                    self.choose(g);
                    self.screen = Choose;
                } else {
                    self.edit = self.data.st.goals[g];
                    self.editing = Some(g);
                    self.screen = Setup;
                }
            }
            Act::Take(i) => {
                if !self.take(i as u32) {
                    return false;
                }
            }
            Act::Date(by) => {
                self.steps = if self.steps * by > 0 { self.steps + by } else { by };
                let by = if self.steps.abs() > 5 { by * 7 } else { by };
                let (now, to) = (self.data.today, self.edit.finish as i32 + by);
                self.edit.finish = (to.max(0) as u32).clamp(now, now + 730);
            }
            Act::Day(k) => {
                let m = self.edit.mask ^ 1 << k;
                if m != 0 {
                    self.edit.mask = m;
                }
            }
            Act::Save => {
                match self.editing {
                    Some(g) => {
                        self.data.st.goals[g] = self.edit;
                    }
                    None => self.data.add_goal(self.edit),
                }
                self.data.mark_today();
                self.save();
                self.home();
            }
            Act::Remove => {
                if let (true, Some(g)) = (sure, self.editing) {
                    self.data.remove_goal(g);
                    self.save();
                    self.screen = if self.data.st.goal_count > 0 { Books(0) } else { Card };
                } else {
                    self.sure = true;
                }
            }
            Act::Three(k) => self.pick = k as usize,
            Act::Stamp => {
                let goal = self.data.st.goals[self.choosing];
                let r = self.data.collect(self.choosing, self.three[self.pick]);
                self.data.remove_goal(self.choosing);
                self.save_with(Some(cut(goal.title().as_bytes(), TITLE)));
                self.screen = One(r as u8, true);
            }
        }
        if self.screen == before {
            self.draw_keeping();
        } else {
            self.focus = 0;
            self.draw();
        }
        false
    }

    /// Row `i` of the shelf becomes the goal to set up. False: it can't.
    fn take(&mut self, i: u32) -> bool {
        let n = dsn_recent_shelf(i, 1, &mut self.d.buf()[..DSN_SHELF_RECORD_MAX as usize]).max(0) as usize;
        let Some((path, title)) = shelf_row(&self.d.mem[..n], 0) else { return false };
        let mut g = NO_GOAL;
        g.set_book(path, title);
        if let Some(old) = self.data.st.goals[..self.data.st.goal_count as usize].iter().position(|o| o.path() == g.path()) {
            self.edit = self.data.st.goals[old];
            self.editing = Some(old);
            self.screen = Setup;
            return true;
        }
        let at = dsn_book_progress(g.path()).max(0) as u32 * 100;
        if at >= FINISHED {
            return false;
        }
        g.base = at as u16;
        g.mask = 127;
        g.pages = pages_of(g.path(), self.d.buf());
        let left = up(g.pages as u32 * (10_000 - at), 10_000);
        g.finish = self.data.today + if left > 0 { up(left, 12).clamp(7, 90) } else { 30 } - 1;
        self.edit = g;
        self.editing = None;
        self.screen = Setup;
        true
    }

    fn album_of(&mut self, rec: u8) -> Screen {
        let s = self.data.st.recs[rec as usize].stamp;
        let r = region_of(s);
        let mut n = 0;
        for rec in &self.data.st.recs[..rec as usize] {
            n += (region_of(rec.stamp) == r) as u8;
        }
        Album(r as u8, n / 4)
    }

    // --- the screens

    fn target(&mut self, r: (i32, i32, i32, i32), act: Act, mark: Mark) {
        if self.count < self.targets.len() {
            self.targets[self.count] = Target { x: r.0, y: r.1, w: r.2, h: r.3, act, mark };
            self.count += 1;
        }
    }
    fn icon(&mut self, p: &Pic, x: i32, y: i32, act: Act, label: &str) {
        self.d.pic(p, 0, x, y);
        describe(x - 10 + self.d.ox, y - 10 + self.d.oy, 52, 52, label);
        self.target((x - 14, y - 14, 60, 60), act, Mark::Under(x + 16, y + 42));
    }
    fn button(&mut self, y: i32, label: &str, act: Act) {
        self.d.button(y, label);
        self.target((92, y, 296, 76), act, Mark::Dot(76, y + 38));
    }
    fn header(&mut self, title: &str, right: &str) {
        self.d.pic(&BACK, 0, 32, 35);
        describe(22 + self.d.ox, 25 + self.d.oy, 52, 52, "Back");
        dsn_back_button(12 + self.d.ox, 15 + self.d.oy, 72, 72);
        self.d.text_in(88, 62, title, T32, Left, 250, BLACK);
        self.d.text(448, 61, right, T20, Right);
    }

    fn draw(&mut self) {
        self.focus = 0;
        self.draw_keeping();
    }
    fn draw_keeping(&mut self) {
        dsn_clear();
        dsn_back_button(0, 0, 0, 0);
        self.count = 0;
        match self.screen {
            Card => self.card(),
            Books(p) => self.books(p),
            Pick(p) => self.shelf(p),
            Setup => self.goal(),
            Reached => self.reached(),
            Calendar(m) => self.calendar(m),
            Choose => self.choice(),
            One(r, _) => self.one(r),
            Cover => self.cover(),
            Route => self.line(),
            Album(r, p) => self.album(r, p),
        }
        self.focus = self.focus.min(self.count.saturating_sub(1));
        if self.keys && self.count > 0 {
            self.mark(self.focus, BLACK);
        }
        dsn_button_hints(b"Back\nSelect\nUp\nDown");
        dsn_refresh();
    }

    /// The goals to read for today, and how far today is, of 256.
    fn today(&self) -> (usize, usize, i32) {
        let (mut due, mut open, mut part) = (0, 0, 0);
        for g in 0..self.data.st.goal_count as usize {
            if self.data.due_today(g) {
                due += 1;
                if !self.data.met_today(g) {
                    open += 1;
                    let goal = &self.data.st.goals[g];
                    let base = goal.base as i32;
                    let all = goal.target(self.data.today) as i32 - base;
                    part += ((self.data.cur[g] as i32 - base) * 256 / all.max(1)).clamp(0, 256);
                } else {
                    part += 256;
                }
            }
        }
        (due, open, part / due.max(1) as i32)
    }

    fn card(&mut self) {
        let today = self.data.today;
        let k = weekday(today) as usize;
        let goals = self.data.st.goal_count as usize;
        let (due, open, part) = self.today();
        let done = self.data.finished();
        let mut pages = 0;
        let mut known = true;
        let mut shown = done.unwrap_or(0);
        let mut found = done.is_some();
        for g in 0..goals {
            if self.data.due_today(g) && !self.data.met_today(g) {
                let goal = &self.data.st.goals[g];
                let left = goal.target(today).saturating_sub(self.data.cur[g] as u32);
                pages += up(goal.pages as u32 * left, 10_000);
                known &= goal.pages > 0;
                if !core::mem::replace(&mut found, true) {
                    shown = g;
                }
            }
        }
        let next = (1..8).find(|n| (0..goals).any(|g| self.data.st.goals[g].reads_on(today + n))).unwrap_or(1);
        let (mut big, mut small) = (Line::new(), Line::new());
        if done.is_some() {
            big.s("Book finished!");
            small.s("Choose a station stamp for it");
        } else if goals == 0 {
            big.s("No goal yet");
            small.s("Choose a book to read");
        } else if self.data.earned(today) {
            big.s("Done for today");
            small.s("You have the ").s(DAYNAMES[k]).s(" stamp");
        } else if due == 0 {
            big.s("A day off");
            small.s("Next is the ").s(DAYNAMES[(k + next as usize) % 7]).s(" stamp");
        } else {
            if known {
                big.s("About ").s(count(pages as i32, " page", " pages").get());
            } else if open == 1 {
                let goal = &self.data.st.goals[shown];
                let left = goal.target(today).saturating_sub(self.data.cur[shown] as u32);
                big.s("About ").s(amount(goal, left).get());
            } else {
                big.n(open as i32).s(" books to read");
            }
            small.s("to the ").s(DAYNAMES[k]).s(" stamp");
        }
        self.d.text(240, 74, big.get(), T44, Center);
        self.d.text(240, 108, small.get(), T20, Center);

        self.d.pic(&CARD, 0, 26, 130);
        let monday = today - k as u32;
        let (mut got, mut all) = (0, 0);
        for n in 0..8usize {
            let (x, y) = (45 + n as i32 % 3 * 416 / 3, 154 + n as i32 / 3 * 148);
            let day = monday + n as u32;
            if n == 7 {
                all = if all > 0 { all.max(3) } else { 7 }; // a week of one or two days is no full week
                let p = if got == all { &DAY_M } else { &PALE_M };
                self.d.pic(p, 7, 192, 450);
                continue;
            }
            let earned = self.data.earned(day);
            let due_later = day >= today && (0..goals).any(|g| self.data.st.goals[g].reads_on(day));
            got += earned as i32;
            all += (earned || self.data.missed(day) || due_later) as i32;
            if earned {
                self.d.pic(&DAY_M, n, x, y);
            } else if day == today && due > 0 && part > 0 {
                let ink = 112 * part.min(230) / 256;
                self.d.pic_in(&PALE_M, n, x, y, (x, y, 112, 112 - ink));
                self.d.pic_in(&DAY_M, n, x, y, (x, y + 112 - ink, 112, ink));
            } else {
                self.d.pic(&PALE_M, n, x, y);
            }
        }
        self.d.text(368, 502, "Full week", T20, Center);
        self.d.text(368, 530, Line::new().n(got).s(" of ").n(all).get(), T20, Center);

        if let Some(g) = done {
            self.button(594, "Choose a stamp", Act::Edit(g as u8));
        } else if goals == 0 {
            self.button(594, "New goal", Act::Go(Pick(0)));
        } else {
            let goal = &self.data.st.goals[shown];
            self.d.text_in(32, 630, goal.title(), T24, Left, 280, BLACK);
            self.d.text(448, 629, left(goal, today).get(), T20, Right);
            self.d.bar(32, 656, self.data.cur[shown] as i32);
            // No mark: when no picture below has a line, the book is selected.
            self.target((0, 596, 480, 84), Act::Edit(shown as u8), Mark::None);
        }
        for (p, x, s, label) in [(&CAL, 101, Calendar(0), "Calendar"), (&STP, 240, Cover, "Stamp book"), (&BOOK, 379, Books(0), "Books")] {
            self.d.pic(p, 0, x - 16, 700);
            self.d.text(x, 748, label, T16, Center);
            self.target((x - 69, 684, 138, 80), Act::Go(s), Mark::Under(x, 692));
        }
    }

    fn pager(&mut self, page: u8, more: bool, to: fn(u8) -> Screen) {
        if page > 0 {
            self.icon(&LEFT, 372, 35, Act::Go(to(page - 1)), "Earlier");
        }
        if more {
            self.icon(&RIGHT, 420, 35, Act::Go(to(page + 1)), "More");
        }
    }

    fn books(&mut self, page: u8) {
        self.header("Your books", "");
        let n = self.data.st.goal_count as usize;
        for g in page as usize * ROWS..n.min((page as usize + 1) * ROWS) {
            let goal = &self.data.st.goals[g];
            let y = 112 + (g % ROWS) as i32 * 138;
            let cur = self.data.cur[g] as u32;
            let mut what = Line::new();
            if cur >= FINISHED {
                what.s("Finished: choose a stamp");
            } else if !self.data.due_today(g) {
                what.s("A day off");
            } else if self.data.met_today(g) {
                what.s("Done for today");
            } else {
                what = amount(goal, goal.target(self.data.today).saturating_sub(cur));
                what.s(" today");
            }
            self.d.text(32, y + 30, goal.title(), T24, Left);
            self.d.text(32, y + 64, what.get(), T20, Left);
            if cur < FINISHED {
                self.d.text(448, y + 64, left(goal, self.data.today).get(), T20, Right);
            }
            self.d.bar(32, y + 90, cur as i32);
            self.target((0, y, 480, 120), Act::Edit(g as u8), Mark::Row(y - 13));
        }
        if n == 0 {
            self.d.text(240, 330, "No goal yet", T32, Center);
            self.d.text(240, 370, "Choose a book and a date.", T20, Center);
        }
        if n < GOALS {
            self.button(680, "New goal", Act::Go(Pick(0)));
        }
        self.pager(page, (page as usize + 1) * ROWS < n, Books);
    }

    fn shelf(&mut self, page: u8) {
        self.header("Choose a book", "");
        let mut n = 0;
        for row in 0..ROWS as i32 {
            let i = page as u32 * ROWS as u32 + row as u32;
            let got = dsn_recent_shelf(i, 1, self.d.buf()).max(0) as usize;
            if got == 0 {
                break;
            }
            n += 1;
            let y = 112 + row * 138;
            let b = &mut self.edit; // free while no goal is set up
            let Some((path, title)) = shelf_row(&self.d.mem[..got], 0) else { continue };
            b.set_book(path, title);
            let at = dsn_book_progress(b.path());
            let has = self.data.st.goals[..self.data.st.goal_count as usize].iter().any(|g| g.path() == b.path());
            let mut what = Line::new();
            match at {
                _ if has => what.s("Has a goal"),
                100.. => what.s("Finished"),
                1.. => what.n(at).s("% read"),
                _ => what.s("Not started"),
            };
            self.d.text(32, y + 30, self.edit.title(), T24, Left);
            self.d.text(32, y + 64, what.get(), T20, Left);
            self.d.bar(32, y + 90, at.clamp(0, 100) * 100);
            if has || at < 100 {
                self.target((0, y, 480, 120), Act::Take(i as u8), Mark::Row(y - 13));
            }
        }
        if n == 0 {
            self.d.text(240, 330, "No books here", T32, Center);
            self.d.text(240, 370, "Open a book once, then come back.", T20, Center);
        }
        let more = n == ROWS as i32 && page < 60 && dsn_recent_shelf((page as u32 + 1) * ROWS as u32, 1, self.d.buf()) > 0;
        self.pager(page, more, Pick);
    }

    fn goal(&mut self) {
        let old = self.editing.is_some();
        self.header(if old { "Your goal" } else { "New goal" }, "");
        let g = &self.edit;
        self.d.pic(&TICKET, 0, 26, 106);
        self.d.fit(240, 216, g.title(), 330, if !japanese(g.title()) { &[T44, T32, T24, T20] } else { &[B60, B40, B28] });
        let days = g.days_from(self.data.today);
        let at = self.editing.map_or(g.base, |i| self.data.cur[i]) as u32;
        let per = amount(g, up(10_000 - at.min(10_000), days));
        self.d.text(240, 264, Line::new().s("About ").s(per.get()).s(" a day").get(), T20, Center);
        self.d.text(240, 394, "Finish by", T20, Center);
        self.d.text_in(240, 430, long_date(self.edit.finish).get(), T32, Center, 280, BLACK);
        self.button(680, if old { "Save" } else { "Start" }, Act::Save);
        for (p, x, by, label) in [(&MINUS, 29, -1, "Earlier"), (&PLUS, 387, 1, "Later")] {
            self.d.pic(p, 0, x, 373);
            describe(x + self.d.ox, 373 + self.d.oy, 64, 64, label);
            self.target((x - 20, 353, 104, 104), Act::Date(by), Mark::Under(x + 32, 450));
        }
        self.d.text(240, 520, "Reading days", T20, Center);
        for (k, s) in KANJI.iter().enumerate() {
            let x = 57 + k as i32 * 61;
            let on = self.edit.mask >> k & 1 != 0;
            self.d.pic(if on { &DAY_ON } else { &DAY_OFF }, 0, x - 28, 546);
            self.d.text_in(x, 584, s, B28, Center, 60, if on { WHITE } else { BLACK });
            self.target((x - 30, 540, 61, 68), Act::Day(k as u8), Mark::Under(x, 614));
        }
        if old {
            let s = if self.sure { "Press again to remove" } else { "Remove goal" };
            self.d.text(240, 654, s, T20, Center);
            self.target((90, 628, 300, 44), Act::Remove, Mark::Dot(76, 647));
        }
    }

    fn reached(&mut self) {
        let today = self.data.today;
        let k = weekday(today) as usize;
        self.d.pic(&DAY_L, k, 78, 76);
        self.d.text(240, 480, "Goal reached!", T44, Center);
        self.d.text(240, 516, Line::new().s(DAYNAMES[k]).s(", ").s(long_date(today).get()).get(), T20, Center);
        for n in 0..7 {
            let p = if self.data.earned(today - k as u32 + n) { &DAY_S } else { &PALE_S };
            self.d.pic(p, n as usize, 32 + n as i32 * 364 / 6, 572);
        }
        self.button(680, "Done", Act::Home);
    }

    fn calendar(&mut self, back: i32) {
        let (y, m, _) = date_of(self.data.today);
        let months = y * 12 + m - 1 - back;
        let (y, m) = (months / 12, months % 12 + 1);
        let first = day_of(y, m, 1);
        let next = if m == 12 { day_of(y + 1, 1, 1) } else { day_of(y, m + 1, 1) };
        let stamps = (first..next).filter(|&d| self.data.earned(d)).count() as i32;
        self.header(Line::new().s(MONTHS[m as usize - 1]).s(" ").n(y).get(), "");
        self.d.text(88, 92, count(stamps, " stamp", " stamps").get(), T20, Left);
        let col = |k: i32| 59 + k * 603 / 10;
        for (k, s) in KANJI.iter().enumerate() {
            self.d.text(col(k as i32), 147, s, B28, Center);
        }
        self.d.pic(&RULE, 0, 32, 159);
        let lead = weekday(first) as i32;
        let rows = (lead + (next - first) as i32 + 6) / 7;
        let pitch = if rows > 5 { 88 } else { 100 };
        for day in first..next {
            let d = (day - first) as i32 + 1;
            let n = lead + d - 1;
            let (x, y) = (col(n % 7), 184 + n / 7 * pitch);
            let earned = self.data.earned(day);
            if earned {
                self.d.pic(&DAY_S, (n % 7) as usize, x - 26, y);
            } else if self.data.missed(day) {
                self.d.pic(&DASH, 0, x - 13, y + 22);
            }
            let (face, dy) = if earned || self.data.missed(day) { (T16, 72) } else { (T20, 35) };
            self.d.text(x, y + dy, Line::new().n(d).get(), face, Center);
        }
        if rows <= 5 {
            let top = 716 + self.d.oy;
            let h = self.d.h - self.d.hint - top;
            dsn_fill(0, top, self.d.w, 4, BLACK);
            dsn_set_clip(0, top + 4, self.d.w, h - 4);
            self.cloth(top - 300);
            dsn_set_clip(0, 0, -1, -1);
        }
        if back < self.months() {
            self.icon(&LEFT, 372, 35, Act::Go(Calendar(back + 1)), "Month before");
        }
        if back > 0 {
            self.icon(&RIGHT, 420, 35, Act::Go(Calendar(back - 1)), "Month after");
        }
    }

    fn cloth(&mut self, y: i32) {
        let mut x = (self.d.w - CLOTH.w) / 2;
        while x > 0 {
            x -= CLOTH.w;
        }
        while x < self.d.w {
            self.d.pic_at(&CLOTH, 0, x, y, BLACK);
            x += CLOTH.w;
        }
    }

    /// Reads a stamp's region and names into `out`.
    fn station<'a>(&self, stamp: u8, out: &'a mut [u8; 64]) -> (usize, &'a str, &'a str) {
        self.d.read_art(NAMES + stamp as u32 * 64, out);
        let part = |b: &'a [u8]| {
            let n = b.iter().position(|&c| c == 0).unwrap_or(b.len());
            text(&b[..n])
        };
        let r = (out[0] as usize).min(8);
        (r, part(&out[1..32]), part(&out[32..]))
    }

    fn choice(&mut self) {
        self.d.text(240, 74, "Book finished!", T44, Center);
        let title = self.data.st.goals[self.choosing].title();
        self.d.text(240, 108, Line::new().s("Choose a stamp for ").s(title).get(), T20, Center);
        let s = self.three[self.pick];
        self.d.pic(&STAMP_280, s as usize, 100, 142);
        let mut b = [0u8; 64];
        let (r, en, ja) = self.station(s, &mut b);
        self.d.text(240, 470, en, T32, Center);
        self.d.text(240, 499, Line::new().s(ja).s(", ").s(REGIONS[r].0).get(), T20, Center);
        self.button(680, "Stamp it", Act::Stamp);
        for k in 0..3 {
            if self.three[k] == 255 {
                continue;
            }
            let x = 54 + k as i32 * 136;
            self.d.pic(&STAMP_100, self.three[k] as usize, x, 530);
            if k == self.pick {
                self.d.pic(&UNDER, 0, x + 10, 637);
            }
            self.target((x - 18, 512, 136, 140), Act::Three(k as u8), Mark::Dot(x + 50, 664));
        }
    }

    fn one(&mut self, rec: u8) {
        let r = self.data.st.recs[rec as usize];
        self.header("", "");
        self.d.pic(&STAMP_368, r.stamp as usize, 56, 130);
        self.d.pic(&TICKET2, 0, 26, 554);
        let mut b = [0u8; 64];
        let (region, en, ja) = self.station(r.stamp, &mut b);
        self.d.fit(172, 630, ja, 236, &[B60, B40, B28]);
        self.d.fit(172, 664, Line::new().s(en).s(", ").s(REGIONS[region].0).get(), 256, &[T20, T16]);
        self.d.text(172, 692, Line::new().n(rec as i32 + 1).s(" of ").n(STAMPS as i32).get(), T16, Center);
        let mut title = [0u8; TITLE];
        self.data.title(rec as usize, &mut title);
        let title = text(&title[..(r.title_len as usize).min(TITLE)]);
        self.d.fit(376, 630, title, 112, if japanese(title) { &[B28, T20] } else { &[T24, T20, T16] });
        self.d.text_in(376, 664, long_date(r.day as u32).get(), T16, Center, 116, BLACK);
        self.d.text(376, 692, Line::new().n(date_of(r.day as u32).0).get(), T16, Center);
    }

    fn cover(&mut self) {
        let (w, h) = (self.d.w, self.d.h - self.d.hint);
        dsn_set_clip(0, 0, w, h); // the key names stay on white
        self.cloth(0);
        dsn_fill(w - 69, 0, 69, h, WHITE);
        self.d.pic_at(&SPINE, 0, w - 69, 0, BLACK);
        dsn_set_clip(0, 0, -1, -1);
        self.d.pic_at(&LABEL_FILL, 0, 14, 18, WHITE);
        self.d.pic_at(&LABEL, 0, 14, 18, BLACK);
        let (ox, oy) = (self.d.ox, self.d.oy);
        for (i, s) in COVER.iter().enumerate() {
            self.d.text(66 - ox, 98 + i as i32 * 67 - oy, s, B60, Center);
        }
        let y = h - 92;
        self.d.pic_at(&CIRCLE_FILL, 0, 16, y, WHITE);
        self.d.pic_at(&CIRCLE, 0, 16, y, BLACK);
        self.d.pic_at(&BACK, 0, 36, y + 20, BLACK);
        describe(16, y, 72, 72, "Back");
        dsn_back_button(6, y - 10, 92, 92);
        self.target((-ox, -oy, w, self.d.h), Act::Go(Route), Mark::None);
    }

    fn line(&mut self) {
        let total = self.data.st.rec_count as usize;
        self.header("Stamp book", Line::new().n(total as i32).s(" of ").n(STAMPS as i32).get());
        self.d.pic(&LINE, 0, 29, 128);
        if self.keys {
            self.region = self.focus;
        } else if let Some(r) = total.checked_sub(1) {
            self.region = region_of(self.data.st.recs[r].stamp);
        }
        for (n, &(en, ja, _, all)) in REGIONS.iter().enumerate() {
            let y = 144 + n as i32 * 72;
            let mut have = 0;
            let mut last = None;
            for r in &self.data.st.recs[..total] {
                if region_of(r.stamp) == n {
                    have += 1;
                    last = Some(r.stamp);
                }
            }
            match last {
                Some(s) => self.d.pic(&STAMP_56, s as usize, 90, y - 28),
                None => self.d.pic(&RING_S, 0, 90, y - 28),
            }
            if n == self.region {
                self.d.pic(&PILL, 0, 68, y - 38);
            }
            self.d.text(164, y + 1, en, T24, Left);
            self.d.text(164, y + 23, ja, T16, Left);
            let mut of = Line::new();
            of.s(" of ").n(all as i32);
            let w = self.d.width(of.get(), T16).unwrap_or(0);
            self.d.text(426, y + 8, of.get(), T16, Right);
            self.d.text(426 - w, y + 8, Line::new().n(have).get(), T24, Right);
            self.target((0, y - 36, 480, 72), Act::Go(Album(n as u8, 0)), Mark::Pill);
        }
    }

    fn album(&mut self, region: u8, page: u8) {
        let (en, _, first, all) = REGIONS[region as usize];
        let total = self.data.st.rec_count as usize;
        let have = self.data.st.recs[..total].iter().filter(|r| region_of(r.stamp) == region as usize).count();
        self.header(en, Line::new().n(have as i32).s(" of ").n(all as i32).get());
        for k in 0..4 {
            let n = page as usize * 4 + k;
            if n >= all as usize {
                break;
            }
            let (x, y) = (130 + k as i32 % 2 * 220, 119 + k as i32 / 2 * 297);
            let mut b = [0u8; 64];
            if n < have {
                let of_region = |r: &(usize, &Rec)| region_of(r.1.stamp) == region as usize;
                let Some((i, rec)) = self.data.st.recs[..total].iter().enumerate().filter(of_region).nth(n) else { break };
                let rec = *rec;
                self.d.pic(&STAMP_186, rec.stamp as usize, x - 93, y);
                let (_, name, _) = self.station(rec.stamp, &mut b);
                self.d.fit(x, y + 227, name, 210, &[T24, T20]);
                self.d.text(x, y + 254, long_date(rec.day as u32).get(), T20, Center);
                self.target((x - 110, y, 220, 270), Act::Go(One(i as u8, false)), Mark::Under(x, y + 274));
            } else {
                let free = (first..first + all).filter(|&s| self.data.has(s).is_none()).nth(n - have);
                let Some(s) = free else { break };
                self.d.pic(&RING, 0, x - 95, y - 2);
                let (_, name, ja) = self.station(s, &mut b);
                self.d.fit(x, y + 108, ja, 164, &[B40, B28, T20]);
                self.d.fit(x, y + 227, name, 210, &[T24, T20]);
            }
        }
        let pages = album_pages(region);
        self.d.text(240, 729, Line::new().n(page as i32 + 1).s(" of ").n(pages as i32).get(), T20, Center);
        if page > 0 {
            self.icon(&LEFT, 152, 706, Act::Go(Album(region, page - 1)), "Page before");
        }
        if page + 1 < pages {
            self.icon(&RIGHT, 296, 706, Act::Go(Album(region, page + 1)), "Next page");
        }
    }
}

fn japanese(s: &str) -> bool {
    s.chars().any(|c| c >= '\u{2e80}')
}
fn turn(page: u8, by: i32, pages: u8) -> Option<u8> {
    let p = page as i32 + by;
    (p >= 0 && p < pages as i32).then_some(p as u8)
}
fn region_of(stamp: u8) -> usize {
    REGIONS.iter().rposition(|r| stamp >= r.2).unwrap_or(0)
}
fn album_pages(region: u8) -> u8 {
    REGIONS[region as usize].3.div_ceil(4)
}
/// Path and title of a row of the shelf; the file's name when the book has no title.
fn shelf_row(list: &[u8], i: usize) -> Option<(&[u8], &[u8])> {
    let row = list.split(|&b| b == b'\n').nth(i)?;
    let mut parts = row.split(|&b| b == b'\t');
    let path = parts.next().filter(|p| !p.is_empty())?;
    let title = parts.next().filter(|t| !t.is_empty());
    Some((path, title.or(path.rsplit(|&b| b == b'/').next())?))
}
