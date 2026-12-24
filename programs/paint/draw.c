#include "paint.h"
#include "gen_assets.h"

u8 ink;

/* ---- one row of dots, or several, cut off where the page ends ---- */
/* (By itself because oscar64 never finishes with draw_block() when this is in it.) */
static __noinline void touch_row(u16 from, u16 to, u8 y)
{
	u8 part = page_part_of(from, y), last = page_part_of(to, y);

	undo_touch(part);
	while (part != last) {
		part++;
		undo_touch(part);
	}
}

void draw_block(int x, int y, int width, int height)
{
	u8 last, row;

	if (x < 0) {
		width += x;
		x = 0;
	}
	if (y < PAGE_TOP) {
		height += y - PAGE_TOP;
		y = PAGE_TOP;
	}
	if (x + width > WIDE)
		width = WIDE - x;
	if (y + height > PAGE_END)
		height = PAGE_END - y;
	if (width <= 0 || height <= 0)
		return;
	last = (u8)(y + height);
	for (row = (u8)y; row < last; row++)
		touch_row((u16)x, (u16)(x + width - 1), row);
	page_box((u16)x, (u8)y, (u16)width, (u8)height, ink);
}

static void dot(int x, int y)
{
	if (x < 0 || x >= WIDE)
		return;
	if (y < PAGE_TOP || y >= PAGE_END)
		return;
	undo_touch(page_part_of((u16)x, (u8)y));
	page_dot((u16)x, (u8)y, ink);
}

/* ---- the brush: round, up to 28 dots across ---- */
#define BRUSH_MOST      28
static u8 across, brush_from[BRUSH_MOST], brush_wide[BRUSH_MOST];

void draw_size(u8 size)
{
	static const u8 sizes[9] = { 1, 2, 3, 5, 8, 12, 16, 22, 28 };
	u8  i, k;
	int a, b;

	across = sizes[size - 1];
	for (i = 0; i < across; i++) {                  /* twice the distance from the middle, to count in whole numbers */
		b = 2 * i - (across - 1);
		for (k = 0; k < across; k++) {
			a = 2 * k - (across - 1);
			if (a * a + b * b <= across * across)
				break;
		}
		brush_from[i] = k;
		brush_wide[i] = (u8)(across - 2 * k);
	}
}

u8 draw_across(void)
{
	return across;
}

void draw_at(int x, int y)
{
	u8 i;

	if (across == 1) {
		dot(x, y);
		return;
	}
	x -= across >> 1;
	y -= across >> 1;
	for (i = 0; i < across; i++) {
		draw_block(x + brush_from[i], y, brush_wide[i], 1);
		y++;
	}
}

void draw_line(int x, int y, int to_x, int to_y)
{
	int dx = to_x - x, dy = to_y - y, sx = 1, sy = 1, left, error, was;

	if (dx < 0) {
		dx = -dx;
		sx = -1;
	}
	if (dy < 0) {
		dy = -dy;
		sy = -1;
	}
	left = dx > dy ? dx : dy;
	error = dx > dy ? dx / 2 : -(dy / 2);
	draw_at(x, y);
	for (; left; left--) {
		was = error;
		if (was > -dx) {
			error -= dy;
			x += sx;
		}
		if (was < dy) {
			error += dx;
			y += sy;
		}
		draw_at(x, y);
	}
}

void draw_box(int x, int y, int to_x, int to_y, u8 full)
{
	int swap;
	u8  half = across >> 1;

	if (x > to_x) {
		swap = x;
		x = to_x;
		to_x = swap;
	}
	if (y > to_y) {
		swap = y;
		y = to_y;
		to_y = swap;
	}
	if (full) {
		draw_block(x, y, to_x - x + 1, to_y - y + 1);
		return;
	}
	draw_block(x - half, y - half, to_x - x + across, across);
	draw_block(x - half, to_y - half, to_x - x + across, across);
	draw_block(x - half, y - half, across, to_y - y + across);
	draw_block(to_x - half, y - half, across, to_y - y + across);
}

static int root_of(long n)
{
	long low = 0, high = 500, middle;

	while (low < high) {
		middle = (low + high + 1) / 2;
		if (middle * middle <= n)
			low = middle;
		else
			high = middle - 1;
	}
	return (int)low;
}

static void around(int x, int y, int a, int b)
{
	draw_at(x + a, y + b);
	draw_at(x - a, y + b);
	draw_at(x + a, y - b);
	draw_at(x - a, y - b);
}

void draw_circle(int x, int y, int to_x, int to_y, u8 full)
{
	int a, b = 0, error, r;

	to_x -= x;
	to_y -= y;
	r = root_of((long)to_x * to_x + (long)to_y * to_y);
	a = r;
	error = 1 - r;
	while (b <= a) {
		if (full) {
			draw_block(x - a, y + b, 2 * a + 1, 1);
			draw_block(x - a, y - b, 2 * a + 1, 1);
			draw_block(x - b, y + a, 2 * b + 1, 1);
			draw_block(x - b, y - a, 2 * b + 1, 1);
		} else {
			around(x, y, a, b);
			around(x, y, b, a);
		}
		b++;
		if (error < 0)
			error += 2 * b + 1;
		else {
			a--;
			error += 2 * (b - a) + 1;
		}
	}
}

void draw_spray(int x, int y)
{
	u8  n, r = (u8)(across + 4);
	int a, b;

	for (n = (u8)(3 + (across >> 1)); n; n--) {
		a = (int)(roll() % (2 * r + 1)) - r;
		b = (int)(roll() % (2 * r + 1)) - r;
		if (a * a + b * b <= (int)r * r)
			dot(x + a, y + b);
	}
}

void draw_letter(int x, int y, u8 letter, u8 scale)
{
	const unsigned char *from = gen_font + (u16)letter * 8;
	u8 row, bits, k;
	int at;

	for (row = 0; row < 8; row++) {
		bits = from[row];
		at = x;
		for (k = 0; k < 8; k++) {
			if (bits & 0x80)
				draw_block(at, y, scale, scale);
			bits = (u8)(bits << 1);
			at += scale;
		}
		y += scale;
	}
}

/* The colours of the icons, as colours of the page; 0: not there */
static const u8 stamp_ink[13] = { 0, 0, 2, 1, 4, 10, 23, 28, 3, 5, 9, 7, 8 };

void draw_stamp(int x, int y, u8 icon, u8 scale)        /* x, y: its middle */
{
	const unsigned char *from = gen_icons[icon];
	u8  row, k, two, was = ink, colour;
	int at;

	x -= 12 * scale;
	y -= 12 * scale;
	for (row = 0; row < 24; row++) {
		at = x;
		for (k = 0; k < 24; k++) {
			two = from[k >> 1];
			colour = stamp_ink[k & 1 ? two & 15 : two >> 4];
			if (colour) {
				ink = colour;
				draw_block(at, y, scale, scale);
			}
			at += scale;
		}
		from += 12;
		y += scale;
	}
	ink = was;
}

/* ---- filling: a row from edge to edge, then what is above and below it ---- */
#define FILL_MOST       400
static u16 fill_x[FILL_MOST], fills;
static u8  fill_y[FILL_MOST], fill_what;

static void fill_later(u16 x, u8 y)
{
	if (fills == FILL_MOST)
		return;
	fill_x[fills] = x;
	fill_y[fills++] = y;
}

void fill_start(int x, int y)
{
	fills = 0;
	fill_what = page_at((u16)x, (u8)y);
	if (fill_what != ink)
		fill_later((u16)x, (u8)y);
}

static void fill_look(u16 x, u16 end, u8 y)     /* what of this row is to be filled, from x to before end */
{
	u16 n;

	while (x < end) {
		n = page_run(x, y);
		if (page_at(x, y) == fill_what)
			fill_later(x, y);
		x += n;
	}
}

u8 fill_some(void)
{
	u16 x, n;
	u8  y;

	if (!fills)
		return 0;
	fills--;
	x = fill_x[fills];
	y = fill_y[fills];
	if (page_at(x, y) != fill_what)
		return 1;
	n = page_run_back(x, y) - 1;
	x -= n;
	n = page_run(x, y);
	draw_block((int)x, y, (int)n, 1);
	if (y > PAGE_TOP)
		fill_look(x, x + n, (u8)(y - 1));
	if (y < PAGE_END - 1)
		fill_look(x, x + n, (u8)(y + 1));
	return 1;
}
