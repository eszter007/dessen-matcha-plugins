# Development

## Build

```sh
git clone --recurse-submodules https://github.com/eszter007/dessen-matcha-plugins
cd dessen-matcha-plugins
make
```

Needs a RISC-V GCC; the one PlatformIO installs for ESP32-C3/S3 is used by
default (`RISCV=` to point elsewhere). Output goes to `dist/<plugin>/`.

Rust plugins (a `Cargo.toml` in the plugin folder) also need Rust from
[rustup](https://rustup.rs), which installs the version in `rust-toolchain.toml`
by itself, and Python 3. They use Dessen's Rust SDK (`dessen/sdk/rust`) and are
Dessen CLI apps: `dsn check`, `dsn build` and `dsn report` work in
`plugins/flashcards`. `dsn build` makes only the program; `make` also packs the
fonts and texts, so use `make` for the folder on the SD card. `dsn test` gives an
app 1 MB of memory, so it cannot run Flashcards, which needs 2.5 MB.

## Tests

`make test` runs the screen tests of Ticket and Insights. It needs [`dsn`](https://github.com/Free-Ink/dessen-cli), the Dessen CLI.

## Ticket data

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

## Flashcards data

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

## Header pictures

`python3 tools/make_headers.py` draws the header picture of each plugin from its `docs/header.json` (name, text, colours,
screens), and the one of the main README. It needs Google Chrome.

The book covers in the pictures of Tab Bar and Ticket are old covers and prints in the public domain, from
[Wikimedia Commons](https://commons.wikimedia.org).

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
  extracted by [`tools/matcha_fonts.py`](../tools/matcha_fonts.py) (licences in
  `plugins/ticket/fonts/LICENSE.txt`).
- Icons are from [Tabler Icons](https://tabler.io/icons) (MIT), as in matcha.
