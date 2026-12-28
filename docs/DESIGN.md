# Design

The look sits between the Atari desktop and the Mac: one menu bar, drives on the desktop and flat
blocks of colour, with the running program's name in the bar and folders that open in a window. All
the artwork, the font included, is drawn for this project (`assets/`).

## Desktop

Built. This picture is made by the program itself (`make pictures`).

![The desktop: a menu bar with the Games menu open on Educational, and the SD card](images/desktop.png)

- **The desktop is clean.** There are no programs on it: only the SD card. A window opens only when it is asked for.
- **The bar** has the K2 menu first, then the running program's name and its own menus: Games, Applications, File
  and View. On the right are the name of whoever is playing, and the time.
  Everything can be done from there: start a program, open the card, open what is chosen, close the window.
- **The window** shows one folder. Its last row gives the whole name of what is chosen, and its size.
- **The Games menu is open at the start,** so the arrows and RETURN are enough to play.
- **The program that is chosen in a menu** shows its picture and name under the card. `src/desk.c` finds the picture
  by the name; any other program has a window with an arrow.

![The Applications menu open on Programming](images/menus.png)

![The desktop with no menu open: only the SD card on it](images/clear.png)

Both menus are made from the card: `/Games` and `/Applications` each hold a folder for each kind, and that one holds the
programs, each in a folder of its own.

| Menu | Kind | In it now |
| --- | --- | --- |
| Games | Action | Xenon 2 |
| | Board Games | Chess, Drafts, Four in a Row |
| | Educational | Piano Coach, Spelling B, Sums, Typing |
| | Platform | Gods, Prince of Persia |
| | Puzzles | Memory |
| Applications | Creativity | Paint |
| | Productivity | Editor |
| | Programming | Pascal, Turtle, and SuperBASIC, which is in the K2 itself |
| | Utilities | Update Forge, Wi-Fi Test |

A new kind is a new folder; nothing in Forge changes. There is room for 48 programs in 14 kinds. A program straight in `Games`
or `Applications`, without a kind, is found too. Things not built yet are grey.

| Key | On the desktop | In a menu |
| --- | --- | --- |
| Arrows | Move the choice | Move; right opens a submenu |
| RETURN | Open or start it | Choose it |
| BS | Up a folder; from the top one, close the window | Close the menu |
| RUN STOP, or the Foenix key | Open the Games menu | Close the menu |
| TAB | Window, or the card | The next menu in the bar |
| A letter | The next name that starts with it | The next choice that starts with it |

The bottom line of the screen shows these keys, by the names printed on the K2's own keyboard. The kernel
calls some of them something else (RUN STOP is "break"), and those names never appear.

**The window moves:** View, then "Move the window", then the arrows, and RETURN when done. HOME puts it back. With a
mouse, drag its title bar.

With a mouse, a click chooses and a second click opens.

## Who is here

![The box that asks who is here, with three names and New](images/names.png)

The name of whoever is playing is in the bar, beside the time. A click on it, or K2 menu, Who is here, opens this box. A new child
types a name and chooses one of eight pictures. What is kept, and where: [Names](programs/01-names.md).

## File commander

Not built yet: this is the design.

![Two panels side by side, with keys F1 to F8 along the bottom](images/design-files.png)

F2, F4, F6 and F8 are typed with Shift on the K2, so deleting takes two fingers.

## Editor

![The Editor with a short SuperBASIC program in large letters](images/editor-basic.png)

- One editor for pages, SuperBASIC, Pascal and plain text: [its own page](programs/13-editor.md) has the keys.
- Pages have bold, italic and underlined letters, and are RTF files.
- BASIC is shown without line numbers; saving adds them (see the PRD).
- Still to come: Help on a word, Run and Examples. This was [the first drawing](images/design-editor.png).

## Terminal

Not built yet: this is the design. It follows [zshell](https://github.com/zoul0813/zeal-zshell).

![The terminal, with a failed command and a red prompt](images/design-terminal.png)

## Colours

| Name | Value | Used for |
| --- | --- | --- |
| Ground | `#9cc3b2` | The desktop |
| Ink | `#101820` | Letters, outlines |
| White | `#ffffff` | Windows, menus, labels |
| Blue | `#1b3fa0` | What is chosen |
| Amber | `#ffc247` | Folders, key names |
| Red | `#b3261e` | Trouble |
| Pale | `#dcebe4` | Title bars |

## Words

Written for a ten-year-old: whole sentences, no codes, and what to do next when there is something to do.
"No file called numbers.pas", not "Error 4".
