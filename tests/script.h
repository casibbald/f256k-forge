/* A program's test in "script" mode, for tests/k2_sim.py: do these steps, and write down the screen after each. */
#ifndef SCRIPT_H
#define SCRIPT_H

#include "plat_host.h"
#include <stdio.h>

#ifdef PROG_IDLE
#define IDLE()  do { } while (prog_idle())
#else
#define IDLE()  do { } while (0)
#endif

#ifdef PROG_FRAME
static u8 held_bit(u8 key)
{
	return key == KEY_UP ? HELD_UP : key == KEY_DOWN ? HELD_DOWN : key == KEY_LEFT ? HELD_LEFT : key == KEY_RIGHT ? HELD_RIGHT : key == ' ' ? HELD_SPACE : 0;
}
#endif

/* test script steps out [/path ours ...]: those small files are on the card, and what is in them at the end is
 * written down too. */
static int run_script(const char *home, int argc, char **argv)
{
	FILE *in = fopen(argv[2], "r"), *to = fopen(argv[3], "wb"), *f;
	char kind, text[256];
	int  i;
	int  n;
#ifdef PROG_FRAME
	u8   held = 0;
#endif

	if (!in || !to)
		return 1;
	host_forget_files();
	for (i = 4; i + 1 < argc; i += 2) {
		f = fopen(argv[i + 1], "r");
		if (!f)
			return 1;
		text[fread(text, 1, 255, f)] = 0;
		fclose(f);
		host_put_file(argv[i], text);
	}
	host_clear();
	for (n = 0; n < 60 * 80; n++)
		host_colour[n / 80][n % 80] = INK(C_INK, C_CLEAR);
	prog_start(home, 21);                           /* k2_sim.py's FIRST_FRAME */
	IDLE();
	host_dump(to);
	while (fscanf(in, " %c %d", &kind, &n) == 2) {
		if (kind == 'k' || kind == 'd') {
#ifdef PROG_FRAME
			if (kind == 'd')
				held |= held_bit((u8)n);
#endif
			prog_key((u8)n);
		}
#ifdef PROG_FRAME
		else if (kind == 'u')
			held &= (u8)~held_bit((u8)n);
#endif
		else
			while (n--) {
#ifdef PROG_FRAME
				prog_frame(held);
#endif
				prog_tick();
				IDLE();
			}
		IDLE();
		host_dump(to);
	}
	for (i = 4; i + 1 < argc; i += 2)
		fprintf(to, "%s\n--\n", host_file_text(argv[i]));
	fclose(in);
	fclose(to);
	return 0;
}

#endif
