/* Paint: a page to draw on.  This is the program; draw.c is what the tools do to the page; main.c the machine. */
#ifndef PAINT_H
#define PAINT_H

#include "kit.h"
#include "page.h"
#include "palette.h"

/* draw.c: everything here stays on the page and can be undone */
#define WIDE            320
extern u8 ink;                                  /* the colour, 1 to 32 */
void draw_size(u8 size);                        /* of the brush, 1 to 9 */
u8   draw_across(void);                         /* the brush, in dots */
void draw_at(int x, int y);
void draw_line(int x, int y, int to_x, int to_y);
void draw_box(int x, int y, int to_x, int to_y, u8 full);
void draw_circle(int x, int y, int to_x, int to_y, u8 full);    /* the middle, and a place on its edge */
void draw_spray(int x, int y);
void draw_block(int x, int y, int width, int height);
void draw_letter(int x, int y, u8 letter, u8 scale);
void draw_stamp(int x, int y, u8 icon, u8 scale);
void fill_start(int x, int y);
u8   fill_some(void);                           /* 0: it is full */

#endif
