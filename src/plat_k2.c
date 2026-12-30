/* The machine: the F256K2's screen, icons, card, keys and mouse.  The kernel does the reading;
 * this file asks it and waits for its answers, which come as events. */
#include "plat.h"
#include "ui.h"
#include "gen_assets.h"
#include "palette.h"

#define VIDEO_MODE      (VKY_TEXT | VKY_OVRLY | VKY_GRAPH | VKY_SPRITE | VKY_TILE)
#define FONT_SET_1      0xc800          /* font set 0 stays as the kernel left it, for other programs */

/* What the next program is told: the bottom of the stack page, which no program loads into and the stack
 * does not reach.  (Not $0200: programs made with oscar64 start there.) */
#define ARGS_WORDS      0x0100
#define ARGS_LIST       0x0102
#define ARGS_PATH       0x010a          /* and a file after it: together no longer than PATH_MAX_LEN (src/desk.c) */

#define ICONS_AT        0x010000ul      /* the pictures, unpacked: 1 KB each, for the graphics chip */
#define ICONS_BLOCK     8               /* the same, as a block of 8 KB */
#define ICONS_LOADED    14              /* ICONS_APART: the program loader puts the packed ones here (tools/pgz_split.py) */

/* The ground is a tile map behind everything, all of one tile of the ground's colour.  It is not the chip's own background
 * colour, which stays black: the K2 sends that between the lines of the picture too, where a television looks for black. */
#define GROUND_BLOCK    15              /* $01E000: the tiles; from $01F000 the map */
#define GROUND_TILE     32              /* a space in the Editor's letters too, which take the place of these tiles */
#define GROUND_WIDE     42
#define GROUND_LAYER    6               /* tile map 2 */

static u32  free_kb;             /* (the kernel's documents say sectors, but it is kilobytes) */
static volatile u8 answer[4];    /* the kernel writes here behind the compiler's back */
static u8   stream;

/* ---- the screen ---- */
/* Not with the machine's own multiplier: its answer is in the page that is about to be put away, and the compiler may
 * read it only when it needs it, which is after that. */
static __noinline u16 cells_at(u8 y)
{
	u16 sixteen = (u16)y << 4;

	return TEXT_MATRIX + sixteen + (sixteen << 2);
}

/* The letters in the bars stand three dots higher than a row, so that there is room above them and below: the cell above
 * shows three lines of a letter and its own cell the other five.  Those halves are made when they are needed, in places
 * where the font has nothing, or something that it has twice: 19 of the Cyrillic letters look as Latin ones do, and
 * what is put on the screen is always the first of such a pair (twin).  The lists of all this are in our own copy of the
 * font, where it has nothing: a program such as the Editor has no other room. */
#define HALVES          82
#define half_kind(i)    gen_font[8 + (i)]             /* 0: free */
#define half_letter(i)  gen_font[8 + HALVES + (i)]
#define half_code(i)    gen_font[8 + 2 * HALVES + (i)]     /* up to character 31 */
#define TWINS_FROM      160
#define twin(i)         gen_font[177 * 8 + (i)]            /* up to character 191 */
#define LISTS(c)        ((c) < 32 || ((c) >= 177 && (c) < 192))
#define HALF_ABOVE      1
#define HALF_LINED      2               /* the same in the lower bar, with the line over the bar */
#define HALF_BELOW      3

static u8 halves;                       /* how many places there are; 0: not looked for yet */

static u8 alike(const unsigned char *a, const unsigned char *b, u8 n)
{
	u8 i;

	for (i = 0; i < n; i++)
		if (a[i] != b[i])
			return 0;
	return 1;
}

static __noinline void find_halves(void)
{
	const unsigned char *at;
	u8 c = 255, k;

	for (;; c--) {
		at = gen_font + (u16)c * 8;
		k = c;
		if (LISTS(c) || alike(at, gen_font + 32 * 8, 8))
			k = ' ';
		else if (c >= TWINS_FROM)
			for (k = 33; k < TWINS_FROM && !alike(at, gen_font + (u16)k * 8, 8); k++)
				;
		if (k == TWINS_FROM)
			k = c;
		if (c >= TWINS_FROM)
			twin(c - TWINS_FROM) = k;
		if (c == 0)
			return;
		if (k != c && halves < HALVES) {
			half_code(halves) = c;
			halves++;
		}
	}
}

/* The font as it is, without halves. */
static __noinline void load_font(void)
{
	volatile byte *to = (volatile byte *)FONT_SET_1;
	const unsigned char *from = gen_font;
	u8 c = 0, i;

	if (!halves)
		find_halves();
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_1);
	do {
		for (i = 0; i < 8; i++)
			to[i] = LISTS(c) ? 0 : from[i];
		to += 8;
		from += 8;
	} while (++c);
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
	for (i = 0; i < HALVES; i++)
		half_kind(i) = 0;
}

static u8 twin_of(u8 c)
{
	return c < TWINS_FROM ? c : twin(c - TWINS_FROM);
}

/* Free all that the bars do not show now. */
static __noinline void sweep_halves(void)
{
	static const u8 rows[4] = { BAR_ROW - 1, BAR_ROW, HINT_ROW, HINT_ROW + 1 };
	volatile byte *at;
	u8 i, k, n, code;

	for (i = 0; i < HALVES; i++)
		half_kind(i) |= 128;
	for (k = 0; k < 4; k++) {
		at = (volatile byte *)cells_at(rows[k]);
		POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_TEXT);
		for (i = 0; i < COLS; i++) {
			code = at[i];
			if (code != ' ')
				for (n = 0; n < halves; n++)
					if (half_code(n) == code) {
						half_kind(n) &= 127;
						break;
					}
		}
		POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
	}
	for (i = 0; i < HALVES; i++)
		if (half_kind(i) & 128)
			half_kind(i) = 0;
}

static __noinline u8 half_of(u8 letter, u8 kind)
{
	const unsigned char *from = gen_font + (u16)letter * 8;
	volatile byte *to;
	u8 i, n = 3, again;

	if (kind == HALF_BELOW) {
		from += 3;
		n = 5;
	}
	for (i = 0; i < n && !from[i]; i++)
		;
	if (i == n)
		return kind == HALF_LINED ? G_LINE_TOP : ' ';
	for (i = 0; i < HALVES; i++)
		if (half_kind(i) == kind && (half_letter(i) == letter
		    || alike(from, gen_font + (u16)half_letter(i) * 8 + (kind == HALF_BELOW ? 3 : 0), n)))
			return half_code(i);
	for (again = 0; again < 2; again++) {
		for (i = 0; i < HALVES; i++)
			if (i < halves && !half_kind(i)) {
				half_kind(i) = kind;
				half_letter(i) = letter;
				letter = half_code(i);
				to = (volatile byte *)(FONT_SET_1 + (u16)letter * 8);
				POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_1);
				for (i = 0; i < 8; i++)
					to[i] = kind == HALF_BELOW ? (i < 5 ? from[i] : 0) : i >= 5 ? from[i - 5] : i || kind == HALF_ABOVE ? 0 : 255;
				POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
				return letter;
			}
		sweep_halves();
	}
	return kind == HALF_BELOW ? letter : kind == HALF_LINED ? G_LINE_TOP : ' ';     /* no place: too low, but it can be read */
}

static __noinline void bar_cell(u8 x, u8 y, u8 letter, u8 colour)
{
	u8 above, below, paper = colour & 15;
	volatile byte *at;

	at = (volatile byte *)cells_at(y == BAR_ROW ? BAR_ROW - 1 : HINT_ROW) + x;
	letter = twin_of(letter);
	above = below = letter;
	if (letter == ' ') {
		if (y == HINT_ROW && (paper == C_WHITE || paper == C_PALE))
			above = G_LINE_TOP;
	} else {
		above = half_of(letter, y == HINT_ROW ? HALF_LINED : HALF_ABOVE);
		POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_TEXT);  /* at once: sweep_halves() takes what is not on the screen */
		at[0] = above;
		POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
		below = half_of(letter, HALF_BELOW);
	}
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_TEXT);
	at[0] = above;
	at[COLS] = below;
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_COLOR);
	at[0] = colour;
	at[COLS] = colour;
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
}

void plat_put(u8 x, u8 y, const char *text, u8 length, u8 colour)
{
	volatile byte *at = (volatile byte *)cells_at(y) + x;
	u8 i;

	if (y == BAR_ROW || y == HINT_ROW) {
		for (i = 0; i < length; i++)
			bar_cell((u8)(x + i), y, (u8)SHOWN(text[i]), colour);
		return;
	}
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_TEXT);
	for (i = 0; i < length; i++)
		at[i] = twin_of((u8)SHOWN(text[i]));
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_COLOR);
	for (i = 0; i < length; i++)
		at[i] = colour;
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
}

void plat_fill(u8 x, u8 y, u8 glyph, u8 length, u8 colour)
{
	volatile byte *at = (volatile byte *)cells_at(y) + x;
	u8 i;

	if (y == BAR_ROW || y == HINT_ROW) {
		for (i = 0; i < length; i++)
			bar_cell((u8)(x + i), y, glyph, colour);
		return;
	}
	glyph = twin_of(glyph);
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_TEXT);
	for (i = 0; i < length; i++)
		at[i] = glyph;
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_COLOR);
	for (i = 0; i < length; i++)
		at[i] = colour;
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
}

u8 plat_colour_at(u8 x, u8 y)
{
	volatile byte *at = (volatile byte *)cells_at(y) + x;
	u8 colour;

	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_COLOR);
	colour = *at;
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
	return colour;
}

/* The pictures go where only the graphics chip looks, seen meanwhile in place of the tables at $A000. */
static void unpack_icons(void)
{
#ifdef ICONS_PACKED
	const unsigned char *from = gen_packed;
	u8 left = 0, dot = 0;
#elif defined ICONS_APART
	static u8 line[(ICON_SIZE - 2 * ICON_EDGE) / 2];
	const volatile u8 *from = (const volatile u8 *)0xa000u;
#else
	const unsigned char *from = gen_icons[0];
#endif
	volatile byte *to;
	u8 kind, x, y, two, edge, was = PEEK(MMU_MEM_BANK_5);

	for (kind = 0; kind < ICONS; kind++) {
#ifdef ICONS_APART
		POKE(MMU_MEM_BANK_5, ICONS_LOADED);
#endif
#ifndef ICONS_PACKED
		edge = (u8)((*from >> 4) * 17);
#endif
		POKE(MMU_MEM_BANK_5, ICONS_BLOCK + (kind >> 3));
		to = (volatile byte *)(0xa000u + ((u16)(kind & 7) << 10));
		/* what the icon stands on, or nothing: as its corner */
#ifdef ICONS_PACKED
		edge = *from & 15;
#endif
		for (y = 0; y < ICON_SIZE; y++) {
#ifdef ICONS_APART
			if (y >= ICON_EDGE && y < ICON_SIZE - ICON_EDGE) {
				POKE(MMU_MEM_BANK_5, ICONS_LOADED);
				for (x = 0; x < sizeof(line); x++)
					line[x] = *from++;
				POKE(MMU_MEM_BANK_5, ICONS_BLOCK + (kind >> 3));
			}
#endif
#ifdef ICONS_PACKED
			for (x = 0; x < ICON_SIZE; x++) {
				two = edge;
				if (y >= ICON_EDGE && y < ICON_SIZE - ICON_EDGE && x >= ICON_EDGE && x < ICON_SIZE - ICON_EDGE) {
					if (!left) {
						dot = *from & 15;
						left = (u8)((*from >> 4) + 1);
						from++;
					}
					left--;
					two = dot;
				}
				to[x] = two;
			}
#else
			for (x = 0; x < ICON_SIZE; x += 2) {
				two = edge;
				if (y >= ICON_EDGE && y < ICON_SIZE - ICON_EDGE && x >= ICON_EDGE && x < ICON_SIZE - ICON_EDGE)
#ifdef ICONS_APART
					two = line[(x - ICON_EDGE) >> 1];
#else
					two = *from++;
#endif
				to[x] = two >> 4;
				to[x + 1] = two & 15;
			}
#endif
			to += ICON_SIZE;
		}
	}
	POKE(MMU_MEM_BANK_5, was);
}

static void lay_ground(void)
{
	volatile byte *at = (volatile byte *)(0xa000u + GROUND_TILE * 64);
	u16 i;
	u8 was = PEEK(MMU_MEM_BANK_5);

	POKE(MMU_MEM_BANK_5, GROUND_BLOCK);
	for (i = 0; i < 64; i++)
		at[i] = 1;                              /* the ground's colour in table 0 */
	at = (volatile byte *)0xb000u;
	for (i = 0; i < GROUND_WIDE * 32; i++) {
		at[0] = GROUND_TILE;
		at[1] = 0;
		at += 2;
	}
	POKE(MMU_MEM_BANK_5, was);
	POKE(VKY_TM0_CTRL, 0);
	POKE(VKY_TM1_CTRL, 0);
	POKEA(VKY_TS0_ADDR_L, 0x01e000ul);
	POKE(VKY_TS0_SQUARE, 0);
	POKEA(VKY_TM2_ADDR_L, 0x01f000ul);
	POKEW(VKY_TM2_SIZE_X, GROUND_WIDE);
	POKEW(VKY_TM2_SIZE_Y, 32);
	POKEW(VKY_TM2_POS_X_L, 0);
	POKEW(VKY_TM2_POS_Y_L, 0);
	POKE(VKY_LAYER_CTRL_0, 0x10);
	POKE(VKY_LAYER_CTRL_1, GROUND_LAYER);
	POKE(VKY_TM2_CTRL, 0x11);                       /* 8 x 8 dots; shown */
}

/* An icon is a sprite of 32 x 32 dots, two screen dots each; its edge of 4 is what it stands on. */
void plat_icon(u8 slot, u8 kind, u8 x, u8 y, u8 on)
{
	uint16_t sprite = VKY_SP0_CTRL + slot * 8;

	POKE(sprite, 0);
	POKEA(sprite + 1, ICONS_AT + ((uint32_t)kind << 10));
	POKEW(sprite + 4, (uint16_t)x * 4 + 32 - ICON_EDGE);
	POKEW(sprite + 6, (uint16_t)y * 4 + 32 - ICON_EDGE);
	POKE(sprite, on << 1 | 1);                      /* 32 x 32; its colours; shown */
}

void plat_icon_off(u8 slot)
{
	POKE(VKY_SP0_CTRL + slot * 8, 0);
}

static void set_colour(uint16_t at, const unsigned char *rgb)
{
	POKE(at, rgb[2]);
	POKE(at + 1, rgb[1]);
	POKE(at + 2, rgb[0]);
	POKE(at + 3, 0xff);
}

static void screen_start(void)
{
	uint16_t i;
	u8 y;

	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
	unpack_icons();
	lay_ground();
	/* A border, black and of no width */
	for (i = VKY_BRDR_COL_B; i <= VKY_BRDR_HORI; i++)
		POKE(i, 0);
	POKE(VKY_BRDR_CTRL, 1);
	POKE(VKY_CRSR_CTRL, 0);
	for (i = 0; i < 64; i++)
		POKE(VKY_SP0_CTRL + i * 8, 0);
	for (i = 0; i < TEXT_COLOURS; i++) {
		set_colour(VKY_TXT_FGLUT + i * 4, text_colour[i]);
		set_colour(VKY_TXT_BGLUT + i * 4, i ? text_colour[i] : ground_colour);    /* 0 shows for a dot, at edges */
	}
	POKE(VKY_BKG_COL_B, 0);
	POKE(VKY_BKG_COL_G, 0);
	POKE(VKY_BKG_COL_R, 0);
	POKE(PS2_M_MODE_EN, 0);

	load_font();
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_1);
	for (i = 0; i < ICON_COLOURS; i++) {
		set_colour(VKY_GR_CLUT_0 + i * 4, i == 1 ? ground_colour : icon_colour[i]);
		set_colour(VKY_GR_CLUT_1 + i * 4, icon_colour[i]);
	}
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);

	for (y = 0; y < ROWS; y++)
		plat_fill(0, y, ' ', COLS, INK(C_INK, C_CLEAR));
	POKE(VKY_MSTR_CTRL_1, VKY_FON_OVLY | VKY_FON_SET);      /* 80 x 60; paper covers icons, but for paper 0 */
	POKE(VKY_MSTR_CTRL_0, VIDEO_MODE);
}

/* As other programs expect to find it. */
static void screen_end(void)
{
	u8 i;

	for (i = 0; i < ICON_SLOTS; i++)
		plat_icon_off(i);
	POKE(PS2_M_MODE_EN, 0);
	for (i = 0; i < ROWS; i++)
		plat_fill(0, i, ' ', COLS, INK(C_WHITE, C_INK));
	POKE(VKY_TM2_CTRL, 0);
	POKE(VKY_MSTR_CTRL_1, 0);
	POKE(VKY_MSTR_CTRL_0, VKY_TEXT);
}

/* ---- the card ---- */
#undef EOF
#undef FILE

/* Wait for the answer to a question about a folder.  Keys pressed meanwhile are lost, but in
 * programs with PROG_KEYS (kit_k2.c). */
static u8 folder_event(void)
{
	for (;;) {
		kernelNextEvent();
		if (kernelError)
			kernelCall(Yield);
		else if (kernelEventData.type >= (byte)kernelEvent(directory.OPENED)
		      && kernelEventData.type <= (byte)kernelEvent(directory.DELETED))
			return kernelEventData.type;
#ifdef PROG_KEYS
		else
			key_meanwhile();
#endif
	}
}

u8 plat_dir_open(const char *path)
{
	path++;                                         /* the kernel's paths have no "/" in front */
	kernelArgs->u.directory.open.drive = 0;
	kernelArgs->u.common.buf = (const uint8_t *)path;
	kernelArgs->u.common.buflen = text_length(path);
	stream = kernelCall(Directory.Open);
	return !kernelError && folder_event() == (byte)kernelEvent(directory.OPENED);
}

static void read_details(u8 length)
{
	kernelArgs->u.common.buf = (const uint8_t *)answer;
	kernelArgs->u.common.buflen = length;
	kernelCall(ReadExt);
}

u8 plat_dir_next(char *name, u8 *is_folder, u32 *sectors)
{
	u8 type, length;

	for (;;) {
		kernelArgs->u.directory.read.stream = stream;
		kernelCall(Directory.Read);
		if (kernelError)
			return 0;
		type = folder_event();
		if (type == (byte)kernelEvent(directory.FREE)) {
			read_details(4);
			free_kb = (u32)answer[3] << 24 | (u32)answer[2] << 16 | (u16)(answer[1] << 8 | answer[0]);
		} else if (type == (byte)kernelEvent(directory.FILE)) {
			length = kernelEventData.u.directory.u.file.len;
			read_details(3);
			*sectors = (u32)answer[2] << 16 | (u16)(answer[1] << 8 | answer[0]);
			if (!length || length > NAME_MAX_LEN)
				continue;
			kernelArgs->u.common.buf = (const uint8_t *)name;
			kernelArgs->u.common.buflen = length;
			kernelCall(ReadData);
			name[length] = 0;
			*is_folder = *sectors == 0;     /* the kernel says no more than this: an empty file looks the same */
			return 1;
		} else if (type != (byte)kernelEvent(directory.VOLUME))
			return 0;                       /* the end, or trouble */
	}
}

void plat_dir_close(void)
{
	kernelArgs->u.directory.close.stream = stream;
	kernelCall(Directory.Close);
	if (!kernelError)
		while (folder_event() != (byte)kernelEvent(directory.CLOSED))
			;
}

/* The same for files.  An answer about a file that is not ours to wait for is passed over by the caller. */
static u8 file_event(void)
{
	for (;;) {
		kernelNextEvent();
		if (kernelError)
			kernelCall(Yield);
		else if (kernelEventData.type >= (byte)kernelEvent(file.NOT_FOUND)
		      && kernelEventData.type <= (byte)kernelEvent(file.ERROR))
			return kernelEventData.type;
#ifdef PROG_KEYS
		else
			key_meanwhile();
#endif
	}
}

static volatile u8 file_bytes[256];             /* the kernel reads and writes here behind the compiler's back */

static void name_a_file(const char *path)
{
	path++;
	kernelArgs->u.common.buf = (const uint8_t *)path;
	kernelArgs->u.common.buflen = text_length(path);
}

static u8 open_file(const char *path, u8 mode)
{
	u8 type;

	name_a_file(path);
	kernelArgs->u.file.open.drive = 0;
	kernelArgs->u.file.open.mode = mode;
	stream = kernelCall(File.Open);
	if (kernelError)
		return 0;
	do
		type = file_event();
	while (type != (byte)kernelEvent(file.OPENED) && type != (byte)kernelEvent(file.NOT_FOUND)
	    && type != (byte)kernelEvent(file.ERROR));
	return type == (byte)kernelEvent(file.OPENED);
}

static void close_file(void)
{
	u8 type;

	kernelArgs->u.file.close.stream = stream;
	kernelCall(File.Close);
	if (kernelError)
		return;
	do
		type = file_event();
	while (type != (byte)kernelEvent(file.CLOSED) && type != (byte)kernelEvent(file.ERROR));
}

u8 plat_open(const char *path)
{
	return open_file(path, 0);
}

u8 plat_read(char *into, u8 room)
{
	u8 type, n, i;

	kernelArgs->u.file.read.stream = stream;
	kernelArgs->u.file.read.buflen = room;
	kernelCall(File.Read);
	if (kernelError)
		return READ_TROUBLE;
	type = file_event();
	if (type != (byte)kernelEvent(file.DATA))
		return type == (byte)kernelEvent(file.EOF) ? 0 : READ_TROUBLE;
	n = kernelEventData.u.file.u.data.delivered;
	kernelArgs->u.common.buf = (const uint8_t *)file_bytes;
	kernelArgs->u.common.buflen = n;
	kernelCall(ReadData);
	for (i = 0; i < n; i++)
		into[i] = (char)file_bytes[i];
	return n;
}

void plat_shut(void)
{
	close_file();
}

u8 plat_load(const char *path, char *into, u8 room)
{
	u8 have = 0, n = 0;

	if (!open_file(path, 0))
		return LOAD_NONE;
	while (have < room) {
		n = plat_read(into + have, (u8)(room - have));
		if (!n || n == READ_TROUBLE)
			break;
		have += n;
	}
	close_file();
	return n == READ_TROUBLE ? LOAD_TROUBLE : have;
}

u8 plat_create(const char *path)
{
	return open_file(path, 1);
}

u8 plat_write(const char *from, u8 length)
{
	u8 done = 0, i, type;

	while (done < length) {
		for (i = 0; done + i < length; i++)
			file_bytes[i] = (u8)from[done + i];
		kernelArgs->u.file.write.stream = stream;
		kernelArgs->u.common.buf = (const uint8_t *)file_bytes;
		kernelArgs->u.common.buflen = i;
		kernelCall(File.Write);
		if (kernelError)
			break;
		type = file_event();
		if (type != (byte)kernelEvent(file.WROTE) || !kernelEventData.u.file.u.data.delivered)
			break;
		done += kernelEventData.u.file.u.data.delivered;
	}
	return done == length;
}

u8 plat_save(const char *path, const char *from, u8 length)
{
	u8 well;

	if (!open_file(path, 1))
		return 0;
	well = plat_write(from, length);
	close_file();
	return well;
}

u8 plat_make_folder(const char *path)
{
	name_a_file(path);
	kernelArgs->u.directory.mkdir.drive = 0;
	kernelCall(Directory.MkDir);
	return !kernelError && folder_event() == (byte)kernelEvent(directory.CREATED);
}

u8 plat_delete(const char *path)
{
	name_a_file(path);
	kernelArgs->u.file.del.drive = 0;
	kernelCall(File.Delete);
	return !kernelError && file_event() == (byte)kernelEvent(file.DELETED);
}

u8 plat_rename(const char *path, const char *to)
{
	name_a_file(path);
	to++;
	kernelArgs->u.common.ext = (const uint8_t *)to;
	kernelArgs->u.common.extlen = text_length(to);
	kernelArgs->u.file.rename.drive = 0;
	kernelCall(File.Rename);
	return !kernelError && file_event() == (byte)kernelEvent(file.RENAMED);
}

#define EOF (-1)

u32 plat_free_kb(void)
{
	return free_kb;
}

/* ---- other programs: neither comes back, but when there is no such program ---- */
static void run_named(const char *name)
{
	kernelArgs->u.common.buf = (const uint8_t *)name;
	kernelArgs->u.common.buflen = text_length(name);
	kernelCall(RunNamed);
}

/* A .pgz, by the K2's own loader, which is called "-"; and a file for it to open, or "". */
static void run_program(const char *path, const char *file)
{
	u8 at = 0, i = 0;

	POKE(ARGS_WORDS, '-');
	POKE(ARGS_WORDS + 1, 0);
	path++;
	do {
		POKE(ARGS_PATH + at, path[i]);
		at++;
	} while (path[i++]);
	POKEW(ARGS_LIST, ARGS_WORDS);
	POKEW(ARGS_LIST + 2, ARGS_PATH);
	POKEW(ARGS_LIST + 4, 0);
	kernelArgs->u.common.extlen = 4;
	if (*file) {
		POKEW(ARGS_LIST + 4, ARGS_PATH + at);
		POKEW(ARGS_LIST + 6, 0);
		kernelArgs->u.common.extlen = 6;
		i = 0;
		do {
			POKE(ARGS_PATH + at, file[i]);
			at++;
		} while (file[i++]);
	}
	kernelArgs->u.common.ext = (const uint8_t *)ARGS_LIST;
	run_named("-");
}
