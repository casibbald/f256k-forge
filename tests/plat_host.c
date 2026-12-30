/* The machine, pretended: characters in an array, a card in a list, and a picture of it all. */
#include "plat_host.h"
#ifndef HOST_ASSETS
#define HOST_ASSETS "../src/gen_assets.h"
#endif
#include HOST_ASSETS
#include "../src/palette.h"
#include "../programs/kit/page.h"
#include "../programs/kit/sheet.h"
#include "../src/ui.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

struct icon { u8 on, kind, ground; int x, y; };                  /* in dots of the graphics */

const struct host_file *host_card;
u8  host_char[60][80], host_colour[60][80];
int host_wild;
static int sheet_is, sheet_small, sheet_coloured;
static const u8 *sheet_dot(int x, int y);
static struct icon icons[ICON_SLOTS];
static const struct host_file *next_file;
static char open_path[PATH_MAX_LEN + 2];
static int  streams;

void host_clear(void)
{
	memset(host_char, ' ', sizeof host_char);
	memset(host_colour, 0, sizeof host_colour);
	memset(icons, 0, sizeof icons);
	host_wild = 0;
}

static void set_cell(u8 x, u8 y, u8 glyph, u8 colour)
{
	if (x >= 80 || y >= 60) {
		host_wild++;
		return;
	}
	host_char[y][x] = glyph;
	host_colour[y][x] = colour;
}

void plat_put(u8 x, u8 y, const char *text, u8 length, u8 colour)
{
	u8 i;

	for (i = 0; i < length; i++)
		set_cell((u8)(x + i), y, (u8)SHOWN(text[i]), colour);
}

void plat_fill(u8 x, u8 y, u8 glyph, u8 length, u8 colour)
{
	u8 i;

	for (i = 0; i < length; i++)
		set_cell((u8)(x + i), y, glyph, colour);
}

u8 plat_colour_at(u8 x, u8 y)
{
	return host_colour[y][x];
}

void plat_icon(u8 slot, u8 kind, u8 x, u8 y, u8 on)
{
	struct icon i = { 1, kind, on == ON_GROUND, x * 4, y * 4 };

	if (slot >= ICON_SLOTS || kind >= ICONS || x > 74 || y > 54)
		host_wild++;
	else
		icons[slot] = i;
}

void plat_icon_off(u8 slot)
{
	icons[slot].on = 0;
}

/* ---- the page to draw on ---- */
u8 host_page[240][320], host_page_on, host_page_mixed[PAGE_COLOURS][3];
static u8 store[PAGE_STORE][256], mixed_any;

void page_mix(u8 colour, const u8 *rgb)
{
	if (!mixed_any)
		memcpy(host_page_mixed, page_colour, sizeof page_colour);
	mixed_any = 1;
	memcpy(host_page_mixed[colour], rgb, 3);
}

u8 page_at(u16 x, u8 y)
{
	if (x >= 320 || y >= 240)
		host_wild++;
	return host_page[y % 240][x % 320];
}

u16 page_run(u16 x, u8 y)
{
	u16 n = 0;

	while (x + n < 320 && host_page[y][x + n] == host_page[y][x])
		n++;
	return n;
}

u16 page_run_back(u16 x, u8 y)
{
	u16 n = 0;

	while (n <= x && host_page[y][x - n] == host_page[y][x])
		n++;
	return n;
}

u8 page_part_of(u16 x, u8 y)
{
	return (u8)((y * 320 + x) / 256 - 15);
}

void page_part(u8 part, u16 place, u8 back)
{
	u8 *at = (u8 *)host_page + (part + 15) * 256;

	if (part >= PAGE_PARTS || place >= PAGE_STORE)
		host_wild++;
	else if (back)
		memcpy(at, store[place], 256);
	else
		memcpy(store[place], at, 256);
}

void page_show(u8 on)
{
	host_page_on = on;
}

void page_clear(u8 colour)
{
	memset(host_page, 0, sizeof host_page);
	memset(host_page[PAGE_TOP], colour, (PAGE_END - PAGE_TOP) * 320);
}

void page_dot(u16 x, u8 y, u8 colour)
{
	if (x >= 320 || y < PAGE_TOP || y >= PAGE_END || colour >= PAGE_COLOURS)
		host_wild++;
	else
		host_page[y][x] = colour;
}

void page_box(u16 x, u8 y, u16 width, u8 height, u8 colour)
{
	int i, k;

	for (i = y; i < y + height; i++)
		for (k = x; k < x + width; k++)
			if (k >= 320 || i >= 240 || colour >= PAGE_COLOURS)
				host_wild++;
			else
				host_page[i][k] = colour;
}

void page_sprite(u8 slot, u8 kind, int x, int y)
{
	struct icon i = { 1, kind, 1, x, y };

	if (slot >= ICON_SLOTS || kind >= ICONS || x < -27 || x > 320 || y < -27 || y > 240)
		host_wild++;
	else
		icons[slot] = i;
}

/* ---- files that have been saved, beside those on the card ---- */
#define SAVED_MAX 220
static struct { char path[PATH_MAX_LEN], text[130000]; int used; size_t length; } saved[SAVED_MAX];
static int next_saved;
int host_locked;

static int saved_at(const char *path)
{
	int i;

	for (i = 0; i < SAVED_MAX; i++)
		if (saved[i].used && !strcasecmp(saved[i].path, path))
			return i;
	return -1;
}

const char *host_file_text(const char *path)
{
	int i = saved_at(path);

	return i < 0 ? 0 : saved[i].text;
}

void host_put_file(const char *path, const char *text)
{
	int i = saved_at(path);

	for (; i < 0;)
		for (i = 0; saved[i].used; i++)
			;
	saved[i].used = 1;
	snprintf(saved[i].path, sizeof saved[i].path, "%s", path);
	snprintf(saved[i].text, sizeof saved[i].text, "%s", text);
	saved[i].length = strlen(text);
}

void host_forget_files(void)
{
	memset(saved, 0, sizeof saved);
	host_locked = 0;
}

const char *host_mount, *host_mounted;
static FILE *reading;
static const char *reading_text;
static size_t reading_left;

u8 plat_open(const char *path)
{
	char real[300];

	reading_text = 0;
	if (!host_card || reading || streams)
		return 0;
	if (host_mount && !strncmp(path, host_mount, strlen(host_mount))) {
		snprintf(real, sizeof real, "%s%s", host_mounted, path + strlen(host_mount));
		reading = fopen(real, "rb");
		return reading != 0;
	}
	reading_text = host_file_text(path);
	reading_left = reading_text ? saved[saved_at(path)].length : 0;
	return reading_text != 0;
}

u8 plat_read(char *into, u8 room)
{
	size_t n;

	if (reading)
		return (u8)fread(into, 1, room > 97 ? 97 : room, reading);      /* less than asked, as a card may */
	n = reading_left;
	if (n > room)
		n = room;
	memcpy(into, reading_text, n);
	reading_text += n;
	reading_left -= n;
	return (u8)n;
}

void plat_shut(void)
{
	if (reading)
		fclose(reading);
	reading = 0;
}

static char writing[PATH_MAX_LEN];

u8 plat_create(const char *path)
{
	if (!host_card || host_locked || streams)
		return 0;
	host_put_file(path, "");
	snprintf(writing, sizeof writing, "%s", path);
	return 1;
}

u8 plat_write(const char *from, u8 length)
{
	int i = saved_at(writing);

	if (length > READ_ROOM || saved[i].length + length >= sizeof saved[i].text)
		return 0;
	memcpy(saved[i].text + saved[i].length, from, length);
	saved[i].length += length;
	saved[i].text[saved[i].length] = 0;
	return 1;
}

u8 plat_load(const char *path, char *into, u8 room)
{
	const char *text = host_card ? host_file_text(path) : 0;
	size_t n;

	if (!text)
		return LOAD_NONE;
	n = strlen(text);
	if (n > room)
		n = room;
	memcpy(into, text, n);
	return (u8)n;
}

u8 plat_save(const char *path, const char *from, u8 length)
{
	char text[256];

	if (!host_card || host_locked || streams)
		return 0;
	memcpy(text, from, length);
	text[length] = 0;
	host_put_file(path, text);
	return 1;
}

u8 plat_make_folder(const char *path)
{
	(void)path;
	return !host_locked;
}

u8 plat_delete(const char *path)
{
	int i = saved_at(path);

	if (i < 0 || streams)
		return 0;
	saved[i].used = 0;
	return 1;
}

u8 plat_rename(const char *path, const char *to)
{
	int i = saved_at(path);

	if (i < 0 || saved_at(to) >= 0 || streams || host_locked)
		return 0;
	snprintf(saved[i].path, sizeof saved[i].path, "%s", to);
	return 1;
}

u8 plat_dir_open(const char *path)
{
	const struct host_file *f;
	int found = !strcmp(path, "/");

	if (!host_card || streams)              /* the kernel has one listing at a time for a drive */
		return 0;
	for (f = host_card; f->path; f++)
		if (f->folder && !strcasecmp(f->path, path))
			found = 1;
	if (!found)
		return 0;
	snprintf(open_path, sizeof open_path, "%s%s", path, path[1] ? "/" : "");
	next_file = host_card;
	next_saved = 0;
	streams++;
	return 1;
}

u8 plat_dir_next(char *name, u8 *is_folder, u32 *sectors)
{
	size_t n = strlen(open_path);

	for (; next_file->path; next_file++)
		if (!strncasecmp(next_file->path, open_path, n) && next_file->path[n] && !strchr(next_file->path + n, '/')
		 && strlen(next_file->path + n) <= NAME_MAX_LEN) {
			strcpy(name, next_file->path + n);
			*is_folder = next_file->folder;
			*sectors = next_file->sectors;
			next_file++;
			return 1;
		}
	for (; next_saved < SAVED_MAX; next_saved++)
		if (saved[next_saved].used && !strncasecmp(saved[next_saved].path, open_path, n) && !strchr(saved[next_saved].path + n, '/')) {
			strcpy(name, saved[next_saved++].path + n);
			*is_folder = 0;
			*sectors = 1;
			return 1;
		}
	return 0;
}

void plat_dir_close(void)
{
	streams--;
}

u32 plat_free_kb(void)
{
	return host_card ? 31247360ul : 0;
}

int host_sees(const char *words)
{
	return host_row(words) >= 0;
}

/* The row the words are in; -1 = they are not on the screen. */
int host_row(const char *words)
{
	int x, y, n = (int)strlen(words);

	for (y = 0; y < 60; y++)
		for (x = 0; x + n <= 80; x++)
			if (!memcmp(&host_char[y][x], words, (size_t)n))
				return y;
	return -1;
}

/* ---- the sheet, and far memory ---- */
#ifdef ICON_CARET
u8 host_sheet[30][40], host_look[30][40];
static u8 far_memory[FAR_PARTS][65536];

void sheet_open(u8 coloured, u8 small)
{
	int x, y;

	sheet_is = small ? 0 : 1;
	sheet_small = small;
	sheet_coloured = coloured;
	for (y = SHEET_Y_SMALL; y < SHEET_Y_SMALL + SHEET_HIGH_SMALL; y++)
		plat_fill(0, (u8)y, ' ', 80, INK(C_INK, small ? C_WHITE : C_CLEAR));
	for (y = 0; y < 30; y++)
		for (x = 0; x < 40; x++) {
			host_sheet[y][x] = y < SHEET_Y / 2 + SHEET_HIGH ? 32 : 0;
			host_look[y][x] = 0;
		}
}

void sheet_close(void)
{
	sheet_is = 0;
}

void sheet_row(u8 x, u8 y, const u8 *letters, const u8 *looks, u8 n)
{
	static const u8 ink[8] = { C_INK, C_BLUE, C_BROWN, C_GREEN, C_DIM, C_PURPLE, C_INK, C_INK };
	int i;

	for (i = 0; i < n; i++) {
		if (letters[i] < 32 || (letters[i] > 126 && letters[i] < 192))
			host_wild++;
		if (sheet_small) {
			if (y >= SHEET_HIGH_SMALL || x + i >= SHEET_WIDE_SMALL)
				host_wild++;
			plat_fill((u8)(SHEET_X + x + i), (u8)(SHEET_Y_SMALL + y), letters[i], 1, looks[i] & LOOK_CARET ? INK(C_INK, C_AMBER)
				: looks[i] & LOOK_CHOSEN ? INK(C_WHITE, C_BLUE) : INK(sheet_coloured ? ink[looks[i] & 7] : C_INK, C_WHITE));
		} else if (y >= SHEET_HIGH || x + i >= SHEET_WIDE)
			host_wild++;
		else {
			host_sheet[y + SHEET_Y / 2][x + i + SHEET_X / 2] = letters[i];
			host_look[y + SHEET_Y / 2][x + i + SHEET_X / 2] = looks[i] & 15;
		}
	}
}

void sheet_caret(u8 x, u8 y, u8 on)
{
	struct icon i = { 1, ICON_CARET, 1, (x + SHEET_X / 2) * 8 - 1, (y + SHEET_Y / 2) * 8 - 1 };

	i.on = on;
	icons[0] = i;
}

void far_read(u8 part, u16 at, u8 *to, u8 n)
{
	if (at + n > 65536 || part >= FAR_PARTS)
		host_wild++;
	else
		memcpy(to, far_memory[part] + at, n);
}

void far_write(u8 part, u16 at, const u8 *from, u8 n)
{
	if (at + n > 65536 || part >= FAR_PARTS)
		host_wild++;
	else
		memcpy(far_memory[part] + at, from, n);
}

void far_move(u8 part, u16 from, u16 to, u16 n)
{
	if ((u32)from + n > 65536 || (u32)to + n > 65536)
		host_wild++;
	else
		memmove(far_memory[part] + to, far_memory[part] + from, n);
}

u16 far_count(u8 part, u16 at, u16 n, u8 letter)
{
	u16 many = 0;

	while (n--)
		many += far_memory[part][at++] == letter;
	return many;
}

static const u8 *sheet_dot(int x, int y)        /* its colour; NULL: there is no sheet */
{
	static const u8 colour[8][3] = {
		{ 0x10, 0x18, 0x20 }, { 0x1b, 0x3f, 0xa0 }, { 0x8a, 0x4a, 0x00 }, { 0x1e, 0x72, 0x4c },
		{ 0x66, 0x70, 0x6d }, { 0x7a, 0x2c, 0x8c }, { 0x10, 0x18, 0x20 }, { 0x10, 0x18, 0x20 }
	};
	static const u8 white[3] = { 0xff, 0xff, 0xff };
	int row = y & 7, look, dots;

	if (!sheet_is || y / 8 >= SHEET_Y / 2 + SHEET_HIGH)     /* the keys are told on the ground */
		return NULL;
	look = host_look[y / 8][x / 8];
	dots = gen_font[host_sheet[y / 8][x / 8] * 8 + row];
	if (!sheet_coloured) {
		if (look & LOOK_BOLD)
			dots |= dots >> 1 & ~(dots << 1) & 0xfe;
		if (look & LOOK_ITALIC)
			dots = row < 3 ? dots >> 1 : row > 5 ? dots << 1 & 255 : dots;
		if (look & LOOK_LINE && row == 7)
			dots = 255;
	}
	if (look & LOOK_CHOSEN)
		return dots >> (7 - (x & 7)) & 1 ? white : colour[1];
	return dots >> (7 - (x & 7)) & 1 ? colour[sheet_coloured ? look & 7 : 0] : white;
}
#endif
#ifndef ICON_CARET
static const u8 *sheet_dot(int x, int y)
{
	(void)x;
	(void)y;
	(void)sheet_is;
	(void)sheet_small;
	(void)sheet_coloured;
	return NULL;
}
#endif

/* Words and pictures where a television does not show them. */
static void look_at_rim(const char *when)
{
	static int told;
	int x, y, n = 0;
	char words[81];

	for (y = 0; y < 60; y++) {
		for (x = 0; x < 80; x++) {
			int c = host_char[y][x], letter = (c > 32 && c < 127) || c >= 192;

			words[x] = (char)(c > 32 && c < 127 ? c : letter ? '#' : ' ');
			if (letter && host_colour[y][x] >> 4 != (host_colour[y][x] & 15) && (y < 2 || y > 57 || x < 3 || x > 76))
				n++;
		}
		words[80] = 0;
		if (n && told < 60) {
			printf("  RIM %s, row %d: %s\n", when, y, words);
			told++;
		}
		n = 0;
	}
	for (n = 0; n < ICON_SLOTS; n++)
		if (icons[n].on && (icons[n].x < 10 || icons[n].x > 308 - 22 || icons[n].y < 7 || icons[n].y > 233 - 24) && told < 60) {
			printf("  RIM %s, picture %d at %d, %d\n", when, icons[n].kind, icons[n].x, icons[n].y);
			told++;
		}
}

void host_dump(FILE *to)
{
	int i;

	fwrite(host_char, 1, sizeof host_char, to);
	fwrite(host_colour, 1, sizeof host_colour, to);
	for (i = 0; i < ICON_SLOTS; i++)
		if (icons[i].on)
			fprintf(to, "%d %d %d %d\n", i, icons[i].kind, icons[i].x, icons[i].y);
	if (host_page_on) {
		fprintf(to, "page\n");
		fwrite(host_page, 1, sizeof host_page, to);
	}
#ifdef ICON_CARET
	if (sheet_is) {
		fprintf(to, "sheet\n");
		fwrite(host_sheet, 1, sizeof host_sheet, to);
		fwrite(host_look, 1, sizeof host_look, to);
	}
#endif
	fprintf(to, "\n--\n");
}

int host_picture(const char *file)
{
	FILE *f = fopen(file, "wb");
	const unsigned char *c;
	int x, y, i, dot, colour;

	if (!f)
		return 0;
	look_at_rim(file);
	fprintf(f, "P6 640 480 255\n");
	for (y = 0; y < 480; y++)
		for (x = 0; x < 640; x++) {
			dot = gen_font[host_char[y / 8][x / 8] * 8 + y % 8] >> (7 - x % 8) & 1;
			colour = host_colour[y / 8][x / 8];
			c = host_page_on && host_page[y / 2][x / 2] ? (mixed_any ? (const u8 (*)[3])host_page_mixed : page_colour)[host_page[y / 2][x / 2]] : ground_colour;
			if (sheet_dot(x / 2, y / 2))
				c = sheet_dot(x / 2, y / 2);
			for (i = ICON_SLOTS - 1; i >= 0; i--)           /* the first is in front */
				if (icons[i].on) {
					int across = x / 2 - icons[i].x + ICON_EDGE, down = y / 2 - icons[i].y + ICON_EDGE, p;

					if (across < 0 || across >= ICON_SIZE || down < 0 || down >= ICON_SIZE)
						continue;
					across -= ICON_EDGE;
					down -= ICON_EDGE;
					p = gen_icons[icons[i].kind][0] >> 4;   /* the edge is as the corner */
					if (across >= 0 && across < 24 && down >= 0 && down < 24)
						p = gen_icons[icons[i].kind][down * 12 + across / 2] >> (across & 1 ? 0 : 4) & 15;
					if (p)
						c = p == 1 && icons[i].ground ? ground_colour : icon_colour[p];
				}
			if (dot)
				c = text_colour[colour >> 4];
			else if (colour & 15)
				c = text_colour[colour & 15];
			fwrite(c, 1, 3, f);
		}
	fclose(f);
	return 1;
}
