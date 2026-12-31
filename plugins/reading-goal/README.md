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

## Copyright

The MIT license of this repository covers the code of Reading Goal, not the pictures.

The designs of the station stamps belong to the railways, towns and other rights holders. Characters on some stamps
belong to their owners. The pictures come from [japan-ekistamp.com](https://japan-ekistamp.com). This project is not
connected to any of them and none of them has endorsed it.

This applies to `art.bin` and to the screenshots in `docs/img` and `tests/golden`. Please do not reuse these pictures
without permission from the rights holders.

If you own one of the designs and want it removed, open an
[issue](https://github.com/eszter007/dessen-matcha-plugins/issues) and it will be taken out.

## Build

Run `make dist/reading-goal/app.bin` in the main folder. It puts three files in `dist/reading-goal/`: `app.bin`, `art.bin` and
`manifest.json`.
