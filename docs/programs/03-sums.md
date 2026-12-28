# 3. Sums

Quick sums and times tables, at the child's own level.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![A wrong answer](../images/sums-plus.png)

**State:** version 1 works in the emulator, in English and Bulgarian. Not yet tried on a real K2. The code is in
[`programs/sums`](../../programs/sums).

## How it goes

1. Choose: plus, minus, times, divide, or a mix.
2. Ten questions. Type the answer and press RETURN.
3. A wrong answer is shown the right way, with dots for small sums and step by step for large ones, and asked again later.
4. At the end: how many, how fast, and what to practise.

## Version 1

- Levels from sums to 10 up to the tables to 12 and sums to 1000
- One table on its own, such as the 7 times table
- No clock unless the child turns it on
- The program remembers which sums a child gets wrong, and asks those more often
- A grid of the tables that fills in with colour as they are learned

![The tables](../images/sums-tables.png)

## Later

- Missing numbers: 7 + _ = 12
- Money, telling the time, halves and quarters
- A race for two

## On the card

- `Games/Educational/Sums/`: the program. Its words are in `says.txt` in the source, a column for each language
- `System/<number>-sums.txt`: what has been learned, table by table

## Finished when

- No question is ever impossible, below zero or not a whole number (tried for all of them by `make test`)
- A sum that was wrong comes back in the same game, and in the next one
