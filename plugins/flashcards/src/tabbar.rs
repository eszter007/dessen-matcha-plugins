//! matcha's bottom tab bar (components/HomeTabBar.cpp): Home, Library, Transfer, Insights,
//! Flashcards and Settings, the screen's own tab filled. Library, Transfer and Settings open the
//! firmware's screens; Insights and Flashcards switch plugin with open_app, which replaces this
//! one rather than stacking it. Dessen has no call for Home itself: that tab closes the plugin.
use crate::{dsn, gfx, store, tabicons as ic};
use alloc::{format, string::String, vec, vec::Vec};
use serde_json::Value;

pub const HEIGHT: i32 = 72; // the Cover Grid theme's coverGridTabBarHeight
const MARGIN: i32 = 10; // its headerSidePadding, after the theme's side trim
const ICON: i32 = 32;

#[derive(Clone, Copy, PartialEq, Eq)]
pub enum Tab {
    Home,
    Library,
    Transfer,
    Insights,
    Flashcards,
    Plugins,
    Settings,
}

pub struct Bar {
    tabs: Vec<(Tab, String)>, // the app.bin for a plugin tab; empty without a bar
    pub current: Tab,
}

const ROOTS: [&str; 3] = ["/.crosspoint/plugins", "/plugins", "/.plugins"];

fn is_app(path: &str) -> bool {
    let mut one = [0u8; 1];
    let n = dsn::fs_read(path, &mut one);
    n == dsn::ERR_TOO_BIG || n == 1
}
/// Whether this board has what the manifest's "requires" asks for.
fn board_runs(dir: &str) -> bool {
    let manifest = store::read(&format!("{}/manifest.json", dir)).and_then(|b| serde_json::from_slice::<Value>(&b).ok());
    let Some(m) = manifest else { return false };
    let needs = |what: &str| m.get("requires").and_then(|r| r.as_array()).is_some_and(|r| r.iter().any(|n| n.as_str() == Some(what)));
    // This plugin runs only with PSRAM, so that one is there.
    !needs("touch") || dsn::device().has_touch
}
fn title_is(dir: &str, name: &str) -> bool {
    store::read(&format!("{}/manifest.json", dir))
        .and_then(|b| serde_json::from_slice::<Value>(&b).ok())
        .is_some_and(|v| v.get("title").and_then(|t| t.as_str()).is_some_and(|t| t.eq_ignore_ascii_case(name)))
}
/// The app called `name`, as the firmware finds it: by its folder, or else by the title in its
/// manifest.json. The path of its app.bin.
fn find_app(name: &str) -> Option<String> {
    let by_folder = ROOTS.iter().map(|r| format!("{}/{}", r, name)).filter(|d| board_runs(d))
        .map(|d| format!("{}/app.bin", d)).find(|p| is_app(p));
    by_folder.or_else(|| {
        ROOTS.iter().find_map(|r| {
            let mut buf = vec![0u8; 4096];
            let n = dsn::dsn_fs_list(r.as_bytes(), &mut buf);
            let names = core::str::from_utf8(buf.get(..n.max(0) as usize)?).ok()?;
            // One name a line, folders with a '/' at the end.
            names.lines().filter_map(|l| l.strip_suffix('/')).map(|d| format!("{}/{}", r, d))
                .filter(|d| title_is(d, name) && board_runs(d)).map(|d| format!("{}/app.bin", d)).find(|p| is_app(p))
        })
    })
}

/// The launcher's folder, when its manifest.json is there too: the firmware asks for both.
fn launcher_dir(app: &str) -> Option<&str> {
    let (dir, _) = app.rsplit_once('/')?;
    store::read(&format!("{}/manifest.json", dir)).map(|_| dir)
}

/// The plugin's own bar, to match the one Home has. None where Home has none.
struct HomeBar {
    insights: Option<String>, // what its Insights tab opens
    plugins: bool,
}

/// Home has matcha's tab bar with the Matcha launcher, or with matcha's built-in Home in the Cover
/// Grid theme.
fn home_bar() -> Option<HomeBar> {
    let v = store::read("/.crosspoint/settings.json").and_then(|b| serde_json::from_slice::<Value>(&b).ok())?;
    let app = find_app("insights");
    // Settings -> Plugins -> Show in Tab Bar; CrossPoint does not save this key.
    let plugins = v.get("pluginsInTabBar").is_some_and(|p| p.as_i64() == Some(1) || p.as_bool() == Some(true));
    // A launcher that is gone from the card leaves the firmware's built-in Home.
    let launcher = v.get("customHomeApp").and_then(|p| p.as_str()).filter(|p| is_app(p)).and_then(launcher_dir);
    if let Some(dir) = launcher {
        // The launcher has an Insights tab only with the app.
        return title_is(dir, "matcha").then_some(HomeBar { insights: app, plugins });
    }
    // CrossPoint has a Cover Grid theme too (4), without the bar; only matcha saves "textProfiles".
    if v.get("uiTheme").and_then(|t| t.as_i64()) != Some(4) || v.get("textProfiles").is_none() {
        return None;
    }
    // The built-in Home always has an Insights tab. Without the app, a matcha that saves this key opens
    // its own Insights for the app's usual path; an older one cannot, and the bar would lack a tab.
    let built_in = v.get("builtInInsights").and_then(|b| b.as_bool()) == Some(true);
    let insights = app.or_else(|| built_in.then(|| String::from("/plugins/insights/app.bin")))?;
    Some(HomeBar { insights: Some(insights), plugins })
}

impl Bar {
    pub fn new(current: Tab) -> Bar {
        let mut tabs = Vec::new();
        let Some(bar) = home_bar() else {
            return Bar { tabs, current };
        };
        tabs.push((Tab::Home, String::new()));
        tabs.push((Tab::Library, String::new()));
        tabs.push((Tab::Transfer, String::new()));
        if let Some(p) = bar.insights {
            tabs.push((Tab::Insights, p));
        }
        if let Some(p) = find_app("flashcards") {
            tabs.push((Tab::Flashcards, p));
        }
        if bar.plugins {
            tabs.push((Tab::Plugins, String::new()));
        }
        tabs.push((Tab::Settings, String::new()));
        Bar { tabs, current }
    }
    pub fn shown(&self) -> bool { !self.tabs.is_empty() }
    pub fn count(&self) -> usize { self.tabs.len() }
    pub fn slot_of_current(&self) -> usize { self.tabs.iter().position(|t| t.0 == self.current).unwrap_or(0) }
    /// Where the band starts, or the bottom of the page without one.
    pub fn top(&self) -> i32 {
        let bottom = crate::ui::safe_bottom();
        if !self.shown() {
            return bottom;
        }
        // Button hints, where the board shows them, go below the bar.
        let dev = dsn::device();
        bottom - HEIGHT + if dev.hint_height == 0 { dev.inset_bottom as i32 } else { 0 }
    }
    /// The bar's left edge and a tab's width. matcha lays the bar out on the whole screen, which
    /// reaches past the app's own area by the insets.
    fn slots(&self) -> (i32, i32) {
        let dev = dsn::device();
        let width = crate::ui::screen().0 + dev.inset_left as i32 + dev.inset_right as i32 - 2 * MARGIN;
        (MARGIN - dev.inset_left as i32, width / self.tabs.len().max(1) as i32)
    }

    /// The band, with a focus ring on `focus` (a button board's cursor), as matcha draws it.
    pub fn draw(&self, focus: Option<usize>) {
        if !self.shown() {
            return;
        }
        let top = self.top();
        let (left, step) = self.slots();
        dsn::fill(0, top, crate::ui::screen().0, HEIGHT, dsn::WHITE);
        for (i, (tab, _)) in self.tabs.iter().enumerate() {
            let x = left + i as i32 * step;
            if focus == Some(i) {
                dsn::stroke(x, top, step, HEIGHT, dsn::BLACK, 4, 8);
            }
            let filled = *tab == self.current;
            let bits: &[u8; 128] = match tab {
                Tab::Home => if filled { &ic::HOME_FILLED_ICON } else { &ic::HOME_ICON },
                Tab::Library => if filled { &ic::LIBRARY_TAB_FILLED_ICON } else { &ic::LIBRARY_TAB_ICON },
                Tab::Transfer => if filled { &ic::TRANSFER_TAB_FILLED_ICON } else { &ic::TRANSFER_TAB_ICON },
                Tab::Insights => if filled { &ic::STATS_FILLED_ICON } else { &ic::STATS_ICON },
                Tab::Flashcards => if filled { &ic::FLASHCARDS_TAB_FILLED_ICON } else { &ic::FLASHCARDS_TAB_ICON },
                Tab::Plugins => &ic::PLUGINS_TAB_ICON, // never this plugin's own tab
                Tab::Settings => if filled { &ic::SETTINGS_TAB_FILLED_ICON } else { &ic::SETTINGS_TAB_ICON },
            };
            gfx::icon(x + (step - ICON) / 2, top + (HEIGHT - ICON) / 2, ICON, bits, dsn::BLACK);
        }
    }

    /// The slot under a tap, if it is in the band.
    pub fn hit(&self, x: i32, y: i32) -> Option<usize> {
        let (left, step) = self.slots();
        if y < self.top() || x < left {
            return None;
        }
        let i = ((x - left) / step.max(1)) as usize;
        (i < self.tabs.len()).then_some(i)
    }

    /// Opens the tab's screen; false when it is this screen's own tab. A successful switch ends
    /// the plugin, so callers save their state first.
    pub fn activate(&self, slot: usize) -> bool {
        let Some((tab, app)) = self.tabs.get(slot) else { return false };
        if *tab == self.current {
            return false;
        }
        match tab {
            Tab::Home => dsn::exit(0),
            Tab::Library => dsn::open_home(dsn::HOME_LIBRARY),
            Tab::Transfer => dsn::open_home(dsn::HOME_TRANSFER),
            Tab::Plugins => dsn::open_home(dsn::HOME_PLUGINS),
            Tab::Settings => dsn::open_home(dsn::HOME_SETTINGS),
            Tab::Insights | Tab::Flashcards => dsn::open_app(app),
        }
        true
    }
}
