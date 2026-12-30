#include "sums.h"
#include "gen_assets.h"
#include "gen_says.h"

/* ---- what is asked, and what is kept for each child ---- */
#define PLUS            0
#define MINUS           1
#define TIMES           2
#define DIVIDE          3
#define MIX             4
#define KINDS           5
#define LEVELS          4
#define TABLE_MAX       12
#define AGAIN_MAX       6

static u8  language, kind, one_table, clock_on; /* one_table: 0 = by the level */
static u8  level[KINDS];
#define NOT_YET         0               /* how well a sum of the tables is known */
#define TO_PRACTISE     1
#define NEARLY          2
#define KNOWN           3
static u8  table[TABLE_MAX * TABLE_MAX];
static u8  again_kind[AGAIN_MAX], agains;       /* sums that went wrong */
static u16 again_a[AGAIN_MAX], again_b[AGAIN_MAX];

/* ---- the game ---- */
#define AT_HOME         0
#define AT_PLAY         1
#define AT_RIGHT        2               /* a moment, then the next */
#define AT_WRONG        3               /* how it goes */
#define AT_END          4
#define AT_TABLES       5

#define ROUND           10
#define QUEUE_MAX       14

#define ROW_LANGUAGE    0
#define ROW_KIND        1
#define ROW_LEVEL       2
#define ROW_TABLE       3
#define ROW_CLOCK       4
#define ROW_SOUND       5
#define ROW_TABLES      6
#define ROW_START       7
#define ROWS_HOME       8

#define STARS_Y         5
#define SUM_Y           15
#define HELP_Y          26

static u8  state, row;
static u8  ask_kind[QUEUE_MAX];
static u16 ask_a[QUEUE_MAX], ask_b[QUEUE_MAX];
static u8  queued, asked, missed[ROUND], went_up;
static u8  new_kind;                            /* the sum that make() made */
static u16 new_a, new_b;
static u16 typed;
static u8  typed_n, room, answer_x, wait;
static u16 used_ticks, sum_ticks;               /* the whole round's; this sum's */

static const char *say(u8 what)
{
	return say_words[language][what];
}

static u16 below(u16 n)
{
	return roll() % n;
}

static u16 answer_to(u8 k, u16 a, u16 b)
{
	if (k == PLUS)
		return a + b;
	if (k == MINUS)
		return a - b;
	if (k == TIMES)
		return a * b;
	return a / b;
}

static u8 table_matters(void)
{
	return kind == TIMES || kind == DIVIDE;
}

/* ---- the child's file.  Six lines or so, and never more than 240 bytes:
 * words 1 / with 2 / level 1 1 2 1 1 / table 7 / clock / quiet / tables 0123... / again 2 7 8 0 345 67 ---- */
static const char hex_digits[] = "0123456789abcdef";

static void note_number(u16 n)
{
	note_letter(' ');
	note(digits(n));
}

static void save_progress(void)
{
	u8 i;

	note_begin();
	note("Sums 1\nwords");
	note_number(language);
	note("\nwith");
	note_number(kind);
	note("\nlevel");
	for (i = 0; i < KINDS; i++)
		note_number(level[i]);
	note("\ntable");
	note_number(one_table);
	if (clock_on)
		note("\nclock");
	if (quiet)
		note("\nquiet");
	note("\ntables ");
	for (i = 0; i < TABLE_MAX * TABLE_MAX; i += 2)
		note_letter(hex_digits[table[i] << 2 | table[i + 1]]);
	note("\nagain");
	for (i = 0; i < agains; i++) {
		note_number(again_kind[i]);
		note_number(again_a[i]);
		note_number(again_b[i]);
	}
	note("\n");
	note_save("sums");
}

static const char *read_at;

static u8 line_is(const char *line, const char *with)
{
	while (*with)
		if (*line++ != *with++)
			return 0;
	read_at = line;
	return 1;
}

static u16 next_number(u16 most)                /* 0xffff: there is none, or it is more than that */
{
	u16 n = 0;
	u8  any = 0;

	while (*read_at == ' ')
		read_at++;
	while (*read_at >= '0' && *read_at <= '9') {
		n = n * 10 + (u16)(*read_at++ - '0');
		any = 1;
		if (n > most)
			return 0xffff;
	}
	return any ? n : 0xffff;
}

static u8 fair(u8 k, u16 a, u16 b)              /* is this a sum that could have been asked? */
{
	if (!a || !b)
		return 0;
	if (k == PLUS)
		return a + b <= 1000;
	if (k == MINUS)
		return a <= 1000 && b < a;
	if (k == TIMES)
		return a <= TABLE_MAX && b <= TABLE_MAX;
	return b <= TABLE_MAX && a % b == 0 && a / b <= TABLE_MAX;
}

static void read_line(const char *line)
{
	u16 n, a, b;
	u8  i, c;

	if (line_is(line, "words ")) {
		n = next_number(LANGUAGES - 1);
		if (n != 0xffff)
			language = (u8)n;
	} else if (line_is(line, "with ")) {
		n = next_number(KINDS - 1);
		if (n != 0xffff)
			kind = (u8)n;
	} else if (line_is(line, "level ")) {
		for (i = 0; i < KINDS; i++) {
			n = next_number(LEVELS);
			if (n == 0xffff || !n)
				return;
			level[i] = (u8)n;
		}
	} else if (line_is(line, "table ")) {
		n = next_number(TABLE_MAX);
		if (n != 0xffff && n != 1)
			one_table = (u8)n;
	} else if (line_is(line, "tables ")) {
		for (i = 0; i < TABLE_MAX * TABLE_MAX; i += 2) {
			c = (u8)*read_at++;
			if (c >= '0' && c <= '9')
				c -= '0';
			else if (c >= 'a' && c <= 'f')
				c -= 'a' - 10;
			else
				return;
			table[i] = c >> 2;
			table[i + 1] = c & 3;
		}
	} else if (line_is(line, "again ")) {
		while (agains < AGAIN_MAX) {
			n = next_number(DIVIDE);
			a = next_number(1000);
			b = next_number(1000);
			if (n == 0xffff || a == 0xffff || b == 0xffff || !fair((u8)n, a, b))
				return;
			again_kind[agains] = (u8)n;
			again_a[agains] = a;
			again_b[agains++] = b;
		}
	} else if (same(line, "clock"))
		clock_on = 1;
	else if (same(line, "quiet"))
		quiet = 1;
}

static void load_progress(void)
{
	const char *line;

	if (!note_load("sums"))
		return;
	for (;;) {
		line = note_line();
		if (line == NULL)
			return;
		read_line(line);
	}
}

static u8 again_find(u8 k, u16 a, u16 b)
{
	u8 i;

	for (i = 0; i < agains; i++)
		if (again_kind[i] == k && again_a[i] == a && again_b[i] == b)
			break;
	return i;
}

static void again_drop(u8 i)
{
	if (i >= agains)
		return;
	agains--;
	for (; i < agains; i++) {
		again_kind[i] = again_kind[i + 1];
		again_a[i] = again_a[i + 1];
		again_b[i] = again_b[i + 1];
	}
}

static void again_add(u8 k, u16 a, u16 b)
{
	if (again_find(k, a, b) < agains)
		return;
	if (agains == AGAIN_MAX)
		again_drop(0);                          /* the oldest makes room */
	again_kind[agains] = k;
	again_a[agains] = a;
	again_b[agains++] = b;
}

static u8 place(u16 a, u16 b)                   /* of a sum in the tables */
{
	return (u8)((a - 1) * TABLE_MAX + b - 1);
}

/* ---- making sums ---- */
static void make(u8 k)
{
	static const u8 easy[5] = { 2, 5, 10, 3, 4 };
	u8  hard = level[kind], only = kind == MIX ? 0 : one_table;
	u16 whole, part;

	new_kind = k;
	if (k == PLUS || k == MINUS) {
		if (hard == 1)
			whole = 2 + below(9);
		else if (hard == 2)
			whole = 11 + below(10);
		else if (hard == 3)
			whole = 21 + below(80);
		else
			whole = 101 + below(900);
		part = 1 + below(whole - 1);
		new_a = k == PLUS ? part : whole;
		new_b = k == PLUS ? whole - part : part;
		return;
	}
	if (only)
		part = only;
	else if (hard == 1)
		part = easy[below(3)];
	else if (hard == 2)
		part = easy[below(5)];
	else if (hard == 3)
		part = 2 + below(9);
	else
		part = 2 + below(11);
	whole = 1 + below(only || hard == LEVELS ? 12 : 10);
	if (k == DIVIDE) {
		new_a = part * whole;
		new_b = part;
	} else if (only || roll() & 1) {
		new_a = whole;
		new_b = part;
	} else {
		new_a = part;
		new_b = whole;
	}
}

/* Of a few sums of the tables, the one that is known least. */
static void make_wanted(u8 k)
{
	static const u8 turn[4] = { 1, 0, 2, 3 };
	u16 best_a = 0, best_b = 0;
	u8  tries, best = 9, now;

	make(k);
	if (k != TIMES)
		return;
	for (tries = 0; tries < 4; tries++) {
		now = turn[table[place(new_a, new_b)]];
		if (now < best) {
			best = now;
			best_a = new_a;
			best_b = new_b;
		}
		make(k);
	}
	new_a = best_a;
	new_b = best_b;
}

static u8 is_queued(void)
{
	u8 i;

	for (i = 0; i < queued; i++)
		if (ask_kind[i] == new_kind && ask_a[i] == new_a && ask_b[i] == new_b)
			return 1;
	return 0;
}

static void queue_new(void)
{
	ask_kind[queued] = new_kind;
	ask_a[queued] = new_a;
	ask_b[queued++] = new_b;
}

static void fill_queue(void)
{
	u8 i, tries;

	queued = 0;
	for (i = 0; i < agains && queued < 3; i++) {    /* what went wrong before comes first */
		new_kind = again_kind[i];
		new_a = again_a[i];
		new_b = again_b[i];
		if (kind != MIX && new_kind != kind)
			continue;
		if (table_matters() && one_table && new_b != one_table && (kind == DIVIDE || new_a != one_table))
			continue;
		queue_new();
	}
	while (queued < ROUND) {
		tries = 0;
		do
			make_wanted(kind == MIX ? (u8)below(4) : kind);
		while (is_queued() && ++tries < 60);
		queue_new();
	}
}

/* ---- drawing ---- */
static const u8 signs[4] = { '+', '-', G_TIMES, G_DIVIDE };

static void draw_hints(void)
{
	u8 x = 2;

	clear_rows(HINT_ROW, HINT_ROW + 1);
	if (state == AT_HOME) {
		x = hint(x, say(SAY_ARROWS), say(SAY_MOVE));
		x = hint(x, "RETURN", say(SAY_CHOOSE));
	} else if (state == AT_PLAY) {
		x = hint(x, "0-9", say(SAY_NUMBERS));
		x = hint(x, "RETURN", say(SAY_READY));
	} else
		x = hint(x, "RETURN", say(SAY_NEXT));
	hint(x, "RUN STOP", say(SAY_LEAVE));
}

static void draw_bar(void)
{
	u8 x;

	title_bar(say(SAY_TITLE));
	if (state == AT_HOME || state == AT_TABLES)
		return;
	if (table_matters() && one_table) {
		ui_text(34, BAR_ROW, say(SAY_TABLE), INK(C_INK, C_WHITE));
		number((u8)(35 + text_length(say(SAY_TABLE))), BAR_ROW, one_table, INK(C_INK, C_WHITE));
	} else {
		ui_text(34, BAR_ROW, say(SAY_LEVEL), INK(C_INK, C_WHITE));
		number((u8)(35 + text_length(say(SAY_LEVEL))), BAR_ROW, level[kind], INK(C_INK, C_WHITE));
	}
	if (state == AT_END)
		return;
	ui_text(62, BAR_ROW, say(SAY_SUM), INK(C_INK, C_WHITE));
	x = number((u8)(63 + text_length(say(SAY_SUM))), BAR_ROW, (u8)(asked + 1), INK(C_INK, C_WHITE));
	plat_fill(x, BAR_ROW, '/', 1, INK(C_DIM, C_WHITE));
	number((u8)(x + 1), BAR_ROW, queued, INK(C_DIM, C_WHITE));
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_WHAT, SAY_LEVEL, SAY_TABLE, SAY_CLOCK, SAY_SOUND, SAY_TABLES, SAY_START };
	const char *value = NULL;

	switch (i) {
	case ROW_LANGUAGE:
		value = say(SAY_NAME);
		break;
	case ROW_KIND:
		value = say((u8)(SAY_PLUS + kind));
		break;
	case ROW_LEVEL:
		value = table_matters() && one_table ? "-" : digits(level[kind]);
		break;
	case ROW_TABLE:
		value = !table_matters() ? "-" : one_table ? digits(one_table) : say(SAY_ANY);
		break;
	case ROW_CLOCK:
		value = say(clock_on ? SAY_ON : SAY_OFF);
		break;
	case ROW_SOUND:
		value = say(quiet ? SAY_OFF : SAY_ON);
		break;
	}
	menu_row(i, i == row, say(label[i]), value);
}

static void draw_home_rows(void)
{
	u8 i;

	for (i = 0; i < ROWS_HOME; i++)
		if (i != row)
			draw_home_row(i);
	draw_home_row(row);                             /* last: its bar reaches over its neighbours */
}

static void draw_home(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	for (i = 0; i < 3; i++)
		plat_icon(i, ICON_STAR, (u8)(29 + i * 8), 7, ON_GROUND);
	menu_box(ROWS_HOME);
	draw_home_rows();
	draw_hints();
}

static u8 large_number(u8 x, u8 y, u16 n, u8 colour)
{
	const char *text = digits(n);

	for (; *text; x += LETTER_PITCH)
		large(x, y, (u8)*text++, colour);
	return x;
}

/* "7 + 8 = " from there on; where the answer goes. */
static u8 large_sum(u8 x, u8 y, u8 k, u16 a, u16 b)
{
	u8 colour = INK(C_INK, C_CLEAR);

	x = (u8)(large_number(x, y, a, colour) + LETTER_PITCH);
	large(x, y, signs[k], colour);
	x = (u8)(large_number((u8)(x + 2 * LETTER_PITCH), y, b, colour) + LETTER_PITCH);
	large(x, y, '=', colour);
	return (u8)(x + 2 * LETTER_PITCH);
}

static u8 digits_in(u16 n)
{
	return n > 999 ? 4 : n > 99 ? 3 : n > 9 ? 2 : 1;
}

static void draw_answer(u16 n, u8 any, u8 colour)
{
	u8 i, x = answer_x;

	for (i = 0; i < LETTER_CELLS + 1; i++)
		plat_fill(answer_x, (u8)(SUM_Y + i), ' ', (u8)(room * LETTER_PITCH - 1), INK(C_INK, C_CLEAR));
	if (any)
		x = large_number(x, SUM_Y, n, colour);
	if (state == AT_PLAY && typed_n < room)
		plat_fill(x, SUM_Y + LETTER_CELLS, G_UPPER, LETTER_CELLS, INK(C_BLUE, C_CLEAR));
}

static void draw_stars(void)
{
	u8 i;

	for (i = 0; i < ROUND && i < asked; i++)
		plat_icon(i, missed[i] ? ICON_STAR_GREY : ICON_STAR, (u8)(5 + i * 7), STARS_Y, ON_GROUND);
}

static void draw_play(void)
{
	u8 k = ask_kind[asked];
	u16 a = ask_a[asked], b = ask_b[asked];
	u8 width;

	clear_rows(3, ROWS);
	draw_bar();
	draw_stars();
	room = digits_in(answer_to(k, a, b));
	if (room < 2)
		room = 2;                               /* or it would give a little away */
	width = (u8)((digits_in(a) + digits_in(b) + 6 + room) * LETTER_PITCH - 1);
	answer_x = large_sum(centred(width), SUM_Y, k, a, b);
	draw_answer(0, 0, 0);
	draw_hints();
}

/* ---- how it goes ---- */
static u8 gap(u8 i)                             /* fives, to count by */
{
	return (u8)(i * 2 + (i >= 5) + (i >= 10));
}

static void dots(u8 rows, u8 across)            /* a table: rows of dots */
{
	u8 x0 = centred((u8)(gap((u8)(across - 1)) + 1)), i, k;

	for (i = 0; i < rows; i++)
		for (k = 0; k < across; k++)
			plat_fill((u8)(x0 + gap(k)), (u8)(HELP_Y + 4 + gap(i)), G_DOT, 1, INK(i & 1 ? C_BLUE : C_INK, C_CLEAR));
}

static void large_dots(u8 first, u8 all, u8 other, u8 colour)   /* in tens; from "first" on they are the other sort */
{
	u8 i;

	for (i = 0; i < all; i++)
		large((u8)(14 + i % 10 * LETTER_PITCH + (i % 10 >= 5 ? 3 : 0)), (u8)(HELP_Y + 6 + i / 10 * 6), i < first ? G_DOT : other,
			INK(i < first ? C_BLUE : colour, C_CLEAR));
}

static u8 step_y;

static u16 step(u8 k, u16 from, u16 by)
{
	u16 to = k == PLUS ? from + by : from - by;
	u8  width = (u8)((digits_in(from) + digits_in(by) + digits_in(to) + 6) * LETTER_PITCH - 1);

	large_number(large_sum(centred(width), step_y, k, from, by), step_y, to, INK(C_BLUE, C_CLEAR));
	step_y += 6;
	return to;
}

/* 345 + 67: the hundreds, the tens, then the ones, by way of a whole ten. */
static void steps(u8 k, u16 a, u16 b)
{
	u16 now = a;
	u8  ones = (u8)(b % 10), part;

	step_y = HELP_Y + 4;
	if (b >= 100)
		now = step(k, now, b / 100 * 100);
	if (b % 100 >= 10)
		now = step(k, now, b % 100 / 10 * 10);
	if (!ones)
		return;
	part = (u8)(now % 10);
	if (k == PLUS)
		part = part ? (u8)(10 - part) : 0;
	if (part && part < ones) {
		now = step(k, now, part);
		ones = (u8)(ones - part);
	}
	step(k, now, ones);
}

static void draw_help(void)
{
	u8 k = ask_kind[asked];
	u16 a = ask_a[asked], b = ask_b[asked];

	centre(HELP_Y, say(SAY_LOOK), INK(C_RED, C_CLEAR));
	if (k == TIMES)
		dots((u8)a, (u8)b);
	else if (k == DIVIDE)
		dots((u8)b, (u8)(a / b));
	else if (k == PLUS && a + b <= 20)
		large_dots((u8)a, (u8)(a + b), G_DOT, C_AMBER);
	else if (k == MINUS && a <= 20)
		large_dots((u8)(a - b), (u8)a, G_RING, C_SHADOW);
	else
		steps(k, a, b);
}

static u8 text_sum(u8 x, u8 y, u8 k, u16 a, u16 b)
{
	x = number(x, y, a, INK(C_INK, C_CLEAR));
	plat_fill((u8)(x + 1), y, signs[k], 1, INK(C_INK, C_CLEAR));
	x = number((u8)(x + 3), y, b, INK(C_INK, C_CLEAR));
	plat_fill((u8)(x + 1), y, '=', 1, INK(C_INK, C_CLEAR));
	return number((u8)(x + 3), y, answer_to(k, a, b), INK(C_BLUE, C_CLEAR));
}

static void draw_end(void)
{
	u8 i, right = 0, x, listed = 0;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	draw_stars();
	for (i = 0; i < ROUND; i++)
		right += !missed[i];
	x = centred((u8)(text_length(say(SAY_SCORE)) + 3));
	number((u8)(x + text_length(say(SAY_SCORE)) + 1), 17, right, INK(C_BLUE, C_CLEAR));
	ui_text(x, 17, say(SAY_SCORE), INK(C_INK, C_CLEAR));
	if (clock_on) {
		x = centred((u8)(text_length(say(SAY_TIME)) + 3));
		ui_text(x, 20, say(SAY_TIME), INK(C_INK, C_CLEAR));
		number((u8)(x + text_length(say(SAY_TIME)) + 1), 20, (used_ticks / queued + TICKS_A_SECOND / 2) / TICKS_A_SECOND, INK(C_BLUE, C_CLEAR));
	}
	if (went_up)
		ui_label(COLS / 2, 25, say(SAY_UP), C_GREEN, C_WHITE, C_CLEAR);
	else if (right == ROUND)
		large_words(24, say(SAY_RIGHT), INK(C_GREEN, C_CLEAR));
	for (i = 0; i < ROUND; i++)
		if (missed[i]) {
			if (!listed)
				centre(33, say(SAY_PRACTISE), INK(C_INK, C_CLEAR));
			text_sum((u8)(listed & 1 ? 44 : 20), (u8)(37 + (listed >> 1) * 3), ask_kind[i], ask_a[i], ask_b[i]);
			listed++;
		}
	draw_hints();
}

/* The tables, a square for each sum, in the colour of how well it is known. */
static const u8 square_paper[4] = { C_WHITE, C_AMBER, C_PALE, C_GREEN };
static const u8 square_ink[4] = { C_DIM, C_INK, C_INK, C_WHITE };

static void draw_tables(void)
{
	u8 a, b, x, y, k, how;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	for (a = 1; a <= TABLE_MAX; a++) {
		number((u8)(a * 6 + 1), 4, a, INK(C_INK, C_CLEAR));
		number(3, (u8)(a * 4 + 3), a, INK(C_INK, C_CLEAR));
		for (b = 1; b <= TABLE_MAX; b++) {
			x = (u8)(b * 6);
			y = (u8)(a * 4 + 2);
			how = table[place(a, b)];
			for (k = 0; k < 3; k++)
				plat_fill(x, (u8)(y + k), ' ', 5, INK(C_INK, square_paper[how]));
			number((u8)(x + 1), (u8)(y + 1), (u16)a * b, INK(square_ink[how], square_paper[how]));
		}
	}
	x = 6;
	for (k = 0; k < 4; k++) {
		plat_fill(x, 55, ' ', 3, INK(C_INK, square_paper[k]));
		ui_text((u8)(x + 4), 55, say((u8)(SAY_NEW + k)), INK(C_INK, C_CLEAR));
		x = (u8)(x + 7 + text_length(say((u8)(SAY_NEW + k))));
	}
	draw_hints();
}

/* ---- playing ---- */
static void ask(void)
{
	typed = typed_n = 0;
	sum_ticks = 0;
	state = AT_PLAY;
	draw_play();
}

static void start_round(void)
{
	u8 i;

	fill_queue();
	asked = went_up = 0;
	used_ticks = 0;
	for (i = 0; i < ROUND; i++)
		missed[i] = 1;
	icons_off();
	ask();
}

static void end_round(void)
{
	u8 i, right = 0;

	for (i = 0; i < ROUND; i++)
		right += !missed[i];
	if (right >= 8 && level[kind] < LEVELS && !(table_matters() && one_table)) {
		went_up = 1;
		level[kind]++;
	}
	save_progress();
	state = AT_END;
	tune(went_up ? TUNE_UP : TUNE_DONE);
	draw_end();
}

static void next_sum(void)
{
	asked++;
	if (asked == queued)
		end_round();
	else
		ask();
}

static void learned(u8 k, u16 a, u16 b, u8 well)
{
	u8 now;

	if (k != TIMES)
		return;
	now = table[place(a, b)];
	now = !well ? TO_PRACTISE : now >= NEARLY ? KNOWN : NEARLY;
	table[place(a, b)] = table[place(b, a)] = now;
}

static void check(void)
{
	u8  k = ask_kind[asked], i, before = 0, well;
	u16 a = ask_a[asked], b = ask_b[asked];

	well = typed == answer_to(k, a, b);
	for (i = 0; i < asked; i++)
		if (ask_kind[i] == k && ask_a[i] == a && ask_b[i] == b)
			before = 1;                     /* it came back: right or wrong, it stays to be practised */
	if (!before)
		learned(k, a, b, well);
	if (well && !before) {
		if (asked < ROUND)
			missed[asked] = 0;
		again_drop(again_find(k, a, b));
	} else if (!well) {
		again_add(k, a, b);
		if (!before && queued < QUEUE_MAX) {
			ask_kind[queued] = k;
			ask_a[queued] = a;
			ask_b[queued++] = b;
		}
	}
	used_ticks += sum_ticks;
	state = well ? AT_RIGHT : AT_WRONG;
	draw_answer(answer_to(k, a, b), 1, INK(C_GREEN, C_CLEAR));
	if (well) {
		wait = TICKS_A_SECOND;
		large_words(HELP_Y + 8, say(SAY_RIGHT), INK(C_GREEN, C_CLEAR));
		if (asked < ROUND)
			plat_icon(asked, missed[asked] ? ICON_STAR_GREY : ICON_STAR, (u8)(5 + asked * 7), STARS_Y, ON_GROUND);
	} else
		draw_help();
	tune(well ? TUNE_RIGHT : TUNE_WRONG);
	draw_hints();
}

static void play_key(u8 key)
{
	if (key >= '0' && key <= '9' && typed_n < room) {
		if (!typed)
			typed_n = 0;                    /* 0 in front counts for nothing */
		typed = typed * 10 + (u16)(key - '0');
		typed_n++;
	} else if (key == KEY_BACKSPACE && typed_n) {
		typed /= 10;
		typed_n--;
	} else if (key == KEY_ENTER && typed_n) {
		check();
		return;
	} else
		return;
	draw_answer(typed, typed_n, INK(C_BLUE, C_CLEAR));
}

/* ---- the first screen ---- */
static u8 around(u8 now, u8 least, u8 most, u8 up)
{
	if (up)
		return now >= most ? least : (u8)(now + 1);
	return now <= least ? most : (u8)(now - 1);
}

static void go_home(void)
{
	state = AT_HOME;
	row = ROW_START;
	draw_home();
}

static void change(u8 up)
{
	switch (row) {
	case ROW_LANGUAGE:
		language = around(language, 0, LANGUAGES - 1, up);
		draw_home();
		return;
	case ROW_KIND:
		kind = around(kind, 0, KINDS - 1, up);
		draw_home_rows();                       /* the level and the table go with it */
		return;
	case ROW_LEVEL:
		if (table_matters() && one_table)
			return;
		level[kind] = around(level[kind], 1, LEVELS, up);
		break;
	case ROW_TABLE:
		if (!table_matters())
			return;
		one_table = around(one_table, 0, TABLE_MAX, up);
		if (one_table == 1)
			one_table = up ? 2 : 0;
		draw_home_rows();
		return;
	case ROW_CLOCK:
		clock_on ^= 1;
		break;
	case ROW_SOUND:
		quiet ^= 1;
		tune(TUNE_RIGHT);
		break;
	default:
		return;
	}
	draw_home_row(row);
}

static void home_key(u8 key)
{
	u8 was = row;

	if (key == KEY_ENTER && row == ROW_START) {
		save_progress();
		start_round();
	} else if (key == KEY_ENTER && row == ROW_TABLES) {
		state = AT_TABLES;
		draw_tables();
	} else if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_ENTER)
		change(key != KEY_LEFT);
	else {
		row = menu_move(row, ROWS_HOME, key);
		if (row != was) {
			draw_home_row(was);
			draw_home_row(row);
		}
	}
}

/* ---- what the machine calls ---- */
u8 prog_key(u8 key)
{
	if (leaves(key)) {
		if (state == AT_HOME)
			return KIT_LEAVE;
		if (state != AT_TABLES && state != AT_END)
			save_progress();
		go_home();
		return KIT_STAY;
	}
	if (state == AT_HOME)
		home_key(key);
	else if (state == AT_PLAY)
		play_key(key);
	else if (key == KEY_ENTER && (state == AT_RIGHT || state == AT_WRONG))
		next_sum();
	else if (key == KEY_ENTER)
		go_home();
	return KIT_STAY;
}

void prog_tick(void)
{
	if (state == AT_RIGHT && !--wait)
		next_sum();
	if (state != AT_PLAY || sum_ticks >= 99 * TICKS_A_SECOND)
		return;                                 /* someone went for tea */
	sum_ticks++;
	if (clock_on && sum_ticks % TICKS_A_SECOND == 0)
		number(77, 5, sum_ticks / TICKS_A_SECOND, INK(C_INK, C_CLEAR));
}

void prog_start(const char *home, u16 seed)
{
	u8 i;

	(void)home;
	chance_from(seed);
	language = kind = one_table = clock_on = quiet = agains = 0;
	for (i = 0; i < KINDS; i++)
		level[i] = 1;
	for (i = 0; i < TABLE_MAX * TABLE_MAX; i++)
		table[i] = NOT_YET;
	load_progress();
	go_home();
}
