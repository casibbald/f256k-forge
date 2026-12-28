/* Spoken words from the card: small MP3 files, which the K2's own chip for it plays (VS1053b).  A program that uses it defines
 * PROG_VOICE before kit_k2.c, and includes voice_k2.c. */
#ifndef VOICE_H
#define VOICE_H

#include "plat.h"

#define VOICE_ROOM      16384u          /* the longest file, in bytes: about three seconds */

void voice_say(const char *path);       /* reads it, and starts; the file has to be there */
void voice_feed(void);                  /* as often as there is time */

#endif
