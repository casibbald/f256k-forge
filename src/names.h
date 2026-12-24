/* Who is at the K2: the children's names and pictures, and which of them is playing now.  Programs use this too:
 * names_load() says who is here, and names_file() where that child's results are kept. */
#ifndef NAMES_H
#define NAMES_H

#include "plat.h"

#define KIDS_MAX        8
#define KID_LETTERS     10
#define KID_NONE        0xff
#define FACES           8
#define NUMBER_MAX      99

struct kid
{
	u8   number;                    /* 1-99, never used again: the results' files are named after it */
	u8   face;                      /* 0-7 */
	char name[KID_LETTERS + 1];
};

struct kids
{
	u8         count, now, next;    /* now: which of them, KID_NONE = a guest; next: the next new number */
	struct kid kid[KIDS_MAX];
};

/* What names_load() found */
#define NAMES_FINE      0
#define NAMES_NEW       1               /* there is no such file yet */
#define NAMES_TROUBLE   2               /* there is, and it cannot be read: do not write over it */

#define NAMES_FOLDER    "/System"
#define NAMES_PATH      "/System/names.txt"

u8   names_load(struct kids *k);                                /* always leaves something that can be used */
u8   names_save(const struct kids *k);                          /* 0: it could not be written */
u8   names_add(struct kids *k, const char *name, u8 face);      /* and makes it the one who is here; 0: full */
void names_remove(struct kids *k, u8 which);
void names_file(char *path, u8 number, const char *program);    /* "/System/3-spelling.txt" */
u8   names_is_file(const char *file, u8 number);                /* does this file in /System belong to that child? */

#endif
