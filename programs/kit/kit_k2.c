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
#ifdef FONT_APART
#pragma bss(tables)
#endif
static char started_from[PATH_MAX_LEN];
#ifdef FONT_APART
#pragma bss(bss)
#endif

static void find_home(int argc, char *argv[])
{
	const char *path = argc > 0 && argc < 16 ? argv[0] : "";
	u8 i, folder = 0;

	kit_told[0] = 0;
	if (argc > 1 && argc < 16)
		for (i = 0; argv[1][i] >= ' ' && argv[1][i] <= '~' && i < PATH_MAX_LEN - 1; i++) {
			kit_told[i] = argv[1][i];
			kit_told[i + 1] = 0;
		}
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

#ifdef PROG_FRAME
static u8  held;
static int mouse_x = 320, mouse_y = 240;

static u8 held_key(u8 key)
{
	switch (key) {
	case KEY_UP:
		return HELD_UP;
	case KEY_DOWN:
		return HELD_DOWN;
	case KEY_LEFT:
		return HELD_LEFT;
	case KEY_RIGHT:
		return HELD_RIGHT;
	case ' ':
		return HELD_SPACE;
	}
	return 0;
}

static int within(int at, int most)
{
	if (at < 0)
		return 0;
	return at > most ? most : at;
}

static void mouse_event(void)
{
	mouse_x = within(mouse_x + (int8_t)kernelEventData.u.mouse.delta.x, 639);
	mouse_y = within(mouse_y + (int8_t)kernelEventData.u.mouse.delta.y, 479);
	prog_mouse((u16)mouse_x, (u16)mouse_y, kernelEventData.u.mouse.delta.buttons);
}
#endif

#ifdef PROG_KEYS
/* The kernel tells of every key when it goes down and when it comes up, and no more. */
/* Its numbers for the keys that change others: 0 and 1 SHIFT, 2 and 3 CTRL, 4 and 5 ALT, 6 and 7 the Foenix key. */
static u8 key_mods, key_held, key_since, key_again, key_times;     /* key_mods: 1 SHIFT, 2 CTRL */

/* What was typed waits here: the kernel's own queue is short, and when a key's coming up is lost, the key seems to be held
 * for ever.  So it is emptied before each key is worked on, and also while the card is busy (src/plat_k2.c). */
#define KEYS_KEPT       32
#ifdef FONT_APART
#pragma bss(tables)
#endif
static u8 kept_type[KEYS_KEPT], kept_raw[KEYS_KEPT], kept_ascii[KEYS_KEPT], kept_flags[KEYS_KEPT], kept_in, kept_out, kept_lost;
#ifdef FONT_APART
#pragma bss(bss)
#endif

static __noinline u8 key_room(void)
{
	return ((u8)(kept_in + 1) & (KEYS_KEPT - 1)) != kept_out;
}

static void key_meanwhile(void)
{
	u8 type = kernelEventData.type;

	if (type != (byte)kernelEvent(key.PRESSED) && type != (byte)kernelEvent(key.RELEASED))
		return;
	if (!key_room()) {
		kept_lost = 1;
		return;
	}
	kept_type[kept_in] = type;
	kept_raw[kept_in] = kernelEventData.u.key.raw;
	kept_ascii[kept_in] = kernelEventData.u.key.ascii;
	kept_flags[kept_in] = kernelEventData.u.key.flags;
	kept_in = (u8)(kept_in + 1) & (KEYS_KEPT - 1);
}

static void next_event(void)                    /* only keys: as kernelNextEvent() would give them */
{
	while (key_room()) {
		kernelNextEvent();
		if (kernelError)
			break;
		key_meanwhile();
	}
	kernelError = kept_in == kept_out;
	if (kernelError) {
		if (kept_lost)
			key_mods = key_held = kept_lost = 0;
		return;
	}
	kernelEventData.type = kept_type[kept_out];
	kernelEventData.u.key.raw = kept_raw[kept_out];
	kernelEventData.u.key.ascii = kept_ascii[kept_out];
	kernelEventData.u.key.flags = kept_flags[kept_out];
	kept_out = (u8)(kept_out + 1) & (KEYS_KEPT - 1);
}

static u8 key_came_up(void)                     /* the key that was the last to be worked on */
{
	while (kept_out != kept_in) {
		if (kept_type[kept_out] == (byte)kernelEvent(key.RELEASED))
			return 1;
		kept_out = (u8)(kept_out + 1) & (KEYS_KEPT - 1);
	}
	return 0;
}

static u8 mod_of(u8 raw)
{
	return raw < 2 ? 1 : raw < 4 ? 2 : 0;
}

static u8 wide_key(void)
{
	u8 raw = kernelEventData.u.key.raw, key = 0;

	if (raw == 0x91)
		key = KEY_DELETE;
	else if (raw >= 0x81 && raw <= 0x88)
		return (u8)(KEY_F1 + raw - 0x81);
	else if (raw == 0xb1)                           /* PAGE UP and DOWN, on a keyboard that has them */
		return KEY_WITH_CTRL + KEY_UP;
	else if (raw == 0xb2)
		return KEY_WITH_CTRL + KEY_DOWN;
	if (key_mods & 2 && (raw | 32) >= 'a' && (raw | 32) <= 'z')
		return (u8)(KEY_CTRL + (raw & 31));
	if (!key)
		key = key_of();
	if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN || key == KEY_HOME || key == KEY_END) {
		if (key_mods & 2)
			return (u8)(KEY_WITH_CTRL + key);
		if (key_mods & 1)
			return (u8)(KEY_SHIFTED + key);
	}
	return key;
}

static void key_goes_on(u8 now)                 /* once for each frame */
{
	if (!key_held || (u8)(now - key_since) < key_again)
		return;
	key_times++;
	if (key_times == 250 || (key_times == 40 && key_held >= ' '))
		key_held = 0;                           /* nobody means that many */
	key_since = now;
	key_again = 3;
	if (key_held)
		prog_key(key_held);
}
#endif

int main(int argc, char *argv[])
{
	u8 key, frames, now;
#ifdef PROG_FRAME
	u8 seen;
#endif

	find_home(argc, argv);
	screen_start();
	POKE(VKY_SYS1, PEEK(VKY_SYS1) & (byte)~SYS_PSG_ST);     /* in both ears */
	for (key = 0x9f; key != 0x1f; key += 0x20)
		psg(key);
	frames = kernelGetTimerAbsolute(TIMER_FRAMES);
#ifdef PROG_KEYS
	key_mods = key_held = kept_in = kept_out = kept_lost = 0;
#endif
	prog_start(started_from, (u16)(kernelGetTimerAbsolute(TIMER_SECONDS) << 8 | frames));
#ifdef PROG_FRAME
	seen = frames;
#endif
	for (;;) {
#ifdef PROG_VOICE
		voice_feed();
#endif
		now = kernelGetTimerAbsolute(TIMER_FRAMES);
#ifdef PROG_FRAME
		if (now != seen) {
			seen = now;
			prog_frame(held);
		}
#endif
		if ((u8)(now - frames) >= 4) {          /* 60 / TICKS_A_SECOND */
			frames = now;
			prog_tick();
			tune_tick();
		}
#ifdef PROG_KEYS
		next_event();
#else
		kernelNextEvent();
#endif
		if (kernelError) {
#ifdef PROG_IDLE
			if (!prog_idle())
#endif
				kernelCall(Yield);
#ifdef PROG_KEYS
			key_goes_on(now);
#endif
		} else if (kernelEventData.type == (byte)kernelEvent(key.PRESSED)) {
#ifdef PROG_KEYS
			key = kernelEventData.u.key.raw;
			if (key < 6 && kernelEventData.u.key.flags) {
				key_mods |= mod_of(key);
				continue;
			}
			key = wide_key();
			key_held = leaves(key) || key == KEY_ENTER || (key > KEY_CTRL && key <= KEY_CTRL + 26) ? 0 : key;
			key_since = now;
			key_again = 24;
			key_times = 0;
#else
			key = key_of();
#endif
#ifdef PROG_FRAME
			held |= held_key(key);
#endif
			if (key && prog_key(key) == KIT_LEAVE) {
				psg(0x9f);
				screen_end();
				restart();
			}
		}
#ifdef PROG_KEYS
		else if (kernelEventData.type == (byte)kernelEvent(key.RELEASED)) {
			key = kernelEventData.u.key.raw;
			if (key < 6 && kernelEventData.u.key.flags)
				key_mods &= (u8)~mod_of(key);
			else
				key_held = 0;
		}
#endif
#ifdef PROG_FRAME
		else if (kernelEventData.type == (byte)kernelEvent(key.RELEASED))
			held &= (u8)~held_key(key_of());
		else if (kernelEventData.type == (byte)kernelEvent(mouse.DELTA))
			mouse_event();
#endif
	}
	return 0;
}

