/* A sheet of white paper with letters twice as large as the others, 40 across, made of the K2's tiles; or with small
 * ones, 80 across.  And memory for long texts: four parts of 64 KB that a program cannot see at once. */
#ifndef SHEET_H
#define SHEET_H

#include "plat.h"

/* The paper: rows 4 to 55 of the screen, with small letters 3 to 56.  Two characters are left white on each side. */
#define SHEET_Y         4
#define SHEET_Y_SMALL   3
#define SHEET_X         4
#define SHEET_WIDE      36              /* large letters in a row, and rows */
#define SHEET_HIGH      26
#define SHEET_WIDE_SMALL 72
#define SHEET_HIGH_SMALL 54

/* How a letter looks: written pages have bold, italic and underlined ones, programs have colours. */
#define LOOK_BOLD       1
#define LOOK_ITALIC     2
#define LOOK_LINE       4
#define LOOK_WORD       1               /* a word of the language */
#define LOOK_QUOTE      2
#define LOOK_NUMBER     3
#define LOOK_REMARK     4
#define LOOK_NAME       5
#define LOOK_MARK       6               /* a sign such as + or ( */
#define LOOK_CHOSEN     8               /* added to either */
#define LOOK_CARET      16              /* small letters only: where the next letter goes */

void sheet_open(u8 coloured, u8 small);         /* clears it too */
void sheet_again(u8 letters);                   /* empty, when something else was on the screen; 1: and where the letters are */
void sheet_close(void);
void sheet_row(u8 x, u8 y, const u8 *letters, const u8 *looks, u8 n);   /* counted from the paper's corner */
void sheet_caret(u8 x, u8 y, u8 on);            /* large letters only */

/* ---- far memory ---- */
#define FAR_PARTS       4
void far_read(u8 part, u16 at, u8 *to, u8 n);
void far_write(u8 part, u16 at, const u8 *from, u8 n);
void far_move(u8 part, u16 from, u16 to, u16 n);                /* they may overlap */
u16  far_count(u8 part, u16 at, u16 n, u8 letter);              /* how many of these */

#endif
