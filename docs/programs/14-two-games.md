# 14. Memory and Four in a Row

Two small games for two at one keyboard, and for the youngest. Each has its own place in the Applications menu.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

**State:** version 1 of both works on the simulated K2, in English and Bulgarian. Not yet tried on a real one.
The code is in [`programs/memory`](../../programs/memory) and [`programs/four`](../../programs/four).

## Memory

![Memory with 30 cards](../images/memory-pictures.png)

1. Turn two cards. If they belong together, they are yours, and you go on.
2. If not, look at them well: they are turned back after two seconds, or at a key.

- Alone, for as few tries as possible; two players; or against the K2
- 12, 20 or 30 cards
- Pictures, letters (`A` and `a`), or sums (`2+3` and `5`). Letters are Bulgarian ones when the language is
- The K2 knows only what has been turned, and remembers a little, much, or almost everything

## Four in a Row

![Four in a Row](../images/four-over.png)

1. Move the disc with the arrows or 1 to 7. RETURN lets it fall.
2. Four in a line win, also slanting.

- Against the K2 at four levels, or two players
- Take a move back, and a hint
- The game is kept when leaving
- At most about 9 seconds for a move at the hardest level, and usually under 3

| Level | The K2 |
| --- | --- |
| 1 | sees that it can win, and every other time that you can |
| 2 | always sees both |
| 3 | looks 3 moves ahead, and knows a good position from a bad one |
| 4 | looks 6 moves ahead |

## Later

- Noughts and crosses
- Battleships

## On the card

- `System/<number>-memory.txt`: how it was last played, and the fewest tries for each number of cards
- `System/<number>-four.txt`: the game being played, and games won at each level

## Finished when

- A child of 5 can play Memory alone
- Each level of Four in a Row beats the one below it (`make test`)
