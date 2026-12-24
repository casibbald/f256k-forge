#ifndef PLAT_HOST_H
#define PLAT_HOST_H

#include "../src/plat.h"
#include <stdio.h>

struct host_file
{
	const char *path;
	u8          folder;
	u32         sectors;
};

extern const struct host_file *host_card;       /* ends with a path of 0; 0 itself = no card */
extern u8  host_char[60][80], host_colour[60][80];
extern u8  host_page[240][320], host_page_on, host_page_mixed[33][3];   /* programs/kit/page.h */
extern int host_wild;                           /* how often something was drawn off the screen */

void host_clear(void);
int  host_sees(const char *words);              /* are they on the screen, in one row? */
int  host_row(const char *words);
const char *host_file_text(const char *path);  /* what has been saved there; 0 = nothing */
void host_put_file(const char *path, const char *text);
void host_forget_files(void);
extern int host_locked;                         /* saving fails */
extern const char *host_mount, *host_mounted;    /* files under this path are read from this folder of ours */
void host_dump(FILE *to);                       /* the characters, the colours and the icons, for k2_sim.py */
int  host_picture(const char *file);            /* what the K2 would show, as a .ppm of 640 x 480 */

#endif
