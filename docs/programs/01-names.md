# 1. Names

Who is at the K2. Each child has a name and a picture, and every program keeps that child's own level and best results.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

## How it goes

1. The desktop shows a picture and a name under the card. The first time it says "Who is here?".
2. RETURN on it, or K2 menu, Who is here, shows everybody.
3. Choose yourself, or New: type a name, then choose a picture.
4. Every program started after that knows who is playing.

## Version 1

- Up to 8 children, names of up to 10 letters, 8 pictures drawn for Forge
- The one chosen last is still chosen after the K2 has been off
- Taking a name off the list, after asking; that child's results go with it
- No passwords, birthdays or anything else about a child is asked for or kept
- Without a card, or without choosing, everyone is a guest: programs work, and keep nothing
- A small library for programs (`src/names.c`): who is here, and loading and saving that child's results

## Later

- Names in Cyrillic, when the font has the letters (with Spelling B)
- A page with a child's results from all programs
- Changing a name or picture

## On the card

- `System/names.txt`: plain text, one line for each child: a number, a picture, a name
- `System/<number>-<program>.txt`: that child's results. Numbers are never used again, so a new child cannot get an old one's results

## Finished when

- Two children keep separate levels in Spelling B on the real K2
- Pulling the card out never loses more than the last game
- A damaged `names.txt` gives a guest, not a crash
