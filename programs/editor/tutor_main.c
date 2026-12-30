/* The tutor's panel on the K2: a program of its own at $8000 to $BFFF, in blocks 62 and 63.  tools/pgz_split.py puts it into
 * editor.pgz, and call_tutor() in run_k2.c shows these blocks and calls $8000 with A, X and Y.  What it remembers stays there,
 * also while a Pascal program runs.  The Editor's zero page is kept meanwhile; its stack ($0100) is shared. */
#include <stdint.h>
#pragma section(entry, 0)
#pragma region(entry, 0x8000, 0x8080, , , {entry})
#pragma section(startup, 0)             /* the compiler's own beginning, which nobody calls */
#pragma region(startup, 0x8080, 0x8100, , , {startup})
#pragma region(main, 0x8100, 0xc000, , , {code, data, bss, heap, stack})
#pragma heapsize(0)
#pragma stacksize(256)

#define PROG_KEYS
#define SHOW_CYRILLIC
#include "../../src/ui.h"
#include "../kit/kit.h"
#include "../kit/page.h"

#undef PEEK
#undef POKE
#define PEEK(at)        (*(volatile u8 *)(at))
#define POKE(at, b)     (*(volatile u8 *)(at) = (b))
#define SLOT_6000       0x0b
#define IO_CTRL         0x01
#define IO_TEXT         2
#define IO_COLOR        3
#define TABLES_BLOCK    5               /* where the Editor has its font, and in it what plat_k2.c calls "twin" */
#define TWIN_AT         (0x6000u + 0x1800u + 177 * 8)
#define TWINS_FROM      160

u8 what_, x_, y_, kept_zero[0xe0], own_stack[192];
static u8 twins[256 - TWINS_FROM];

int main(void);
__asm enter
{
		sta	what_
		stx	x_
		sty	y_
		ldx	#0
l1:		lda	$10, x
		sta	kept_zero, x
		inx
		cpx	#$e0
		bne	l1
		lda	#<(own_stack + 190)
		sta	__sp
		lda	#>(own_stack + 190)
		sta	__sp + 1
		jsr	main
		ldx	#0
l2:		lda	kept_zero, x
		sta	$10, x
		inx
		cpx	#$e0
		bne	l2
		rts
}

#pragma data(entry)
__export const struct { u8 jump; void *to; } entry_ = { 0x4c, enter };
#pragma data(data)

u8 text_length(const char *text)
{
	u8 n = 0;

	while (text[n])
		n++;
	return n;
}

void plat_fill(u8 x, u8 y, u8 glyph, u8 length, u8 colour)
{
	volatile u8 *at = (volatile u8 *)(0xc000u + (u16)y * COLS + x);
	u8 i;

	if (glyph >= TWINS_FROM)
		glyph = twins[glyph - TWINS_FROM];
	POKE(IO_CTRL, IO_TEXT);
	for (i = 0; i < length; i++)
		at[i] = glyph;
	POKE(IO_CTRL, IO_COLOR);
	for (i = 0; i < length; i++)
		at[i] = colour;
	POKE(IO_CTRL, 0);
}

void plat_put(u8 x, u8 y, const char *text, u8 length, u8 colour)
{
	u8 i;

	for (i = 0; i < length; i++)
		plat_fill((u8)(x + i), y, (u8)text[i], 1, colour);
}

#include "tutor.c"

int main(void)
{
	u8 i, was;

	if (what_ == TUTOR_BEGIN) {
		was = PEEK(SLOT_6000);
		POKE(SLOT_6000, TABLES_BLOCK);
		for (i = 0; i < sizeof(twins); i++)
			twins[i] = PEEK(TWIN_AT + i);
		POKE(SLOT_6000, was);
	}
	tutor(what_, x_, y_);
	return 0;
}
