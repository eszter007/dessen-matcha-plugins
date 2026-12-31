# dessen-matcha-plugins

Apps for e-readers that run [matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) or another CrossPoint fork with
Dessen plugin support. They bring matcha's Home, Insights, Flashcards and Ticket screens to the SD card as
[Dessen](https://github.com/Free-Ink/dessen) apps, so the firmware itself needs no changes.

| Plugin | Latest release | What it does |
|---|---|---|
| [Matcha](plugins/home) | [launcher 0.1](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/launcher-v0.1) | matcha's Home as a home launcher: the book you are reading with its progress, the next six recent books as covers with New tabs, and matcha's tab bar. [User guide](plugins/home/docs/GUIDE.md) |
| [Insights](plugins/insights) | [insights 0.1.1](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/insights-v0.1.1) | matcha's Insights screen: streak, this week, books finished, days read, total time, longest streak, sessions, average session, month calendar, language tabs, and a page per book. [User guide](plugins/insights/docs/GUIDE.md) |
| [Flashcards](plugins/flashcards) | [flashcards 0.1.2](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/flashcards-v0.1.2) | matcha's Flashcards, in Rust. Reviews Anki decks on any topic, Migaku decks or a word list (words mined in matcha, or your own list); each works without the others. Anki syncs with the SD card through [an Anki add-on](#anki-add-on), or over Wi-Fi through [matcha-anki-server](https://github.com/eszter007/matcha-anki-server). Migaku needs the server, a word list does not. The [Anki Converter](https://eszter007.github.io/matcha-reader-tools/anki.html) makes a deck from an `.apkg` file without Anki. Scheduled with FSRS-5 and Anki's learning steps, burying, Easy Days and leeches. Anki cards keep their CSS; words mined in matcha show on its spine card, and move to Anki or Migaku if you sync. 37 languages. [User guide](plugins/flashcards/docs/GUIDE.md) |
| [Ticket](plugins/ticket) | [ticket 0.1.1](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/ticket-v0.1.1) | matcha's end-of-book ticket: when you finish a book, a flight ticket with the dates, reading time, days and sessions, or matcha's torn ticket with a 読了 stamp. Below it: Home, and Continue with the next book. [User guide](plugins/ticket/docs/GUIDE.md) |

<p>
<img src="plugins/home/docs/img/home.png" width="160" alt="Home">
<img src="plugins/insights/docs/img/insights.png" width="160" alt="Insights">
<img src="plugins/insights/docs/img/insights-calendar.png" width="160" alt="Insights: calendar">
<img src="plugins/ticket/docs/img/ticket-flight.png" width="160" alt="Ticket: flight ticket">
<img src="plugins/ticket/docs/img/ticket-ja.png" width="160" alt="Ticket: torn ticket">
</p>
<p>
<img src="plugins/flashcards/docs/img/deck-list.png" width="160" alt="Flashcards: deck list">
<img src="plugins/flashcards/docs/img/spine-ja-front.png" width="160" alt="Flashcards: spine card">
<img src="plugins/flashcards/docs/img/spine-de-back.png" width="160" alt="Flashcards: spine card, back">
<img src="plugins/flashcards/docs/img/anki-kaishi-back.png" width="160" alt="Flashcards: Anki card with furigana">
<img src="plugins/flashcards/docs/img/anki-grammar-back.png" width="160" alt="Flashcards: Anki card with a table">
</p>
<p>
<img src="plugins/flashcards/docs/img/anki-picture-back.png" width="160" alt="Flashcards: vocabulary card with a picture, furigana and a sentence">
<img src="plugins/flashcards/docs/img/anki-diagram-front.png" width="160" alt="Flashcards: diagram card, front">
<img src="plugins/flashcards/docs/img/anki-diagram-back.png" width="160" alt="Flashcards: diagram card with a table, back">
<img src="plugins/flashcards/docs/img/anki-element-back.png" width="160" alt="Flashcards: chemistry card with a table and formulas">
<img src="plugins/flashcards/docs/img/anki-hanzi-back.png" width="160" alt="Flashcards: Chinese card with pinyin and columns">
</p>

## Requirements

[matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) or another CrossPoint fork,
with support for Dessen 0.2 plugins, and plugins turned on
(off by default): **Settings → Plugins → Use Plugins** in matcha-reader, **Settings →
Connectivity → Plugins** in CrossPoint. Other forks can have the switch in another place.

The apps in `dist/` and the firmware must come from a matching Dessen version:
these are built for 0.2.0 (`dessen` submodule at 015fbc0). The Matcha tab theme
([launcher](plugins/home)) and Flashcards need a board with PSRAM. Insights and Ticket run on every board, on the X3
and X4 from version 0.1.1.

## Install

1. Download the zip of a plugin from its latest release (links in the table above) and unzip it.
2. Copy the folder inside to `/plugins/` on the SD card. When you update, copy
   the files inside it into the folder on the card instead. On a Mac, dragging the whole folder there and
   choosing **Replace** deletes the old one with your settings and decks.
3. Restart the device. The plugin shows up under **Home → Plugins**. In matcha-reader's
   Cover Grid theme, the default on touch devices, it is under **Settings → Plugins** instead.

[`dist/`](dist) has the same folders, built from the current source.

### Anki add-on

Flashcards has an add-on for Anki on your computer, **Sync with Flashcards Plugin**. It copies your decks to the SD
card and brings your reviews back to Anki, without a server or Wi-Fi. It needs Anki 25.09 or newer.

It is a separate file on the same release page as the app:

1. Download `flashcards_plugin_sync.ankiaddon` from the
   [Flashcards release](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/flashcards-v0.1.2).
2. Open it with a double click and restart Anki.
3. Put the SD card into the computer and choose **Tools → Sync with Flashcards Plugin** in Anki.

More in the [guide](plugins/flashcards/docs/GUIDE.md#sync-with-the-sd-card). No Anki? The
[Anki Converter](https://eszter007.github.io/matcha-reader-tools/anki.html) makes a deck from an `.apkg` file in your
browser.

The [user guide](docs/USER_GUIDE.md) explains setup and use of all four apps.

## Build

```sh
git clone --recurse-submodules https://github.com/eszter007/dessen-matcha-plugins
cd dessen-matcha-plugins
make
```

`make test` runs the screen tests of Ticket and Insights. It needs [`dsn`](https://github.com/Free-Ink/dessen-cli), the Dessen CLI.

Needs a RISC-V GCC; the one PlatformIO installs for ESP32-C3/S3 is used by
default (`RISCV=` to point elsewhere). Output goes to `dist/<plugin>/`.

Rust plugins (a `Cargo.toml` in the plugin folder) also need Rust from
[rustup](https://rustup.rs), which installs the version in `rust-toolchain.toml`
by itself, and Python 3. They use Dessen's Rust SDK (`dessen/sdk/rust`) and are
Dessen CLI apps: `dsn check`, `dsn build` and `dsn report` work in
`plugins/flashcards`. `dsn build` makes only the program; `make` also packs the
fonts and texts, so use `make` for the folder on the SD card. `dsn test` gives an
app 1 MB of memory, so it cannot run Flashcards, which needs 2.5 MB.

The Ticket's fonts are generated from a matcha-reader checkout:

```sh
python3 tools/matcha_fonts.py ../matcha-reader plugins/ticket/fonts \
  s=ubuntu_8_regular:0020-2FFF b10=ubuntu_10_bold:0020-2FFF b12=ubuntu_12_bold:0020-2FFF \
  j8=notosansjp_joyo_8_regular:2E80-FFEF j12=notosansjp_joyo_12_regular:2E80-FFEF
# Chinese ideographs the Japanese subsets lack, from Noto Sans CJK SC (needs Pillow):
python3 tools/matcha_fonts.py ../matcha-reader plugins/ticket/fonts \
  c8=@NotoSansCJKsc-Regular.otf:8:j8 c12=@NotoSansCJKsc-Regular.otf:12:j12
# matcha's stamps, pre-turned (the costliest part of a ticket to do on the device):
python3 tools/make_stamps.py ../matcha-reader plugins/ticket
```

`make` packs them with `tools/pack_ticket.py` into `fonts.bin` and `stamps.bin`. The X3 and X4 must
have an app's memory free in one piece, so Ticket asks for only 46 KB: `plugins/ticket/ticket.ld`
puts the listings it reads at the start where its drawing code goes later.

The Flashcards plugin's data is generated the same way (sources: a matcha-reader checkout and
the Noto CJK fonts from [notofonts/noto-cjk](https://github.com/notofonts/noto-cjk)):

- `fonts/`: `tools/matcha_fonts.py` — card text faces `cs*`/`cn*` (Noto Serif/Sans, 12–40 pt,
  `text` set), CJK faces `k14*`, `k20*`, `k32*` (Noto Sans CJK SC/JP/TC/KR, `cjkall`/`kr` sets, which
  include the JIS and KS character sets), spine faces `sp`, `spk*`, `spmj` (Noto Serif Bold,
  Noto Serif CJK Bold), Arabic `ar*` and Hebrew `he*` (Noto Sans Arabic/Hebrew); `tc.bin` marks
  the ideographs only Traditional Chinese uses.
- `hyph/`: `python3 tools/matcha_hyph.py ../matcha-reader-migaku plugins/flashcards` (matcha's
  Liang patterns).
- `make` packs all of these with `tools/pack_data.py` into 9 font files, `translations.bin` and
  `hyphenation.bin`. A character that several fonts have is stored once, and the two largest
  Chinese, Japanese and Korean sizes are compressed.
- `i18n/`: one JSON file per language code the firmware stores (`/.crosspoint/settings.json`);
  `EN.json` is the source.
  `tools/anki_terms.py` (run with matcha-anki-server's Python, which has the `anki` package) puts
  Anki's own translations in where Anki has the term.

## Notes for Dessen apps

- Apps get 64 KB unless they ask for more (`APP_MEM_<plugin>` in the Makefile;
  boards with PSRAM allow up to 4 MB, others 128 KB). `dsn_fs_read` reads whole
  files; `dsn_fs_read_at` reads a part of a bigger one.
- The firmware draws the button hints: keep `hint_height` (from `dsn_device`)
  free at the bottom and call `dsn_button_hints` before `dsn_refresh`. It is 0
  on touch boards.
- An app that draws its own back arrow gives its place to `dsn_back_button`; a
  tap there then arrives as `DSN_EV_BACK`.
- A crash in Flashcards is written to `crash_report.txt` in its folder.
- Apps can only draw text upright and can't read the screen back. The ticket
  turns its text with the paper by drawing it itself, with matcha's UI fonts
  extracted by [`tools/matcha_fonts.py`](tools/matcha_fonts.py) (licences in
  `plugins/ticket/fonts/LICENSE.txt`).
- Icons are from [Tabler Icons](https://tabler.io/icons) (MIT), as in matcha.
