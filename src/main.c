/* Forge for the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.
 * One translation unit: the other files are included at the end.
 *
 * Build with oscar64's default optimisation (other programs found -O2 and -Os miscompiling).
 *
 * Memory: the program has $0280-$9FFF.  $A000-$BFFF holds the large tables (desk.c): f256lib
 * maps RAM there when it starts, so nothing needed before that, or that must start as zero, may
 * be there. */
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

#include "desk.h"
#include "ui.h"

static u16 mouse_x = 320, mouse_y = 240;
static u8  mouse_down;

static void run_program(const char *path);
static void run_named(const char *name);
static void screen_start(void);
static void screen_end(void);

static u8 from_bcd(u8 n)
{
	return (u8)((n >> 4) * 10 + (n & 15));
}

static void tell_time(void)
{
	static volatile struct rtc_time_t now;

	kernelArgs->u.common.buf = (const uint8_t *)&now;
	kernelArgs->u.common.buflen = sizeof(now);
	kernelCall(Clock.GetTime);
	desk_clock(from_bcd(now.hours), from_bcd(now.minutes));
}

/* Start the K2 afresh, by the kernel's own way in: a cartridge first, then SuperBASIC.  Not f256Reset(): on
 * a K2 its reset does nothing, and it then puts memory where the kernel is and jumps to what lies there. */
static void restart(void)
{
	u8 from = kernelGetTimerAbsolute(TIMER_FRAMES);

	do                                        /* the key must be up, or what starts next gets it too */
		kernelNextEvent();
	while (kernelEventData.type != kernelEvent(key.RELEASED) && (u8)(kernelGetTimerAbsolute(TIMER_FRAMES) - from) < 60);
	__asm volatile { sei }
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
	POKE(VKY_MSTR_CTRL_1, 0);
	POKE(VKY_MSTR_CTRL_0, 1);                 /* letters only */
	POKE_MEMMAP(MMU_MEM_CTRL, 0xb3);
	POKE_MEMMAP(MMU_MEM_BANK_7, 0x7f);        /* the kernel's start, in flash */
	__asm volatile { jmp ($fffc) }
}

static void act(u8 action)
{
	switch (action) {
	case DO_RUN:
		screen_end();
		run_program(desk_run_path());
		screen_start();
		desk_trouble("That did not start", "The K2's program loader is missing.");
		break;
	case DO_BASIC:
		screen_end();
		run_named("basic");
		screen_start();
		desk_trouble("That did not start", "SuperBASIC is not in this K2.");
		break;
	case DO_RESTART:
		screen_end();
		restart();
		break;
	}
}

/* Keys that come without a letter, by the kernel's own numbers. */
static u8 key_of(void)
{
	if (!kernelEventData.u.key.flags && kernelEventData.u.key.ascii)
		return kernelEventData.u.key.ascii;
	switch (kernelEventData.u.key.raw) {
	case 0x06:                              /* the Foenix key, left of SHIFT: the menu, as RUN STOP */
	case 0x07: return KEY_ESC;
	case 0x92: return KEY_BACKSPACE;
	case 0x93: return KEY_TAB;
	case 0x94: return KEY_ENTER;
	case 0x95: return KEY_ESC;
	case 0xb3: return KEY_HOME;
	case 0xb4: return KEY_END;
	case 0xb6: return KEY_UP;
	case 0xb7: return KEY_DOWN;
	case 0xb8: return KEY_LEFT;
	case 0xb9: return KEY_RIGHT;
	}
	return 0;
}

static u16 moved(u16 from, int8_t by, u16 limit)
{
	int16_t to = (int16_t)from + by;

	return to < 0 ? 0 : to >= (int16_t)limit ? (u16)(limit - 1) : (u16)to;
}

static void mouse_moved(void)
{
	u8 down = kernelEventData.u.mouse.delta.buttons & 1;

	mouse_x = moved(mouse_x, kernelEventData.u.mouse.delta.x, 640);
	mouse_y = moved(mouse_y, kernelEventData.u.mouse.delta.y, 480);
	POKEW(PS2_M_X_LO, mouse_x);
	POKEW(PS2_M_Y_LO, mouse_y);
	POKE(PS2_M_MODE_EN, 1);
	if (down && !mouse_down)
		act(desk_click((u8)(mouse_x / 8), (u8)(mouse_y / 8)));
	else if (down)
		desk_drag((u8)(mouse_x / 8), (u8)(mouse_y / 8));
	else if (mouse_down)
		desk_drop();
	mouse_down = down;
}

/* "make try KEYS=..." builds a program that presses these keys itself, one a second: for trying
 * things on a K2 that nobody is sitting at. */
#ifdef TEST_KEYS
#include "../build/test_keys.h"
static u8 test_at, test_wait;

static u8 test_key(void)
{
	u8 now = kernelGetTimerAbsolute(TIMER_SECONDS);

	if (now == test_wait || !test_keys[test_at])
		return 0;
	test_wait = now;
	return test_keys[test_at++];
}
#endif

int main(int argc, char *argv[])
{
	u8 key, second = 0, now;

	screen_start();
	desk_start();
	tell_time();
	for (;;) {
		kernelNextEvent();
		if (kernelError) {
			now = kernelGetTimerAbsolute(TIMER_SECONDS);
			if (now != second)
				tell_time();
			second = now;
#ifdef TEST_KEYS
			key = test_key();
			if (key)
				act(desk_key(key));
#endif
			kernelCall(Yield);
		} else if (kernelEventData.type == (byte)kernelEvent(key.PRESSED)) {
			key = key_of();
			if (key)
				act(desk_key(key));
		} else if (kernelEventData.type == (byte)kernelEvent(mouse.DELTA))
			mouse_moved();
	}
	return 0;
}

#include "ui.c"
#include "card.c"
#include "names.c"
#include "desk.c"
#include "plat_k2.c"
