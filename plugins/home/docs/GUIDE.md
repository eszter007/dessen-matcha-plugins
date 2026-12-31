# Tab Bar

<img src="img/header.png" alt="Tab Bar: your books on the Home screen">

matcha's Home screen as a home launcher for
[matcha-reader](https://github.com/eszter007/matcha-reader),
[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) and other CrossPoint forks with
Dessen plugin support. On the device, the app is called **Matcha**.

<img src="img/home.png" width="200" alt="The Home screen with seven books">

- **Top:** the book you are reading, with its cover, title, author and progress.
- **Grid:** the next six books, recently opened first, then recently added.
  A book you have never opened has a **New** tab on its cover.
- **Tab bar:** Home, Library, Transfer, Insights, Flashcards and Settings, as
  in matcha. Insights and Flashcards show only when those plugins are
  installed. Leaving them, or a book, brings you back here.

Tap a cover to open the book. With buttons, Up and Down move between the
covers and the tab bar, and Confirm opens the selected item.

## Setup

1. Copy `dist/home` to `/plugins/home` on the SD card.
2. Turn on plugins: **Settings → Plugins → Use Plugins** in matcha-reader, **Settings →
   Connectivity → Plugins** in CrossPoint. The app needs a board with PSRAM.
3. Choose **Settings → Display → Home Launcher → Matcha**.

To go back to the built-in Home, set Home Launcher to **Default**. If the
launcher ever fails to start, hold **Back** and the device falls back to the
built-in Home.

If it says **No open book** and you do have books, open **Library** once: the firmware makes
its book list there.

Covers come from the firmware's thumbnail cache. The first time a book is
shown, its cover takes a moment to make. Titles use the firmware's UI font, so
characters missing from that font show as boxes, as on the built-in Home.
