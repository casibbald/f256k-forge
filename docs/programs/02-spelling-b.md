# 2. Spelling B

A spelling game that grew out of Hangman, in English and Bulgarian, with more languages from a folder.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![The topics, each with a picture and how many of its words are known](../images/spelling-topics.png)

**State:** version 1 was played on the real K2 from 25 December 2026. Version 2, of 28 December, is for children who were through
it in three days. It works in the emulator. The code is in [`programs/spelling-b`](../../programs/spelling-b).

## What there is

- **More than 1,300 words:** about 670 in each language, in 12 topics and 5 levels, each with a sentence. And a topic of
  the family's own words.
- **Six ways to play,** or a bit of everything, where each word comes in another way than the last:

| | How |
| --- | --- |
| Guess | Letters in any order, each in the place that is marked |
| Spell | The word is shown, then hidden, and written from memory |
| Mixed up | Its letters are there, but not in order |
| Find the mistake | One letter is wrong, as a child may write it: find it, and type the right one |
| Listen | The K2 says the word, and it is written from hearing. SPACE says it again |
| Crossword | Five to seven words, laid out anew each time |

- **Every word is spoken** when it is done, too, unless the sound is off. The words of the family's own are not.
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

![Listen: the word has been spoken, and is written](../images/spelling-listen.png)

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
- `<language>/voice/animals/01.mp3`: the first word of `animals.txt`, spoken; and so on. What is not there is not asked for by ear
- `System/<number>-spelling.txt`: the choices, the honey, the levels, and the words to practise again
- `System/<number>-spelling-<language>.txt`: which words are known

![Bulgarian](../images/spelling-bulgarian.png)

## The voices

Alice speaks English and MarMar Bulgarian, both from ElevenLabs, made on 28 December 2026 in the family's account. English is
`eleven_multilingual_v2`, a list of words with `<break time="1s"/>` between them. Bulgarian needs the newer `eleven_v4`, a
sentence before the list and `[long pause]` between the words: with the older one it was wrong and too fast.

`tools/make_voice.py` cuts such a recording at its silences into a file for each word, all equally loud, Bulgarian a little slower,
and stops when it does not find exactly as many words as the topic has. A new recording goes through it the same way:

```
.venv/bin/python tools/make_voice.py Bulgarian recording.mp3 animals
```

The K2's VS1053b plays the files (`programs/kit/voice_k2.c`): MP3, 24 kHz, one voice, without headers.

## Later

- Recording words with a microphone, for the family's own and in the voice of somebody the children know
- A picture as the clue
- Words with an apostrophe, hyphen or space

## Finished when

- A third language is added by copying a folder, with no change to the program
- Every word in the lists can be made from its alphabet and has a sentence with a gap (checked by `make test`)
- Every crossword is right: words cross in the same letter, and nothing else touches (600 are checked by `make test`)
- A native speaker has read the Bulgarian list
- A child of 8 plays a round without being told how

## Still to decide

- Who reads the Bulgarian words
