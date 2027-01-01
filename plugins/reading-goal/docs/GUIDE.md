# Reading Goal: user guide

<img src="img/header.png" alt="Reading Goal: this week's stamps, the stamp book and a station stamp">

## Install

1. Download `matcha-reading-goal-0.1.zip` from the [release page](https://github.com/eszter007/dessen-matcha-plugins/releases/tag/reading-goal-v0.1) and unzip it. Copy the folder
   `reading-goal` to `/plugins/` on the SD card.
2. Turn plugins on. They are off by default.
   - matcha-reader: **Settings → Plugins → Use Plugins**
   - CrossPoint: **Settings → Connectivity → Plugins**
3. Restart the device and set the clock.
4. Open **Home → Plugins → Reading Goal**. In matcha-reader's Cover Grid theme, the list is under
   **Settings → Plugins** instead.

The firmware must keep a reading session log. matcha-reader and CrossPoint have it on their `develop` branch.

## Start a goal

<table>
<tr>
<td align="center"><img src="img/choose-book.png" width="180" alt="1. Choose a book"><br>1. Choose a book</td>
<td align="center"><img src="img/new-goal.png" width="180" alt="2. Choose the date"><br>2. Choose the date</td>
<td align="center"><img src="img/today.png" width="180" alt="3. Start reading"><br>3. Start reading</td>
<td align="center"><img src="img/books.png" width="180" alt="Your books"><br>Your books</td>
</tr>
</table>

1. Choose **New goal** and then a book. A book is in the list once the device knows it. Finished books are left out. If it is missing, open it once.
2. Set the date with **−** and **+**, or tap it to choose the day in a calendar. Switch off the weekdays on which you do not want to read.
3. Choose **Start**.

Read as usual. The app says how far to read today, for example **Read to 46%**. That is the percent of the book that the
reader shows too. Another font size can move it slightly.

You can have six goals at once. **Books** shows them all. Open one there to change its date and days, or to remove it.

## Day stamps

<table>
<tr>
<td align="center"><img src="img/goal-reached.png" width="180" alt="Goal reached"><br>Goal reached</td>
<td align="center"><img src="img/calendar.png" width="180" alt="Calendar"><br>Calendar</td>
</tr>
</table>

You get the stamp of the day when every book due that day has reached its goal. Each weekday has its own stamp. A week without a missed
day gives the flower too.

If you miss a day, the calendar shows a line there. What is left is spread over the days that are left.

## Station stamps

<table>
<tr>
<td align="center"><img src="img/book-finished.png" width="180" alt="Choose one of three"><br>Choose one of three</td>
<td align="center"><img src="img/stamp.png" width="180" alt="Your stamp"><br>Your stamp</td>
</tr>
</table>

When you finish the book of a goal, you choose one of three station stamps. It goes into your stamp book, with the book's title and the
date. Books you finished before you made a goal do not count.

<table>
<tr>
<td align="center"><img src="img/cover.png" width="180" alt="Stamp book"><br>Stamp book</td>
<td align="center"><img src="img/regions.png" width="180" alt="Regions"><br>Regions</td>
<td align="center"><img src="img/album.png" width="180" alt="Kanto"><br>Kanto</td>
</tr>
</table>

The stamp book has nine regions. An empty ring is a stamp you do not have yet.

## Buttons

Up and Down move, Confirm chooses, Back goes back. On the first page, the book is selected when no picture at the
bottom has a line above it.

## Good to know

- The app is in English and works only with the device held upright.
- Your goals and stamps are in `save-a.bin` and `save-b.bin`, in the app's folder. Keep both when you update: copy
  the new files into the folder, and do not replace the whole folder.
