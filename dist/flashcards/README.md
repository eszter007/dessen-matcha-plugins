Flashcards

Matcha's Flashcards as a plugin, written in Rust. It reviews Anki decks, Migaku
decks or a word list: words you mined in matcha, or a list you made yourself.
Use one of them, or any combination. A word list needs no server. Anki and
Migaku need matcha-anki-server, and get your reviews back with each sync.

Reviews use FSRS-5 and Anki's learning steps, burying, Easy Days and leeches,
as matcha does.

Cards keep their look: Anki cards are laid out from their HTML and CSS (serif
and sans in eight sizes, furigana, lists, tables, pictures, right-to-left
text), and words mined in matcha show on matcha's spine card. Words mined in
matcha (/sentence-mining) can be reviewed without Anki. If you do sync, they
move to Anki or Migaku as matcha does.

Word list: nothing to set up.

Anki or Migaku: open Flashcards, choose the settings icon at the right of the title,
then Flashcards Sync: enter the server address, its key and your Anki or
Migaku decks. Back on the deck list, choose Sync Flashcards.

Needs a board with PSRAM (2.5 MB of app memory) and about 170 MB on the SD card.
It works with matcha-reader, CrossPoint and other CrossPoint forks with
Dessen 0.2 plugin support.
The screens follow the firmware's language.

User guide with screenshots:
https://github.com/eszter007/dessen-matcha-plugins/blob/main/plugins/flashcards/docs/GUIDE.md
