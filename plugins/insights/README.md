# Insights

<img src="https://raw.githubusercontent.com/eszter007/dessen-matcha-plugins/main/plugins/insights/docs/img/header.png" alt="Insights: how much you read">

Matcha's Insights screen as a plugin: streak and this week, books finished,
days read, total time, longest streak, sessions and average session, a month
calendar and your books, with a tab per book language. Open a book for its
own page: sessions, time, average session, days read and a calendar marking
the day you started and the day you finished.

A book counts as finished when you leave it past its last page.

Open it every dozen reading sessions or so: sessions wait in a small queue
(4 KB) that the firmware drops if it overflows. Needs the clock set.

Your statistics are in stats.db in this folder. To update, copy the new files into
the folder and keep stats.db.

Runs on every board, also without PSRAM (X3, X4).

Works with matcha-reader, CrossPoint and other CrossPoint forks with
Dessen 0.2 plugin support.

When Home has matcha's tab bar (the Matcha launcher, or matcha-reader's built-in
Home in the Cover Grid theme), Insights and Flashcards show it at the bottom of
the main page: Home, Library, Transfer, Insights, Flashcards (when installed) and
Settings. With any other Home there is no bar, and on a touch
device a back arrow closes the app.
Tap a tab, or press Down past the last book row to move into the bar, Up/Down
to pick a tab and Confirm to switch.

[User guide](https://github.com/eszter007/dessen-matcha-plugins/blob/main/plugins/insights/docs/GUIDE.md)
