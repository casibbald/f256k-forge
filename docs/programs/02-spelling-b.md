# 2. Spelling B

A spelling game that grew out of Hangman, in English and Bulgarian, with more languages from a folder.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![The topics, each with a picture and how many of its words are known](../images/spelling-topics.png)

**State:** version 1 was played on the real K2 from 25 December 2026. Version 2, of 28 December, is for children who were through
it in three days. It works in the emulator. The code is in [`programs/spelling-b`](../../programs/spelling-b).

## What there is

- **More than 1,300 words:** about 670 in each language, in 12 topics and 5 levels, each with a sentence. And a topic of
  the family's own words.
- **Five ways to play,** or a bit of everything, where each word comes in another way than the last:

| | How |
| --- | --- |
| Guess | Letters in any order, each in the place that is marked |
| Spell | The word is shown, then hidden, and written from memory |
| Mixed up | Its letters are there, but not in order |
| Find the mistake | One letter is wrong, as a child may write it: find it, and type the right one |
| Crossword | Five to seven words, laid out anew each time |

- **Two players,** in turn: another child by name, or a friend. Each has their own honey, and there is a winner.
- **Honey:** ten drops for a word, less for wrong letters, more for several right ones in a row. For honey the bee gets a new
  name, from Egg to Ruler of the hive: nine in all.
- **Words known** in each topic, which fill its bar. Words that are not known yet are asked first.

![A crossword, with the sentence of the chosen word below](../images/spelling-cross.png)

## How it goes

1. Choose what the words are about, how to play, and a level. RETURN on "Words about" shows the topics.
2. A word is a row of places. The clue is a sentence with the word missing.
3. One place is marked. Type a letter, and it goes there. LEFT and RIGHT mark another place. DOWN goes to the letters on the
   screen, to choose with the arrows and RETURN; UP goes back to the word.
4. A right letter stays, and the next empty place is marked. A wrong one stands there in red and blows
   the bee a step back from its flower, unless it belongs elsewhere in the word: that is said, and costs nothing.
   BS takes it back, with what it has cost the bee, though not the honey.
5. Seven wrong letters and the word is shown; it comes back later in the same game, and first in the next one.
6. Eight words of ten right the first time, and the level goes up. It never goes down by itself.

In a crossword the arrows go over the letters, RETURN goes to the next word, and SPACE gives a letter, for some honey.

![Find the mistake](../images/spelling-mistake.png)

## Your own words

`ours.txt` in each language's folder is the topic "Our own": this week's list from school, or names. One word on a line, or
a word, `;` and a sentence with `___` where the word goes. Open the file in Forge's Editor, or on another computer. `make card` never
writes over it.

## On the card

- `Games/Educational/Spelling B/`: the program, and a folder for each language
- `<language>/words.txt`, UTF-8: the language's name for itself, its alphabet in order, letters that are easily taken for each other
  (`pairs=`), what the program says, and its topics (`file=animals;Animals`). `keys=` gives the key for each letter when the K2's
  keyboard doesn't have it
- `<language>/animals.txt` and the others: `level=1`, then `word;sentence with ___`. At most 60 words of 2 to 13 letters. New
  words go at the end of the file: what a child knows is kept by a word's place in it. A new topic is a file and a `file=` line; the first
  two letters of its name must be its own
- `System/<number>-spelling.txt`: the choices, the honey, the levels, and the words to practise again
- `System/<number>-spelling-<language>.txt`: which words are known

![Bulgarian](../images/spelling-bulgarian.png)

## Later

- **Listen and spell:** words spoken by a person or a good voice, played from the card
- A picture as the clue
- Words with an apostrophe, hyphen or space

## Finished when

- A third language is added by copying a folder, with no change to the program
- Every word in the lists can be made from its alphabet and has a sentence with a gap (checked by `make test`)
- Every crossword is right: words cross in the same letter, and nothing else touches (600 are checked by `make test`)
- A native speaker has read the Bulgarian list
- A child of 8 plays a round without being told how

## Still to decide

- Who reads the Bulgarian words, and who records the voices
