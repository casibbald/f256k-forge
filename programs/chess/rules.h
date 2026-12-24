/* Chess: the board, the moves, and a player.  Nothing here knows about a screen.
 *
 * A square is its rank from white's side times 16, and its file: a1 = 0, h1 = 7, a8 = $70.  What is off the board has
 * a bit of $88. */
#ifndef RULES_H
#define RULES_H

#include "plat.h"

#define PAWN            1
#define KNIGHT          2
#define BISHOP          3
#define ROOK            4
#define QUEEN           5
#define KING            6
#define KIND            7                       /* piece & KIND */
#define WHITE           16
#define BLACK           32
#define OTHER(side)     ((u8)((side) ^ (WHITE | BLACK)))
#define NOWHERE         0x88

#define CASTLE_K        1                       /* white may castle on the king's side; then the queen's ... */
#define CASTLE_Q        2
#define CASTLE_k        4                       /* ... and black */
#define CASTLE_q        8

extern u8 board[128], side, castling, passing, clock50;         /* passing: where a pawn may be taken in passing */
extern u8 no_check;                             /* a lesson: only one side, and kings may stand anywhere */

/* What sort of move it is */
#define M_PLAIN         0
#define M_DOUBLE        1                       /* a pawn, two squares */
#define M_PASSING       2
#define M_CASTLE        3
#define M_PROMOTE       4                       /* + the piece - KNIGHT: 4 knight, 5 bishop, 6 rook, 7 queen */
#define MOVES_ROOM      1500
extern u8  m_from[MOVES_ROOM], m_to[MOVES_ROOM], m_sort[MOVES_ROOM];
extern u16 moves_end;

void board_new(void);
void board_counted(void);                       /* after putting pieces on it by hand */
u8   moves_legal(void);                         /* the list of moves, from 0; how many */
u8   attacked(u8 at, u8 by);
u8   in_check(void);                            /* the side whose turn it is */
u8   too_few(void);                             /* neither can ever win */
void move_do(u16 m);                            /* and the other side's turn.  Up to DEEPEST can be undone */
void move_undo(void);
void move_keep(void);                           /* the last one is for good */

/* The player.  Start it, then call think_some() until it says 0: the move is think_best. */
#define THINK_LEVELS    6
extern u16 think_best, think_nodes;
void think_start(u8 level);
u8   think_some(void);
void think_stop(void);

u8   seen_before(void);                         /* the game's part: has this position been on the board? */
u16  roll(void);                                /* chance, from the kit */

#endif
