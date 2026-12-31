# Flashcards — user guide

<img src="img/header.png" alt="Flashcards: saved Japanese, German and Chinese words">

matcha's Flashcards as a Dessen plugin for
[matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) and other CrossPoint forks with
Dessen plugin support. It reviews cards on the e-reader with FSRS-5. The cards can come from these places:

**Manual, no server**

- [**Words you saved in matcha-reader**](#words-mined-in-matcha-the-spine-card), or
  [a word list you make yourself](#make-your-own-word-list). You need nothing else.
- **Your Anki decks, with the SD card** (new in 0.1.2). You need Anki on a computer and [the Anki add-on](#sync-with-the-sd-card).
- **An Anki deck file (`.apkg`), without Anki** (new in 0.1.2). You need [the Anki Converter](#a-deck-file-without-anki), a web page.

**With your own server, over Wi-Fi**

- **Your Anki decks.** You need [matcha-anki-server](https://github.com/eszter007/matcha-anki-server) and
  [the sync](#set-up-the-sync).
- **Your Migaku decks.** You need the same server.

Use one of them, or any combination. You do not need a word list to review Anki or Migaku decks, and you do not
need Anki or Migaku to review a word list.

<p>
<img src="img/deck-list.png" width="200" alt="Deck list">
<img src="img/spine-ja-front.png" width="200" alt="A mined Japanese word on the spine card">
<img src="img/anki-kaishi-back.png" width="200" alt="An Anki vocabulary card with furigana">
<img src="img/done.png" width="200" alt="All caught up">
</p>

- [Install](#install)
- [Set up the sync](#set-up-the-sync)
- [Sync with the SD card](#sync-with-the-sd-card)
- [A deck file without Anki](#a-deck-file-without-anki)
- [The deck list](#the-deck-list)
- [Reviewing](#reviewing)
- [Anki cards](#anki-cards)
- [Words mined in matcha: the spine card](#words-mined-in-matcha-the-spine-card)
- [Mined words before they reach Anki](#mined-words-before-they-reach-anki)
- [Make your own word list](#make-your-own-word-list)
- [Scheduling and vacation mode](#scheduling-and-vacation-mode)
- [How the sync works](#how-the-sync-works)
- [Languages](#languages)
- [Files on the SD card](#files-on-the-sd-card)
- [Limits](#limits)

## Install

You need:

- matcha-reader, CrossPoint or another CrossPoint fork with Dessen 0.2 plugins, and plugins turned on (**Settings → Plugins →
  Use Plugins** in matcha-reader, **Settings → Connectivity → Plugins** in CrossPoint).
- A board with PSRAM: the plugin uses 2.5 MB of app memory.
- About 70 MB free on the SD card, almost all of it fonts.
- Only for the sync over Wi-Fi: [matcha-anki-server](https://github.com/eszter007/matcha-anki-server)
  running on your network, connected to Anki (and to Migaku if you use it).

Copy [`dist/flashcards`](../../../dist/flashcards) to `/plugins/flashcards` on the SD card and
restart the device. Flashcards shows up under **Home → Plugins** (**Settings → Plugins** in
matcha-reader's Cover Grid theme), and as a tab where Home has a tab bar (the Tab Bar app, or
matcha-reader's built-in Home in the Cover Grid theme).

**To update:**

1. Download the zip of the newest [release](https://github.com/eszter007/dessen-matcha-plugins/releases) and unzip it.
2. Open the new `flashcards` folder. Select everything in it and copy it.
3. Connect the e-reader with USB file transfer. On it, open `plugins`, then `flashcards`.
4. Only when you update from version 0.1: delete these three folders there: `fonts`, `hyph` and `i18n`. They
   are old files of the app. Delete nothing else.
5. Paste. Click **Replace** for all files. This only replaces the files of the app. **Your decks, settings and progress are not deleted.**
6. Eject the e-reader and restart it.

**Worried?** Make a backup first: copy the `flashcards` folder from the e-reader to your computer before step 4. If something goes wrong, copy it back.

**Why only the content, and not the whole folder?** The app saves your decks, settings and progress in the same `flashcards` folder on the card. If you replace the whole folder, a Mac deletes the old one first, and your data with it. If you copy only the content, just the app's own files are replaced and your data stays.

**What can I delete?** Only `fonts`, `hyph` and `i18n` from version 0.1, before you paste. If you leave them,
the app still works, but the old files take up space. Everything else stays: files such as `config.json`
(your settings) and those ending in `.state` (your progress) are yours.

Pictures that version 0.1 left out do not come back by themselves. A card gets its pictures again after you
edit it in Anki and sync.

Without the [Insights](../../insights/docs/GUIDE.md) app, the Insights tab opens matcha-reader's own
Insights. Versions of matcha-reader that cannot do that show no tab bar in Flashcards until the Insights
app is installed.

## Set up the sync

Only for the sync over Wi-Fi with Anki and Migaku. Skip this if you review a word list or
[sync with the SD card](#sync-with-the-sd-card).

Open Flashcards and choose the settings icon at the right of the title (or press Up from the
first row, then Confirm).

<p>
<img src="img/settings.png" width="200" alt="Settings">
<img src="img/settings-sync.png" width="200" alt="Sync settings">
</p>

Under **Flashcards Sync**:

| Setting | What to enter |
|---|---|
| Server Address | The server, e.g. `http://192.168.1.2:8080` |
| Server Key | The server's key (`MATCHA_TOKEN` on the server) |
| Anki Decks | The Anki decks to review, comma separated, as Anki names them (`Kaishi 1.5k, Spanish::Verbs`) |
| Migaku Decks | The same for Migaku decks |
| Mined Words To | Where words mined in matcha go: Anki or Migaku |
| Anki Server / Anki Key | Only if Anki runs on a different matcha-anki-server than the one above. Anki on your computer (AnkiConnect) does not work here |
| Migaku Server / Migaku Key | The same for Migaku |
| Test Connection | Connects to each server and checks the key, without syncing |

Text is typed on the firmware's keyboard. A key is readable while you type it; the list shows dots. Then go back to the deck list and choose **Sync
Flashcards**. The first sync downloads every card and its pictures, which takes a while for a big
deck; later syncs only fetch new cards.

## Sync with the SD card

For Anki on a computer (version 25.09 or newer), without a server, Wi-Fi or AnkiWeb. An Anki add-on puts your
decks on the SD card and brings your reviews back.

**Once:**

1. Download `flashcards_plugin_sync.ankiaddon` from the newest
   [Flashcards release](https://github.com/eszter007/dessen-matcha-plugins/releases).
2. Open it with a double click. Anki asks if you want to install it. Then restart Anki.

**Each time:**

1. Put the reader's SD card into the computer, or connect the reader with USB file transfer.
2. In Anki, choose **Tools → Sync with Flashcards Plugin**. The first time, tick your decks and click **Sync**.
3. Eject the card, put it back into the reader and open Flashcards.

One click does both directions: first your reviews go from the card into Anki, then the decks go to the card as
they are in Anki now. The add-on finds the SD card by itself. If it does not, click **Choose…** and pick the card.
To add or remove decks, click **Change Decks…** in the message at the end.

- A deck includes its subdecks and is one deck on the reader. Suspended cards are left out.
- Reviews keep their time, rating and how long you took, so Anki's statistics count them.
- If you reviewed a card on the reader and later in Anki, Anki's schedule counts for that card.
- New cards, edited cards and reviews you did in Anki reach the reader with the next sync.
- Do not sync the same deck both ways, with the SD card and over Wi-Fi. It would be in the list twice.
- With several computers, sync Anki with AnkiWeb as usual after the add-on is done.

## A deck file without Anki

If you do not use Anki, open the [Anki Converter](https://eszter007.github.io/matcha-reader-tools/anki.html) in a
browser. It turns an `.apkg` file, for example a shared deck from AnkiWeb, into a deck for the reader. Put the
downloaded `.deck` file into the folder `flashcards` on the SD card (make the folder if there is none) and open
Flashcards.

Your progress stays on the reader and does not go to Anki. A newer file of the same deck keeps your progress.
The numbers under **Settings** (such as New Cards per Day) count for these decks.

To remove a deck, delete its file in `/flashcards`. Its progress stays, in case you put the file back.

## The deck list

<p>
<img src="img/deck-list.png" width="200" alt="Deck list">
<img src="img/mined-local.png" width="200" alt="Local decks of mined words">
</p>

The big number is everything due today across your decks; each row shows one deck's due and new
cards for today. **Sync Flashcards** is at the bottom, or after the last deck in a long list. A deck with nothing due does not open.

Keys: Up and Down move, Confirm opens. When Home has the tab bar (Home,
Library, Transfer, Insights, Flashcards, Settings), it is here too: Down past the last row moves into
it, Up/Down there pick a tab and Confirm switches. Without it, a back arrow beside the title closes
the plugin on touch devices.
Back closes the plugin.

## Reviewing

<p>
<img src="img/anki-basic-front.png" width="200" alt="Front">
<img src="img/anki-basic-back.png" width="200" alt="Back with the ratings">
<img src="img/done.png" width="200" alt="Session done">
</p>

- **Turn the card:** tap it, or press Confirm or a side button.
- **Rate:** tap one of the four boxes, or move with Left/Right and press Confirm. Each box shows
  when the card comes back with that rating (`10m`, `3d`, `2mo`). Good is selected at first.
- **Long sides** split into pages (`1 / 2` at the bottom right); the side buttons page through
  them before they turn the card.
- **Back** leaves the session. Progress is saved after every rating, so leaving, sleep or a flat
  battery lose nothing.

When the session is done, **All caught up** shows how many cards you reviewed and how often you
gave each rating.

Scheduling follows matcha: FSRS-5 with your deck's desired retention and maximum interval, Anki's
learning and relearning steps, burying of siblings, Easy Days, and leeches (tagged, and suspended
if the deck's preset says so) — all from the deck's own Anki preset.

## Anki cards

Anki cards are laid out from their own HTML and their note type's CSS, so they keep their look.
Pictures, furigana, tables, lists, formulas and columns can be on one card:

<p>
<img src="img/anki-picture-back.png" width="200" alt="Vocabulary card with a picture, furigana and a sentence">
<img src="img/anki-diagram-front.png" width="200" alt="Diagram card, front">
<img src="img/anki-diagram-back.png" width="200" alt="Diagram card with a table, back">
<img src="img/anki-element-back.png" width="200" alt="Chemistry card with a table and formulas">
<img src="img/anki-hanzi-back.png" width="200" alt="Chinese card with pinyin and columns">
</p>

More examples:

<p>
<img src="img/anki-kaishi-front.png" width="200" alt="Vocabulary card, front">
<img src="img/anki-kaishi-back.png" width="200" alt="Vocabulary card, back">
<img src="img/anki-cloze-front.png" width="200" alt="Cloze, front">
<img src="img/anki-cloze-back.png" width="200" alt="Cloze, back">
</p>
<p>
<img src="img/anki-grammar-back.png" width="200" alt="Grammar card with a table and lists">
<img src="img/anki-grammar-back-2.png" width="200" alt="Second page: blockquote, justified text, sub/superscript">
<img src="img/anki-arabic-back.png" width="200" alt="Arabic">
<img src="img/anki-hebrew-back.png" width="200" alt="Hebrew">
</p>

What the renderer handles:

- **Fonts:** Noto Serif or Noto Sans (from `font-family`), at eight sizes from 12 to 40 pt,
  regular, bold, italic and bold italic; Anki's 20 px text is set at 14 pt. Chinese, Japanese and
  Korean use the Noto CJK cut of the card's language, so 骨 or 漏 have their Japanese,
  Traditional or Korean shapes. A word too wide for the card steps down a size.
- **Text:** colour as black, or grey for light colours; highlights (`background`, `<mark>`);
  underline, strike-through, sub- and superscript; `line-height`; `text-transform`; justified
  text; hyphenation of Latin and Cyrillic words at their syllables in left-aligned and justified
  text (patterns for de, en, es, fi, fr, it, pl, pt, ru, sv, uk). The language comes from the
  card's own text when it tells (letters or common words); a card too short to tell uses its
  deck's language, guessed at sync from up to 80 of its cards (a `Matcha::<language>` deck from
  its name, a local deck of mined words from its file).
- **Blocks:** margins and padding, borders as rules (a left border as a bar, as in blockquotes),
  background bands, `text-align`, numbered and nested lists, tables with columns sized to their
  content, `<hr>`, `<br>`, `display: none`.
- **Symbols:** arrows (→ ⇒ ⇌), maths signs (≠ ≤ ∞ ∑), numbers in circles (①) and shapes (■ ★ ✓),
  at the size of the text.
- **Ruby:** furigana (Anki's `{{furigana:...}}`) and pinyin over their words.
- **Pictures:** sized by `width`/`height` attributes or CSS; small ones (icons, stars) sit in the
  line. They are stored as 1-bit pictures, dithered.
- **Right to left:** Arabic is joined, and Hebrew, Arabic and Persian are set right to left,
  also inside a left-to-right line (punctuation goes where the Unicode bidi rules put it).
- **Large CJK** (a 56 px word over its sentence) in Noto Sans CJK at 32 pt, or Noto Serif CJK
  Bold at 36 pt when bold.
- **Old decks:** `<font color size face>`, `align=`, `<center>`.

<p>
<img src="img/anki-css-1.png" width="200" alt="Flex row, nth-child stripes, :not, attribute and child selectors, @media">
<img src="img/anki-css-2.png" width="200" alt="A floated picture">
</p>

CSS selectors: tag, `.class`, `#id`, attribute tests (`[lang]`, `[lang=ja]`, `~=`, `^=`, `$=`,
`*=`, `|=`), descendant and child (`>`) combinators, `:first-child`, `:last-child`,
`:only-child`, `:nth-child()`, `:nth-last-child()`, `:not()` and `:root`, with CSS specificity.
`@media` rules apply as on a portrait screen in light mode at the card's width, so
`(max-width: …)` and `(orientation: portrait)` work and `print` or dark-mode rules do not.
Night mode classes never apply. `display: flex` lays a row's children side by side (column flex
stacks them); a floated picture goes to its side, with the text below it. Interaction states
(`:hover`, `:focus`), pseudo-elements (`::before`) and sibling combinators (`+`, `~`, read as
descendants) are left out.

## Words mined in matcha: the spine card

Notes of matcha's **Matcha sentence** type (the words you save while reading in matcha) are not
drawn from their HTML but on matcha's own card: the word along a spine like a book's back, the
sentence it came from beside it, and on the back the reading, the senses and the sentence again.

<p>
<img src="img/spine-de-front.png" width="200" alt="German, front">
<img src="img/spine-de-back.png" width="200" alt="German, back">
<img src="img/spine-ja-front.png" width="200" alt="Japanese, front">
<img src="img/spine-ja-back.png" width="200" alt="Japanese, back">
</p>
<p>
<img src="img/spine-zh-front.png" width="200" alt="Chinese, front">
<img src="img/spine-tc-back.png" width="200" alt="Traditional Chinese, back">
<img src="img/spine-ko-front.png" width="200" alt="Korean, front">
<img src="img/spine-ko-back.png" width="200" alt="Korean, back">
</p>

- **Latin and Cyrillic words** run up the spine in Noto Serif Bold; **Chinese, Japanese and
  Korean** stand upright down it, in Noto Serif CJK Bold of the word's language.
- **Front:** the sentence under a large opening quote, the saved word bold and underlined, the
  book's title at the foot.
- **Japanese** is bound on the right like a vertical book: the front reads in columns, and on the
  back the furigana stand beside each kanji of the word (from the note's Furigana field, or
  matched against the reading).
- **Back:** the reading (IPA and pinyin included), the numbered senses with the part of speech
  and grammar notes, then the sentence and the book.

The language is read from the text: kana mean Japanese, Hangul Korean, a character only
Traditional Chinese uses means Traditional, else Simplified.

## Mined words before they reach Anki

<p>
<img src="img/mined-local.png" width="200" alt="Local decks">
<img src="img/mined-ja-front.png" width="200" alt="A local Japanese word">
<img src="img/mined-ja-back.png" width="200" alt="Its back">
</p>

matcha keeps mined words in `/sentence-mining/sentences-<language>.csv`. When those files are on
the SD card, Flashcards lists one deck per language (**Mined German**, **Mined Japanese**, …) and
reviews them on the spine card, offline, before they ever reach Anki. Progress is matcha's own
file (`/.system/flashcards-<language>.bin`), so reviews done in matcha and in the plugin count
for both.

The next sync hands them over, as matcha does: each word not yet in Anki becomes a **Matcha
sentence** note in the deck `Matcha::<language>` (made in Anki if missing, and added to your
Anki or Migaku decks), its progress and review history move to the new card, and the local deck
leaves it out from then on. A word already in Anki (same word and sentence) is not added twice.
Words matcha handed over itself are left out too.

The files are read each time Flashcards opens, and need no server. CrossPoint cannot save words
itself, but it reviews the files matcha wrote.

## Make your own word list

You can write a file like the ones from matcha-reader yourself, in a text editor or with a script. It needs no server.

1. Save it as UTF-8 text with the name `sentences-<language>.csv`, for example `sentences-de.csv` for German or `sentences-ja.csv` for Japanese.
2. Put it in the `/sentence-mining` folder on the SD card. If matcha-reader already made a file for this language, add your rows at the end of it.
3. Open Flashcards. The words are in their own deck, for example **Mined German**.

This is a complete file with two words:

```csv
#separator:comma
#html:true
#guid column:1
#tags column:11
#columns:GUID,Word,Reading,Sentence,Definition,Book,Author,Date,Dictionary,Furigana,Tags
m0000000000000001,Gemütlichkeit,,Der Abend war voller <b>Gemütlichkeit</b>.,"noun, feminine<br>1. cosiness<br>2. friendly, relaxed mood",My word list,,,,,matcha
m0000000000000002,verstehen,,"Ich <b>verstehe</b> dich nicht, sagte sie.",to understand,,,,,,matcha
```

A Japanese row with furigana:

```csv
m0000000000000001,木漏れ日,こもれび,窓から<b>木漏れ日</b>が差し込んでいた。,noun<br>1. sunlight filtering through trees,My word list,,,,木[こ]漏[も]れ 日[び],matcha
```

Both files are in the repo: [sentences-de.csv](example/sentences-de.csv) and [sentences-ja.csv](example/sentences-ja.csv).

The first five lines start with `#`. Copy them as they are: Anki needs them if you import the file there. After them, each word is one row with these 11 columns, in this order:

| Column | What to write | Needed |
|---|---|---|
| GUID | The ID of the card: `m` and exactly 16 characters from `0-9` and `a-f` | Yes |
| Word | The word | Yes |
| Reading | The pronunciation, for example kana, pinyin or IPA | No |
| Sentence | A sentence with the word. Put `<b>` and `</b>` around the word to highlight it | Yes |
| Definition | The meaning. `<br>` starts a new line. Number the lines `1.`, `2.` for a list of meanings | Yes |
| Book | Where the sentence is from. It is at the bottom of the card | No |
| Author, Date, Dictionary | Not on the card in this app. They go to Anki with the word. Write the date as `2026-12-26` | No |
| Furigana | Japanese only: the reading in brackets after each kanji, with a space before a kanji that follows kana, for example `木[こ]漏[も]れ 日[び]` | No |
| Tags | Tags for Anki, separated by spaces | No |

- **Each ID must be different.** You can count up: `m0000000000000001`, `m0000000000000002`. The app skips a row with a wrong ID, and a row with an ID that is already in the file, without a message.
- **Do not change an ID later.** Your progress belongs to it.
- Leave a column empty when you do not need it, but keep its comma.
- Put `"` around a text that has a comma, a line break or a `"` in it. Write a `"` inside such a text as `""`.
- After you change the file, open Flashcards again to see the change.
- If you use the sync, your words move to Anki or Migaku like the words from matcha-reader.

## Scheduling and vacation mode

<p>
<img src="img/settings-scheduling.png" width="200" alt="Scheduling">
</p>

matcha's **Desired Retention** (80–95 %), **New Cards per Day** (5–50) and **Maximum Interval**
(1 month – no limit) apply to decks without an Anki preset: the local decks of mined words, and
any deck whose preset could not be read. A deck's own preset always wins.

**Vacation Mode** pauses every deck: the list shows *On vacation* and no cards come up. When you
turn it off, every card's due date moves forward by the days you were away, so nothing piles up.

## How the sync works

Each sync, per service (Anki, then Migaku):

1. The server syncs with AnkiWeb (or Migaku) first.
2. Mined words are handed over (to the service chosen in *Mined Words To*).
3. Per deck: its preset, new cards with their sides and pictures, Anki's reviews since the last
   sync, then the device's reviews and the resulting schedules go to Anki.
4. The server syncs with AnkiWeb again.

Each review goes to Anki with the time you took for the card, from its front to your rating, up to 60
seconds. Anki's own statistics count it as study time. Reviews from version 0.1.1 and older were sent
without a time, and stay at 0 in Anki.

Only what changed is fetched: new cards, and cards whose note was edited in Anki since the last
sync. A deck with nothing new costs a few small requests. With a current
matcha-anki-server the sync is much quicker: cards come 50 to a request, pictures arrive scaled and dithered
for the panel (no decoding on the device), and the schedules of all reviewed cards go back in
one request; an older server still works, card by card.

Cards that arrive already studied in Anki (a deck synced for the first time, or a mined word
already in Anki) start with their Anki progress: their review history is replayed and Anki's
FSRS memory taken over. A card with no history to replay (rescheduled by hand) takes Anki's
schedule as it is; this needs a current matcha-anki-server, which tells the device
Anki's day count (`device.today`), and otherwise counts the card due today.

The result shows per service: new cards, reviews received, reviews sent. If AnkiWeb could not be
synced it says so, and the next sync tries again. If AnkiWeb is waiting for you to choose which
copy to keep (a full sync), the sync stops before sending anything: choose in Anki, then sync
again.

A sync cannot be stopped half way (Dessen gives apps no way to check for a key while they work);
holding Back closes the plugin, and everything synced so far is kept.

## Languages

<p>
<img src="img/ui-de.png" width="200" alt="German">
<img src="img/ui-ja.png" width="200" alt="Japanese">
<img src="img/ui-ar.png" width="200" alt="Arabic">
<img src="img/ui-ar-review.png" width="200" alt="Arabic, reviewing">
</p>

The plugin follows the firmware's language (Settings → Language), in all 37 of matcha's
languages, with matcha's plural rules. Arabic, Hebrew and Persian mirror the layout: titles and
labels on the right, Again on the right of the rating boxes.

Where Anki has the same term, the plugin uses Anki's own translation: the ratings (Again, Hard,
Good, Easy), Desired Retention, New cards/day, Maximum interval and the short time units under
the rating boxes. The rest of the plugin's words were machine-made and are not yet checked by
native speakers; corrections to `plugins/flashcards/i18n/<language>.json` in this repo are welcome.

## Files on the SD card

In `/plugins/flashcards/`:

| File | What it holds |
|---|---|
| `config.json` | The settings: `server`, `key`, `anki`, `migaku`, `minedTo`, `ankiServer`, `ankiKey`, `migakuServer`, `migakuKey`, `retention`, `newPerDay`, `maxInterval`, `vacation` |
| `decks.json` | The decks the list shows |
| `<deck>.json`, `.ids`, `.sx`, `.s0`…, `.state`, `.log`, `.steps`, `.leeches`, `.due`, `.pics` | Per deck: its preset, cards, card sides and their index, progress, unsent reviews, learning steps, new leeches, today's counts, pictures still to fetch after a sync that broke off |
| `crash_report.txt` | Why the app closed, if it ever crashed |
| `css-*.css`, `img-*.bit` | Note type styles and pictures |
| `fonts/`, `hyphenation.bin`, `translations.bin` | Fonts, hyphenation patterns, translations |

`config.json` can also be written by hand; the settings screen writes the same keys.

In `/flashcards/`, for decks without a server:

| File | What it holds |
|---|---|
| `<deck>.deck` | A deck from the Anki add-on or the Anki Converter |
| `<deck>.reviews` | Your reviews of a deck from the add-on, until the next sync with Anki. Do not delete it |

## Limits

- Pictures are black and white (dithered); matcha's greyscale pass needs firmware support.
- A sync cannot be stopped half way (see above).
- The plugin opens about a second after you choose it (the Home screen is drawn first), and the
  first sync of a big deck is slow: apps run in a sandbox at about 1.5 million instructions a
  second.

## The other plugins

<p>
<img src="../../insights/docs/img/insights.png" width="200" alt="Insights">
<img src="../../ticket/docs/img/ticket-ja.png" width="200" alt="Ticket">
</p>

[Insights](../../insights/docs/GUIDE.md) shows your reading streak, time and books, and
[Ticket](../../ticket/docs/GUIDE.md) turns a finished book into matcha's torn ticket. Flashcards
shares their tab bar.
