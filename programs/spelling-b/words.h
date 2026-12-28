/* A language, from its folder: what the program says in it, its letters and its topics (words.txt), and the words of one
 * topic or two (animals.txt and the others). */
#ifndef WORDS_H
#define WORDS_H

#include "plat.h"

#define LETTERS_MAX     34              /* in an alphabet: what the screen has room for is 40 */
#define WORDS_MAX       130             /* from two topics */
#define TOPIC_WORDS     60              /* in a topic */
#define WORD_LONGEST    13
#define LEVELS          5
#define TOPICS_MAX      14
#define TOPIC_FILE      9
#define NO_TOPIC        0xff
#define RANKS           9

/* What the program says: the words before the "=" in words.txt, in this order (words.c) */
enum {
	SAY_NAME, SAY_LANGUAGE, SAY_TOPIC, SAY_ANY, SAY_PLAY, SAY_MIXTURE, SAY_GUESS, SAY_SPELL, SAY_MIXED, SAY_MISTAKE, SAY_LISTEN, SAY_CROSS,
	SAY_LEVEL, SAY_PLAYERS, SAY_ONE, SAY_FRIEND, SAY_SOUND, SAY_ON, SAY_OFF, SAY_START, SAY_WORD, SAY_LOOK, SAY_FIX, SAY_RIGHT,
	SAY_WAS, SAY_SCORE, SAY_UP, SAY_AGAIN, SAY_HONEY, SAY_UNTIL, SAY_TURN, SAY_WINS, SAY_DRAW, SAY_KNOWN, SAY_OURS, SAY_MOVE,
	SAY_CHOOSE, SAY_NEXT, SAY_OTHER, SAY_HELP, SAY_HEAR, SAY_LEAVE, SAY_ARROWS, SAY_BACK, SAY_ELSEWHERE, SAY_RANK, SAYS = SAY_RANK + RANKS
};

u8   path_add(char *path, u8 at, const char *words);     /* puts them there, and a 0; where the next ones go */

/* All text here is in the font's own code: ASCII, and Cyrillic from 192. */
u8   words_language(const char *folder);        /* 0: there is no words.txt that can be used */
u8   topics_count(void);
const char *topic_file(u8 topic);               /* "animals" */
const char *topic_name(u8 topic);
u8   words_load(const char *folder, u8 topic, u8 other);        /* other: NO_TOPIC, or a second one; 0: there are no words */

u8   words_count(void);
const char *words_word(u8 i);                   /* in capitals */
const char *words_clue(u8 i);                   /* with "___" in it, or "" */
u8   words_level(u8 i);                         /* 0: any */
u8   words_topic(u8 i);
u8   words_place(u8 i);                         /* which in its file, 0 to TOPIC_WORDS - 1 */
u8   words_spoken(u8 i);                        /* is there a recording of it? */
u8   words_voice(char *path, u8 at, u8 i);      /* the rest of its path, after the language's folder; where the next would go */
u16  words_hash(u8 i);                          /* to remember a word by */
const char *words_letters(void);                /* the alphabet, in capitals */
const char *words_pairs(void);
u8   words_key(u8 key);                         /* the letter a key stands for, by its place; 0xff = none */
const char *words_say(u8 what);

#endif
