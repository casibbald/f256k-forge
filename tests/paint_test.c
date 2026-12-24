/* The program's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#define PROG_IDLE
#define PROG_FRAME
#include "../programs/paint/paint.c"
#include "../programs/paint/draw.c"
#include "../programs/kit/page_undo.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Paint", 1, 0 }, { "/Pictures", 1, 0 }, { 0, 0, 0 } };
static const char names[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
void kit_tune(u8 which) { (void)which; }

static void idle(void) { while (prog_idle()) ; }
static void keys(const char *k) { for (; *k; k++) { prog_key((u8)*k); idle(); } }
static void frames(int n, u8 held) { while (n--) prog_frame(held); }

#define UP      "\020"
#define DOWN    "\016"
#define LEFT    "\002"
#define RIGHT   "\006"
#define ENTER   "\015"
#define BREAK   "\003"
#define BS      "\010"
#define TAB     "\011"

static u8 kept_page[60][240][320];
static void keep_page(int n) { memcpy(kept_page[n], host_page, sizeof host_page); }
static int  same_page(int n) { return !memcmp(kept_page[n], host_page, 208 * 320); }
static int  dots_of(u8 c) { int n = 0, x, y; for (y = PAGE_TOP; y < PAGE_END; y++) for (x = 0; x < 320; x++) n += host_page[y][x] == c; return n; }

/* Filling, the plain way: again and again until nothing changes. */
static void plain_fill(int x, int y, u8 c)
{
	u8 what = host_page[y][x];
	int more = 1, i, k;

	if (what == c)
		return;
	host_page[y][x] = c;
	while (more) {
		more = 0;
		for (i = PAGE_TOP; i < PAGE_END; i++)
			for (k = 0; k < 320; k++)
				if (host_page[i][k] == what && ((k && host_page[i][k - 1] == c && kept_page[0][i][k - 1] == what)
				 || (k < 319 && host_page[i][k + 1] == c && kept_page[0][i][k + 1] == what)
				 || (i > PAGE_TOP && host_page[i - 1][k] == c && kept_page[0][i - 1][k] == what)
				 || (i < PAGE_END - 1 && host_page[i + 1][k] == c && kept_page[0][i + 1][k] == what))) {
					host_page[i][k] = c;
					more = 1;
				}
	}
}

static void use(u8 what)                                /* a tool, by the paint box */
{
	keys(TAB);
	while (tool != what)
		keys(tool % 6 != what % 6 ? RIGHT : tool < what ? DOWN : UP);
	keys(ENTER);
}

static void put(int x, int y) { go_to(x, y); }

static void scribble(unsigned *r)                       /* anything that draws */
{
	int a, b;

	*r = *r * 1103515245u + 12345u;
	a = (int)(*r >> 8 & 0x1ff) - 90;
	b = (int)(*r >> 17 & 0xff);
	put(a, b);
	choose_colour((u8)((*r >> 25) % COLOURS));
	choose_size((u8)(1 + (*r >> 13) % 9));
	stamp = (u8)((*r >> 11) % STAMPS);
	tool = (u8)((*r >> 5) % PICK);
	if (tool == LETTERS)
		prog_key((u8)('a' + (*r >> 20) % 26));
	else
		prog_key(' ');
	idle();
	*r = *r * 1103515245u + 12345u;
	put((int)(*r >> 8 & 0x1ff) - 90, (int)(*r >> 17 & 0xff));
	if (anchored)
		prog_key(' ');
	prog_frame(0);
}

int main(int argc, char **argv)
{
	unsigned r = 9, i;
	int n;

	host_card = card;
	if (argc > 3)
		return run_script("/Applications/Paint", argc, argv);

	host_forget_files();
	host_put_file("/System/names.txt", names);
	host_clear();
	prog_start("", 7);
	CHECK(state == AT_HOME && host_sees("Anna") && !host_page_on);
	keys(ENTER);
	CHECK(state == AT_PAGE && host_page_on && dots_of(PAGE_WHITE) == 320 * 196 && host_sees("Brush") && host_sees("Picture 1"));

	/* the cross: a tap is one dot; held, it goes on and gets faster; it stays on the page */
	n = at_x;
	keys(RIGHT);
	CHECK(at_x == n + 1);
	frames(8, HELD_RIGHT);
	CHECK(at_x == n + 1);
	frames(10, HELD_RIGHT);
	CHECK(at_x == n + 11);
	frames(300, HELD_RIGHT | HELD_DOWN);
	CHECK(at_x == 319 && at_y == PAGE_END - 1);
	CHECK(dots_of(PAGE_WHITE) == 320 * 196);

	/* the brush draws while SPACE is held */
	put(50, 50);
	keys("1 ");
	frames(1, HELD_SPACE);
	keys(RIGHT);
	frames(30, HELD_SPACE | HELD_RIGHT);
	n = at_x;
	CHECK(n > 65 && dots_of(2) == n - 50 + 1 && host_page[50][n] == 2);
	frames(30, HELD_RIGHT);
	CHECK(dots_of(2) == n - 50 + 1);
	keys("u");
	CHECK(dots_of(2) == 0);

	/* shapes: two ends with SPACE, or SPACE held between them; BS takes it away */
	put(100, 60);
	use(BLOCK);
	keys(" ");
	frames(3, 0);
	CHECK(anchored && host_sees("go to the other end"));
	put(109, 64);
	keys(" ");
	CHECK(!anchored && dots_of(2) == 50);
	put(150, 60);
	keys(" ");
	frames(1, HELD_SPACE);
	put(159, 61);
	frames(1, HELD_SPACE);
	frames(1, 0);
	CHECK(!anchored && dots_of(2) == 70);
	keys(" ");
	put(200, 100);
	keys(BS);
	CHECK(!anchored && dots_of(2) == 70);
	use(LINE);
	keys(".");
	put(0, 12);
	keys(" ");
	put(319, 207);
	keys(" ");
	CHECK(dots_of(order[1]) >= 318 && host_page[12][0] == order[1] && host_page[207][319] == order[1]);
	use(RING);
	keys(".");
	put(160, 110);
	keys(" ");
	put(160, 150);
	keys(" ");
	CHECK(host_page[150][160] == order[2] && host_page[70][160] == order[2] && host_page[110][120] == order[2] && host_page[110][200] == order[2]);
	use(PICK);
	keys(" ");
	CHECK(tool == BRUSH && colour == 2);

	/* filling is the same as the plain way, on a page full of anything */
	for (i = 0; i < 12; i++) {
		int x, y;

		for (n = 0; n < 6; n++)
			scribble(&r);
		tool = FILL;
		put((int)(r >> 9 & 0xff), 12 + (int)(r >> 20 & 0x7f));
		choose_colour((u8)((r >> 4) % COLOURS));
		x = at_x;
		y = at_y;
		keep_page(0);
		plain_fill(x, y, ink);
		keep_page(1);
		memcpy(host_page, kept_page[0], sizeof host_page);
		keys(" ");
		CHECK(state == AT_PAGE && same_page(1));
	}

	/* undo goes back exactly, a step at a time, as far as it remembers */
	undo_clear();
	for (i = 0; i < 30; i++) {
		keep_page((int)i);
		scribble(&r);
	}
	for (n = 0; undo_back(0); n++)
		;
	CHECK(n >= 5);
	for (i = 0; i < 30 && !same_page((int)i); i++)
		;
	CHECK(i < 30);
	tool = FILL;                                    /* the most there can be in a step: five whole pages at once */
	undo_clear();
	page_clear(PAGE_WHITE);
	for (i = 0; i < 9; i++) {
		choose_colour((u8)i);
		keys(" ");
	}
	for (n = 0; undo_back(0); n++)
		;
	CHECK(n == 4 && dots_of(order[4]) == 320 * 196);

	/* a picture put on the card and opened again is the same, dot for dot, with its own colours */
	keys(BREAK);
	CHECK(state == AT_HOME && host_file_text("/Pictures/1-Anna-1.pic"));
	while (row != ROW_NEW)
		keys(DOWN);
	keys(ENTER);
	CHECK(which == 2 && dots_of(PAGE_WHITE) == 320 * 196);
	for (i = 0; i < 25; i++)
		scribble(&r);
	choose_colour(6);
	keys("m" RIGHT RIGHT DOWN LEFT LEFT LEFT ENTER);
	CHECK(state == AT_PAGE && mixed[order[6]][1] < page_colour[order[6]][1]);
	n = mixed[order[6]][1];
	keep_page(3);
	keys(BREAK);
	CHECK(there_is(2) && host_file_text("/Pictures/1-Anna-2.pic"));
	prog_start("", 9);
	CHECK(which == 2 && there_is(1) && there_is(2) && !there_is(3));
	keys(ENTER);
	CHECK(same_page(3) && mixed[order[6]][1] == n && host_page_mixed[order[6]][1] == n);
	put(20, 20);
	tool = STAMP;
	keys(" ");
	keep_page(4);
	keys(BREAK);
	CHECK(host_file_text("/Pictures/1-Anna-2.old"));        /* what it was before is still there */
	while (row != ROW_PICTURE)
		keys(UP);
	keys(LEFT);
	CHECK(which == 1);
	keys(ENTER);
	CHECK(dots_of(order[8]) == 320 * 196 || dots_of(order[4]) == 320 * 196);
	keys(BREAK);
	while (row != ROW_PICTURE)
		keys(UP);
	keys(RIGHT ENTER);
	CHECK(which == 2 && same_page(4));
	keys(BREAK);
	host_locked = 1;
	keys(ENTER " " BREAK);
	CHECK(state == AT_PAGE && host_sees("could not be written"));
	keys(BREAK);
	CHECK(state == AT_HOME);
	host_locked = 0;
	host_put_file("/Pictures/1-Anna-7.pic", "PIC1 and then something else altogether");
	prog_start("", 9);
	which = 7;
	keys(ENTER);
	CHECK(state == AT_PAGE && host_sees("cannot be read"));

	/* letters: typed where the cross is; RETURN goes below, BS takes one back; Bulgarian too */
	which = 9;
	keys(BREAK ENTER);
	use(LETTERS);
	CHECK(host_sees("Type the letters"));
	choose_size(1);
	put(20, 20);
	keys("1");
	keep_page(5);
	n = at_x;
	keys("u5" ENTER "k");
	CHECK(at_x == 28 && at_y > 20);
	keys(BS);
	CHECK(at_x == 20);
	language = 1;
	keep_page(6);
	keys("q");
	CHECK(!same_page(6));
	keys(BS);
	CHECK(same_page(6));
	language = 0;

	/* a mouse: press, drag, let go; a colour; a tool */
	tool = BRUSH;
	choose_size(1);
	choose_colour(0);
	keep_page(7);
	prog_mouse(200, 200, 0);
	CHECK(at_x == 100 && at_y == 100);
	prog_mouse(200, 200, 1);
	prog_mouse(240, 200, 1);
	prog_mouse(240, 200, 0);
	prog_frame(0);
	prog_mouse(300, 260, 0);
	CHECK(!drawing && host_page[100][110] == 2 && host_page[100][120] == 2 && host_page[100][121] != 2);
	prog_mouse((COLOUR_X + 7) * 8, 420, 1);
	CHECK(colour == 3);
	prog_mouse(10, 450, 0);
	prog_mouse(10, 450, 1);
	CHECK(state == AT_BOX);
	prog_mouse(10, 300, 0);
	prog_mouse((u16)(tool_x(FILL) * 8 + 9), (u16)(tool_y(FILL) * 8 + 9), 1);
	CHECK(state == AT_PAGE && tool == FILL);

	/* everything said fits its place */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = SAY_BRUSH; i <= SAY_PICK; i++)
			CHECK(strlen(say((u8)i)) < 22);
		CHECK(strlen(say(SAY_PICTURE)) < 16 && strlen(say(SAY_SIZE)) < 12);
		for (i = SAY_RED_PART; i <= SAY_BLUE_PART; i++)
			CHECK(strlen(say((u8)i)) < 11);
		CHECK(strlen(say(SAY_DRAW)) + strlen(say(SAY_UNDO)) + strlen(say(SAY_COLOUR)) + strlen(say(SAY_PAINT_BOX)) + strlen(say(SAY_LEAVE)) + 2 + 8 + 4 + 6 + 6 + 11 + 12 < 80);
	}
	language = 0;

	/* a monkey */
	host_wild = 0;
	for (i = 0; i < 60000; i++) {
		static const char some[] = UP DOWN LEFT RIGHT UP DOWN LEFT RIGHT "        " ENTER ENTER BREAK TAB BS "u123456789m.,,..xt";
		u8 key;

		r = r * 1103515245u + 12345u;
		key = (u8)some[(r >> 19) % (sizeof some - 1)];
		if (key == KEY_BREAK && (r >> 11 & 15))
			key = ' ';
		prog_key(key);
		if ((r >> 28) != 3)
			idle();
		frames((int)(r >> 29) * 4, (u8)(r >> 14 & 31));
		if (!(r & 0x700))
			prog_mouse((u16)((r >> 12) % 640), (u16)((r >> 7) % 480), (u8)(r >> 30 & 1));
		if (state > AT_MIX || tool >= TOOLS || colour >= COLOURS || !size || size > 9 || stamp >= STAMPS || undo_used > PAGE_STORE || at_x < 0 || at_x > 319)
			break;
	}
	CHECK(i == 60000 && host_wild == 0);

	/* pictures for the documents, when asked */
	if (argc > 1) {
		static const struct { u8 tool, colour, size; int x, y, to_x, to_y; } draw[] = {
			{ BLOCK, 23, 1, 0, 12, 319, 150 }, { BLOCK, 19, 1, 0, 150, 319, 207 }, { DISC, 14, 1, 270, 45, 270, 62 },
			{ BLOCK, 26, 1, 70, 100, 150, 165 }, { BLOCK, 9, 1, 102, 130, 120, 165 }, { BLOCK, 22, 1, 78, 110, 94, 124 }, { BLOCK, 22, 1, 128, 110, 144, 124 },
			{ BOX, 9, 2, 78, 110, 94, 124 }, { BOX, 9, 2, 128, 110, 144, 124 }, { LINE, 5, 5, 62, 100, 110, 62 }, { LINE, 5, 5, 110, 62, 158, 100 }, { LINE, 5, 5, 62, 100, 158, 100 }
		};

		host_forget_files();
		host_put_file("/System/names.txt", names);
		host_clear();
		prog_start("", 6);
		keys(ENTER);
		undo_clear();
		page_clear(PAGE_WHITE);
		for (i = 0; i < sizeof draw / sizeof *draw; i++) {
			tool = draw[i].tool;
			choose_colour(draw[i].colour);
			choose_size(draw[i].size);
			put(draw[i].x, draw[i].y);
			keys(" ");
			put(draw[i].to_x, draw[i].to_y);
			keys(" ");
		}
		tool = FILL;
		choose_colour(6);
		put(110, 80);
		keys(" ");
		tool = STAMP;
		choose_size(5);
		for (i = 0; i < 6; i++) {
			static const u8 what[6] = { 2, 2, 7, 5, 6, 6 };
			static const int where[6][2] = { { 30, 140 }, { 200, 142 }, { 180, 178 }, { 255, 172 }, { 40, 60 }, { 200, 80 } };

			stamp = what[i];
			choose_size(i < 4 ? 5 : 2);
			put(where[i][0], where[i][1]);
			keys(" ");
		}
		tool = LETTERS;
		choose_colour(0);
		choose_size(4);
		put(90, 184);
		keys("Anna");
		tool = BRUSH;
		choose_colour(6);
		draw_page();
		host_picture("build/paint-page.ppm");
		tool = STAMP;
		keys(TAB);
		host_picture("build/paint-box.ppm");
	}
	CHECK_DONE("paint");
}
