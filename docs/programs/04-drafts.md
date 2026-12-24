# 4. Drafts

The board game, against the K2 or each other. The board and the way of thinking are made here, and used again by Chess.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

## How it goes

1. Choose one player or two, and how hard.
2. Move with the arrows: RETURN picks up a piece and puts it down.
3. Places it can go are marked. A capture that must be made is pointed out.
4. The K2 thinks, with a sign that it does, and moves.

## Version 1

- English draughts, 8 x 8: captures must be made, kings move one step both ways
- Four levels; the first makes mistakes on purpose
- Take back a move, ask for a hint, turn the board round
- The game is kept when leaving, and goes on next time
- At most 10 seconds for a move at the hardest level

## Later

- Russian draughts, with flying kings, which many in Bulgaria know
- Going through a game again, move by move

## On the card

- `System/<number>-drafts.txt`: the game being played, and games won at each level

## Finished when

- The count of possible moves, several moves deep, equals the published figures (`make test`)
- Level 4 beats level 1 nearly always, over many games on the Mac
- No illegal move in 10,000 random games

## Still to decide

- English or Russian rules first
