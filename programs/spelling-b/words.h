/* A language: what the program says in it, its letters, and the words of one level, from its words.txt. */
#ifndef WORDS_H
#define WORDS_H

#include "plat.h"

#define LETTERS_MAX     34              /* in an alphabet: what the screen has room for is 40 */
#define WORDS_MAX       100             /* in a level */
#define WORD_LONGEST    12
#define LEVELS          3

/* What the program says: the words before the "=" in words.txt, in this order (words.c) */
enum {
	SAY_NAME, SAY_LANGUAGE, SAY_PLAY, SAY_GUESS, SAY_SPELL, SAY_LEVEL, SAY_SOUND, SAY_ON, SAY_OFF, SAY_START, SAY_WORD,
	SAY_LOOK, SAY_RIGHT, SAY_WAS, SAY_SCORE, SAY_UP, SAY_AGAIN, SAY_MOVE, SAY_CHOOSE, SAY_NEXT, SAY_LEAVE, SAY_ARROWS, SAY_BACK, SAY_ELSEWHERE, SAYS
};

/* All text here is in the font's own code: ASCII, and Cyrillic from 192. */
u8   words_load(const char *folder, u8 level);  /* 0: there is no words.txt that can be used */
u8   words_count(void);
const char *words_word(u8 i);                   /* in capitals */
const char *words_clue(u8 i);                   /* with "___" in it */
u16  words_hash(u8 i);                          /* to remember a word by */
const char *words_letters(void);                /* the alphabet, in capitals */
u8   words_key(u8 key);                         /* the letter a key stands for, by its place; 0xff = none */
const char *words_say(u8 what);

#endif
