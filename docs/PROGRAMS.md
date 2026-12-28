# Programs for Forge

What a child finds in the Games and Applications menus ([which is where](DESIGN.md#desktop)). Each has its own requirements in `programs/`,
and the numbers are those of its page. Piano Coach and Xenon 2 are projects of their own.

| | Program | | State |
| --- | --- | --- | --- |
| 1 | [Names](programs/01-names.md) | Who is at the K2. Each child has a name and a picture, and every program keeps that child's own level and best results. | In Forge |
| 2 | [Spelling B](programs/02-spelling-b.md) | Words to spell in six ways, by ear and in crosswords among them, for one or two; 1,300 words in 12 topics, spoken in English and Bulgarian. | Version 1 played on the real K2; version 2 works in the emulator |
| 3 | [Sums](programs/03-sums.md) | Quick sums and times tables, at the child's own level. | Works in the emulator |
| 4 | [Drafts](programs/04-drafts.md) | The board game, against the K2 or each other. The board and the way of thinking are made here, and used again by Chess. | Works in the emulator |
| 5 | [Turtle](programs/05-turtle.md) | Drawing by giving orders. The step before BASIC. | Works in the emulator |
| 6 | [Chess](programs/06-chess.md) | Chess against the K2 or each other, from very gentle to hard. | Works in the emulator |
| 7 | [Calculator](programs/07-calculator.md) | Basic and Scientific, with one key between them. |  |
| 8 | [Paint](programs/08-paint.md) | A page to draw on, with tools, stamps and undo. | Works in the emulator |
| 9 | [Pixels](programs/09-pixels.md) | The bitmap editor: small pictures, dot by dot, for games. |  |
| 10 | [PETSCII editor](programs/10-petscii.md) | Pictures from characters, as on old home computers. |  |
| 11 | [Solitaire](programs/11-solitaire.md) | Klondike, the one most people know. |  |
| 12 | [Typing](programs/12-typing.md) | Finding the letters without looking, and a game with falling letters. | Works in the emulator |
| 13 | [Editor](programs/13-editor.md) | Stories and book reports, and programs in SuperBASIC and Pascal. | Works in the emulator |
| 14 | [Memory and Four in a Row](programs/14-two-games.md) | Two small games for two at one keyboard, and for the youngest. | Work in the emulator |
| 15 | [World](programs/15-world.md) | Where things are: countries, capitals and flags. |  |
| 16 | [Story](programs/16-story.md) | Adventures where the reader chooses, and which a child can also write. |  |
| 17 | [Post](programs/17-post.md) | Reports to a teacher, and letters only from people a parent has chosen. | Designed. [Wi-Fi Test](programs/17-post.md#milestone-0-wi-fi-test) passed on the real K2 |

## In which order

The first six were put in order on 24 December 2026; Drafts came before Chess because Chess uses its board, its keys
and its way of searching. After them, on the same day: first what the children will use right away, and what is for
programming last. Then the Editor moved up, because one program serves both book reports and programming.

1. Paint
2. Memory and Four in a Row
3. Typing
4. Editor
5. Running programs from the Editor
6. Solitaire
7. Calculator
8. World
9. Story
10. Pixels and the PETSCII editor
11. The other tools for programming, which are milestones 3 to 7 of the [roadmap](ROADMAP.md)

## What others have made

| Program | Others have made | What we do |
| --- | --- | --- |
| Calculator | Nothing found for the F256 | Build. Basic and Scientific, one key to switch |
| Solitaire | [Fallitaire](https://programmervsworld.itch.io/fallitaire): Pyramid, SuperBASIC, keyboard and joystick, made for the K2 | Try it, and ask its author. Build Klondike, the one most people mean |
| Chess | No F256 version found. [MicroChess](https://benlo.com/microchess/) (6502, 1976, MIT) is small but weak, and does not know every rule | Build, with levels from gentle to hard, and a hint |
| Drafts | Nothing found | Build first of the board games: the board and the thinking are then used by Chess |
| Pixels (bitmap editor) | [F256-GraphicToolkit](https://github.com/econtrerasd/F256-GraphicToolkit): sprites, tile maps, fonts, in SuperBASIC. Its licence is still to be read | Try it. Build a simple one for children, whose pictures SuperBASIC and Pascal can load |
| PETSCII editor | Nothing found | Build, on Forge's own character drawing. The symbols are drawn by us, not copied from Commodore |
| Spelling B | [Typing Star](https://github.com/clandrew/typestar) is near, but is a typing game | Build |
| Paint | Nothing found | Build, sharing its tools with Pixels: brush, line, box, circle, fill, spray, undo, save |

"Nothing found" means in the F256 wiki's software list, its game jams and a web search; much is only shared on Discord.

**Other people's programs** are offered only with their author's permission or a licence that allows it, with their
name on them. Until then Forge can say where to get them.

## One kit under all of them

Written once, with Names and Spelling B, and used by every program after it:

- Forge's boxes, menus and font, with a line of keys at the bottom
- Everything by keyboard; a mouse or joystick makes it nicer
- RUN STOP opens the menu, and its last choice goes back to Forge
- Drawing by the CPU, never by many small DMA copies (see ARCHITECTURE.md)
- Finding its own folder, loading and saving, and saying plainly when the card is missing
- English and Bulgarian words on the screen, from one table

They live in `programs/` in this repository, under the same licence; what they share is `programs/kit`.
