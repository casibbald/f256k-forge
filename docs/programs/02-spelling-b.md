# 2. Spelling B

Hangman that teaches spelling, in English and Bulgarian, with more languages from a file.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![English](../images/spelling-guess.png)

**State:** version 1 works in the emulator, in both languages, and keeps each child's place. Not yet tried on a
real K2. The code is in [`programs/spelling-b`](../../programs/spelling-b).

## How it goes

1. Choose a language and a level.
2. A word is a row of empty places. The clue is a sentence with the word missing.
3. Pick letters with the arrows and RETURN, or type them. Used letters turn grey.
4. A right letter goes to its places and turns green. A wrong one blows the bee a step back from its flower.
5. Seven wrong letters and the word is shown; it comes back later in the same game.

## Version 1

- **Guess**: letters in any order, as in Hangman
- **Spell**: the word is shown for a moment, then hidden; its letters must come in order
- English (26 letters) and Bulgarian (30), 3 levels of at least 60 words each
- The level goes up after a good round, and never down by itself
- Everything on the screen in the language being played
- Sounds for right, wrong and done, which can be turned off

## Later

- Two children in turn, each with their own words
- Words spoken by a person, played from the card
- A picture as the clue
- Words with an apostrophe, hyphen or space
- A list of a child's own hard words

## On the card

- `Applications/Spelling B/`: the program, and a folder for each language
- `<language>/words.txt`, UTF-8: the language's name for itself, its alphabet in order, what the program says, then `level;word;sentence with ___`. `keys=` gives the key for each letter when the K2's keyboard doesn't have it
- `System/<number>-spelling.txt`: level, and the words to practise again

![Bulgarian](../images/spelling-bulgarian.png)

## Finished when

- A third language is added by copying a folder, with no change to the program
- Every word in the lists can be made from its alphabet and has a sentence with a gap (checked by `make test`)
- A native speaker has read the Bulgarian list
- A child of 8 plays a round without being told how

## Still to decide

- Who reads the Bulgarian words, and who records the voices
