# Ticket

<img src="https://raw.githubusercontent.com/eszter007/dessen-matcha-plugins/main/plugins/ticket/docs/img/header.png" alt="Ticket: a ticket for every book you finish">

Matcha's end-of-book screen as a plugin: the finished book as a ticket torn in
two, the cover and title on one half with a 読了 stamp (读完, 讀完 or 睇完 for
Chinese and Cantonese books) and the start and finish dates, the reading time
and days on the stub, your Nth book overall and in its language. Below it: Home,
and Continue with the next book in the folder.

It opens when you leave a book you read to the end. Back returns to the book.
Open it from Plugins to see the ticket of the last book you finished, and to
choose the ticket style in its settings: flight ticket (default) or torn ticket.

In matcha-reader the numbers come from the reading history it keeps itself. In
CrossPoint they come from the Insights plugin, so install that too. Text is drawn
with matcha's own UI fonts (in `fonts.bin`), so it turns with the ticket as in
matcha. Lookups and saved sentences are not on the ticket.

Works with matcha-reader, CrossPoint and other CrossPoint forks with
Dessen 0.2 plugin support, on every board. On a board without PSRAM (X3, X4) a
book has its cover on the ticket if the firmware has already made one, for
example for the Home screen.

[User guide](https://github.com/eszter007/dessen-matcha-plugins/blob/main/plugins/ticket/docs/GUIDE.md)
