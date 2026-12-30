/* The sheet on the K2: tile map 0 of 8 x 8 dots, two screen dots each.  Its letters are tiles at $020000, eight sets of
 * 256; a program's text is at $040000 and up.  All of it is seen through the 8 KB at $A000, so nothing here may use the
 * tables that are at $A000 otherwise. */
#include "sheet.h"

#define SET_BLOCK       16              /* $020000, in blocks of 8 KB: two for each set */
#define MAP_BLOCK       10              /* $014000 */
#define FAR_BLOCK       32              /* $040000: eight for each part */
#define MAP_WIDE        42              /* the chip starts with the second column of a map of 8 x 8 tiles */
#define MAP_FIRST       1
#define SHEET_PAPER     1               /* colours in the tables 2 (as it is) and 3 (chosen) */
#define SHEET_INK       2               /* to 9: one for each set */

static u8 sheet_small, sheet_coloured;

static const unsigned char look_colour[8][3] = {
	{ 0x10, 0x18, 0x20 }, { 0x1b, 0x3f, 0xa0 }, { 0x8a, 0x4a, 0x00 }, { 0x1e, 0x72, 0x4c },
	{ 0x66, 0x70, 0x6d }, { 0x7a, 0x2c, 0x8c }, { 0x10, 0x18, 0x20 }, { 0x10, 0x18, 0x20 }
};
static const unsigned char look_white[3] = { 0xff, 0xff, 0xff }, look_chosen[3] = { 0x1b, 0x3f, 0xa0 };

static void sheet_colours(void)
{
	u8 i;

	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_1);
	set_colour(VKY_GR_CLUT_2 + SHEET_PAPER * 4, look_white);
	set_colour(VKY_GR_CLUT_3 + SHEET_PAPER * 4, look_chosen);
	for (i = 0; i < 8; i++) {
		set_colour(VKY_GR_CLUT_2 + (SHEET_INK + i) * 4, look_colour[sheet_coloured ? i : 0]);
		set_colour(VKY_GR_CLUT_3 + (SHEET_INK + i) * 4, look_white);
	}
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
}

/* One row of dots of a letter, bold, italic or underlined. */
static u8 look_dots(u8 dots, u8 row, u8 look)
{
	if (look & LOOK_BOLD)
		dots |= dots >> 1 & ~(dots << 1) & 0xfe;        /* not so far that a hole or the next letter is gone */
	if (look & LOOK_ITALIC) {
		if (row < 3)
			dots >>= 1;
		else if (row > 5)
			dots <<= 1;
	}
	if (look & LOOK_LINE && row == 7)
		dots = 0xff;
	return dots;
}

static volatile u8 sheet_shape[8];              /* (the shapes themselves may lie at $A000 and up) */

static void sheet_letters(u8 set)
{
	const unsigned char *from;
	volatile byte *to;
	u8 letter = 32, row, dots, bit, ink = (u8)(SHEET_INK + set), look = sheet_coloured ? 0 : set;

	do {
		if (letter == 127)
			letter = 192;
		from = gen_font + (u16)letter * 8;
		POKE(MMU_MEM_BANK_5, 5);
		for (row = 0; row < 8; row++)
			sheet_shape[row] = from[row];
		POKE(MMU_MEM_BANK_5, (u8)(SET_BLOCK + set * 2 + (letter >> 7)));
		to = (volatile byte *)(0xa000u + ((u16)(letter & 127) << 6));
		for (row = 0; row < 8; row++) {
			dots = look_dots(sheet_shape[row], row, look);
			for (bit = 0; bit < 8; bit++) {
				to[bit] = dots & 0x80 ? ink : SHEET_PAPER;
				dots <<= 1;
			}
			to += 8;
		}
	} while (++letter);
}

static void sheet_clear(void)                   /* paper, and nothing where the keys are told */
{
	volatile byte *map = (volatile byte *)0xa000u;
	u8 y, x, tile = 32, was = PEEK(MMU_MEM_BANK_5);

	POKE(MMU_MEM_BANK_5, SET_BLOCK);
	for (x = 0; x < 64; x++)                        /* the see-through one */
		map[x] = 0;
	POKE(MMU_MEM_BANK_5, MAP_BLOCK);
	for (y = 0; y < 32; y++) {
		if (y == SHEET_Y / 2 + SHEET_HIGH)
			tile = 0;
		for (x = 0; x < MAP_WIDE * 2; x += 2) {
			map[x] = tile;
			map[x + 1] = 2 << 3;
		}
		map += MAP_WIDE * 2;
	}
	POKE(MMU_MEM_BANK_5, was);
}

static void sheet_show(void);

static void sheet_ground(void)
{
	u8 i;

	for (i = SHEET_Y_SMALL; i < SHEET_Y_SMALL + SHEET_HIGH_SMALL; i++)
		plat_fill(0, i, ' ', COLS, INK(C_INK, sheet_small ? C_WHITE : C_CLEAR));
}

static void sheet_shapes(void)
{
	u8 i, was = PEEK(MMU_MEM_BANK_5);

	for (i = 0; i < 8; i++) {
		sheet_letters(i);
		POKE(MMU_MEM_BANK_5, was);
	}
}

void sheet_open(u8 coloured, u8 small)
{
	sheet_small = small;
	sheet_coloured = coloured;
	sheet_ground();
	if (small) {
		POKE(VKY_TM0_CTRL, 0);
		return;
	}
	sheet_shapes();
	sheet_show();
}

static void sheet_show(void)
{
	u8 i;

	sheet_colours();
	for (i = 0; i < 8; i++) {
		POKEA(VKY_TS0_ADDR_L + i * 4, 0x020000ul + ((uint32_t)i << 14));
		POKE(VKY_TS0_SQUARE + i * 4, 0);
	}
	sheet_clear();
	POKEA(VKY_TM0_ADDR_L, 0x014000ul);
	POKEW(VKY_TM0_SIZE_X, MAP_WIDE);
	POKEW(VKY_TM0_SIZE_Y, 32);
	POKEW(VKY_TM0_POS_X_L, 0);
	POKEW(VKY_TM0_POS_Y_L, 0);
	POKE(VKY_TM1_CTRL, 0);
	POKE(VKY_BM0_CTRL, 0);
	POKE(VKY_BM1_CTRL, 0);
	POKE(VKY_BM2_CTRL, 0);
	POKE(VKY_LAYER_CTRL_0, 0x04);                   /* tile map 0 in front, and bitmap 0, which is off */
	POKE(VKY_LAYER_CTRL_1, GROUND_LAYER);
	POKE(VKY_TM0_CTRL, 0x11);                       /* 8 x 8 dots; shown */
}

void sheet_again(u8 letters)
{
	sheet_ground();
	if (letters && !sheet_small)
		sheet_shapes();
	if (!sheet_small)
		sheet_show();
}

void sheet_close(void)
{
	POKE(VKY_TM0_CTRL, 0);
}

static const u8 small_ink[8] = { C_INK, C_BLUE, C_BROWN, C_GREEN, C_DIM, C_PURPLE, C_INK, C_INK };

static u8 small_colour(u8 look)
{
	if (look & LOOK_CARET)
		return INK(C_INK, C_AMBER);
	if (look & LOOK_CHOSEN)
		return INK(C_WHITE, C_BLUE);
	return INK(sheet_coloured ? small_ink[look & 7] : C_INK, C_WHITE);
}

void sheet_row(u8 x, u8 y, const u8 *letters, const u8 *looks, u8 n)
{
	volatile byte *at;
	u8 i, letter, look, was;

	if (sheet_small) {
		for (i = 0; i < n; i++)
			plat_fill((u8)(SHEET_X + x + i), (u8)(SHEET_Y_SMALL + y), letters[i], 1, small_colour(looks[i]));
		return;
	}
	at = (volatile byte *)(0xa000u + mathUnsignedMultiply(MAP_WIDE * 2, y + SHEET_Y / 2)) + (x + SHEET_X / 2 + MAP_FIRST) * 2;
	was = PEEK(MMU_MEM_BANK_5);
	POKE(MMU_MEM_BANK_5, MAP_BLOCK);
	for (i = 0; i < n; i++) {
		letter = letters[i];
		look = looks[i];
		*at = letter;
		at++;
		*at = look & LOOK_CHOSEN ? 3 << 3 | (look & 7) : 2 << 3 | (look & 7);
		at++;
	}
	POKE(MMU_MEM_BANK_5, was);
}

void sheet_caret(u8 x, u8 y, u8 on)
{
	if (!on) {
		plat_icon_off(0);
		return;
	}
	POKE(VKY_SP0_CTRL, 0);
	POKEA(VKY_SP0_CTRL + 1, ICONS_AT + ((uint32_t)ICON_CARET << 10));
	POKEW(VKY_SP0_CTRL + 4, (uint16_t)(x + SHEET_X / 2) * 8 + 31 - ICON_EDGE);
	POKEW(VKY_SP0_CTRL + 6, (uint16_t)(y + SHEET_Y / 2) * 8 + 31 - ICON_EDGE);
	POKE(VKY_SP0_CTRL, 1);
}

/* ---- far memory ---- */
#define far_bytes file_bytes    /* 256, from plat_k2.c: neither is needed when a file's reading or a move is done */

/* Out of line: inside far_write() the compiler never came to an end with it. */
static __noinline void far_copy(volatile u8 *to, const volatile u8 *from, u8 n)
{
	u8 i;

	for (i = 0; i < n; i++)
		to[i] = from[i];
}

static __noinline u8 far_first(u16 at, u8 n)    /* how many of them come before the end of their 8 KB */
{
	u16 room = 0x2000 - (at & 0x1fff);

	return room < n ? (u8)room : n;
}

static __noinline void far_show(u8 part, u16 at)
{
	POKE(MMU_MEM_BANK_5, (u8)(FAR_BLOCK + part * 8 + (at >> 13)));
}

void far_read(u8 part, u16 at, u8 *to, u8 n)
{
	u8 was = PEEK(MMU_MEM_BANK_5), first = far_first(at, n);

	far_show(part, at);
	far_copy(to, (const volatile u8 *)(0xa000u | (at & 0x1fff)), first);
	if (first != n) {
		far_show(part, at + first);
		far_copy(to + first, (const volatile u8 *)0xa000u, (u8)(n - first));
	}
	POKE(MMU_MEM_BANK_5, was);
}

void far_write(u8 part, u16 at, const u8 *from, u8 n)
{
	u8 was = PEEK(MMU_MEM_BANK_5), first = far_first(at, n);

	far_show(part, at);
	far_copy((volatile u8 *)(0xa000u | (at & 0x1fff)), from, first);
	if (first != n) {
		far_show(part, at + first);
		far_copy((volatile u8 *)0xa000u, from + first, (u8)(n - first));
	}
	POKE(MMU_MEM_BANK_5, was);
}

void far_move(u8 part, u16 from, u16 to, u16 n)
{
	u8 some;

	if (from == to)
		return;
	if (to < from) {
		while (n) {
			some = n > 240 ? 240 : (u8)n;
			far_read(part, from, (u8 *)far_bytes, some);
			far_write(part, to, (const u8 *)far_bytes, some);
			from += some;
			to += some;
			n -= some;
		}
		return;
	}
	from += n;                                      /* from the end, or it would be written over */
	to += n;
	while (n) {
		some = n > 240 ? 240 : (u8)n;
		from -= some;
		to -= some;
		n -= some;
		far_read(part, from, (u8 *)far_bytes, some);
		far_write(part, to, (const u8 *)far_bytes, some);
	}
}

u16 far_count(u8 part, u16 at, u16 n, u8 letter)
{
	u16 many = 0;
	u8  some, i;

	while (n) {
		some = n > 240 ? 240 : (u8)n;
		far_read(part, at, (u8 *)far_bytes, some);
		for (i = 0; i < some; i++)
			if (far_bytes[i] == letter)
				many++;
		at += some;
		n -= some;
	}
	return many;
}
