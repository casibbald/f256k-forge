/* A page to draw on, 320 dots across, for Turtle and Paint.  It lies under the characters and the icons, and shows
 * where the paper of the characters is see-through.  Colours are those of page_colour in src/palette.h. */
#ifndef PAGE_H
#define PAGE_H

#ifndef __OSCAR64C__
#define __noinline                      /* only the K2's compiler has it, and needs it */
#endif
#include "plat.h"

#define PAGE_TOP        12                      /* rows of dots: under the bar ... */
#define PAGE_END        208                     /* ... and above the line to type on */
#define PAGE_COLOURS    33
#define PAGE_WHITE      1

void page_show(u8 on);
void page_clear(u8 colour);
void page_dot(u16 x, u8 y, u8 colour);          /* on the page: x 0-319, y PAGE_TOP to PAGE_END - 1 */
void page_box(u16 x, u8 y, u16 width, u8 height, u8 colour);       /* filled; anywhere on the screen */
void page_sprite(u8 slot, u8 kind, int x, int y);       /* an icon at any dot; it may stand partly outside */

void page_mix(u8 colour, const u8 *rgb);        /* another colour for it, everywhere */
u8   page_at(u16 x, u8 y);
u16  page_run(u16 x, u8 y);                     /* so many dots are the same, from this one to the right */
u16  page_run_back(u16 x, u8 y);                /* ... and to the left */

/* Undo (page_undo.c): the page in parts of 256 dots, and a store for them. */
#define PAGE_PARTS      245
#define PAGE_STORE      1216                    /* 304 KB: almost five times the page */
u8   page_part_of(u16 x, u8 y);
void page_part(u8 part, u16 place, u8 back);    /* to its place in the store, or back from there */
void undo_clear(void);                          /* there is nothing to undo */
void undo_start(void);                          /* a new step */
void undo_touch(u8 part);                       /* before drawing on it */
u8   undo_back(u8 keep);                        /* as it was before the last step; keep: the step goes on.  0: there is none */

#endif
