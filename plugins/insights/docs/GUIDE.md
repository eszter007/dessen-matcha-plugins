# Insights — user guide

matcha's Insights screen as a Dessen plugin for
[matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) and other CrossPoint forks with
Dessen plugin support: how much and how often you read.

<p>
<img src="img/insights.png" width="240" alt="Insights: streak, this week, totals">
<img src="img/insights-calendar.png" width="240" alt="Insights: month calendar and books">
</p>

*Screenshots from the Dessen VM with a demo reading history.*

## What it shows

- **Streak and this week:** the days in a row you read, the minutes read this week, and which
  days of the week you read.
- **Totals:** books finished, days read, total reading time, longest streak, sessions and the
  average session.
- **Calendar:** a month at a time (‹ › to move), the days you read filled in, today ringed.
- **Books:** every book you read, newest first, with a tab per book language when you read in
  more than one. Open a book for its own page: its sessions, time, average session, days read,
  and a calendar marking the day you started and the day you finished.

A book counts as finished when you leave it past its last page.

## Install

Copy [`dist/insights`](../../../dist/insights) to `/plugins/insights` on the SD card and restart
the device. It needs matcha-reader, CrossPoint or another CrossPoint fork with Dessen 0.2 plugins, and the clock set.

It runs on every board. Boards without PSRAM (X3, X4) need version 0.1.1 or newer: it uses about 49 KB of
memory, version 0.1 needed 64 KB.

## Update

Your statistics are in the file `stats.db`, in the same folder as the app. Keep that file.

1. Open the new `insights` folder on your computer. Select everything in it and copy it.
2. On the SD card, open `plugins`, then `insights`.
3. Paste, and choose **Replace** for all files. Delete nothing.
4. Restart the device.

Do not drag the whole folder over the old one: on a Mac, **Replace** deletes the old folder first, and
`stats.db` with it. To be safe, copy `stats.db` to your computer before you update.

Version 0.1 could lose the statistics when `stats.db` grew to about 22 KB, which takes hundreds of reading
days and many books. Version 0.1.1 saves all 500 days and 40 books, and does not save when it could not read the
file.

## How it collects

The reader reports each reading session (`reader.session`) and each time you leave a book
(`reader.exit`). The firmware keeps them in a small queue (4 KB, about a dozen sessions) in the
plugin's folder, and Insights folds them into `stats.db` each time you open it. The firmware drops
a full queue, so open Insights now and then.

It keeps the last 500 days and 40 books. A day counts once for each language you read in.

When Home has matcha's tab bar (the Matcha launcher, or matcha-reader's built-in Home in the Cover
Grid theme), Insights and [Flashcards](../../flashcards/docs/GUIDE.md) show it too: Home, Library,
Transfer, Insights, Flashcards and Settings. Tap a tab, or press Down past the last row to move into
the bar, Up/Down to pick a tab and Confirm. With any other Home there is no bar, and on a touch
device a back arrow beside the title closes the app.
