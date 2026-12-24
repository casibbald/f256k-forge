/* English draughts: the board, the moves, and a player.  Nothing here knows about a screen.
 *
 * The 32 squares are numbered so that a step is always 4 or 5 up or down, with edges between (after Fierz):
 *
 *       37  38  39  40
 *     32  33  34  35
 *       28  29  30  31
 *     23  24  25  26
 *       19  20  21  22
 *     14  15  16  17
 *       10  11  12  13
 *      5   6   7   8         red starts here, and goes first */
#ifndef RULES_H
#define RULES_H

#include "plat.h"

#define BOARD           46
#define SQUARES         32
#define SQUARE(n)       ((u8)((n) + 5 + ((n) + 4) / 8))         /* n = 0 to 31, from red's left */

#define EMPTY           0
#define RED             1
#define WHITE           2
#define KING            4                                       /* RED | KING */
#define EDGE            8
#define OTHER(side)     ((u8)(3 - (side)))

extern u8 board[BOARD], side;                   /* side: whose turn it is */

/* A move is a few bytes in "moves": from, to, the piece, how many it takes, then for each its square and piece. */
#define M_FROM          0
#define M_TO            1
#define M_PIECE         2
#define M_TAKES         3
#define M_TAKEN         4
#define TAKES_MAX       12
#define MOVES_ROOM      4000
extern u8  moves[MOVES_ROOM];
extern u16 moves_end;                           /* where the list that was made last ends */
extern u8  must_take;

void board_new(void);
u8   moves_make(u16 at);                        /* the list of moves, from there on; how many */
u16  move_next(u16 at);
u8   king_row(u8 at, u8 for_side);
void move_do(u16 at);                           /* and the other side's turn */
void move_undo(u16 at);

/* The player.  Start it, then call think_some() until it says 0: the move is think_best. */
#define THINK_LEVELS    4
extern u16 think_best;
extern u16 think_nodes;
void think_start(u8 level);
u8   think_some(void);
void think_stop(void);

u16  roll(void);                                /* chance, from the kit */

#endif
