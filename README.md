# FContact

An address book for the Atari ST, STE, TT and Falcon: people, telephone numbers and addresses, for you and for your other programs. It runs in GEM windows under TOS,
MultiTOS and the like, with 80 columns or more, and was made with SpIDE, from the [spasm](https://github.com/FrankBRetro/spasm) project.

![FContact](docs/fcontact.png)

## Use

Type a few letters into *Find*, and only those stay who have them somewhere: in the name, the town, the notes. Several words narrow it down. The arrow keys walk
through the list, Return opens somebody, Esc shows all again. Groups are words with commas between them; the box at the right shows one group.

*Copy the address* puts it into the clipboard as it stands on an envelope. *Options* has the postcode before the town, as in Germany, and first names first.
Everything is saved at once.

## Files

The book is `FCONTACT.VCF`, in the vCard format that telephones and other computers have. What FContact does not know in such a file, such as a photograph, stays in it.
*Import* takes `.VCF` files, versions 2.1 to 4, and `.CSV` tables with the names of their columns in the first line: FContact's own (`First`, `Last`, `Phone`...), and
those of Outlook and Google. Somebody who is there already, with the same `UID`, is renewed. *Export* writes both.

*Send to FSheet* makes a table of all people. *Birthdays to FCal* puts them into the calendar, for every year.

## Addresses for other programs

TeXT, FDraw, FSheet and FCal have *Address...* in their *Edit* menu or dialog: they ask for a name, and get the address from FContact through STREX, starting it if it
does not run. Programs made with SpIDE need one call for that, `contact_address()`. Others, and scripts, use the port, `FCONTACT.1`:

| | |
|---|---|
| `ADDRESS who`, `WORKADDRESS who` | a line each for the name, the street and so on |
| `PHONE who`, `MAIL who`, `NAME who` | the first that there is |
| `FIELD name who`, `PERSON who` | one thing; all of them, as `Name=value` |
| `FIND words`, `LIST [group]` | a line for each, with the number first |
| `COUNT`, `GROUPS`, `CHOSEN`, `SHOW who` | |
| `BIRTHDAYS [days]` | number, day, how old and the name, for the next 30 days or as many as you say |
| `ADD first last`, `SETFIELD name number value` | the answer is the number |
| `DELETE number`, `IMPORT path`, `EXPORT path` | |

*who* is a number, a name, or words that only one person has. The names of the fields are `First`, `Last`, `Company`, `Title`, `Groups`, `Birthday`, `Mobile`, `Phone`,
`WorkPhone`, `Fax`, `Mail`, `WorkMail`, `Web`, `Street`, `Town`, `Region`, `Postcode`, `Country`, the same five with `Work` before them, and `Note`.

```rexx
options results
address 'FCONTACT.1' 'ADDRESS Ann Smith'
if rc = 0 then say result
```

The port also knows what every program made with SpIDE does: `GET`, `SET`, `CLICK`, `MENU`, `KEY`, `TYPE`, `FORMS`, `CONTROLS`, `THEME`, `ERROR`, `VERSION`, `QUIT`.

## Building

`make` in this folder, with the spasm project beside it (or `make SPASM=/where/it/is`). `FCONTACT.PRG` is for every Atari, `FCON030.PRG` for a 68030 and up.
`make test` runs the tests on a simulated Atari. `FCONTACT.PRJ` opens in SpIDE on the Atari too.

## Known limits

Two mail addresses and four numbers for each person. Letters that the Atari does not have become a question mark, and are saved as one. A note has up to 240 letters.
**Tested in the simulator of the spasm project so far, not on an Atari; asking through STREX has not been tried with the real REXXD yet.**

MIT licence, see LICENSE.
