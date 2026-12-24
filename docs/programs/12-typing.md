# 12. Typing

Finding the letters without looking.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![A lesson](../images/typing-lesson.png)

**State:** version 1 works in the emulator, in English and Bulgarian. Not yet tried on a real K2.
The code is in [`programs/typing`](../../programs/typing).

## How it goes

1. A line to type, in large letters. The next letter is marked, and so are its key and the finger for it.
2. The keyboard on the screen is the K2's own, key for key. Letters not yet learned are grey on it.
3. Two letters more in each lesson, then words, then sentences with capitals.
4. At the end: how many were right, how many in a minute, and one to three stars. With two or more the next lesson is
   ready.

## Version 1

- 17 lessons in English, 18 in Bulgarian. Words are made only of letters already learned
- Bulgarian on the phonetic keys, or on those of the Bulgarian typewriter (BDS)
- A wrong key does not go on; a rest of more than 5 seconds is not counted
- Letters fall: type them before they land. Five hearts, and it gets faster

![Letters fall](../images/typing-rain.png)

With the phonetic keys, Ч and Ю need ALT on the K2, so words with them come only with BDS, where each letter has a key.

## On the card

- `System/<number>-typing.txt`: for English, phonetic and BDS each: the lesson, the most letters in a minute, and the
  most points

Its words and sentences are in [`words.txt`](../../programs/typing/words.txt), and are built in.

## Finished when

- The picture matches the K2's real keyboard, key for key
- Every line of every lesson can be typed with the keys learned so far (`make test`)
