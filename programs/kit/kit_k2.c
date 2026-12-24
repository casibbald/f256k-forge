/* The K2's part of the kit: starting, the loop, and the sound.  PROG_FOLDER is where the program is when it was not
 * started from the card. */
#include "kit.h"
#include "../../src/keys_k2.c"

static void screen_start(void);         /* src/plat_k2.c */
static void screen_end(void);

/* ---- tunes, on the first voice of the PSG: a note and how many ticks, again and again, then 0 ---- */
#define N_A3            508     /* 3.58 MHz / 32 / the note's frequency */
#define N_E4            339
#define N_C5            214
#define N_E5            170
#define N_G5            143
#define N_C6            107
static const u16 tunes[5][10] = {
	{ N_E5, 1, N_G5, 2, 0 },
	{ N_E4, 1, N_A3, 3, 0 },
	{ N_C5, 1, N_E5, 1, N_G5, 1, N_C6, 4, 0 },
	{ N_G5, 2, N_E5, 2, N_C5, 4, 0 },
	{ N_C5, 2, N_G5, 2, N_E5, 2, N_C6, 6, 0 }
};
static const u16 *tune_at;
static u8 tune_left;

static void psg(u8 value)
{
	POKE(VKY_PSG0, value);
}

static void tune_tick(void)
{
	if (tune_left && --tune_left)
		return;
	if (!tune_at || !*tune_at) {
		tune_at = NULL;
		psg(0x9f);
		return;
	}
	psg((u8)(0x80 | (*tune_at & 15)));
	psg((u8)(*tune_at >> 4 & 63));
	psg(0x93);
	tune_left = (u8)tune_at[1];
	tune_at += 2;
}

void kit_tune(u8 which)
{
	tune_at = tunes[which];
	tune_left = 0;
	tune_tick();
}

/* ---- the folder this program is in: the loader says what it was started as ---- */
static char started_from[PATH_MAX_LEN];

static void find_home(int argc, char *argv[])
{
	const char *path = argc > 0 && argc < 16 ? argv[0] : "";
	u8 i, folder = 0;

	started_from[0] = '/';
	for (i = 0; path[i] >= ' ' && path[i] <= '~' && i < PATH_MAX_LEN - 2; i++) {
		started_from[i + 1] = path[i];
		if (path[i] == '/')
			folder = i;
	}
	if (path[i] || !folder)                 /* it does not look like a path: started over the cable, say */
		path = PROG_FOLDER;
	else {
		started_from[folder + 1] = 0;
		return;
	}
	for (i = 0; path[i]; i++)
		started_from[i + 1] = path[i];
	started_from[i + 1] = 0;
}

int main(int argc, char *argv[])
{
	u8 key, frames, now;

	find_home(argc, argv);
	screen_start();
	POKE(VKY_SYS1, PEEK(VKY_SYS1) & (byte)~SYS_PSG_ST);     /* in both ears */
	for (key = 0x9f; key != 0x1f; key += 0x20)
		psg(key);
	frames = kernelGetTimerAbsolute(TIMER_FRAMES);
	prog_start(started_from, (u16)(kernelGetTimerAbsolute(TIMER_SECONDS) << 8 | frames));
	for (;;) {
		now = kernelGetTimerAbsolute(TIMER_FRAMES);
		if ((u8)(now - frames) >= 4) {          /* 60 / TICKS_A_SECOND */
			frames = now;
			prog_tick();
			tune_tick();
		}
		kernelNextEvent();
		if (kernelError) {
#ifdef PROG_IDLE
			if (!prog_idle())
#endif
				kernelCall(Yield);
		} else if (kernelEventData.type == (byte)kernelEvent(key.PRESSED)) {
			key = key_of();
			if (key && prog_key(key) == KIT_LEAVE) {
				psg(0x9f);
				screen_end();
				restart();
			}
		}
	}
	return 0;
}

