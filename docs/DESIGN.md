# Design

The look sits between the Atari desktop and the Mac: one menu bar, drives on the desktop and flat
blocks of colour, with the running program's name in the bar and folders that open in a window. All
the artwork, the font included, is drawn for this project (`assets/`).

## Desktop

Built. This picture is made by the program itself (`make pictures`).

![The desktop: a menu bar, the SD card and a row of programs](images/desktop.png)

- **The desktop is clear at first.** A window opens only when it is asked for.
- **The bar** has the K2 menu first, then the running program's name and its own menus: Applications, File and View.
  Everything can be done from there: start a program, open the card, open what is chosen, close the window.
- **The window** shows one folder. Its last row gives the whole name of what is chosen, and its size.
- **The rows of programs** are the first 14 in the Applications folder, and SuperBASIC. Those for children have a
  picture each, which `src/desk.c` finds by the name; any other has a window with an arrow.

![The desktop with all the programs for children](images/desktop-full.png)

![The Applications menu open on Games](images/menus.png)

RUN STOP, right, RETURN starts the first program. The Applications menu is made from the card. A folder with a `.pgz` in it is a program. A folder with
only folders in it becomes a submenu. Things not built yet are grey.

| Key | On the desktop | In a menu |
| --- | --- | --- |
| Arrows | Move the choice | Move; right opens a submenu |
| RETURN | Open or start it | Choose it |
| BS | Up a folder; from the top one, close the window | Close the menu |
| RUN STOP, or the Foenix key | Open the K2 menu | Close the menu |
| TAB | Window, programs, drive | |
| A letter | The next name that starts with it | |

The bottom line of the screen shows these keys, by the names printed on the K2's own keyboard. The kernel
calls some of them something else (RUN STOP is "break"), and those names never appear.

**The window moves:** View, then "Move the window", then the arrows, and RETURN when done. HOME puts it back. With a
mouse, drag its title bar.

With a mouse, a click chooses and a second click opens.

## Who is here

![The box that asks who is here, with three names and New](images/names.png)

The picture under the card is whoever is playing. RETURN on it, or K2 menu, Who is here, opens this box. A new child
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
