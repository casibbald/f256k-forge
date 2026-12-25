/* Look at the flash cartridge, from the K2 itself, and change nothing on it.
 * Shows the DIP switches, the flash chip's own number and the start of every 8 KB block. */
#pragma stacksize(512)
#define MMU_CTRL (*(volatile char *)0x0000)
#define IO_CTRL  (*(volatile char *)0x0001)
#define WINDOW   (*(volatile char *)0x000b)      /* what is seen at $6000 */
#define FLASH    ((volatile char *)0x6000)
#define SCREEN   ((volatile char *)0xc000)

static char block[32][8];
static char used[32];
static unsigned at;

static void put(char c)
{
	SCREEN[at++] = c;
}

static void hex(char n)
{
	put("0123456789ABCDEF"[n >> 4]);
	put("0123456789ABCDEF"[n & 15]);
}

static void say(const char *s)
{
	while (*s) put(*s++);
}

/* the chip's command signal: these three writes, in this order */
static void command(char c)
{
	WINDOW = 0x82; FLASH[0x1555] = 0xaa;
	WINDOW = 0x81; FLASH[0x0aaa] = 0x55;
	WINDOW = 0x82; FLASH[0x1555] = c;
}

int main(void)
{
	char b, i, old_mmu, old, maker, chip, dips, id;
	unsigned n;

	__asm { sei }
	old_mmu = MMU_CTRL;
	MMU_CTRL = old_mmu | 0x80 | 0x30;
	old = WINDOW;
	for (b = 0; b < 32; b++) {
		WINDOW = 0x80 + b;
		for (i = 0; i < 8; i++) block[b][i] = FLASH[i];
		used[b] = 0;
		for (n = 0; n < 8192; n++)
			if (FLASH[n] != 0xff) { used[b] = 1; break; }
	}
	command(0x90);
	WINDOW = 0x80;
	maker = FLASH[0];
	chip = FLASH[1];
	command(0xf0);
	WINDOW = old;
	MMU_CTRL = old_mmu;
	IO_CTRL = 0;
	dips = *(volatile char *)0xd670;
	id = *(volatile char *)0xd6a7;
	*(volatile char *)0xd000 = 1;           /* text only */
	*(volatile char *)0xd001 = 0;
	IO_CTRL = 3;
	for (n = 0; n < 4800; n++) SCREEN[n] = 0xf0;
	IO_CTRL = 2;
	for (n = 0; n < 4800; n++) SCREEN[n] = ' ';
	at = 80;
	say("dips "); hex(dips); say("  machine "); hex(id);
	say("  flash "); hex(maker); put(' '); hex(chip);
	for (b = 0; b < 32; b++) {
		at = 240 + 80 * (unsigned)b;
		hex(0x80 + b); put(' ');
		for (i = 0; i < 8; i++) { hex(block[b][i]); put(' '); }
		say(used[b] ? "used" : "empty");
	}
	/* the same for tools/peek.py over the cable, at $5E00 */
	for (b = 0; b < 32; b++)
		for (i = 0; i < 8; i++)
			((volatile char *)0x5e00)[(unsigned)b * 8 + i] = block[b][i];
	*(volatile char *)0x5f00 = maker;
	*(volatile char *)0x5f01 = chip;
	*(volatile char *)0x5f02 = dips;
	*(volatile char *)0x5f03 = 'E';
	for (;;) ;
	return 0;
}
