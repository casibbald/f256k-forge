# Architecture

## The parts

```mermaid
flowchart TB
    main["main.c<br>events: keys, mouse, clock"] --> desk["desk.c<br>what is open, chosen and drawn"]
    desk --> card["card.c<br>listings, paths, programs"]
    desk --> ui["ui.c<br>boxes, bars, labels"]
    card --> plat["plat.h"]
    ui --> plat
    plat --> k2["plat_k2.c<br>the F256K2"]
    plat --> host["tests/plat_host.c<br>a pretend screen and card"]
```

`card.c`, `ui.c` and `desk.c` are plain C99 and know nothing of the K2. They reach it through the nine
functions in `plat.h`. The tests give them a pretend machine, which also draws the pictures in these
documents.

`desk_key()` and `desk_click()` return what the machine must do (start a program, start BASIC,
restart). Only `main.c` does it.

## Memory

| Addresses | Used for |
| --- | --- |
| `$0100`-`$0177` | What the next program is told: its loader's name, its path, a file to open, and pointers to them. Below the stack, where no program loads |
| `$0280`-`$9FFF` | The program: code, font, icons, variables and stack. About 26 KB of 40 KB is used |
| `$A000`-`$BFFF` | The large tables: the open folder, the programs, the open menus |
| `$C000` up | The K2's registers and kernel |

Later parts (commander, compiler) will be modules swapped in from the cartridge.

The Editor needs more, and sees it through the 8 KB at `$A000` (`programs/kit/sheet_k2.c`):

| Addresses in the whole memory | Used for |
| --- | --- |
| `$014000` | The paper: 42 x 32 letters, as a tile map. The chip begins with the second column when tiles are 8 x 8 |
| `$01C000` | Its icons, packed. The program loader puts them there (`tools/pgz_split.py`), to be unpacked at the start; Turtle has this too |
| `$020000`-`$03FFFF` | The large letters, eight sets: with bold, italic and a line, or in eight colours |
| `$040000`-`$05FFFF` | The text, and how each letter looks. The gap in it is where the caret is, so typing moves nothing |
| `$060000`-`$06FFFF` | What was copied |
| `$070000`-`$07BFFF` | What undo needs |
| `$07C000`-`$07FFFF` | The tutor's panel, a program of its own (`programs/editor/tutor_main.c`): the Editor has it at `$8000` for as long as it does something, and its own memory there meanwhile not |

- What is in the tables at `$A000` must not be given to anything that looks through there.
- It is made with `-Os`, or it would not fit: a few hundred bytes are left. The next thing for it must be a program of its own.

## The cartridge

```mermaid
flowchart LR
    reset["Reset"] --> kernel["Kernel<br>finds the header"] --> loader["Loader<br>block 0, at $A000"]
    loader -- "a program waits<br>from the USB cable" --> xdev["xdev<br>in the K2's flash"]
    loader -- "no" --> copy["Copy the blocks after it<br>into memory"] --> forge["Forge"]
```

- Forge runs from memory, never from the cartridge, because the graphics chip reads the icons there.
- The K2's `xdev` starts what is sent over the USB cable, but the cartridge gets its turn first. So the
  loader looks for `xdev`'s mark at `$0080` and hands over. Without this, `make run` would stop working.
- Forge lies in blocks 0-3, then 8-11 and so on, never in one that needs the address line A15. On 25 December that line of our
  cartridge stopped working after a move, and blocks 4-7 showed 0-3 again. `make cart-info` shows such a thing.
- The installer clears the header first and writes it last. If it is cut off, the K2 skips the cartridge.
- `make test-cart` runs the installer and the loader on a simulated 6502 with the K2's memory map and the
  flash chip.

## What a program can count on

- **Its own path.** The loader passes on what Forge gave it: `argv[0]` is, say, `Games/Action/Xenon 2/xenon2.pgz`, so
  a program can find its files in its own folder.
- **Programs that want the K2 to themselves.** `tools/big_program.py` makes a pair of files from such a `.pgz`: a small
  loader of our own under the program's name, and the program, packed, as `.big` beside it. While it loads, the screen
  shows how to play. Then the K2 is as after a cold start, without its kernel. For programs that read the keyboards as
  the cc8b games do, RUN STOP held for a second leaves them (`tools/bigload/wayout.s`): the K2 starts afresh, with Forge.
  A program that reads a card of its own by the number of the sector can have that card as a file, `NAME.dat`
  (`tools/bigload/carddata.s`). `ca65` and `ld65` (cc65) build it.
- **512 KB, and no long addresses.** On the core a K2 comes with (machine ID `$11`), the 65816 is there, but its long
  addresses all end in bank zero: `lda $010000` reads `$0000`, and `sta $010000` changes the memory map. Memory above
  64 KB is only to be had 8 KB at a time through the map, and there are 512 KB of it. Tried on the real K2, 28 December.
  The emulator `k2emu --core1x` allows more, so a program that runs there need not run on the K2.
- **An unread answer.** The loader leaves the kernel's "file closed" for the program file unread. A program that
  waits for an answer about its first file must skip it.
- **No DMA for small copies.** Many small transfers by Vicky's DMA can stop a real K2 for good; emulators do not show
  it. Piano Coach and Xenon 2 draw with the CPU instead (`src/f256k_draw.c` in Piano Coach).
- **A file to open.** `argv[1]`, when it was started by opening a file. Only the Editor is, so far.
- **Its own folder.** `argv[0]` is the program's path, so its files are beside it.
- **Keys while the card is busy.** They are lost, and a CTRL let go of then seems to be held for ever. Programs with
  `PROG_KEYS` keep them for later (`programs/kit/kit_k2.c`).
- **Its files.** `plat_open()`, `plat_read()` and `plat_shut()` read a file of any length, a piece at a time.
- **Who is playing.** `src/names.h`: `names_load()` gives the children and who is here now; `names_file()` the path of
  that child's results for a program. Forge throws those files away with the name.
- **The way back.** Restarting the K2 through the kernel (`restart()` in `main.c`) starts Forge again.

## The screen

- 80 x 60 characters of 8 x 8 dots, over sprites. The font goes in font set 1, so set 0 stays as the
  kernel left it for other programs.
- The bars at the top and at the bottom are two rows high, and their letters stand between the two, with room on both
  sides. A cell cannot be moved, so `src/plat_k2.c` makes the upper and the lower part of such a letter as characters of
  their own, in places where the font has nothing or the same shape twice. There are 80 places, and the fullest screen
  that is known needs about 75.
- Icons are sprites of 32 x 32 dots, two screen dots each. The middle 24 x 24 is the picture and takes
  6 x 6 characters. They are packed in the program, a byte for up to 16 dots of a colour, and unpacked to `$010000`.
- Paper colour 0 is see-through. Any other covers the icons, so windows and menus hide what is under
  them without the icons being moved.

## What the real K2 taught us

Found on hardware on 24 December 2026, with MicroKernel 19/02/25. None of it showed in the pretend machine.

| What happens | What we do |
| --- | --- |
| Free space comes in kilobytes, though the kernel's documents say sectors | `plat_free_kb()` |
| The kernel fills in answers behind the compiler's back, so a plain variable read as zero | Answers go into a `volatile` buffer |
| Where see-through paper meets opaque paper, one dot of paper colour 0 or of the ground shows | Icons have an edge of 4 dots; the cells beside them are drawn as letters; paper 0 has the ground's colour |
| Without a border, the K2 sends the background's colour between the lines of the picture too. A Samsung television took it for black: Forge was all white, Piano Coach blue. A capture device did not mind (25 December) | The border is on, black, and 0 wide. Nothing is lost at the edges. `make screen-test` and `make colour-test` show what a television does |
| Writing our own mouse picture made a black square | The kernel has already put one there: leave it |
| A folder and an empty file look the same: both have a size of 0 | A folder, unless its name ends like a file's, such as `.dat` |
| The keyboard has no plain Esc key, and no key marked Break: that is RUN STOP | RUN STOP and the Foenix key open the menu |
| The kernel's Yield waits for the next interrupt, about 1/60 second | Never count loops to measure time: ask for the timer |
| The USB debug port cannot see the cartridge: it reads as zeros | `make cart-info` asks from the K2 itself |
| The card slot has a spring: a card that is not pressed in until it catches is not felt, and Forge says "No card" | `make slot-test` shows what the slot says, again and again |
| Asking the debug port for 2 KB at once stops it, with the processor paused, until a reset | Read at most 1 KB at a time |
| The library's f256Reset() does not restart a K2: it runs the same program again, or jumps to nothing | restart() in main.c: put the kernel's block $7F at $E000 and jump through $FFFC |
| Only one listing can be open on a drive | Programs are found one folder at a time |

## The network

`programs/kit/net.h`: which networks there are, join, connect encrypted, send, read, close. `net.c` speaks the Wi-Fi module's
language (WizFi360, "AT" commands), `net_k2.c` is its wires.

| Address, in I/O page 0 | |
| --- | --- |
| `$DD80` | Control. 0 is what the examples write |
| `$DD81` | The next byte, both ways |
| `$DD82`, `$DD83` | How many bytes have come. We take only 12 of the 16 bits to be good, as with the MIDI chip, which is built alike |
| `$DD84`, `$DD85` | How many are still to go |

- 115,200 baud is a byte every 550 cycles or so. There is no way to say "wait": what is not fetched in time is lost.
- Each call waits until it is done. It watches RUN STOP, and tells the program four times a second (`net_waits()`).
- On the real K2 all of it worked at the first try (25 December 2026, firmware 1.1.1.8). What it does differently one day belongs here.

## The compiler

oscar64, built from the `f256k-support` branch. It has quirks:

- It crashes on a variable or a function named like a struct (`struct menu menu`), also one in a library: the kernel's
  has a `struct call`.
- A macro with empty brackets (`#define nothing() 0`) spoils the line it is used in.
- `sizeof` needs brackets, and `x ? pointer : 0` needs `NULL`.
- It works out what values a number can have, and has got that wrong: a comparison that is sometimes true became "never".
  A small table instead of the comparison helped.
- It has put nothing on the board where `board[*at++]` and then `board[*at]` in a loop did it; a number instead of the
  pointer worked.
- It has made one call of two that differ in the order of what they are given, and mixed that up. `__noinline` on the
  function that is called helps.
- It has left out part of a function: three calls in a row that differed in one small sum (`y - 1`, `y`, `y + 1`).
  `make test-k2` finds such things.
- It has crashed on a tiny function that filled a small array and passed it on, and made wrong code for long `||` chains.
  When it crashes, `python3 tools/blame.py programs/turtle` empties functions until it stops, and names those.
- It has left out what does not change in the first of two loops that call the same function. One loop for both helped.
- It has never finished with a function, saying "locked in infinite loop". The Makefile stops it after two minutes; a loop
  put into a function of its own helped.
- It has made a constant 0 of `return ROOM - used >= n` after an `if` with the same sum.
- It moves reads of the K2's registers past a change of what is seen at `$C000`: the answer of the hardware's multiplier
  was read when it was no longer there. Do such things in a function of their own.
- Use its default optimisation; other programs found `-O2` and `-Os` making wrong code. The Editor uses `-Os`, and is
  held to `make test-k2` and `make test-random`.

`scripts/deps.sh` fetches it, the hardware library and the uploader at fixed versions.

## Testing

`make test` tries everything on this computer. `make test-k2` takes the programs exactly as they go on the card, runs
them on a simulated 6502 with the K2's screen, sprites and kernel calls (`tests/k2_sim.py`), presses the same keys
in both, and compares every screen, and the saved files at the end. It finds code that the compiler made wrong.
`make test-random` does the same with random keys, and has found what neither the tests nor playing had.

Wi-Fi Test has a pretend module on the simulated K2 instead (`tests/wifi_sim.py`), as slow as the real wire. `make test-wifi` gives that
module real connections, made by this computer. No mailbox and no password is needed for it.

- `make test` runs every key, menu and click against the pretend machine, then 200,000 random ones, and
  checks that nothing is drawn off the screen. Memory errors stop the tests.
- The [FoeniJS](https://www.white-flame.com/foenijs/) emulator runs the K2's real kernel and takes real
  keys. To try the cartridge there, put `build/forge-cartridge.bin` in its memory at `$100000`
  (`foenixMachine.ram`, from the browser's console) and reset. The K2 here has the kernel of 19 February 2025,
  which is in [f256-firmware](https://github.com/FoenixRetro/f256-firmware) at commit `3d4c793`.
- `make try KEYS='stop down right'` builds a copy that presses those keys itself, one a second, and
  starts it on a K2 over the USB cable. It changes nothing on the card or in flash.

## k2lib

[k2lib](https://github.com/cmassat/k2lib) is a C library for the K2 with fast graphics, sound and its own
card driver. It takes the place of the kernel, and Forge needs the kernel: for the program loader, for
SuperBASIC, and to rename files and make folders, which k2lib cannot. So Forge does not use it.

It is a good base for larger programs that run *from* Forge. It needs a K2 with the 65816 processor;
whether this one has it is still to be checked.
