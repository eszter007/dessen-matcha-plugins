# dessen-matcha-plugins

Five apps for e-readers that run [matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) or another CrossPoint fork with
Dessen plugin support. Four of them bring matcha's Home, Insights, Flashcards and Ticket screens to the SD card as
[Dessen](https://github.com/Free-Ink/dessen) apps, so the firmware itself needs no changes. The fifth is
[Reading Goal](#reading-goal).

<table>
<tr>
<td align="center"><img src="plugins/home/docs/img/home.png" width="180" alt="Matcha"><br><a href="plugins/home/docs/GUIDE.md">Matcha</a></td>
<td align="center"><img src="plugins/insights/docs/img/insights.png" width="180" alt="Insights"><br><a href="plugins/insights/docs/GUIDE.md">Insights</a></td>
<td align="center"><img src="plugins/flashcards/docs/img/spine-ja-front.png" width="180" alt="Flashcards"><br><a href="plugins/flashcards/docs/GUIDE.md">Flashcards</a></td>
<td align="center"><img src="plugins/ticket/docs/img/ticket-ja.png" width="180" alt="Ticket"><br><a href="plugins/ticket/docs/GUIDE.md">Ticket</a></td>
</tr>
</table>

| App | What it does | Runs on | Download |
|---|---|---|---|
| [Matcha](plugins/home/docs/GUIDE.md) | matcha's Home screen: your current book, the next six books and a tab bar | Boards with PSRAM | [0.1](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/launcher-v0.1) |
| [Insights](plugins/insights/docs/GUIDE.md) | How much and how often you read: streak, totals, a calendar and a page for each book | Every board | [0.1.1](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/insights-v0.1.1) |
| [Flashcards](plugins/flashcards/docs/GUIDE.md) | Reviews Anki decks, Migaku decks or a word list | Boards with PSRAM | [0.1.2](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/flashcards-v0.1.2) |
| [Ticket](plugins/ticket/docs/GUIDE.md) | Shows a ticket when you finish a book, as a flight ticket or a torn ticket | Every board | [0.1.1](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/ticket-v0.1.1) |
| [Reading Goal](plugins/reading-goal/docs/GUIDE.md) | Finish a book by a date and collect Japanese station stamps | Not tested on a device yet | No release yet, see [`dist/reading-goal`](dist/reading-goal) |

The X3 and X4 have no PSRAM, so of the first four apps only Insights and Ticket run there. The
[user guide](docs/USER_GUIDE.md) explains those four, with more pictures. Reading Goal has its
[own guide](plugins/reading-goal/docs/GUIDE.md).

## Install

You need [matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) or another CrossPoint fork, with support for Dessen
0.2 plugins.

1. Download the zip of an app from the table above and unzip it.
2. Copy the folder inside to `/plugins/` on the SD card.
3. Turn plugins on. They are off by default.
   - matcha-reader: **Settings → Plugins → Use Plugins**
   - CrossPoint: **Settings → Connectivity → Plugins**
   - Other forks: look for **Plugins** in the settings
4. Restart the device and open the app under **Home → Plugins**. In matcha-reader's Cover Grid theme, the default on
   touch devices, the list is under **Settings → Plugins** instead.

**To update an app,** copy the new files into its folder on the card. Do not replace the whole folder: on a Mac,
**Replace** deletes the old one with your settings, decks and statistics.

## Flashcards

- **Decks:** Anki decks on any topic, Migaku decks, or words you saved in matcha. Each works without the others.
- **Anki:** sync with the SD card through the [Anki add-on](#anki-add-on), or over Wi-Fi through
  [matcha-anki-server](https://github.com/eszter007/matcha-anki-server). Migaku needs the server.
- **Without Anki:** the [Anki Converter](https://eszter007.github.io/matcha-reader-tools/anki.html) makes a deck from
  an `.apkg` file.
- **Scheduling:** FSRS-5, with Anki's learning steps, burying, Easy Days and leeches.
- **Languages:** the app itself is in 37 languages.

Words you saved while reading:

<table>
<tr>
<td align="center"><img src="plugins/flashcards/docs/img/mined-local.png" width="180" alt="Decks"><br>Decks</td>
<td align="center"><img src="plugins/flashcards/docs/img/spine-ja-front.png" width="180" alt="Japanese, front"><br>Japanese, front</td>
<td align="center"><img src="plugins/flashcards/docs/img/spine-ja-back.png" width="180" alt="Japanese, back"><br>Japanese, back</td>
<td align="center"><img src="plugins/flashcards/docs/img/spine-de-back.png" width="180" alt="German, back"><br>German, back</td>
</tr>
</table>

Anki cards keep their own layout:

<table>
<tr>
<td align="center"><img src="plugins/flashcards/docs/img/anki-picture-back.png" width="180" alt="Vocabulary"><br>Vocabulary</td>
<td align="center"><img src="plugins/flashcards/docs/img/anki-hanzi-back.png" width="180" alt="Chinese characters"><br>Chinese characters</td>
<td align="center"><img src="plugins/flashcards/docs/img/anki-grammar-back.png" width="180" alt="Grammar"><br>Grammar</td>
<td align="center"><img src="plugins/flashcards/docs/img/anki-element-back.png" width="180" alt="Chemistry"><br>Chemistry</td>
</tr>
</table>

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

## Reading Goal

Choose a book and a date, and the app tells you about how many pages to read each day. Reach the day's goal and you get
the stamp of that weekday. Finish the book and you choose a real Japanese station stamp. There are 250.

<table>
<tr>
<td align="center"><img src="plugins/reading-goal/docs/img/today.png" width="180" alt="Today"><br>Today</td>
<td align="center"><img src="plugins/reading-goal/docs/img/goal-reached.png" width="180" alt="A day stamp"><br>A day stamp</td>
<td align="center"><img src="plugins/reading-goal/docs/img/book-finished.png" width="180" alt="A finished book"><br>A finished book</td>
<td align="center"><img src="plugins/reading-goal/docs/img/regions.png" width="180" alt="The stamp book"><br>The stamp book</td>
</tr>
</table>

It needs firmware that keeps a reading session log. matcha-reader has it in development builds since 31 December 2026.

## Build

```sh
git clone --recurse-submodules https://github.com/eszter007/dessen-matcha-plugins
cd dessen-matcha-plugins
make
```

The apps are built into `dist/<plugin>/`. What you need for that, the tests, the font data and notes about Dessen are
in [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md). The
apps in [`dist/`](dist) are built from the current source, for Dessen 0.2.0 (`dessen` submodule at 015fbc0).

## Copyright

The code is under the [MIT license](LICENSE). The license does not cover the pictures in Reading Goal.

The designs of the station stamps belong to the railways, towns and other rights holders. Characters on some stamps
belong to their owners. The pictures come from [japan-ekistamp.com](https://japan-ekistamp.com). This project is not
connected to any of them and none of them has endorsed it. Please do not reuse the pictures without permission from the
rights holders.

If you own one of the designs and want it removed, open an
[issue](https://github.com/eszter007/dessen-matcha-plugins/issues) and it will be taken out.
