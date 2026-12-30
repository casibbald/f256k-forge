/* What Forge's programs for children share: letters four times as large, a menu, the line of keys, tunes, chance,
 * and each child's own file.  kit.c is the same everywhere; kit_k2.c is the K2: starting, the loop, the sound. */
#ifndef KIT_H
#define KIT_H

#include <stddef.h>
#include "plat.h"
#include "keys.h"
#include "names.h"
#include "ui.h"

/* ---- what each program has ---- */
#define KIT_STAY        0
#define KIT_LEAVE       1               /* back to Forge */
#define TICKS_A_SECOND  15
void prog_start(const char *home, u16 seed);    /* home: the folder the program is in */
u8   prog_key(u8 key);
void prog_tick(void);
#ifdef PROG_FRAME                                       /* keys that are held down, and a mouse */
#define HELD_UP         1
#define HELD_DOWN       2
#define HELD_LEFT       4
#define HELD_RIGHT      8
#define HELD_ARROWS     15
#define HELD_SPACE      16
void prog_frame(u8 held);                       /* 60 times a second, or as often as there is time */
void prog_mouse(u16 x, u16 y, u8 buttons);      /* it has moved, or a button has: 640 x 480 */
#endif
#define KEY_DELETE      127                     /* INST DEL */
#ifdef PROG_KEYS                                        /* more keys, and they go on while they are held */
#define KEY_CTRL        0x80                    /* + 1 to 26: CTRL and a letter */
#define KEY_SHIFTED     0xa0                    /* + an arrow or KEY_HOME, with SHIFT */
#define KEY_F1          0xc1                    /* to F8 */
#define KEY_WITH_CTRL   0xd0                    /* + an arrow or KEY_HOME */
#endif
extern char kit_told[];                         /* the file it was started with, or "" */
#ifdef PROG_IDLE
u8   prog_idle(void);                            /* a little work when there are no keys; 0: there is none */
#endif

/* ---- sound ---- */
#define TUNE_RIGHT      0
#define TUNE_WRONG      1
#define TUNE_DONE       2
#define TUNE_LOST       3
#define TUNE_UP         4
extern u8 quiet;
void tune(u8 which);
void kit_tune(u8 which);                        /* the machine's part */

/* ---- small things ---- */
void chance_from(u16 seed);
u16  roll(void);                                /* any number */
u8   same(const char *a, const char *b);
const char *digits(u16 n);                      /* good until the next one */
u8   small_letter(u8 key);                      /* never a capital */
u8   letter_typed(u8 key, u8 bulgarian);        /* the letter in the font; 0: it is none */
u8   letter_bds(u8 key);                         /* the same on the Bulgarian typewriter's keys */
u8   leaves(u8 key);                            /* RUN STOP, or ESC */

/* ---- drawing ---- */
#define BAR_ROW         1       /* the words in the bar at the top, and the line under it */
#define BAR_LINE        2
#define HINT_ROW        58      /* a television can hide a row at the top and at the bottom, and three letters at the sides */
#define SAFE_X          3
#define LETTER_CELLS    4
#define LETTER_PITCH    5
void clear_rows(u8 from, u8 to);
u8   centred(u8 length);
void centre(u8 y, const char *text, u8 colour);
void large(u8 x, u8 y, u8 letter, u8 colour);
void large_words(u8 y, const char *text, u8 colour);
u8   number(u8 x, u8 y, u16 n, u8 colour);                      /* where the next thing can go */
u8   hint(u8 x, const char *key, const char *words);            /* the same */
void icons_off(void);
void title_bar(const char *title);                              /* with the child's name */

/* A menu in a box: rows of a label and a value. */
#define MENU_Y          16
void menu_box(u8 rows);
void menu_row(u8 i, u8 on, const char *label, const char *value);       /* value NULL: it has none */
u8   menu_move(u8 row, u8 rows, u8 key);

/* ---- the child who is here, and a small text file of what the child has done ---- */
extern struct kids family;
void note_begin(void);
void note(const char *words);
void note_letter(char c);
void note_save(const char *program);                            /* a guest's is not kept */
u8   note_load(const char *program);                            /* finds out who is here too; 0: nothing */
const char *note_line(void);                                    /* the next one, NULL at the end */

/* ---- text files of any length, in UTF-8; what is read and written is in the font's code ---- */
u8   text_open(const char *path);                               /* plat_shut() when done */
u8   text_letter(void);                                         /* the next one, 0 at the end; "?" is one the font does not have */
u8   text_write(const char *words);                             /* after plat_create(); 0: it could not */

#endif
