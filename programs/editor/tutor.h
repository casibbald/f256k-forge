/* The tutor's panel at the right of the Editor (tutor.c).  On the K2 it is a program of its own in two blocks that the Editor
 * does not see (tutor_main.c), and this one call is all there is between the two. */
#ifndef TUTOR_H
#define TUTOR_H

#define TUTOR_X         48              /* from here on the screen is the panel's */
#define TUTOR_PAPER     42              /* how many letters of the program fit beside it */

#define TUTOR_BEGIN     0               /* x: the language.  Nothing has been said yet */
#define TUTOR_DRAW      1               /* x: do the keys go to it?  y: the language */
#define TUTOR_LETTER    2               /* x: a letter, in the font's code */
#define TUTOR_KEY       3               /* x: another key */
#define TUTOR_TICK      4
#define TUTOR_MISTAKE   5               /* x, y: the line of the last mistake, its lower half first; 0: there is none */

void tutor(u8 what, u8 x, u8 y);

#endif
