# Arcade games on the K2

`shared/` is what every arcade game here uses; it is ours.

| File | What it does |
|---|---|
| `start.s` | Takes the K2 over completely, however the program was started, and goes back to Forge at the end |
| `k2_keys.h` | Built-in keyboard (both kinds), PS/2 keyboard, joysticks, RUN STOP held for a second |
| `k2build.py` | Compiles a game with cc8b and puts `start.s` around it |
| `pack.py` | Packs it for the card, with the page that says how to play |

## Before a game counts as ported

1. **Memory.** 512 KB, and none of it above 64 KB by long addresses (`lda $030000,x` reads bank zero). Go
   through a memory slot, or let the picture chip or its DMA read it.
2. **Start.** From Forge, and as the USB cable starts it. The cable starts the K2's own system first, and that
   stays: its interrupts take the keys, its memory table hides the top 8 KB, and variables hold rubbish.
3. **Keys.** All of it with the built-in keyboard alone.
4. **Picture.** Nothing that matters in the outer 12 dots at the sides and 8 lines at the top and bottom.
5. **No coins.** SPACE starts, 2 starts for two.
6. **RUN STOP** held for a second leaves, from the title and from play.
7. **Sound.** Recorded and compared with the original.
8. Then on the real K2, from the card.

An emulator that is kinder than the K2 hides 1, 2 and 3: test with one that is not.
