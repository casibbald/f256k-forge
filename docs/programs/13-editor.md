# 13. Editor

One place to write: stories and book reports, SuperBASIC and Pascal.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![A page about whales](../images/editor-page.png)

**State:** version 1 works in the emulator, in English and Bulgarian. Not yet tried on a real K2. It runs Pascal
programs; SuperBASIC ones come later. The code is in [`programs/editor`](../../programs/editor).

## How it goes

1. Choose what to write: a page, a plain text, a BASIC program or a Pascal program. Or go on with the last one.
2. Type. CTRL S asks for a name the first time, and puts it in the right folder.
3. From then on it saves by itself, 45 seconds after a change.
4. RUN STOP opens the menus. Every command that has a key shows it there.

In Forge, RETURN on a `.rtf`, `.txt`, `.bas` or `.pas` file opens it here.

![A program, with a menu open](../images/editor-menu.png)

## Version 1

- Pages have bold, italic and underlined letters, seen as they are, and a count of words
- Programs have colours for their words, numbers, quotes, remarks and the names of procedures. A new line starts as far in
  as the one before
- Programs and plain text in small, crisp letters, 72 in a line and 54 lines at once; CTRL K gives large ones. Written pages always have large letters, 36 in a line, because only those can be bold or italic
- Choose with SHIFT and the arrows; cut, copy and paste, also between two files; find; go to a line
- Undo, many steps back
- English and Bulgarian letters, on the phonetic keys or those of the Bulgarian typewriter
- Up to 60,000 letters

| Keys | |
| --- | --- |
| CTRL N, O, S | New, open, save (also F3) |
| CTRL Z, X, C, V, A | Undo, cut, copy, paste, choose everything |
| CTRL F, G, L | Find, find the next one, go to a line |
| CTRL B, I, U | Bold, italic, underlined |
| CTRL K, T | Large or small letters; English or Bulgarian |
| CTRL R | Run a Pascal program (also F5) |
| CTRL H | The tutor, beside a Pascal program |
| CTRL and arrows | A word left or right, a screen up or down |

![Pascal in small letters](../images/editor-small.png)

## Running a program

F5 or CTRL R, as in Turbo Pascal. The program is saved first when it has a name, then compiled and run. Any key leads back to
the text, at the place where one was; RUN STOP stops a program. When something is wrong, the caret stands at the mistake and the
line below says in a sentence what it is, until it is put right.

"Make it a program", in the menu, puts it on the card as a program of its own: `stars.pas` becomes Applications, My programs,
Stars in Forge.

The compiler is our own, [f256k-pascal](https://github.com/casibbald/f256k-pascal): `make` there, then copy its
`build/card/Applications/Programming/Pascal` to the card. The Editor finds `pascal.k2` in it.

## The tutor, a trial

![The tutor beside a program](../images/editor-tutor.png)

CTRL H, or "Ask the tutor" in the menu Program, puts a panel beside a Pascal program. The child asks there, and gets help to
think, not a finished program. RUN STOP leads back to the program with the panel still there, also while it runs and
after; CTRL H closes it.

**It only pretends as yet,** and says so. The answers are fixed: `programs/editor/tutor_says.txt` has them, and the words by which it
knows what a question is about. Each time the same is asked, it goes one step further, from a question to a small example about
something else. "More" or "I still do not get it" are enough. This is to see whether such a panel is good to use; what a real
tutor would need is in [f256k-pascal](https://github.com/casibbald/f256k-pascal/blob/main/tutor/PLAN.md). It would take the place of `pretend_answer()`
in `programs/editor/tutor.c`.

## BASIC without line numbers

They are hidden when a program is opened, and written in steps of 10 when it is saved, so SuperBASIC reads it as it is.
A program that uses `goto`, `gosub` or `restore` with a number keeps its numbers in view.

## Later

- **Run** for SuperBASIC
- F1 explains the word at the caret; examples; a list of the procedures
- Replace, larger headings, pictures from Paint
- Spelling help, from Spelling B's words

## On the card

- `Documents/<name>.rtf`: a page. Word, Pages and LibreOffice open it, and most of what they write can be read here
- `Documents/<name>.txt`: plain UTF-8
- `Projects/<name>.bas` and `.pas`
- `System/<number>-editor.txt`: the last file, and the settings

A file with something the Editor cannot keep, such as pictures or tables, is never written over: it asks for another name.
Each save goes to `<name>~` first, so that switching off in the middle leaves the old one.

## Finished when

- Switching off in the middle of a sentence loses at most the last minute
- A child writes a book report with it, and it is printed on another computer
