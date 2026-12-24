# 5. Turtle

Drawing by giving orders. The step before BASIC.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![A tree](../images/turtle-tree.png)

**State:** version 1 works in the emulator, in English and Bulgarian. Not yet tried on a real K2. The code is in
[`programs/turtle`](../../programs/turtle): `logo.c` is the language, `turtle.c` the turtle and the screen. The page
it draws on is in `programs/kit`, for Paint to use too.

## How it goes

1. A turtle sits in the middle of the page. Below is one line to type on.
2. `forward 50`, `right 90`: it moves, and draws.
3. `repeat 4 [forward 50 right 90]` makes a square.
4. `to square` opens a box to write in, and teaches it a new word, which can be used like any other. `edit square` opens it again.

## Version 1

- forward, back, left, right, pen up, pen down, colour, home, clear, repeat, to, if, random
- Numbers with names, and words that take numbers: `square 50`. Whole numbers only
- `count`: which time round it is, so `repeat 80 [forward count right 89]` is a spiral
- A word may call itself: at its end for ever, elsewhere 60 deep
- 16 words of a child's own, each up to 240 letters
- Orders in English or Bulgarian; both work in either. The Bulgarian letters are on the phonetic keyboard, where Ш and
  Щ are on `[` and `]`, so round brackets do as well
- A slow turtle, so that a child sees each step, and a fast one
- Mistakes explained in a sentence, at the word that is wrong
- Ten pictures to copy, from a square to a snowflake

![Bulgarian](../images/turtle-bulgarian.png)

## Later

- Drawings saved on the card, in the form that Paint opens: with Paint
- Numbers with a fraction, such as 360 / 7
- Filling a shape with colour
- Several turtles
- Tunes
- Showing the same program in BASIC

## On the card

- `Projects/<number>-<name>-turtle.txt`: a child's own words, as text that any editor can open
- `System/<number>-turtle.txt`: the language, the speed and the sound

## Finished when

- All ten pictures can be drawn as the help shows them
- A program that never ends can always be stopped with RUN STOP
