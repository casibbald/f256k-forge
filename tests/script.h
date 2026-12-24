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

/* test script steps out [/path ours ...]: those small files are on the card, and what is in them at the end is
 * written down too. */
static int run_script(const char *home, int argc, char **argv)
{
	FILE *in = fopen(argv[2], "r"), *to = fopen(argv[3], "wb"), *f;
	char kind, text[256];
	int  i;
	int  n;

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
		if (kind == 'k')
			prog_key((u8)n);
		else
			while (n--) {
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
