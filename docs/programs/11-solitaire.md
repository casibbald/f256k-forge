# 11. Solitaire

Klondike, the one most people know.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

## How it goes

1. Seven columns, a pack, and four places for the suits.
2. Arrows choose a card, RETURN picks it up and puts it down.
3. SPACE turns the next card.

## Version 1

- One card or three at a time
- Undo without end, hint, and finishing by itself when nothing is hidden
- A choice of deals that can be won, each with a number
- Cards large enough to read, drawn by us

## Later

- FreeCell and Spider
- The day's deal, the same for everybody

## On the card

- `System/<number>-solitaire.txt`: the game being played, played and won

## Finished when

- No card is ever lost or doubled in 100,000 random moves (`make test`)

## Still to decide

- Whether to offer Fallitaire (Pyramid) too: ask its author
