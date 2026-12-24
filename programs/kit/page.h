/* A page to draw on, 320 dots across, for Turtle and Paint.  It lies under the characters and the icons, and shows
 * where the paper of the characters is see-through.  Colours are those of page_colour in src/palette.h. */
#ifndef PAGE_H
#define PAGE_H

#include "plat.h"

#define PAGE_TOP        12                      /* rows of dots: under the bar ... */
#define PAGE_END        208                     /* ... and above the line to type on */
#define PAGE_COLOURS    13
#define PAGE_WHITE      1

void page_show(u8 on);
void page_clear(u8 colour);
void page_dot(u16 x, u8 y, u8 colour);          /* on the page: x 0-319, y PAGE_TOP to PAGE_END - 1 */
void page_box(u16 x, u8 y, u8 width, u8 height, u8 colour);       /* filled; anywhere on the screen */
void page_sprite(u8 slot, u8 kind, int x, int y);       /* an icon at any dot; it may stand partly outside */

#endif
