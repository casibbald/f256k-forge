/* Spelling B on the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.  One translation unit.
 *
 * Memory: the program has $0280-$9FFF; $A000-$BFFF holds the words (words.c).  The pictures are unpacked to
 * $010000 (src/plat_k2.c). */
#define WITHOUT_BITMAP
#define WITHOUT_TILE
#define WITHOUT_SPRITE
#define WITHOUT_TEXT
#define WITHOUT_FILE
#define WITHOUT_RANDOM
#define WITHOUT_VGMPLAY
#define WITHOUT_FILEPICKER
#define WITHOUT_MIDIPLAY
#define WITHOUT_MIDIIN
#define WITHOUT_MIDI
#define WITHOUT_DISPATCH
#define WITHOUT_SID
#define WITHOUT_OPL3
#define WITHOUT_PSG
#define WITHOUT_PADS
#define WITHOUT_MOUSE
#define WITHOUT_LEDS
#define WITHOUT_LCD
#define WITHOUT_TIMER0
#define WITHOUT_VS1053B
#define WITHOUT_UART
#define WITHOUT_RTC
#define WITHOUT_GENERAL
#define WITHOUT_PLATFORM
#define WITHOUT_KEYBOARD
#include "f256lib.h"

#pragma region(main, 0x0280, 0xa000, , , {code, data, bss, heap, stack})
#pragma section(tables, 0, , , bss)
#pragma region(tables, 0xa000, 0xc000, , , {tables})
#pragma heapsize(0)
#pragma stacksize(768)

#define SHOW_CYRILLIC
#include "spell.h"
#include "gen_assets.h"         /* this program's own: it keeps src/gen_assets.h out */
#include "../../src/keys.h"
#include "../../src/ui.h"
#include "../../src/keys_k2.c"

static void screen_start(void);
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
		tune_at = 0;
		psg(0x9f);
		return;
	}
	psg((u8)(0x80 | (*tune_at & 15)));
	psg((u8)(*tune_at >> 4 & 63));
	psg(0x93);
	tune_left = (u8)tune_at[1];
	tune_at += 2;
}

void spell_tune(u8 which)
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
		path = "Applications/Spelling B";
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
	spell_start(started_from, (u16)(kernelGetTimerAbsolute(TIMER_SECONDS) << 8 | frames));
	for (;;) {
		now = kernelGetTimerAbsolute(TIMER_FRAMES);
		if ((u8)(now - frames) >= 4) {          /* 60 / TICKS_A_SECOND */
			frames = now;
			spell_tick();
			tune_tick();
		}
		kernelNextEvent();
		if (kernelError)
			kernelCall(Yield);
		else if (kernelEventData.type == (byte)kernelEvent(key.PRESSED)) {
			key = key_of();
			if (key && spell_key(key) == SPELL_LEAVE) {
				psg(0x9f);
				screen_end();
				restart();
			}
		}
	}
	return 0;
}

#include "../../src/ui.c"
#include "../../src/names.c"
#include "words.c"
#include "spell.c"
#include "../../src/plat_k2.c"
