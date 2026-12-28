/* The K2's side of voice.h.  The whole file is read into memory first ($030000), and goes from there to the chip as it takes it.
 *
 * The chip is started once.  After that every file is only more of the same for it: they are all of one kind, without a header,
 * and end in silence, so it never has to be stopped (tools/make_voice.py). */
#include "voice.h"

#define VS_CTRL         0xd700
#define VS_ADDR         0xd701
#define VS_DATA         0xd702
#define VS_FIFO         0xd704          /* how much waits there, 2 KB at most; + 1: 40 full */
#define VS_SEND         0xd707
#define VOICE_BLOCK     24
#define VOICE_PART      64

static u8   voice_ready;
static u16  voice_in, voice_out;        /* so much is in memory, so much has gone to the chip */
static char voice_part[READ_ROOM];

static __noinline void vs_write(u8 at, u8 high, u8 low)
{
	u8 n = 0;

	POKE(VS_ADDR, at);
	POKE(VS_DATA, low);
	POKE(VS_DATA + 1, high);
	POKE(VS_CTRL, 1);
	POKE(VS_CTRL, 0);
	while ((PEEK(VS_CTRL) & 0x80) && --n)
		;
}

static __noinline void voice_start(void)
{
	u8 n = 0;

	voice_ready = 1;
	POKE(0xd620, 0x1f);                     /* the mixer: all that makes sound */
	POKE(0xd621, 0x2a);
	POKE(0xd622, 1);
	while ((PEEK(0xd622) & 1) && --n)
		;
	vs_write(0, 0x08, 0x04);                /* anew */
	n = 0;
	do
		PEEK(VS_CTRL);
	while (--n);
	vs_write(3, 0xe0, 0x00);                /* its clock */
	vs_write(11, 0x04, 0x04);               /* a little less than full */
}

static __noinline void voice_keep(u8 n)         /* what was read, to its place */
{
	u8 was = PEEK(MMU_MEM_BANK_5), i;
	volatile byte *to;

	for (i = 0; i < n; i++) {
		if (!i || !(voice_in & 0x1fff)) {
			POKE(MMU_MEM_BANK_5, VOICE_BLOCK + (u8)(voice_in >> 13));
			to = (volatile byte *)(0xa000u + (voice_in & 0x1fff));
		}
		*to = (byte)voice_part[i];
		to++;
		voice_in++;
	}
	POKE(MMU_MEM_BANK_5, was);
}

void voice_say(const char *path)
{
	u8 n;

	voice_in = voice_out = 0;
	if (!voice_ready)
		voice_start();
	if (!plat_open(path))
		return;
	for (;;) {
		n = plat_read(voice_part, READ_ROOM);
		if (!n || n == READ_TROUBLE || voice_in > VOICE_ROOM - READ_ROOM)
			break;
		voice_keep(n);
	}
	plat_shut();
	voice_feed();
}

void voice_feed(void)
{
	u8 was, high, i;
	volatile byte *from;

	while (voice_out < voice_in) {
		high = PEEK(VS_FIFO + 1);
		if ((high & 0x40) || (high & 7) == 7)
			return;
		was = PEEK(MMU_MEM_BANK_5);
		POKE(MMU_MEM_BANK_5, VOICE_BLOCK + (u8)(voice_out >> 13));
		from = (volatile byte *)(0xa000u + (voice_out & 0x1fff));
		for (i = 0; i < VOICE_PART; i++) {      /* (a little past the end is silence, or was a word before: too short to hear) */
			POKE(VS_SEND, *from);
			from++;
		}
		POKE(MMU_MEM_BANK_5, was);
		voice_out += VOICE_PART;
	}
}
