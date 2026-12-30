# Forge for the F256K2

A small desktop for the Foenix F256K2, for children from about 8 to 10 and anyone learning to program.
It starts when the K2 is switched on, and replaces the BASIC prompt with menus of games and applications, among them an editor for stories, SuperBASIC and Pascal.

![The desktop: a clean page and one menu bar, with the Games menu open on Educational](docs/images/desktop.png)

**Now:** the desktop works on a real K2. It shows the SD card, makes its menus from it, and starts any
`.pgz` program and SuperBASIC. Programs for children come first; the file commander, terminal
and compiler come after them.

## Try it

**From the card, once.** Copy `forge.pgz` to the SD card and type `/- forge.pgz` at the SuperBASIC prompt.

**For good, on a 256 KB flash cartridge.** Copy `forge-cartridge.pgz` to the card and start it the same
way. It asks first, replaces the first part of the cartridge, and checks what it wrote. DIP switch 1
must be off. Turn it on, or take the cartridge out, to get the BASIC prompt back.

**Over the USB debug port,** from a Mac or Linux: `make run` starts Forge without changing anything, and
`make cartridge` writes it to the cartridge.

The Games menu is open at the start. The arrows move and RETURN starts what is chosen. TAB goes to the next
menu, and RUN STOP closes it or opens it again. The bottom line of the screen always shows the keys. All of them are in
[the design](docs/DESIGN.md).

`make` also builds programs for children, in English and Bulgarian: **Paint**, **Spelling B**, **Sums**,
**Memory**, **Four in a Row**, **Typing**, **Drafts**, **Chess**, and **Turtle**, which draws what it is
told. The **[Editor](docs/programs/13-editor.md)** writes pages with bold and italic letters, and programs in colour.
**[Wi-Fi Test](docs/programs/17-post.md#milestone-0-wi-fi-test)** is for a parent: can this K2 send and fetch mail?
Copy the two folders in `build/card`, `Games` and `Applications`, to the card; `make card` does it on a Mac.

The menus are the folders on the card, so what kind of thing a program is, is where its folder lies:

```
Games/Platform/Snake/snake.pgz                 Games, Platform, Snake
Applications/Programming/Turtle/turtle.pgz     Applications, Programming, Turtle
```

A new kind is a new folder. A program straight in `Games` or `Applications` is found too.
Programs by others can wait in `f256k-community/card`, a folder beside this one, in the same way: `make card` takes them along.

## Build it

You need a C compiler, make, git and Python 3.

```
make toolchain      # once
make                # tests, then build/forge.pgz
make help           # the rest
```

## Documents

- [PRD](docs/PRD.md): what it is for and what it must do
- [Design](docs/DESIGN.md): how it looks and the keys
- [Architecture](docs/ARCHITECTURE.md): how it is built, and what the hardware taught us
- [Roadmap](docs/ROADMAP.md): what is done and what is next

## Licence

[Apache 2.0](LICENSE). Built with [oscar64](https://github.com/drmortalwombat/oscar64) and
[f256lib-oscar64](https://github.com/sdwfrost/f256lib-oscar64) (MIT). How to write to the cartridge's flash
chip was learned from [cartflash](https://github.com/rmsk2/cartflash) (MIT).

The letters are those of [SuperBASIC](https://github.com/FoenixRetro/f256-superbasic) for the F256 (MIT License, `assets/font-license.txt`); the Bulgarian
ones were drawn here to go with them.
