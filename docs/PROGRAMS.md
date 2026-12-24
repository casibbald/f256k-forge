# Programs for Forge

What a child finds in the Applications menu. The first eight were asked for on 24 December 2026; the rest are
proposals. Nothing here is built yet, except Piano Coach and Xenon 2, which are projects of their own.

## The eight

| Program | Others have made | What we do |
| --- | --- | --- |
| Calculator | Nothing found for the F256 | Build. Basic and Scientific, one key to switch |
| Solitaire | [Fallitaire](https://programmervsworld.itch.io/fallitaire): Pyramid, SuperBASIC, keyboard and joystick, made for the K2 | Try it, and ask its author. Build Klondike, the one most people mean |
| Chess | No F256 version found. [MicroChess](https://benlo.com/microchess/) (6502, 1976, MIT) is small but weak, and does not know every rule | Build, with levels from gentle to hard, and a hint |
| Drafts | Nothing found | Build first of the board games: the board and the thinking are then used by Chess |
| Pixels (bitmap editor) | [F256-GraphicToolkit](https://github.com/econtrerasd/F256-GraphicToolkit): sprites, tile maps, fonts, in SuperBASIC. Its licence is still to be read | Try it. Build a simple one for children, whose pictures SuperBASIC and Pascal can load |
| PETSCII editor | Nothing found | Build, on Forge's own character drawing. The symbols are drawn by us, not copied from Commodore |
| Spelling B | [Typing Star](https://github.com/clandrew/typestar) is near, but is a typing game | Build. See below |
| Paint | Nothing found | Build, sharing its tools with Pixels: brush, line, box, circle, fill, spray, undo, save |

"Nothing found" means in the F256 wiki's software list, its game jams and a web search; much is only shared on Discord.

**Other people's programs** are offered only with their author's permission or a licence that allows it, with their
name on them. Until then Forge can say where to get them.

## One kit under all of them

Written once, with the Calculator, and used by every program after it:

- Forge's boxes, menus and font, with a line of keys at the bottom
- Everything by keyboard; a mouse or joystick makes it nicer
- RUN STOP opens the menu, and its last choice goes back to Forge
- Drawing by the CPU, never by many small DMA copies (see ARCHITECTURE.md)
- Finding its own folder, loading and saving, and saying plainly when the card is missing
- English and Bulgarian words on the screen, from one table

They live in `programs/` in this repository, under the same licence.

## Spelling B

- **It is played like Hangman** (asked for on 24 December 2026). The word is a row of empty places, with a clue: the
  sentence with a gap, and later a picture or the word spoken. The child picks letters.
- Instead of a gallows, something kinder: a bee on its way to a flower. Each wrong letter blows it back a step.
- All the letters stand on the screen, 26 or 30, and grey out once used. They are picked with the arrows and RETURN, or
  typed. So Bulgarian needs no Cyrillic keyboard, and no letters on the keys.
- Two ways to play, with the same words:
  1. **Guess**: Hangman itself. It teaches which letters a word has.
  2. **Spell**: the letters must come in order, from the first. It teaches the spelling. The word is heard, or
     shown for a moment and then hidden.
- A word that went wrong comes back later in the same game.
- The K2 can play recorded sound from the card, so words can be spoken by a real person. Guess needs no recordings.
- A language is a folder: `words.txt` (UTF-8: level, word, a sentence with a gap; its first line lists the alphabet), and `sounds/` for recordings. A new
  language needs no programming, as long as the font has its letters.
- Bulgarian needs Cyrillic letters in the font. For those who type, the keys are phonetic: A for А, B for Б.
- Our own short lists, a few hundred words at three levels, rather than a dictionary: the free Bulgarian ones
  hold every form of every word, and are not made for children. A native speaker checks them.

## Order

1. **Calculator**, and the kit. Its decimal arithmetic is written so that Pascal's `real` can use it later.
2. **Spelling B**
3. **Drafts**, then **Chess**
4. **Paint**, then **Pixels** and the **PETSCII editor**, which share its tools
5. **Solitaire** (Klondike)

## What else a child needs: proposals

| Program | Why |
| --- | --- |
| **Turtle** | Drawing by giving orders: forward, turn, repeat. The step before BASIC |
| **Sums** | Times tables and quick sums, at the child's own level |
| **Typing** | The letters, and where the fingers go; Latin and Cyrillic |
| **Writer** | Stories and letters in large type. The editor of milestone 4, with another face |
| **Memory and Four in a Row** | For two at one keyboard, and for the youngest |
| **World** | Flags, capitals and where countries are; a data file, like Spelling B |
| **Story** | Choose-your-own adventures, which a child can also write, in a text file |
| **Names** | Each child picks a name and picture; levels and best results are kept for each |

Names is not a program so much as part of the kit, and should come early: adding it later means changing them all.
