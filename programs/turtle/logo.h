/* The turtle's language: orders in English or Bulgarian, words that a child teaches it, and a machine that does
 * them a step at a time.  It knows nothing of a screen; it tells the turtle through the functions at the end. */
#ifndef LOGO_H
#define LOGO_H

#include "plat.h"

#define NAME_LONGEST    12
#define NAMES           60                      /* words and numbers with names, together */
#define WORDS           16                      /* words that can be taught */
#define WORD_TEXT       240                     /* the longest: "to square size", and its lines */
#define NAME_NONE       0xff

/* A mistake: what is wrong (SAY_E_...), where in the text, and in which word (NAME_NONE: in the line). */
extern u8 wrong, wrong_at, wrong_word;

void logo_start(void);                          /* forgets everything */
u8   logo_order(const char *text);              /* what the line starts with: a keyword (SAY_...), or 0 */
u8   logo_do(const char *line);                 /* gets ready to do it; 0: there is a mistake */

#define LOGO_DONE       0
#define LOGO_GOES_ON    1
#define LOGO_MOVED      2                       /* the turtle has done something that can be seen */
#define LOGO_WRONG      3
u8   logo_step(void);

/* Words.  Their text starts with the line "to name numbers..." */
extern char word_text[WORDS][WORD_TEXT + 1];    /* "": free */
extern u8   word_name[WORDS];
const char *name_of(u8 name);
u8   word_find(const char *text);               /* the word that the second word of the text names; NAME_NONE = there is none */
u8   word_teach(const char *text);              /* 0: there is a mistake, and nothing is changed */
void word_forget(u8 slot);

u8   small(u8 letter);                          /* never a capital */
u8   is_letter(u8 letter);
const char *skip_word(const char *text);        /* past a word and the spaces after it */
u8   copy_word(char *into, const char *from, u8 room);
u8   keyword_of(const char *word);              /* SAY_..., 0 = it is none */

/* The turtle */
u8   turtle_go(int steps);                      /* 0: that is too far away */
void turtle_turn(int degrees);
void turtle_do(u8 what, int number);            /* SAY_PENUP, SAY_COLOUR and the others */

u16  roll(void);                                /* chance, from the kit */

#endif
