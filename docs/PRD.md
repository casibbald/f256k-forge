# Forge for the F256K2: PRD

24 December 2026 · Charles Sibbald

## Summary

Forge turns the F256K2 into a machine you switch on and use. It boots to a small desktop, in a style between Atari and Mac, instead of the BASIC prompt, and from there you manage files, and write and run programs in SuperBASIC or Pascal.

It is for children from about 8 to 10 upwards, and anyone learning to program. They write in two languages. Anything more advanced, such as larger applications and tools, we build for them and supply ready to run.

It has five parts:

- **Desktop:** the first screen, with drives, folders and programs
- **File commander:** two panels for copying, moving and viewing files
- **Editor:** one simple place to write and run SuperBASIC and Pascal
- **Pascal compiler:** a one-pass compiler, written in C, that turns Turbo Pascal source into programs for the K2
- **Terminal:** a simple prompt for typed commands

Any standard `.pgz` program starts from the desktop or the commander. Forge runs on the K2’s existing kernel, so it is a new front end and toolset, not a new operating system.

It was first called Workbench, but that name is a registered trademark for Amiga system software.

## Goals and limits

Version 1 succeeds when a ten-year-old can switch on, open an example, change it and run it without help, in either language.

| Goal | Proposed measure |
| --- | --- |
| Boots straight to the desktop | Desktop usable within 3 seconds of the kernel starting it |
| Files are easy to manage | Copy, move, rename, delete and make a folder without typing a path |
| Runs existing software | Piano Coach and at least five other published `.pgz` programs start correctly |
| Edit, compile and run in one place | One key from source to running program; an error puts the cursor on the faulty line |
| Compiles original code | Hello worlds, sorting programs and short games, in the style of old magazine listings, compile with no source changes |
| Compiles quickly | 1,000 lines in under 15 seconds |

The two timing figures are targets to test in the first milestone, not measurements.

**Not in version 1:**

- Overlapping windows, or several programs running at once
- Networking or printing. [Post](programs/17-post.md) is the first idea for later
- Turbo Pascal 4 and later features: units, objects and the Borland graphics library
- Older F256 models; this is for the K2 only
- Other languages, including assembler and C

## The experience

Everything works from the keyboard, and a PS/2 mouse makes it nicer.

1. **Switch on.** The desktop appears: a menu bar on top, the Games menu open, and an icon for each drive.
2. **Open a drive or folder.** The file commander opens there, with a second panel beside it.
3. **Press Enter on a file.** A `.pgz` runs, a folder opens, and a `.pas`, BASIC, text or `.rtf` file opens in the editor.
4. **Write a program.** F5 runs it, in either language.
5. **Leave a program.** The desktop returns to the folder and file you left.

The look is clean and light: a menu bar, plain boxes, a few colours and one readable font. It uses the K2’s sharp text mode with our own character set, which allows a detailed 80-column desktop without a heavy graphics layer. The K2’s hardware pointer handles the mouse.

All icons, fonts and layouts are our own. The Atari and Mac desktops inspire the feel; they are not a source of artwork.

## Requirements

### Menus, drives and folders

The look sits between Atari and Mac, as the [screen designs](DESIGN.md) show.

- **From Atari:** one menu bar, drives on the desktop, flat blocks of colour and sharp edges
- **From Mac:** the running program’s name and its own menus in the bar, and folders that open in a window
- **K2 menu:** always first, with a System submenu
- **Games and Applications menus:** in the bar, the programs by kind; everything can be started and closed without a mouse
- **One folder window at a time;** the two-panel file commander handles copying and moving

| Folder on the card | What goes in it |
| --- | --- |
| Games | A folder for each kind (Platform, Educational and so on), and in it one for each program. The names are what the menu shows |
| Applications | The same: Programming, Productivity, Creativity, Utilities |
| Documents | Text and notes |
| Projects | Programs you write, in BASIC or Pascal, plus an Examples folder |
| System | Forge settings only |

- The SD card is C:. Floppy drives are A: and B:, shown only when connected.
- The kernel reads one SD card, and only its first partition. The K2’s internal card and any further partitions need extra driver work, so they are not in version 1.
- Files and Terminal are built in, so they appear in the menus even with no card. The Editor is a program on the card.
- Folder names may contain spaces, which must be tested with pexec in milestone 1.
- Deleting has no undo. A trash folder would need a full copy of every file, because the kernel cannot move files between folders.

### Terminal

The terminal follows [zshell](https://github.com/zoul0813/zeal-zshell), the Zeal 8-bit OS shell, and reuses its code where that fits.

- **Files:** `dir`, `cd`, `pwd`, `type`, `copy`, `move`, `ren`, `del` and `mkdir`; `ls`, `cp`, `mv`, `rm` and `cat` also work
- **Shell:** `help`, `history`, `which`, `echo`, `cls` and `desktop`
- The prompt shows the current folder, shortened when deep, and turns red after a failed command
- Up and Down go through the last 10 commands, and a half-typed line is kept
- Typing a program’s name runs it, from any folder
- Names with spaces go in quotes, and capitals never matter
- Errors are plain sentences, with a short beep
- A script is a text file of commands. One named `startup` in the System folder runs when the terminal opens

A program takes over the whole K2, so the terminal saves its history and current folder to the card before starting one. In version 1, a script ends when it starts a program.

| From zshell | What we do with it |
| --- | --- |
| Command history | Reuse the code; add saving to the card |
| Script runner, with run-if-it-worked and run-if-it-failed lines | Reuse the code |
| Line editing and prompt | Reuse the logic; rewrite the screen and keyboard calls |
| Built-in command table | Reuse the pattern |
| Status colours, error beep, shortened path | Copy the idea |
| Short lessons run from the prompt | Copy the idea, for a later version |
| Search path list | Replace with a search of the Games and Applications folders |
| No quoting, exact capitals, error codes | Change, as listed above |

### Desktop and program launcher

- Shows each connected drive, and no programs: they are in the menus
- Builds the Games and Applications menus from the card’s folders of those names: a folder for each kind, then one for each program
- Starts any standard `.pgz` through pexec, the loader already in the K2’s flash, and passes it a file name when needed
- Remembers the last folder and selection in a small settings file on the card
- Offers BASIC as a menu choice, so nothing is lost
- Says plainly when there is no card, or a file is not a valid program

### File commander

- Two panels, each on its own drive and folder; Tab switches between them
- Copy, move, rename, delete, make folder, and view as text or hex
- Several files can be marked for one operation
- Asks before overwriting or deleting, and shows progress on long copies
- Reports every read or write error; a failed copy never looks finished
- Shows file names and approximate sizes only, because the kernel gives a size in sectors and no dates

### Editor

- Edits SuperBASIC (`.bas`), Pascal (`.pas`), plain text (`.txt`) and pages with bold, italic and underlined letters (`.rtf`); the file’s ending decides which
- Four main keys: F1 Help, F3 Save, F5 Run and F7 Examples
- Large text by default, 38 letters across, with a switch to 76
- Colours for keywords, words in quotes and numbers
- F1 explains the word at the cursor in one sentence, with an example
- Errors are plain sentences, and the faulty line is highlighted
- BASIC line numbers are hidden, and added when saving (see below)
- Examples open as copies, so the originals cannot be spoiled
- Copy, cut, paste, undo, and find and replace; Turbo Pascal’s WordStar keys also work
- A list of the program’s procedures and functions, to jump to one, in both languages. Files are up to 60,000 letters, saved through a temporary file so a failed save keeps the old version

### BASIC without line numbers

SuperBASIC has named procedures (`proc` and `endproc`), functions (`fn`), and blocks for `if`, `while`, `repeat` and `for`. All of them work by name, so line numbers carry no meaning in a well-written program. SuperBASIC still needs a number on every line of a saved file, in rising order, and it has no command to renumber.

- The editor hides the numbers when it opens a file, and adds them in steps of 10 when it saves.
- Learners therefore see much the same shape in BASIC and in Pascal, which makes the second language easier.
- Our examples and help teach `proc`, not `goto` and `gosub`.
- A program that uses `goto`, `gosub` or `restore` with a number keeps its numbers in view, because there they matter.
- An error in “line 120” is shown at the right line of the editor, without the number.

### Running SuperBASIC

The SuperBASIC in the K2’s flash cannot be told which program to open: it always starts at its own prompt. Forge will therefore carry its own small build of SuperBASIC on the cartridge.

- It loads the program from memory, runs it, then waits for a key and returns to the editor. The source already has an unused load-and-run option to build on.
- After an error, it passes the line number back to the editor.
- Saved files also open in the normal SuperBASIC, so nothing is tied to Forge.

### Pascal compiler

The language is Turbo Pascal 3, the last version before units arrived. Later versions can follow if learners outgrow it.

| Stage | Language features |
| --- | --- |
| First | Integer, Byte, Char, Boolean, strings, arrays, constants; procedures and functions with recursion; all loops and `case`; screen input and output |
| Second | Records, sets, enumerated and subrange types, pointers with `New` and `Dispose`, text and typed files, include files |
| Third | Real numbers and the maths functions, and the remaining standard procedures |
| K2 extras | Simple calls for colour, sprites, sound and joystick, clearly separate from the standard language |

Version 1 needs the first stage only, and the K2 extras its games use. It proves the idea; the other stages follow once children have used it.

The example programs suit ages 8 to 10. Magazine listings are still under copyright, so we write our own in that style, or ask the owner first.

- Reads the source once and produces 65C02 machine code directly, with no separate linker
- Compiles to memory for a quick run, or to a `.pgz` that runs without Forge
- Stops at the first error, as Turbo Pascal did, and returns to that place in the editor
- Can check array bounds and number ranges while a program runs
- Also builds and runs on the Mac, so every language feature is tested automatically

Original programs that contain PC machine code, DOS or BIOS calls, or direct PC screen access will not compile unchanged. The compiler names the unsupported feature rather than failing obscurely.

## How it fits the K2

Forge lives on a 256 KB flash cartridge, because the kernel already starts a cartridge before BASIC. That needs no change to the K2’s own flash: remove the cartridge and the machine is stock again.

```mermaid
flowchart LR
    K["K2 kernel<br>starts the cartridge"] --> W
    subgraph W["Forge, on the cartridge"]
        D["Desktop"]
        F["File commander"]
        E["Editor"]
        P["Pascal compiler"]
    end
    W --> X["pexec<br>loads the .pgz"] --> R["Your program<br>has the whole K2"]
    R -- "exit or reset" --> K
    W <--> C["SD card: programs, projects, settings"]
```

A program gets the whole machine, so Forge does not stay in memory while it runs. The settings file is what makes the return feel seamless.

| What the K2 gives us | What it means for the design |
| --- | --- |
| Kernel checks the cartridge, then its own flash, for the first valid program | Boot switch 1 must be off; with it on, the kernel skips the cartridge |
| A program sees about 48 KB at a time, in 8 KB blocks | Desktop, commander, editor and compiler are separate modules, swapped in as needed |
| 2 MB of fast memory, of which a program gets 512 KB with the core and kernel a K2 comes with, and 256 KB per cartridge | Room for source, compiled code and all four modules, but only through swapping. What needs more: step 8 of the [roadmap](ROADMAP.md) |
| Kernel handles FAT32 files, folders, keyboard and mouse. The K2’s keyboard has no plain Esc key (it is SHIFT with RUN STOP) | We write no disk drivers. RUN STOP opens the menu, as well as Esc |
| Kernel has no current folder | Forge keeps full paths itself |
| Rename works only within a folder | A move to another folder is a copy, a check, then a delete |
| 65816 processor starts in 6502-compatible mode | Compiled programs target 65C02 instructions that both processors share |

Forge is written in C with oscar64, the toolchain already proven on Piano Coach.

Sources: [microkernel documentation and boot code](https://github.com/FoenixRetro/f256-microkernel), [pexec](https://github.com/FoenixRetro/f256-pexec), [K2 specifications](https://c256foenix.com/f256k2/).

## Milestones

Each milestone is usable on its own, and the riskiest questions come first.

1. **Prove the foundations.** On the real K2: start from the cartridge, swap code modules, launch a `.pgz`, and return to the same place. Measure boot time.
2. **Desktop and launcher.** Boots to the desktop and starts Piano Coach. This already replaces the BASIC prompt.
3. **File commander.** All file operations work, including full-card and card-removed errors. The terminal uses the same code, so it arrives here too.
4. **Editor.** Edits and saves a 64 KB file reliably, and runs SuperBASIC programs with F5. This is the first version a child can use to program.
5. **Compiler, first stage.** Runs on the Mac first, then on the K2. A simple text game compiles and plays.
6. **Edit, compile and run.** One key from the editor, with errors shown at the right line.
7. **Compiler, second and third stages.** After version 1: a wider set of original Turbo Pascal 3 programs.

**State on 24 December 2026:** a real K2 now starts from the cartridge straight into the desktop, which reads the card, builds the menus from it, and starts Piano Coach and SuperBASIC. Still to do in milestones 1 and 2: swapping modules, returning to the same folder, and trying a mouse by hand.

Compiler work on the Mac can start at any time, because it does not depend on the desktop.

## Risks

| Risk | Response |
| --- | --- |
| The compiler is too large: Turbo Pascal 3 fitted editor, compiler and runtime in about 39 KB of hand-written assembly, and C will be bigger | Split it into swapped modules, and check size at every stage |
| Compiling is slow on the K2 | Measure early; rewrite only the slowest parts in assembly |
| Some programs do not exit cleanly | The K2’s reset always leads back to the desktop |
| Swapping modules causes hard-to-find crashes | One small, well-tested switching routine, proven in milestone 1 |

## Reuse and licences

- **pexec** (MIT) is already in flash, so Forge calls it rather than replacing it.
- **[SuperBASIC](https://github.com/FoenixRetro/f256-superbasic)** (MIT) is used as our own small build, with its authors credited.
- **Zeal’s [zshell](https://github.com/zoul0813/zeal-zshell) and [coreutils](https://github.com/zoul0813/zeal-coreutils)** (Apache 2.0) supply code for the terminal and file commands. We keep their licence and credit the authors in the source and on the About screen.
- **f/manager** is GPLv3. Copying its code would put Forge under the GPL, so the commander is written from scratch.
- **Turbo Pascal** is a reference for behaviour only. No Borland code, decompiled code or manual text goes into the project.
- **[k2lib](https://github.com/cmassat/k2lib)** (MIT) replaces the kernel, so Forge itself cannot use it. It suits the larger games and tools we build for the children, which take the whole machine. It needs a K2 with the 65816 processor.

## Open decisions

- [ ] **How does this relate to PascalOS and SuperPascal?** Proposal: Forge is the shortest path to something working, and SuperPascal stays a separate, richer language.

**Decided on 24 December 2026:** the name is Forge, the licence is Apache 2.0, a flash cartridge is in the K2, and version 1 is only what proves the concept.

To confirm before a release: k2lib’s author reports that programs built with oscar64 may be distributed without any requirements, citing [the compiler’s author](https://github.com/drmortalwombat/oscar64/issues/399).
