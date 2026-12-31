# User guide

Four apps for e-readers that run [matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) or another CrossPoint fork with Dessen plugin
support. Each one works on its own, but they are made to be
used together.

<table>
<tr>
<td align="center"><img src="../plugins/home/docs/img/home.png" width="180" alt="Matcha"><br><a href="#matcha">Matcha</a></td>
<td align="center"><img src="../plugins/insights/docs/img/insights.png" width="180" alt="Insights"><br><a href="#insights">Insights</a></td>
<td align="center"><img src="../plugins/flashcards/docs/img/spine-ja-front.png" width="180" alt="Flashcards"><br><a href="#flashcards">Flashcards</a></td>
<td align="center"><img src="../plugins/ticket/docs/img/ticket-ja.png" width="180" alt="Ticket"><br><a href="#ticket">Ticket</a></td>
</tr>
</table>

| App | What it does | Runs on |
|---|---|---|
| [Matcha](#matcha) | Replaces the Home screen: your current book, six more covers and a tab bar | Boards with PSRAM |
| [Insights](#insights) | Shows how much and how often you read | Every board |
| [Flashcards](#flashcards) | Reviews Anki decks, Migaku decks or a word list; each works on its own | Boards with PSRAM |
| [Ticket](#ticket) | Shows a ticket when you finish a book | Every board |

The X3 and X4 have no PSRAM: only Insights and Ticket run there, both from version 0.1.1. The other apps appear in the plugin list, but do not open.

## Install

You need [matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) or another CrossPoint fork, with support for
Dessen 0.2 plugins or newer.

1. Download the apps you want from their [latest releases](../README.md), unzip them and copy the folders to
   `/plugins/` on the SD card, for example `/plugins/insights`. Flashcards needs about 70 MB, almost all of it fonts. The others need under 4 MB.
2. Turn plugins on. They are off by default.
   - matcha-reader: **Settings → Plugins → Use Plugins**
   - CrossPoint: **Settings → Connectivity → Plugins**
   - Other forks: look for **Plugins** in the settings
3. Restart the device. Insights and Ticket start to collect your reading only after a restart.
4. Open an app from **Home → Plugins**. In matcha-reader's Cover Grid theme, the default on touch devices, the list is
   under **Settings → Plugins** instead.

To update an app, open its new folder on your computer, copy everything inside it into the app's folder on the
card, and replace the files that are already there. Do not drag the whole folder over the old one: on a Mac,
**Replace** deletes the old folder first, and your settings, decks and statistics are in it.

## Moving around

| | Touch | Buttons |
|---|---|---|
| Open or choose | Tap | Confirm |
| Move | Tap or swipe | Up and Down |
| Go back | Tap the arrow, or swipe right from the left edge | Back |
| Leave the app | Go Home, as in the firmware | Hold Back for one second |

### The tab bar

Matcha has a tab bar at the bottom: Home, Library, Transfer, Insights, Flashcards and Settings. With buttons, go down
past the last item to reach it.

- Insights and Flashcards are in the bar only when they are installed.
- The Insights and Flashcards apps show the same bar when your Home has it: with Matcha as the Home Launcher, or on
  matcha-reader with the built-in Home in the Cover Grid theme.
- With any other Home they have no bar. On a touch device, a back arrow beside the title closes the app.
- On matcha-reader, **Settings → Plugins → Show in Tab Bar** adds a Plugins tab before Settings (off by default).
- Without the Insights app, the Insights tab in Flashcards opens matcha-reader's own Insights. On a version that cannot
  do that, Flashcards has no tab bar.

## Matcha

<img src="../plugins/home/docs/img/home.png" width="180" alt="Home">

To use it as your Home screen, choose **Settings → Display → Home Launcher → Matcha**. The default is the built-in Home.

- The book you are reading is at the top, with its progress. The next six books are below it.
- **New** marks a book you have never opened.
- Tap a cover to open the book.

If it says **No open book** and you do have books, open **Library** once from the tab bar. The firmware makes its book
list there.

To go back to the built-in Home, set Home Launcher to the first entry, **Default**. If the app does not start, hold
**Back**.

## Insights

<table>
<tr>
<td align="center"><img src="../plugins/insights/docs/img/insights.png" width="180" alt="Streak and totals"><br>Streak and totals</td>
<td align="center"><img src="../plugins/insights/docs/img/insights-calendar.png" width="180" alt="Calendar and books"><br>Calendar and books</td>
</tr>
</table>

- **At the top:** the days in a row you read, the minutes this week, and totals such as books finished and reading time.
- **Calendar:** the days you read are filled in. The arrows change the month.
- **Books:** open a book to see its sessions, reading time and days.
- **Languages:** when you read in more than one language, tabs at the top show one language at a time.

A book counts as finished when you turn past its last page.

Set the clock first, or days are not counted. Open Insights now and then: the firmware keeps only about a dozen
sessions until the app collects them.

[More about Insights](../plugins/insights/docs/GUIDE.md)

## Flashcards

Flashcards reviews Anki decks, Migaku decks or a word list: words you saved in matcha, or a list you made yourself. Use one
of them, or any combination. None of them needs the others.

### Words you saved in matcha

This needs no server and no Wi-Fi. matcha saves each word with its sentence in
`/sentence-mining/sentences-<language>.csv` on the SD card. Flashcards reads these files every time it opens and shows
one deck per language, for example **Mined German**.

<table>
<tr>
<td align="center"><img src="../plugins/flashcards/docs/img/mined-local.png" width="180" alt="One deck per language"><br>One deck per language</td>
<td align="center"><img src="../plugins/flashcards/docs/img/spine-ja-front.png" width="180" alt="Front"><br>Front</td>
<td align="center"><img src="../plugins/flashcards/docs/img/spine-ja-back.png" width="180" alt="Back"><br>Back</td>
</tr>
</table>

CrossPoint cannot save words, but it can review them: put the CSV files from matcha in `/sentence-mining`.

You can also [make your own word list](../plugins/flashcards/docs/GUIDE.md#make-your-own-word-list) in the same format.

### Anki and Migaku decks

Anki cards keep the layout of their note type, with pictures, furigana, tables and formulas. Pictures are shown in
black and white.

<table>
<tr>
<td align="center"><img src="../plugins/flashcards/docs/img/anki-picture-back.png" width="180" alt="Vocabulary"><br>Vocabulary</td>
<td align="center"><img src="../plugins/flashcards/docs/img/anki-diagram-back.png" width="180" alt="Diagram"><br>Diagram</td>
<td align="center"><img src="../plugins/flashcards/docs/img/anki-element-back.png" width="180" alt="Chemistry"><br>Chemistry</td>
<td align="center"><img src="../plugins/flashcards/docs/img/anki-hanzi-back.png" width="180" alt="Chinese characters"><br>Chinese characters</td>
</tr>
</table>

There are three ways to get the decks on the device:

- **With the SD card**, for Anki on a computer. An Anki add-on puts your decks on the card and brings your reviews
  back. No server or Wi-Fi. [How to do it](../plugins/flashcards/docs/GUIDE.md#sync-with-the-sd-card)
- **From an `.apkg` file**, without Anki. A web page makes the deck. Your progress stays on the device.
  [How to do it](../plugins/flashcards/docs/GUIDE.md#a-deck-file-without-anki)
- **Over Wi-Fi**, for Anki and Migaku, as described here.

For Wi-Fi you need [matcha-anki-server](https://github.com/eszter007/matcha-anki-server) and a saved Wi-Fi network on the device.

1. Open Flashcards and choose the settings icon at the top right. With buttons, press Up from the first deck, then
   Confirm.
2. Open **Flashcards Sync**.
3. Enter **Server Address** (for example `http://192.168.1.2:8080`) and **Server Key**. You can read the key while you
   type it. In the settings list it shows as dots.
4. Enter your **Anki Decks** or **Migaku Decks**, separated by commas, with the same names as in Anki or Migaku.
5. Choose **Test Connection**.
6. Go back to the decks and choose **Sync Flashcards**.

The first sync loads all cards and can take long for a big deck. Later syncs load only what changed.

If you also have words saved in matcha, a sync moves them to Anki. They get their own decks there, such as `Matcha::Deutsch`, and
keep the reviews you already did. **Mined Words To** chooses Anki (the default) or Migaku.

### Reviewing

<table>
<tr>
<td align="center"><img src="../plugins/flashcards/docs/img/anki-kaishi-front.png" width="180" alt="Front: tap to turn"><br>Front: tap to turn</td>
<td align="center"><img src="../plugins/flashcards/docs/img/anki-kaishi-back.png" width="180" alt="Back: choose a rating"><br>Back: choose a rating</td>
<td align="center"><img src="../plugins/flashcards/docs/img/done.png" width="180" alt="All cards done"><br>All cards done</td>
</tr>
</table>

1. Open a deck.
2. Tap the card to see the answer, or press Confirm.
3. Choose **Again**, **Hard**, **Good** or **Easy**. Below each one is the time until the card comes back. With buttons,
   move to the rating and press Confirm.

A number such as `1 / 2` on the card means there is another page. Progress is saved after every rating, so you can stop
at any time.

**Scheduling** in the settings has the number of new cards per day (10 by default) and **Vacation Mode** (off by
default), which pauses all decks. The options of an Anki deck are used instead of these numbers when it has its own.

[More about Flashcards](../plugins/flashcards/docs/GUIDE.md)

## Ticket

<table>
<tr>
<td align="center"><img src="../plugins/ticket/docs/img/ticket-flight.png" width="180" alt="Flight ticket"><br>Flight ticket</td>
<td align="center"><img src="../plugins/ticket/docs/img/ticket-ja.png" width="180" alt="Torn ticket"><br>Torn ticket</td>
</tr>
</table>

Ticket opens by itself when you turn past the last page of a book. In matcha-reader the
numbers come from its own reading history. In CrossPoint they come from Insights, so install that too.

- **Home** goes to the Home screen. **Continue with** opens the next book in the same folder. Back returns to the book.
- There are two styles, the flight ticket (default) and the torn ticket. To change the style, open Ticket from
  the plugin list, choose the settings button beside **Go to Home**, then **Ticket style**. The choice is kept.
- Open Ticket from the plugin list to see the ticket of the last book you finished.
- On the X3 and X4 the cover is there if the firmware has already made one, for example for the Home screen.

[More about Ticket](../plugins/ticket/docs/GUIDE.md)

## Differences between matcha-reader and CrossPoint

| | matcha-reader | CrossPoint |
|---|---|---|
| Covers in Matcha and Ticket | EPUB, comics and XTC | EPUB. Other books show a book icon |
| Japanese, Chinese and Korean titles in Matcha and Insights | Shown | Shown as � |
| Saving words for Flashcards | Yes | No |

## If something does not work

| Problem | What to do |
|---|---|
| **Plugins** is not on the Home screen | Turn plugins on (see [Install](#install)) |
| An app closes again right after you open it | It needs PSRAM, or the firmware is older than Dessen 0.2 |
| Insights or Ticket does not open on an X3 or X4 | Update it to version 0.1.1. If you have it, restart the device and open the app before a book |
| Insights stays empty | Restart after installing, set the clock, then read for a few minutes |
| No ticket at the end of a book | Turn past the last page. Restart once after installing |
| Flashcards does not connect | Use **Test Connection**. The device and the server must be in the same network, unless the server is on the internet |
| Flashcards closes by itself | Report it with the file `/plugins/flashcards/crash_report.txt` |
