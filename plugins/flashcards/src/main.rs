//! matcha-reader's Flashcards as a Dessen app. Start-up, the heap and the crash report are the Dessen
//! SDK's (dessen/sdk/rust): a crash's reason and place go to crash_report.txt in the plugin folder.
#![no_std]
#![no_main]
extern crate alloc;

mod cardfaces;
mod cardhtml;
mod dsn;
mod fsrs;
mod gfx;
mod handover;
mod html;
mod hyph;
mod i18n;
mod icons;
mod filedeck;
mod mined;
mod pack;
mod png;
mod rpc;
mod rtl;
mod spine;
mod store;
mod sync;
mod tabbar;
mod tabicons;
mod ui;

// Of the app's 2.5 MB (.cargo/config.toml), after the code and the stack.
dessen::heap!(1856 * 1024);
dessen::main!(run);

fn run() -> i32 {
    store::init();
    ui::run();
    0
}
