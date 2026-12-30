#include "kit.h"
#include "gen_assets.h"

u8 quiet;
#ifdef FONT_APART
#pragma bss(tables)
#endif
char kit_told[PATH_MAX_LEN];
#ifdef FONT_APART
#pragma bss(bss)
#endif
#ifdef FONT_APART
#pragma bss(tables)
#endif
struct kids family;
#ifdef FONT_APART
#pragma bss(bss)
#endif
static u16 dice;

void tune(u8 which)
{
	if (!quiet)
		kit_tune(which);
}

/* ---- small things ---- */
void chance_from(u16 seed)
{
	dice = seed ? seed : 1;
}

u16 roll(void)
{
	dice ^= (u16)(dice << 7);
	dice ^= dice >> 9;
	dice ^= (u16)(dice << 8);
	return dice;
}

u8 same(const char *a, const char *b)
{
	while (*a && *a == *b) {
		a++;
		b++;
	}
	return *a == *b;
}

static char digit_text[6];

const char *digits(u16 n)
{
	u8 at = 5;

	digit_text[5] = 0;
	do {
		digit_text[--at] = (char)('0' + n % 10);
		n /= 10;
	} while (n);
	return digit_text + at;
}

u8 small_letter(u8 key)
{
	return key >= 'A' && key <= 'Z' ? (u8)(key + 32) : key;
}

/* In Bulgarian, from the phonetic keyboard; { and } are the square brackets there.  Capitals stay capitals. */
u8 letter_typed(u8 key, u8 bulgarian)
{
	static const char keys[] = "abwgdevzijklmnoprstufhc`[]yx\\q";
	u8 i, small = small_letter(key);

	if (key < ' ' || key > '~')
		return 0;
	if (!bulgarian)
		return key;
	if (key == '{')
		return '[';
	if (key == '}')
		return ']';
	for (i = 0; keys[i]; i++)
		if ((u8)keys[i] == small) {
			small = (u8)(224 + (i < 27 ? i : i == 27 ? 28 : i + 2));
			return key >= 'A' && key <= 'Z' ? (u8)(small - 32) : small;
		}
	return key;
}

u8 letter_bds(u8 key)
{
	static const char keys[] = "qwertyuiop[]asdfghjkl;'zxcvbnm,./";
	static const char there[] =
		",\363\345\350\370\371\352\361\344\347\366;" "\374\377\340\356\346\343\362\355\342\354\367" "\376\351\372\375\364\365\357\360\353\341";
	static const char with_shift[] = "QWERTYUIOP{}ASDFGHJKL:\"ZXCVBNM<>?";
	u8 i, letter;

	if (key == '=')                                 /* where the typewriter has them */
		return '.';
	if (key == '+')
		return '!';
	for (i = 0; keys[i]; i++) {
		letter = (u8)there[i];
		if ((u8)keys[i] == key)
			return letter;
		if ((u8)with_shift[i] == key)
			return letter >= 224 ? (u8)(letter - 32) : letter == ';' ? ':' : letter;
	}
	return key;
}

u8 leaves(u8 key)
{
	return key == KEY_BREAK || key == KEY_ESC;
}

/* ---- drawing ---- */
void clear_rows(u8 from, u8 to)
{
	for (; from < to; from++)
		plat_fill(0, from, ' ', COLS, INK(C_INK, from == HINT_ROW && to == HINT_ROW + 1 ? C_WHITE : C_CLEAR));
}

u8 centred(u8 length)
{
	return (u8)((COLS - length) / 2);
}

void centre(u8 y, const char *text, u8 colour)
{
	ui_text(centred(text_length(text)), y, text, colour);
}

/* A letter four times as wide and high as the others, from quarters of a cell. */
void large(u8 x, u8 y, u8 letter, u8 colour)
{
	const unsigned char *from = gen_font + (u16)letter * 8;
	u8 up, down, i, k;

	for (k = 0; k < LETTER_CELLS; k++) {
		up = *from++;
		down = *from++;
		for (i = 0; i < LETTER_CELLS; i++) {
			plat_fill((u8)(x + i), (u8)(y + k), (u8)(G_QUARTERS + (up >> 6 << 2 | down >> 6)), 1, colour);
			up = (u8)(up << 2);
			down = (u8)(down << 2);
		}
	}
}

void large_words(u8 y, const char *text, u8 colour)
{
	u8 n = text_length(text), x;

	if (n > COLS / LETTER_PITCH) {
		centre(y, text, colour);
		return;
	}
	for (x = centred((u8)(n * LETTER_PITCH - 1)); *text; x += LETTER_PITCH)
		large(x, y, (u8)*text++, colour);
}

u8 number(u8 x, u8 y, u16 n, u8 colour)
{
	const char *text = digits(n);

	ui_text(x, y, text, colour);
	return (u8)(x + text_length(text));
}

u8 hint(u8 x, const char *key, const char *words)
{
	u8 n = text_length(key);

	if (x < SAFE_X)
		x = SAFE_X;
	plat_fill(x, HINT_ROW, ' ', (u8)(n + 2), INK(C_INK, C_PALE));
	ui_text((u8)(x + 1), HINT_ROW, key, INK(C_INK, C_PALE));
	x = (u8)(x + n + 3);
	ui_text(x, HINT_ROW, words, INK(C_INK, C_WHITE));
	return (u8)(x + text_length(words) + 3);
}

void icons_off(void)
{
	u8 i;

	for (i = 0; i < ICON_SLOTS; i++)
		plat_icon_off(i);
}

void title_bar(const char *title)
{
	plat_fill(0, 0, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, 1, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, BAR_LINE, G_LINE_TOP, COLS, INK(C_INK, C_CLEAR));
	ui_text(SAFE_X, BAR_ROW, title, INK(C_BLUE, C_WHITE));
	if (family.now != KID_NONE)
		ui_text((u8)(text_length(title) + SAFE_X + 3), BAR_ROW, family.kid[family.now].name, INK(C_INK, C_WHITE));
}

/* ---- the menu ---- */
static u8 menu_on;                      /* the row with the bar, which reaches half over the lines above and below */

void menu_box(u8 rows)
{
	ui_box(6, MENU_Y, 68, (u8)(rows * 2 + 3), C_WHITE);
	ui_shadow(6, MENU_Y, 68, (u8)(rows * 2 + 3));
	menu_on = 255;
}

void menu_row(u8 i, u8 on, const char *label, const char *value)
{
	u8 y = (u8)(MENU_Y + 2 + i * 2), colour = on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE), k;

	if (on) {
		ui_bar(7, y, 66, C_BLUE, C_WHITE);
		menu_on = i;
	} else                                          /* (one line for each row: oscar64 lost the second) */
		for (k = 0; k < 3; k++)
			if (k == 1 || i == menu_on)
				plat_fill(7, (u8)(y + k - 1), ' ', 66, INK(C_INK, C_WHITE));
	ui_text(9, y, label, colour);
	if (value == NULL)
		return;
	ui_text(28, y, value, colour);
	if (on) {
		plat_fill(26, y, '<', 1, colour);
		plat_fill(71, y, '>', 1, colour);
	}
}

u8 menu_move(u8 row, u8 rows, u8 key)
{
	if (key == KEY_UP)
		return row ? (u8)(row - 1) : (u8)(rows - 1);
	if (key == KEY_DOWN)
		return row + 1 == rows ? 0 : (u8)(row + 1);
	return row;
}

/* ---- the child's file ---- */
#ifdef FONT_APART
#pragma bss(tables)
#endif
static char note_text[READ_ROOM];
#ifdef FONT_APART
#pragma bss(bss)
#endif
static u8   note_at, note_end;

void note_begin(void)
{
	note_at = 0;
}

void note_letter(char c)
{
	if (note_at < READ_ROOM - 1)
		note_text[note_at++] = c;
}

void note(const char *words)
{
	while (*words)
		note_letter(*words++);
}

void note_save(const char *program)
{
	char path[PATH_MAX_LEN];

	if (family.now == KID_NONE)
		return;
	names_file(path, family.kid[family.now].number, program);
	plat_save(path, note_text, note_at);
}

u8 note_load(const char *program)
{
	char path[PATH_MAX_LEN];

	note_at = note_end = 0;
	names_load(&family);
	if (family.now == KID_NONE)
		return 0;
	names_file(path, family.kid[family.now].number, program);
	note_end = plat_load(path, note_text, READ_ROOM - 1);
	if (note_end >= READ_ROOM)
		note_end = 0;
	return note_end > 0;
}

const char *note_line(void)
{
	u8 from = note_at;

	if (note_at >= note_end)
		return NULL;
	while (note_at < note_end && (u8)note_text[note_at] >= ' ')
		note_at++;
	note_text[note_at++] = 0;
	return note_text + from;
}

/* ---- text files, in UTF-8 ---- */
static char read_bytes[READ_ROOM];                /* for writing too: never both at once */
static u8   bytes_have, bytes_at, bytes_ended;

u8 text_open(const char *path)
{
	bytes_have = bytes_at = bytes_ended = 0;
	return plat_open(path);
}

static u8 next_byte(void)               /* 0 = the end */
{
	if (bytes_at == bytes_have) {
		if (bytes_ended)
			return 0;
		bytes_have = plat_read(read_bytes, READ_ROOM);
		bytes_at = 0;
		if (!bytes_have || bytes_have == READ_TROUBLE) {
			bytes_ended = 1;
			bytes_have = 0;
			return 0;
		}
	}
	return (u8)read_bytes[bytes_at++];
}

/* A letter from UTF-8, in the font's code; what the font does not have is "?". */
u8 text_letter(void)
{
	u8  b = next_byte(), more;
	u16 code;

	if (b < 0x80)
		return b;
	if (b >= 0xf0) {
		code = 0;
		more = 3;
	} else if (b >= 0xe0) {
		code = b & 15;
		more = 2;
	} else {
		code = b & 31;
		more = 1;
	}
	for (; more; more--)
		code = (u16)(code << 6 | (next_byte() & 63));
	if (code >= 0x410 && code <= 0x44f)
		return (u8)(code - 0x410 + 192);
	return code == 0xfeff ? ' ' : '?';      /* some editors start a file with that one */
}

u8 text_write(const char *words)
{
	u8 n = 0, c;

	for (; *words; words++) {
		c = (u8)*words;
		if (n > READ_ROOM - 2) {
			if (!plat_write(read_bytes, n))
				return 0;
			n = 0;
		}
		if (c >= 192) {                         /* U+0410 and on */
			read_bytes[n++] = (char)(c < 240 ? 0xd0 : 0xd1);
			c = (u8)(c < 240 ? c - 192 + 0x90 : c - 240 + 0x80);
		}
		read_bytes[n++] = (char)c;
	}
	return !n || plat_write(read_bytes, n);
}
