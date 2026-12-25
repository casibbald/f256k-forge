/* Put Forge on the 256 KB flash cartridge (an SST39VF020), from the K2 itself.
 *
 * tools/make_cart.py lays the image in memory at $040000: one block with the number of blocks,
 * then the blocks.  Only those blocks of the cartridge are changed.  The first block, which is
 * what makes the K2 start from it, is cleared first and written last: a cartridge that was cut
 * off half way is skipped, not started. */
#ifndef NO_ASK          /* only asking needs the library, for its keys */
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
#pragma region(main, 0x0280, 0x6000, , , {code, data, bss, heap, stack})
#pragma heapsize(0)
#endif
#pragma stacksize(512)

#undef MMU_CTRL
#define MMU_CTRL (*(volatile char *)0x0000)
#undef IO_CTRL
#define IO_CTRL  (*(volatile char *)0x0001)
#define MAP_A    (*(volatile char *)0x000b)      /* what is seen at $6000: the cartridge */
#define MAP_B    (*(volatile char *)0x000c)      /* and at $8000: the image */
#define FLASH    ((volatile char *)0x6000)
#define IMAGE    ((volatile char *)0x8000)
#define SCREEN   ((volatile char *)0xc000)
#define KEYS     ((volatile char *)0xdb80)

#define CART     0x80
#define IMAGE_BLOCK 0x20

/* How far it is, for tools/peek.py over the cable: 'F', the block it is at, and at the end 'E' and the result. */
#define TOLD     ((volatile char *)0x5ff0)

enum { FINE, NO_CARTRIDGE, NOT_ERASED, NOT_WRITTEN };

static char old_mmu, old_a, old_b;

static void say(char row, const char *s)
{
	unsigned at = 80 * (unsigned)row + 8;

	IO_CTRL = 2;
	while (*s) SCREEN[at++] = *s++;
	IO_CTRL = 0;
}

static void screen_clear(void)
{
	unsigned n;

	*(volatile char *)0xd000 = 1;           /* letters only */
	*(volatile char *)0xd001 = 0;
	IO_CTRL = 3;
	for (n = 0; n < 4800; n++) SCREEN[n] = 0xf0;
	IO_CTRL = 2;
	for (n = 0; n < 4800; n++) SCREEN[n] = ' ';
	IO_CTRL = 0;
}

/* The chip only listens after these writes, so nothing changes by accident. */
static void command(char c)
{
	MAP_A = CART + 2; FLASH[0x1555] = 0xaa;
	MAP_A = CART + 1; FLASH[0x0aaa] = 0x55;
	MAP_A = CART + 2; FLASH[0x1555] = c;
}

static char chip_found(void)
{
	char maker, chip;

	command(0x90);
	MAP_A = CART;
	maker = FLASH[0];
	chip = FLASH[1];
	command(0xf0);
	return maker == 0xbf && chip == 0xd6;
}

/* The chip answers with the byte itself once it is written, and $FF once erased. */
static char settled(volatile char *at, char want)
{
	unsigned n;

	for (n = 0; n < 60000; n++)
		if (*at == want)
			return 1;
	return 0;
}

/* Where a block of the image goes: 0-3, then 8-11, 16-19 and 24-27.  The address line A15 of the first cartridge came to
 * nothing one day, and blocks 4-7 were 0-3 once more.  The half without that line has room for Forge four times over. */
static char place(char block)
{
	return CART + block + (block & 0x1c);
}

static char erase(char block)
{
	char half;

	for (half = 0; half < 2; half++) {
		volatile char *at = FLASH + (half ? 0x1000 : 0);

		command(0x80);
		MAP_A = CART + 2; FLASH[0x1555] = 0xaa;
		MAP_A = CART + 1; FLASH[0x0aaa] = 0x55;
		MAP_A = place(block);
		*at = 0x30;
		if (!settled(at, 0xff))
			return 0;
	}
	return 1;
}

static char spoilt(unsigned n)                          /* which byte, and what is there instead */
{
	TOLD[4]++;
	TOLD[5] = (char)n;
	TOLD[6] = (char)(n >> 8);
	TOLD[7] = IMAGE[n];
	TOLD[8] = FLASH[n];
	return 0;
}

static char right(char block)
{
	unsigned n;

	MAP_B = IMAGE_BLOCK + 1 + block;
	MAP_A = place(block);
	for (n = 0; n < 8192; n++)
		if (FLASH[n] != IMAGE[n])
			return spoilt(n);
	return 1;
}

static char write_block(char block)
{
	unsigned n;

	MAP_B = IMAGE_BLOCK + 1 + block;
	for (n = 0; n < 8192; n++) {
		char c = IMAGE[n];

		if (c == 0xff)
			continue;
		command(0xa0);
		MAP_A = place(block);
		FLASH[n] = c;
		if (!settled(FLASH + n, c))
			return spoilt(n);
	}
	return right(block);
}

static char install(void)
{
	char blocks, b, tries, all;

	MAP_B = IMAGE_BLOCK;
	blocks = IMAGE[0];
	if (!chip_found())
		return NO_CARTRIDGE;
	TOLD[0] = 'F';
	TOLD[2] = TOLD[4] = 0;
	for (b = 0; b < blocks; b++)
		if (!erase(b))
			return NOT_ERASED;
	for (b = blocks; b; b--) {
		TOLD[1] = b;
		for (tries = 0; !write_block(b - 1); tries++)
			if (tries == 3 || !erase(b - 1))
				return NOT_WRITTEN;
	}
	/* With a poor contact, what was meant for one block can go to another: so all of it once more, until all is right. */
	for (tries = 0; tries < 8; tries++) {
		TOLD[9] = tries;
		all = 1;
		for (b = blocks; b; b--)
			if (!right(b - 1)) {
				all = 0;
				if (erase(b - 1))
					write_block(b - 1);
			}
		if (all)
			return FINE;
	}
	return NOT_WRITTEN;
}

#ifndef NO_ASK
/* Enter: yes.  Any other key: no. */
static char agreed(void)
{
	for (;;) {
		kernelNextEvent();
		if (kernelError)
			kernelCall(Yield);
		else if (kernelEventData.type == (byte)kernelEvent(key.PRESSED))
			return kernelEventData.u.key.ascii == 13 || kernelEventData.u.key.raw == 0x94;
	}
}
#endif

#ifdef NO_ASK
int main(void)
#else
int main(int argc, char *argv[])
#endif
{
	char result;

	screen_clear();
	say(4, "Forge: install on the cartridge");
#ifndef NO_ASK
	say(7, "The K2 will start with Forge when this cartridge is in.");
	say(8, "The first part of the cartridge will be replaced.");
	say(11, "Enter: install     Any other key: leave it alone");
	if (!agreed()) {
		say(14, "Nothing was changed. Press Reset to go on.");
		for (;;) ;
	}
#endif
	say(14, "Writing. Do not switch off.");
	__asm { sei }
	old_mmu = MMU_CTRL;
	MMU_CTRL = 0xb3;
	old_a = MAP_A;
	old_b = MAP_B;
	result = install();
	TOLD[2] = 'E';
	TOLD[3] = result;
	MAP_A = old_a;
	MAP_B = old_b;
	MMU_CTRL = old_mmu;
	switch (result) {
	case FINE:
		say(17, "Done, and checked. Press Reset to start Forge.");
		say(19, "If it does not start, see that DIP switch 1 is off.");
		break;
	case NO_CARTRIDGE:
		say(17, "No flash cartridge found. Switch off, push it in, and try again.");
		break;
	case NOT_ERASED:
		say(17, "The cartridge could not be cleared. It may be worn out.");
		break;
	default:
		say(17, "The cartridge did not keep what was written. Try again.");
		break;
	}
	for (;;) ;
	return 0;
}
