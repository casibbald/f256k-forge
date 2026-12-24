# 9. Pixels

The bitmap editor: small pictures, dot by dot, for games.

Part of the [Forge PRD](../PRD.md); the whole list is in [PROGRAMS.md](../PROGRAMS.md).

## How it goes

1. Choose a size: 8, 16, 24 or 32.
2. A large grid to fill in; beside it the picture at its real size.
3. Copy it to the next frame, change it a little, and see it move.

## Version 1

- Paint's tools on a grid, and mirror, turn and shift
- Up to 16 frames, played as an animation
- Saved as sprites that SuperBASIC and Pascal can show, with a page of BASIC that does it

## Later

- Tiles, and maps made of them
- Opening files of F256-GraphicToolkit

## On the card

- `Projects/<name>.spr`

## Finished when

- A sprite made here moves in a BASIC program of ten lines

## Still to decide

- The licence of F256-GraphicToolkit, and whether to offer that as well
