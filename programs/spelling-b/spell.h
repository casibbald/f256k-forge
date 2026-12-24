/* Spelling B: Hangman that teaches spelling.  This is the game; main.c is the machine. */
#ifndef SPELL_H
#define SPELL_H

#include "plat.h"

#define SPELL_STAY      0
#define SPELL_LEAVE     1       /* back to Forge */

#define TICKS_A_SECOND  15

void spell_start(const char *home, u16 seed);   /* home: the folder the program is in */
u8   spell_key(u8 key);
void spell_tick(void);                          /* that often */

/* What the game asks of the machine beyond plat.h */
#define TUNE_RIGHT      0
#define TUNE_WRONG      1
#define TUNE_DONE       2
#define TUNE_LOST       3
#define TUNE_UP         4
void spell_tune(u8 which);

#endif
