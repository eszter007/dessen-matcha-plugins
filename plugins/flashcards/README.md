# Flashcards

<img src="https://raw.githubusercontent.com/eszter007/dessen-matcha-plugins/main/plugins/flashcards/docs/img/header.png" alt="Flashcards: the words you save while you read">

Matcha's Flashcards as a plugin, written in Rust: your Anki and Migaku decks,
and the words you mined in matcha, reviewed with FSRS-5 and Anki's learning
steps, burying, Easy Days and leeches, as matcha does. Reviews go back to Anki
(or Migaku) with each sync through matcha-anki-server.

Cards keep their look: Anki cards are laid out from their HTML and CSS (serif
and sans in eight sizes, furigana, lists, tables, pictures, right-to-left
text), and words mined in matcha show on matcha's spine card. Words mined in
matcha (/sentence-mining) can be reviewed before they reach Anki, and the
sync hands them over as matcha does.

Setup: open Flashcards, choose the settings icon at the right of the title,
then Flashcards Sync: enter the server address, its key and your Anki or
Migaku decks. Back on the deck list, choose Sync Flashcards.

Without a server: the Anki add-on "Sync with Flashcards Plugin" syncs with the
SD card, and a web page makes a deck from an .apkg file. See the guide below.

Needs a board with PSRAM (2.5 MB of app memory) and about 70 MB on the SD card.
It works with matcha-reader, CrossPoint and other CrossPoint forks with
Dessen 0.2 plugin support.
The screens follow the firmware's language.

[User guide](https://github.com/eszter007/dessen-matcha-plugins/blob/main/plugins/flashcards/docs/GUIDE.md)
