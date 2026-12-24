/* The card: paths, a sorted listing of one folder, and the programs to put in the menu. */
#ifndef CARD_H
#define CARD_H

#include "plat.h"

#define KIND_FOLDER     0       /* folders sort first */
#define KIND_PROGRAM    1       /* .pgz */
#define KIND_TEXT       2       /* .txt .rtf .bas .pas: for the Editor */
#define KIND_OTHER      3

#define LIST_MAX        96
#define LIST_NAMES      2560

struct listing
{
	u8   count, more;           /* more: there was no room for all */
	u8   kind[LIST_MAX];
	u16  sectors[LIST_MAX];     /* 512 bytes each; 0xffff = that many or more */
	u16  name[LIST_MAX];        /* where its name starts in names */
	char names[LIST_NAMES];
};

#define APPS_MAX        24
#define GROUPS_MAX      6
#define APP_NAME        20
#define GROUP_NONE      0xff

struct app
{
	char name[APP_NAME];        /* its folder's name: what the menu shows */
	char path[PATH_MAX_LEN];    /* the .pgz */
	u8   group;                 /* GROUP_NONE, or which group it is in */
};

struct apps
{
	u8         count, groups;
	struct app app[APPS_MAX];
	char       group[GROUPS_MAX][APP_NAME];
};

#define APPS_FOLDER     "/Applications"

u8   same_name(const char *a, const char *b);                   /* capitals do not matter */
u8   ends_with(const char *name, const char *ending);
u8   path_add(char *path, const char *name);                    /* 0: it would be too long; path as it was */
void path_up(char *path);
void shorten(char *out, const char *name, u8 width);            /* at most width letters; "~" where cut */
u8   size_words(char *out, u16 sectors);                        /* "62 KB"; the length */
u8   free_words(char *out, u32 kb);                        /* "29.8 GB free" */

u8   card_list(const char *path, struct listing *into);         /* 0: could not */
const char *list_name(const struct listing *l, u8 i);
void card_apps(struct apps *a, struct listing *scratch);     /* uses scratch; what was in it is gone */

#endif
