# Roadmap

Each step can be used on its own. Programs for children (at the end) come first now; steps 3 to 7, for programming, after
them.

## 1. Foundations: part done

- [x] Start a `.pgz` and SuperBASIC from Forge, on a real K2
- [x] Load Forge over the USB cable, with keys pressed by itself for tests
- [x] Start from the flash cartridge at power-on, on a real K2
- [x] The folder without a name: a real, empty entry on the card whose name is character 1, shown as ?. What made it is not known
- [ ] Swap a module in and out from the cartridge
- [ ] Come back to the same folder after a program (needs the settings file)
- [ ] Try a folder name with a space in it, such as `Piano Coach`, with the K2's loader

## 2. Desktop: done, but for hands

- [x] Menu bar, menus and submenus
- [x] Folder window from the real card
- [x] Games and Applications menus made from the card, by kind
- [x] A clean desktop: no programs on it, and the name of who is here in the bar
- [x] Keys shown on the screen, by the names on the keyboard
- [x] A window that moves
- [ ] Try a PS/2 mouse by hand
- [ ] Set the clock

## 3. File commander and terminal

- [ ] Copy, move, rename, delete, make folder, with every error shown
- [ ] Settings file, which also finishes step 1
- [ ] Terminal, with zshell's history and script code

## 4. Editor, and SuperBASIC with F5

- [x] Edit, save, large and small letters, colours
- [x] Pages with bold, italic and underlined letters
- [x] BASIC without line numbers
- [x] RETURN on a file in Forge opens it
- [ ] List of the procedures
- [ ] Our own small SuperBASIC, which runs the program it is given
- [ ] Help on a word, and the examples

This is the first version a child can program with.

## 5. Pascal compiler, first stage

- [x] On the Mac first, with a test for every language feature
- [x] Then on the K2: [f256k-pascal](https://github.com/casibbald/f256k-pascal), in the emulator so far

## 6. Edit, compile and run

- [x] F5 for Pascal; errors at the right line (in the emulator; not yet on a real K2)

Version 1 ends here: hello worlds, sorting programs and short games for ages 8 to 10.

## 7. Later: the rest of Pascal

- [x] Records, sets, pointers and real numbers
- [x] Files, include files, pictures, sprites, sound, joystick; finished programs as `.pgz` (in the emulator; not yet on a real K2)
- [ ] SuperPascal, as far as one pass on a K2 goes: [the plan](https://github.com/casibbald/f256k-pascal/blob/main/docs/SUPERPASCAL.md)
- [ ] A wider set of original Turbo Pascal 3 programs

## 8. When a program can use all 2 MB

With the core a K2 comes with, a program gets 512 KB. The core Core2x opens all 2 MB. In the emulator today's kernel starts
on it, so this can be made and tried there. On a real K2 it waits for that core, and it holds up nothing above.

- [ ] Forge, its programs and the start from the cartridge, tried with that core, unchanged
- [ ] Forge stays in memory while a program runs, so the way back takes no loading and leads to the same folder
- [ ] Editor: colours for Pascal's newer types (`longint`, `cardinal`, `Q8.8`), for which its program has no room left.
      Shorter code there could bring this one earlier
- [ ] Editor: undo with more than 24 KB, copying more than 24 KB at once, texts longer than 60,000 letters
- [ ] Editor: the looks of a written page and Pascal side by side, instead of one in the place of the other
- [ ] Editor: help on a word and the tutor always there
- [ ] Pascal: `ansistring`, `unicodestring`, dynamic arrays and the rest of
      [its own list](https://github.com/casibbald/f256k-pascal/blob/main/docs/TODO.md)
- [ ] Larger games, and pictures kept ready instead of made or loaded while one plays

More memory does not widen what the processor sees at once: 64 KB. The Editor's own code gets more room only by being
divided into parts that take turns.

## Programs for children

Beside the milestones above: [PROGRAMS.md](PROGRAMS.md) has the list, what exists already, and the order.

- [x] Names: who is at the K2
- [x] Typing: tried in the emulator; still to try on a real K2, and to have the Bulgarian read
- [x] Memory and Four in a Row: played in the emulator; still to try on a real K2, and to have the Bulgarian read
- [x] Paint: tried in the emulator; still to try on a real K2 with a mouse, and to have the Bulgarian read
- [x] Chess: tried in the emulator; still to try on a real K2, and to have the Bulgarian read
- [x] Turtle: tried in the emulator; still to try on a real K2, and to have the Bulgarian read
- [x] Drafts: played in the emulator; still to try on a real K2, and to have the Bulgarian read
- [x] Sums: played in the emulator; still to try on a real K2, and to have the Bulgarian read
- [x] Spelling B: played in the emulator; still to try on a real K2, and to have the Bulgarian words read
- [ ] SuperBASIC: an `EXIT` command ([proposal](SUPERBASIC-EXIT.md)); until then `/forge`
