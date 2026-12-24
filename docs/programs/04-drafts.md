# 4. Drafts

The board game, against the K2 or each other. The board and the way of thinking are made here, and used again by Chess.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![Drafts](../images/drafts-must.png)

**State:** version 1 works in the emulator, in English and Bulgarian, with the English rules. Not yet tried on a real
K2. The code is in [`programs/drafts`](../../programs/drafts): `rules.c` is the rules and the K2's play, `drafts.c`
the board and the keys.

## How it goes

1. Choose one player or two, and how hard.
2. The arrows go from one piece that can move to the next: RETURN picks it up and puts it down.
3. Places it can go are marked. A capture that must be made is pointed out.
4. The K2 thinks, with a sign that it does, and moves.

## Version 1

- English draughts, 8 x 8: captures must be made, kings move one step both ways
- Four levels; the first makes mistakes on purpose
- Take back a move, ask for a hint, turn the board round
- The game is kept when leaving, and goes on next time
- At most 10 seconds for a move at the hardest level. The K2 stops after so many positions, not so much time, so
  the tests can check that it plays the same as on this computer
- 40 moves each with kings only, and nothing taken, is a draw

## Later

- Russian draughts, with flying kings, which many in Bulgaria know
- Going through a game again, move by move

## On the card

- `System/<number>-drafts.txt`: the game being played, and games won at each level

## Finished when

- The count of possible moves, several moves deep, equals the published figures (`make test`)
- Level 4 beats level 1 nearly always, over many games on the Mac
- No illegal move, whatever keys are pressed
