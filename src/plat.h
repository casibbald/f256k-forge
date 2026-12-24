/* What the desktop needs from the machine.  plat_k2.c does it on the F256K2; tests/plat_host.c
 * does it on the computer the tests run on, with a pretend screen and a pretend card. */
#ifndef PLAT_H
#define PLAT_H

#include <stdint.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;

/* ---- the screen: 80 x 60 characters over 320 x 240 graphics ---- */
/* Letters.  The font has none outside 32-126: those show as "?", so that a strange name can be seen. */
#ifdef SHOW_CYRILLIC            /* for programs whose words are in the font's own code: 192-255 is Cyrillic */
#define SHOWN(c)        ((u8)(c) < 32 || ((u8)(c) > 126 && (u8)(c) < 192) ? '?' : (c))
#else
#define SHOWN(c)        ((u8)(c) < 32 || (u8)(c) > 126 ? '?' : (c))
#endif
void plat_put(u8 x, u8 y, const char *text, u8 length, u8 colour);
void plat_fill(u8 x, u8 y, u8 glyph, u8 length, u8 colour);
u8   plat_colour_at(u8 x, u8 y);

/* Icon number "slot" (0-47) with its top left at a character cell.  kind = ICON_...; on = what it
 * stands on: ON_GROUND or ON_WHITE.  Opaque characters cover icons. */
#define ON_GROUND       0
#define ON_WHITE        1
#define ICON_SLOTS      48
void plat_icon(u8 slot, u8 kind, u8 x, u8 y, u8 on);
void plat_icon_off(u8 slot);

/* ---- the card: paths start with "/" and have no "/" at the end, but for "/" itself ---- */
#define NAME_MAX_LEN    40      /* longer names are not listed */
#define PATH_MAX_LEN    112     /* what fits the page that hands a path to the program loader */

u8   plat_dir_open(const char *path);                           /* 0: there is no such folder, or no card */
u8   plat_dir_next(char *name, u8 *is_folder, u32 *sectors);    /* 0: no more */
void plat_dir_close(void);
/* A file, from its start to its end, one at a time and no listing meanwhile. */
#define READ_ROOM       240                                     /* the most to ask for at once */
#define READ_TROUBLE    255
u8   plat_open(const char *path);                               /* 0: there is no such file */
u8   plat_read(char *into, u8 room);                            /* how many bytes; 0 = the end */
void plat_shut(void);
u8   plat_create(const char *path);                             /* a new one, in place of what was there */
u8   plat_write(const char *from, u8 length);                   /* more of it, 240 at most; 0: could not */

/* Small files, whole: at most 240 bytes. */
#define LOAD_NONE       254     /* there is no such file */
#define LOAD_TROUBLE    255     /* there is, and it cannot be read */
u8   plat_load(const char *path, char *into, u8 room);          /* how many bytes, or one of those */
u8   plat_save(const char *path, const char *from, u8 length);  /* in place of what was there; 0: could not */
u8   plat_make_folder(const char *path);
u8   plat_delete(const char *path);
u8   plat_rename(const char *path, const char *to);             /* both whole paths, in the same folder */
u32  plat_free_kb(void);           /* as the last whole listing found it; 0 = not known */

#endif
