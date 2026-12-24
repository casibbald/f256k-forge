/* The board of Four in a Row, and the K2's play. */
#ifndef RULES_H
#define RULES_H

#include "plat.h"

#define WIDE            7
#define HIGH            6
#define CELLS           42              /* number: column + 7 * row, row 0 at the bottom */
#define LINES           69              /* so many ways to have four in a row */
#define RED             0
#define YELLOW          1
#define NOBODY          2

extern u8 cell[CELLS];                  /* RED, YELLOW or NOBODY */
extern u8 height[WIDE];
extern u8 played[CELLS], plays;         /* the columns, in order: red began */
extern u8 won_line;                     /* which line the last disc completed, or NO_LINE */
#define NO_LINE         0xff
extern u8 line_from[LINES], line_step[LINES];

void rules_start(void);                 /* once */
void board_empty(void);
u8   turn_of(void);
void drop_in(u8 column);                /* there must be room */
void lift_out(void);                    /* the last one again */

#define THINK_LEVELS    4
extern u8 think_best;                   /* the column */
void think_start(u8 level);
u8   think_some(void);                  /* 0: it is done.  The board is as it was then */
void think_stop(void);

#endif
