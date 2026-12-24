# 6. Chess

Chess against the K2 or each other, from very gentle to hard.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

## How it goes

1. As Drafts: the same board, the same keys.
2. RETURN on a piece shows where it can go, which also teaches how it moves.
3. The K2 says check, and why a move is not allowed.

## Version 1

- All the rules: castling, en passant, promotion, stalemate, threefold repetition, fifty moves
- Six levels; the first looks one move ahead and errs on purpose
- Take back, hint, turn the board, two players
- Lessons: one small board for each piece
- The game is kept when leaving

## Later

- Puzzles: mate in one, mate in two
- Openings from a file
- Going through a game again, and saving it as PGN

## On the card

- `System/<number>-chess.txt`: the game being played, and games won at each level

## Finished when

- Move counts equal the published perft figures to depth 4 from the usual test positions (`make test`)
- It mates with king and rook against king
- At most 30 seconds for a move at the hardest level
