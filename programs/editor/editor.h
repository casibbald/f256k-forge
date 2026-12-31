/* The Editor: programs and written pages.
 *   doc.c    the text, in far memory: putting in, taking out, undo, the clipboard
 *   lang.c   which words of a program have which colour
 *   files.c  reading and writing: UTF-8, RTF for written pages, and SuperBASIC's line numbers
 *   view.c   what is on the paper, and where the caret is
 *   editor.c the menus, the keys and the rest; main.c the machine
 *   run_k2.c our Pascal, called from here
 *   tutor.c  the tutor's panel; tutor_main.c the machine for it */
#ifndef EDITOR_H
#define EDITOR_H

#include "kit.h"
#include "page.h"              /* __noinline */
#include "sheet.h"
#include "tutor.h"

#define NOWHERE         0xffffu
#define NEW_LINE        10

/* What is being written */
#define KIND_PAGE       0               /* .rtf: with bold and so on */
#define KIND_TEXT       1               /* .txt */
#define KIND_BASIC      2
#define KIND_PASCAL     3
#define KINDS           4

/* ---- doc.c ---- */
#define DOC_ROOM        60000u
extern u16 doc_length, doc_lines;       /* doc_lines: how many ends of lines */
extern u8  doc_changed, doc_looks;      /* doc_looks: letters have looks */
extern u8  run[256], run_look[256];     /* what doc_read() has read */
void doc_empty(u8 looks);
u8   doc_append(const u8 *letters, const u8 *looks, u8 n);      /* while reading a file: no undo.  0: it is full */
u8   doc_read(u16 at, u8 n);                                    /* into run[]; how many there were */
u8   doc_letter(u16 at);                                        /* 0 at the end */
void doc_step(void);                                            /* what comes now is undone on its own */
u8   doc_insert(u16 at, const u8 *letters, const u8 *looks, u8 look, u8 n);     /* looks NULL: all have "look" */
void doc_delete(u16 at, u16 n);
void doc_style(u16 at, u16 n, u8 look, u8 on);
u8   doc_has_style(u16 at, u16 n, u8 look);                     /* do all of them have it? */
u16  doc_undo(void);                                            /* where to go, or NOWHERE */
u16  doc_line_start(u16 at);
u16  doc_line_end(u16 at);
u16  doc_find(u16 from, const char *words);                     /* round the end; capitals or not; NOWHERE */
void doc_whole(void);                                           /* in one piece at the start of part 0, with a 0 behind it */
u16  doc_words(void);
u16  doc_line_number(u16 at);
extern u16 clip_length;
void clip_copy(u16 at, u16 n);
u8   clip_paste(u16 at);                                        /* 0: there was no room for all of it */

/* ---- lang.c ---- */
void lang_start(u8 kind);
u8   lang_line(const u8 *line, u8 *looks, u8 n, u8 inside);     /* inside: a remark goes on from the line before; and after */

/* ---- files.c ---- */
extern u8 file_strange;                 /* there was something that would be lost */
u8   kind_of(const char *path);         /* by its ending; KINDS: none that we know */
u8   file_read(const char *path, u8 kind);
#define FILE_FINE       0
#define FILE_NONE       1
#define FILE_LONG       2
#define FILE_TROUBLE    3
u8   file_write(const char *path, u8 kind);     /* 0: it could not; what was there is there still */

/* ---- run_k2.c ---- */
#define RUN_WELL        0
#define RUN_MISTAKE     1               /* in run_line at run_column (from 0); run_tell() says what */
#define RUN_STOPPED     2
#define RUN_BROKE       3               /* it went wrong in run_line */
#define RUN_NO_PASCAL   4               /* it is not on the card */
extern u8  run_kept;                    /* 0: a page has been where Pascal was */
extern u8  run_over;                             /* what was compiled is so large that some of our screen is overwritten: run_back() */
extern u16 run_line;
extern u8  run_column;
u8   run_compile(u8 language, const char *path, u8 n);   /* 1 English, 2 Bulgarian; its files are in the folder that is the first n letters */
u8   run_make(const char *path);        /* what was compiled, as a program of its own: RUN_WELL, or RUN_BROKE and run_tell() */
u8   run_compiled(void);                 /* what it wrote is still to be seen, in 80 x 30 letters */
void run_back(void);                    /* the screen as before; the paper is empty */
#define RAN_PAPER       0xf1            /* the screen still has Pascal's colours: white, and yellow, on blue */
#define RAN_TELL        0xe1
void run_tell(u8 x, u8 y, u8 colour);

/* ---- view.c ---- */
extern u16 caret, anchor;               /* anchor: the other end of what is chosen, or NOWHERE */
extern u8  view_small, view_beside;     /* view_beside: the tutor's panel is there, and the paper is narrower */
void view_open(u8 kind);                /* the paper, from the top */
void view_draw(void);                   /* all of it, with the caret on it */
void view_typed(void);                  /* only letters in the caret's line have changed */
void view_moved(void);                   /* only the caret has */
void view_caret(u8 on);
void view_up(u8 rows, u8 up);           /* the caret goes so many rows */
void view_home(void);
void view_end(void);
u8   view_rows(void);
u16  chosen_from(void);
u16  chosen_to(void);
void view_goal_off(void);               /* the next step up or down is in the caret's own column */

#endif
