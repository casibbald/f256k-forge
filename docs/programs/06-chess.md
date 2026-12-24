# 6. Chess

Chess against the K2 or each other, from very gentle to hard.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

![Chess](../images/chess-knight.png)

**State:** version 1 works in the emulator, in English and Bulgarian. Not yet tried on a real K2. The code is in
[`programs/chess`](../../programs/chess): `rules.c` is the rules and the K2's play, `chess.c` the board and the keys.

## How it goes

1. As Drafts: the same board, the same keys.
2. RETURN on a piece shows where it can go, which also teaches how it moves.
3. The K2 says check. Only moves that are allowed can be chosen: in check, those that save the king.

## Version 1

- All the rules: castling, en passant, promotion, stalemate, threefold repetition, fifty moves
- Six levels; the first looks one move ahead, and the first three err on purpose
- Take back, hint, turn the board, two players
- Lessons: a board for each piece, with pawns for it to take
- The game is kept when leaving

![A lesson](../images/chess-lesson.png)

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
