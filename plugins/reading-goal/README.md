# Reading Goal

Finish a book by a date, and collect stamps on the way. For matcha-reader and CrossPoint.

<table>
<tr>
<td align="center"><img src="docs/img/today.png" width="180" alt="Today"><br>Today</td>
<td align="center"><img src="docs/img/goal-reached.png" width="180" alt="A day stamp"><br>A day stamp</td>
<td align="center"><img src="docs/img/book-finished.png" width="180" alt="A finished book"><br>A finished book</td>
<td align="center"><img src="docs/img/regions.png" width="180" alt="The stamp book"><br>The stamp book</td>
</tr>
</table>

- Choose a book and a date. The app tells you about how many pages to read each day.
- Reach the day's goal and you get the stamp of that weekday.
- Finish the book and you choose a real Japanese station stamp. There are 250.

[User guide](docs/GUIDE.md)

## Private

The station stamps belong to the railways and towns, and the source of the flower pattern is not known. Do not push `art.bin`, the pictures in
`docs/img` or the pictures in `tests/golden`, and do not put them in a release.

## Build

Run `make dist/reading-goal/app.bin` in the main folder. It puts three files in `dist/reading-goal/`: `app.bin`, `art.bin` and
`manifest.json`.
