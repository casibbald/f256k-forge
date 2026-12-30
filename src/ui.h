/* Drawing: boxes, windows and labels made of characters. */
#ifndef UI_H
#define UI_H

#include "plat.h"

#define COLS            80
#define ROWS            60

/* The bars at the top and at the bottom are two rows high, and what is put on these rows stands between the two
 * (src/plat_k2.c), with the same room above it and below.  The line under the upper bar is on the row after it. */
#define BAR_ROW         1
#define HINT_ROW        58

/* Colours.  A cell's colour is INK(letters, paper).  Paper 0 is see-through: the ground and icons show. */
#define C_SHADOW        0       /* as letters */
#define C_CLEAR         0       /* as paper */
#define C_INK           1
#define C_WHITE         2
#define C_BLUE          3
#define C_DIM           4
#define C_AMBER         5
#define C_RED           6
#define C_PALE          7
#define C_GREEN         8
#define C_BROWN         9
#define C_PURPLE        10
#define INK(fore, back) ((u8)((fore) << 4 | (back)))

/* The font's own characters (assets/font.txt) */
#define G_FULL          128
#define G_UPPER         129     /* the upper half */
#define G_LOWER         130
#define G_LINE_TOP      131
#define G_LINE_BOTTOM   132
#define G_LINE_LEFT     133
#define G_LINE_RIGHT    134
#define G_TOP_LEFT      135
#define G_TOP_RIGHT     136
#define G_BOTTOM_LEFT   137
#define G_BOTTOM_RIGHT  138
#define G_RULE          139
#define G_MORE          140     /* a menu item that opens another menu */
#define G_CLOSE         141
#define G_LEFT          142     /* the left half */
#define G_CORNER        143     /* the upper left quarter */
#define G_UP            144
#define G_DOWN          145
#define G_RULE_LEFT     146     /* a box's left side, with a rule running from it */
#define G_RULE_RIGHT    147
#define G_TIMES         148
#define G_DIVIDE        149
#define G_DOT           150
#define G_RING          151
#define G_QUARTERS      160     /* + 8 upper left, 4 upper right, 2 lower left, 1 lower right */

u8   text_length(const char *text);
void ui_text(u8 x, u8 y, const char *text, u8 colour);
void ui_box(u8 x, u8 y, u8 width, u8 height, u8 paper);
void ui_shadow(u8 x, u8 y, u8 width, u8 height);
void ui_rule(u8 x, u8 y, u8 width, u8 paper);
/* Row i of a drop-down menu of n whose box begins at x, y: chosen or not, without its words.  They go to MENU_ROW.  Draw the chosen one last. */
#define MENU_HEIGHT(n)  ((u8)((n) * 2 + 1))
#define MENU_ROW(y, i)  ((u8)((y) + 1 + (i) * 2))
void ui_choice(u8 x, u8 y, u8 width, u8 i, u8 n, u8 on);
void ui_bar(u8 x, u8 y, u8 width, u8 paper, u8 outside);
void ui_label(u8 centre, u8 y, const char *text, u8 paper, u8 letters, u8 outside);

#endif
