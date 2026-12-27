# Ticket — user guide

matcha's end-of-book screen as a Dessen plugin for
[matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) and other CrossPoint forks with
Dessen plugin support: when you finish a book, you get a ticket for it.
There are two styles, a flight ticket (the default) and matcha's ticket torn in two.

<p>
<img src="img/ticket-flight.png" width="240" alt="Flight ticket">
<img src="img/ticket-zh.png" width="240" alt="Ticket for a Chinese book: 读完 stamp">
<img src="img/ticket-ja.png" width="240" alt="Ticket for a Japanese book: 読了 stamp">
<img src="img/ticket-de.png" width="240" alt="Ticket for a German book">
</p>

*Screenshots from the Dessen VM with test books and a demo reading history.*

## Change the style

Open Ticket from **Home → Plugins** (**Settings → Plugins** in matcha-reader's Cover Grid theme) and
choose the settings button at the right end of the bottom row.
**Ticket style** switches between **Flight ticket** (the default) and **Torn ticket**. The choice is
kept. At the end of a book the ticket has no settings button.

## The flight ticket

The day you started and the day you finished, the book with its cover, the reading time, the days
to finish, the days read, the sessions and the average session. The stub has your book number.

## The torn ticket

- **The top half:** the book's cover and title, with matcha's stamp: 読了 (Japanese and most
  languages), 读完 (Simplified Chinese), 讀完 (Traditional Chinese) or 睇完 (Cantonese), and the
  day you started and the day you finished.
- **The stub:** your Nth book overall and in its language, the reading time and the days you
  read it.

Both styles have two buttons below: Home, and *Continue with* the next book in the same folder (with its cover).

It opens by itself when you leave a book you read to the end; Back returns to the book. Open it
from Plugins to see the ticket of the last book you finished.

## Install

Copy [`dist/ticket`](../../../dist/ticket) to `/plugins/ticket` on the SD card and restart the
device. In matcha-reader the numbers come from the reading history it keeps itself. In CrossPoint
they come from the [Insights](../../insights/docs/GUIDE.md) plugin, so install that too. It needs matcha-reader, CrossPoint or another CrossPoint fork with Dessen 0.2 plugins, and runs on every board.
On a board without PSRAM (X3, X4) a book has its cover on the ticket if the firmware has already
made one, for example for the Home screen.

**To update:**

1. Open the new `ticket` folder on your computer. Select everything in it and copy it.
2. On the SD card, open `plugins`, then `ticket`.
3. Only when you update from version 0.1: delete the folders `fonts` and `stamps` there. Ticket does not
   use them any more.
4. Paste, and choose **Replace** for all files. Always copy all files: `app.bin`, `fonts.bin` and `stamps.bin`
   belong together.
5. Restart the device.

Your reading history is not in this folder, so an update does not change it. The file `theme` is the
ticket style you chose.

Text is drawn with matcha's own fonts, so it turns with the ticket as in matcha; the stamps are
pre-turned (`tools/make_stamps.py`). Lookups and saved sentences are not on the
ticket, with either firmware.
