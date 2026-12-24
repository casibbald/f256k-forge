#include "turtle.h"
#include "gen_assets.h"
#include "gen_says.h"

/* ---- where things are ---- */
#define MIDDLE_X        160
#define MIDDLE_Y        110
#define TYPE_TOP        52                      /* the white rows below the page */
#define MESSAGE_Y       53
#define LINE_Y          55
#define LINE_MOST       72
#define LESSON_Y        45
#define EDIT_X          4
#define EDIT_Y          8
#define EDIT_WIDE       70
#define EDIT_LINES      21

/* ---- what is kept for each child ---- */
static u8 language, speed;                      /* 1 slow, 2 quick, 3 at once */

/* ---- the turtle ---- */
#define ONE             16384L                  /* a dot; places are kept finer than that */
#define FAR             2000
static long place_x, place_y;                   /* from the middle, up and to the right */
static int  heading;                            /* degrees: up is 0, then round to the right */
static u8   pen, pen_colour, pen_width, seen;
static int  dot_x, dot_y;                       /* where it is on the screen */
static int  line_dx, line_dy, line_sx, line_sy, line_error, line_left;  /* the line that is being drawn */

static const u16 sines[91] = {
	0, 286, 572, 857, 1143, 1428, 1713, 1997, 2280, 2563, 2845, 3126, 3406,
	3686, 3964, 4240, 4516, 4790, 5063, 5334, 5604, 5872, 6138, 6402, 6664, 6924,
	7182, 7438, 7692, 7943, 8192, 8438, 8682, 8923, 9162, 9397, 9630, 9860, 10087,
	10311, 10531, 10749, 10963, 11174, 11381, 11585, 11786, 11982, 12176, 12365, 12551, 12733,
	12911, 13085, 13255, 13421, 13583, 13741, 13894, 14044, 14189, 14330, 14466, 14598, 14726,
	14849, 14968, 15082, 15191, 15296, 15396, 15491, 15582, 15668, 15749, 15826, 15897, 15964,
	16026, 16083, 16135, 16182, 16225, 16262, 16294, 16322, 16344, 16362, 16374, 16382, 16384
};

/* ---- the screens ---- */
#define AT_HOME         0
#define AT_LINE         1               /* typing an order */
#define AT_RUN          2
#define AT_OVER         3               /* something lies over the page: any key takes it away */
#define AT_EDIT         4               /* writing a word */
#define AT_PICTURES     5

#define ROW_LANGUAGE    0
#define ROW_SPEED       1
#define ROW_SOUND       2
#define ROW_PICTURES    3
#define ROW_START       4
#define ROWS_HOME       5
#define PICTURES        10

static u8   state, row, picture, lesson, example;       /* lesson: the picture to copy + 1; example: it is on the page */
static char line[LINE_MOST + 1];
static u8   line_n, line_at;
#define BEFORE          6
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static char before[BEFORE][LINE_MOST + 1];      /* the last lines, the newest first */
static char text[WORD_TEXT + 1];                /* the word that is being written */
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u8   before_at;
static u8   text_n, text_at, warned;
static char built[200];

/* The pictures, in English; they are shown in the child's language. */
static const char *const picture_line[PICTURES] = {
	"repeat 4 [forward 70 right 90]",
	"repeat 3 [forward 80 right 120]",
	"colour red repeat 5 [forward 80 right 144]",
	"colour blue repeat 36 [forward 9 right 10]",
	"repeat 4 [forward 50 right 90] forward 50 right 30 colour red repeat 3 [forward 50 right 120]",
	"colour orange width 2 repeat 24 [forward 65 back 65 right 15]",
	"colour purple repeat 90 [forward count right 89]",
	"colour sky width 2 repeat 6 [forward 60 back 20 left 45 forward 20 back 20 right 90 forward 20 back 20 left 45 back 40 right 60]",
	"repeat 8 [colour count repeat 36 [forward 4 right 10] right 45]",
	"repeat 18 [colour count repeat 4 [forward 45 right 90] right 20]"
};

static const char *say(u8 what)
{
	return say_words[language][what];
}

/* ---- the child's files: a few numbers in /System, and the words, which are the child's own, in /Projects ---- */
static void save_settings(void)
{
	note_begin();
	note("Turtle 1\nwords ");
	note(digits(language));
	note("\nspeed ");
	note(digits(speed));
	if (quiet)
		note("\nquiet");
	note("\n");
	note_save("turtle");
}

static void load_settings(void)
{
	const char *l;

	if (!note_load("turtle"))
		return;
	for (;;) {
		l = note_line();
		if (l == NULL)
			return;
		if (same(l, "words 1"))
			language = 1;
		else if (same(l, "speed 1"))
			speed = 1;
		else if (same(l, "speed 2"))
			speed = 2;
		else if (same(l, "speed 3"))
			speed = 3;
		else if (same(l, "quiet"))
			quiet = 1;
	}
}

static char *join(char *to, const char *from)
{
	while (*from)
		*to++ = *from++;
	*to = 0;
	return to;
}

static void words_path(char *path)              /* /Projects/2-Boris-turtle.txt */
{
	path = join(path, "/Projects/");
	if (family.now == KID_NONE)
		path = join(path, "guest");
	else {
		path = join(path, digits(family.kid[family.now].number));
		path = join(path, "-");
		path = join(path, family.kid[family.now].name);
	}
	join(path, "-turtle.txt");
}

static u8 save_words(void)
{
	char path[PATH_MAX_LEN];
	u8 i, well = 1;

	words_path(path);
	plat_make_folder("/Projects");                  /* it may be there already */
	if (!plat_create(path))
		return 0;
	for (i = 0; i < WORDS && well; i++)
		if (word_text[i][0])
			well = text_write(word_text[i]) && text_write("\nend\n\n");
	plat_shut();
	return well;
}

static void load_words(void)
{
	char path[PATH_MAX_LEN], word[8];
	u8 c, from = 0, n;

	words_path(path);
	if (!text_open(path))
		return;
	text_n = 0;
	do {
		c = text_letter();
		if (c == '\r' || c == '\t')
			c = ' ';
		if (c && c != '\n') {
			if (text_n < WORD_TEXT)
				text[text_n++] = (char)c;
			continue;
		}
		text[text_n] = 0;
		n = copy_word(word, text + from, 7);
		if (n && !text[from + n] && keyword_of(word) == SAY_END) {      /* the word is whole */
			text[from ? from - 1 : 0] = 0;
			if (logo_order(text) == SAY_TO)
				word_teach(text);
			text_n = from = 0;
		} else if (text_n != from && text_n < WORD_TEXT) {
			text[text_n++] = '\n';
			from = text_n;
		}
	} while (c);
	plat_shut();
	wrong = 0;
}

/* ---- the turtle ---- */
static void put_dot(int x, int y)
{
	if (x >= 0 && x < 320 && y >= PAGE_TOP && y < PAGE_END)
		page_dot((u16)x, (u8)y, pen_colour);
}

static void draw_dot(void)
{
	u8 i, k;
	int x, y;

	if (!pen)
		return;
	if (pen_width == 1) {
		put_dot(dot_x, dot_y);
		return;
	}
	y = dot_y - (pen_width >> 1);
	for (i = 0; i < pen_width; i++) {
		x = dot_x - (pen_width >> 1);
		for (k = 0; k < pen_width; k++)
			put_dot(x++, y);
		y++;
	}
}

static void draw_turtle(void)
{
	if (seen && dot_x >= 0 && dot_x < 320 && dot_y >= PAGE_TOP && dot_y < PAGE_END)
		page_sprite(0, (u8)(ICON_TURTLE_0 + ((heading * 2 + 22) / 45 & 15)), dot_x - 12, dot_y - 12);
	else
		plat_icon_off(0);
}

static long sine(int degrees)                   /* 0 to 719 */
{
	if (degrees >= 360)
		degrees -= 360;
	if (degrees <= 90)
		return sines[degrees];
	if (degrees <= 180)
		return sines[180 - degrees];
	if (degrees <= 270)
		return -(long)sines[degrees - 180];
	return -(long)sines[360 - degrees];
}

static int whole(long n)                        /* to the nearest dot */
{
	n += ONE / 2;
	if (n >= 0)
		return (int)(n / ONE);
	return -(int)((ONE - 1 - n) / ONE);
}

u8 turtle_go(int steps)
{
	long x = place_x + sine(heading) * steps, y = place_y + sine(heading + 90) * steps;
	int  to_x, to_y;

	if (x > FAR * ONE || x < -FAR * ONE || y > FAR * ONE || y < -FAR * ONE)
		return 0;
	place_x = x;
	place_y = y;
	to_x = MIDDLE_X + whole(x);
	to_y = MIDDLE_Y - whole(y);
	line_dx = to_x - dot_x;
	line_sx = 1;
	if (line_dx < 0) {
		line_dx = -line_dx;
		line_sx = -1;
	}
	line_dy = to_y - dot_y;
	line_sy = 1;
	if (line_dy < 0) {
		line_dy = -line_dy;
		line_sy = -1;
	}
	line_left = line_dx > line_dy ? line_dx : line_dy;
	line_error = line_dx > line_dy ? line_dx / 2 : -(line_dy / 2);
	draw_dot();
	return 1;
}

static void line_some(u8 most)
{
	int was;

	for (; most && line_left; most--) {
		was = line_error;
		if (was > -line_dx) {
			line_error -= line_dy;
			dot_x += line_sx;
		}
		if (was < line_dy) {
			line_error += line_dx;
			dot_y += line_sy;
		}
		draw_dot();
		line_left--;
	}
}

void turtle_turn(int degrees)
{
	heading = (heading + degrees % 360 + 360) % 360;
}

static void draw_speed(void)
{
	plat_fill(60, 1, ' ', 19, INK(C_INK, C_WHITE));
	ui_text(60, 1, say((u8)(SAY_SPEED_1 + speed - 1)), INK(C_DIM, C_WHITE));
}

void turtle_do(u8 what, int n)
{
	switch (what) {
	case SAY_PENUP:
		pen = 0;
		break;
	case SAY_PENDOWN:
		pen = 1;
		break;
	case SAY_HIDE:
		seen = 0;
		break;
	case SAY_SHOW:
		seen = 1;
		break;
	case SAY_COLOUR:                                /* 0 is white; the others go round */
		if (n < 0)
			n = -n;
		pen_colour = (u8)(n ? (n - 1) % (PAGE_COLOURS - 2) + 2 : PAGE_WHITE);
		break;
	case SAY_WIDTH:
		pen_width = (u8)(n < 1 ? 1 : n > 9 ? 9 : n);
		break;
	case SAY_CLEAR:
		page_clear(PAGE_WHITE);
		pen = seen = pen_width = 1;
		pen_colour = 2;
		/* and home */ /* fall through */
	case SAY_HOME:
		place_x = place_y = 0;
		heading = 0;
		line_left = 0;
		dot_x = MIDDLE_X;
		dot_y = MIDDLE_Y;
		break;
	case SAY_SLOW:
	case SAY_QUICK:
	case SAY_FAST:
		speed = (u8)(what - SAY_SLOW + 1);
		draw_speed();
		break;
	}
}

/* ---- the line to type on ---- */
static void message(const char *words, u8 colour)
{
	plat_fill(0, MESSAGE_Y, ' ', COLS, INK(C_INK, C_WHITE));
	ui_text(3, MESSAGE_Y, words, INK(colour, C_WHITE));
}

static void draw_line(void)
{
	plat_fill(0, LINE_Y, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(1, LINE_Y, '>', 1, INK(C_BLUE, C_WHITE));
	ui_text(3, LINE_Y, line, INK(C_INK, C_WHITE));
	if (state == AT_LINE)
		plat_fill((u8)(3 + line_at), LINE_Y, line_at < line_n ? (u8)line[line_at] : ' ', 1, INK(C_WHITE, C_BLUE));
}

static void draw_hints(void)
{
	u8 x = 2;

	clear_rows(HINT_ROW, HINT_ROW + 1);
	switch (state) {
	case AT_HOME:
	case AT_PICTURES:
		x = hint(x, say(SAY_ARROWS), say(SAY_MOVE));
		x = hint(x, "RETURN", say(SAY_CHOOSE));
		break;
	case AT_LINE:
		x = hint(x, "RETURN", say(SAY_DO));
		x = hint(x, "TAB", say(SAY_SHOW_HELP));
		break;
	case AT_RUN:
		hint(x, "RUN STOP", say(SAY_STOP_IT));
		return;
	case AT_OVER:
		hint(x, "RETURN", say(SAY_NEXT));
		return;
	case AT_EDIT:
		x = hint(x, "RETURN", say(SAY_NEW_LINE));
		hint(x, "RUN STOP", say(SAY_READY));
		return;
	}
	hint(x, "RUN STOP", say(SAY_LEAVE));
}

/* An order in English, in the child's language; round brackets in Bulgarian, whose letters are on [ and ]. */
static void translate(const char *from)
{
	char word[NAME_LONGEST + 1];
	char *to = built;
	const char *w;
	u8 n, key;

	while (*from) {
		n = copy_word(word, from, NAME_LONGEST);
		if (!n) {
			*to++ = !language ? *from : *from == '[' ? '(' : *from == ']' ? ')' : *from;
			from++;
			continue;
		}
		from += n;
		key = keyword_of(word);
		for (w = key ? say(key) : word; *w && *w != ' '; w++)
			*to++ = *w;
	}
	*to = 0;
}

static void draw_lesson(void)                   /* what to type for the picture */
{
	u8 y, x = 3, n;
	const char *t;

	if (!lesson)
		return;
	for (y = LESSON_Y; y < TYPE_TOP; y++)
		plat_fill(0, y, ' ', COLS, INK(C_INK, C_PALE));
	ui_text(3, LESSON_Y + 1, say(SAY_COPY), INK(C_BLUE, C_PALE));
	translate(picture_line[lesson - 1]);
	y = LESSON_Y + 3;
	t = built;
	while (*t) {
		n = 0;
		while (t[n] && t[n] != ' ')
			n++;
		if (x + n > COLS - 3) {
			x = 3;
			y += 2;
		}
		plat_put(x, y, t, n, INK(C_INK, C_PALE));
		x = (u8)(x + n + 1);
		t += n;
		if (*t)
			t++;
	}
}

static void draw_page(void)                     /* the bar, the page and the line */
{
	u8 y;

	icons_off();
	title_bar(say(SAY_TITLE));
	draw_speed();
	clear_rows(3, TYPE_TOP);
	for (y = TYPE_TOP; y < HINT_ROW - 1; y++)
		plat_fill(0, y, ' ', COLS, INK(C_INK, C_WHITE));
	clear_rows(HINT_ROW - 1, HINT_ROW);
	page_show(1);
	draw_lesson();
	draw_turtle();
	draw_line();
	draw_hints();
}

static void next_line(void)                     /* ready for one */
{
	line_n = line_at = before_at = 0;
	line[0] = 0;
	state = AT_LINE;
	draw_line();
	draw_hints();
}

static void show_mistake(const char *from)      /* from: the text it is in */
{
	char word[NAME_LONGEST + 1];
	char *to = built;

	if (wrong_word != NAME_NONE) {
		to = join(to, say(SAY_IN));
		to = join(to, " ");
		to = join(to, name_of(wrong_word));
		to = join(to, ": ");
	}
	to = join(to, say(wrong));
	if (copy_word(word, from + wrong_at, NAME_LONGEST)) {
		to = join(to, ": ");
		join(to, word);
	}
	message(built, C_RED);
	tune(TUNE_WRONG);
}

static void remember_line(void)
{
	u8 i;

	if (same(line, before[0]))
		return;
	for (i = BEFORE - 1; i; i--)
		join(before[i], before[i - 1]);
	join(before[0], line);
}

/* ---- the turtle at work ---- */
static void finished(void)
{
	draw_turtle();
	next_line();
}

static void has_gone_wrong(void)                /* the line stays, to be mended */
{
	u8 slot;

	draw_turtle();
	state = AT_LINE;
	before_at = 0;
	line_n = text_length(line);
	line_at = wrong_word == NAME_NONE ? wrong_at : line_n;
	draw_line();
	draw_hints();
	if (wrong_word == NAME_NONE) {
		show_mistake(line);
		return;
	}
	for (slot = 0; slot < WORDS - 1 && word_name[slot] != wrong_word; slot++)
		;
	show_mistake(word_text[slot]);
}

/* So many dots, or turns, which take as long as so many dots. */
static void run_some(u8 dots, u8 turn)
{
	u8 orders = 40, what, n;

	while (dots) {
		if (line_left) {
			n = line_left < dots ? (u8)line_left : dots;
			line_some(n);
			dots = (u8)(dots - n);
			continue;
		}
		if (!orders--)
			break;
		what = logo_step();
		if (what == LOGO_DONE) {
			finished();
			return;
		}
		if (what == LOGO_WRONG) {
			has_gone_wrong();
			return;
		}
		if (what == LOGO_MOVED && !line_left)
			dots = dots > turn ? (u8)(dots - turn) : 0;
	}
	draw_turtle();
}

static void run(const char *order)
{
	message("", C_INK);
	line_left = 0;
	if (!logo_do(order)) {
		has_gone_wrong();
		return;
	}
	state = AT_RUN;
	draw_line();
	draw_hints();
}

/* ---- over the page: the help, and the child's words ---- */
static void over_box(const char *title)
{
	state = AT_OVER;
	plat_icon_off(0);
	ui_box(1, 4, 78, 47, C_WHITE);
	ui_text(3, 6, title, INK(C_BLUE, C_WHITE));
	draw_line();
	draw_hints();
}

static void show_help(void)
{
	char word[NAME_LONGEST + 1];
	u8 i, x = 3, y = 45, n;

	over_box(say(SAY_SHOW_HELP));
	for (i = SAY_H1; i <= SAY_H13; i++)
		ui_text(3, (u8)(9 + (i - SAY_H1) * 5 / 2), say(i), INK(C_INK, C_WHITE));
	for (i = SAY_WHITE; i <= SAY_GREY; i++) {
		n = copy_word(word, say(i), NAME_LONGEST);
		if (x + n > 76) {
			x = 3;
			y += 2;
		}
		ui_text(x, y, word, INK(C_DIM, C_WHITE));
		x = (u8)(x + n + 2);
	}
}

static void show_words(void)
{
	u8 i, n, listed = 0;

	over_box(say(SAY_MY_WORDS));
	for (i = 0; i < WORDS; i++) {
		if (!word_text[i][0])
			continue;
		for (n = 0; word_text[i][n] && word_text[i][n] != '\n' && n < 70; n++)
			;
		plat_put(3, (u8)(9 + listed * 5 / 3), word_text[i], n, INK(C_INK, C_WHITE));
		listed++;
	}
	if (!listed)
		ui_text(3, 9, say(SAY_NO_WORDS), INK(C_INK, C_WHITE));
}

/* ---- writing a word ---- */
static void draw_text(void)
{
	u8 x = EDIT_X, y = EDIT_Y, i;

	for (i = EDIT_Y; i < 50; i++)
		plat_fill(EDIT_X, i, ' ', EDIT_WIDE + 2, INK(C_INK, C_WHITE));
	for (i = 0; i <= text_n && y < 50; i++) {
		if (i == text_at)
			plat_fill(x, y, i < text_n && text[i] != '\n' ? (u8)text[i] : ' ', 1, INK(C_WHITE, C_BLUE));
		else if (i < text_n && text[i] != '\n')
			plat_fill(x, y, (u8)text[i], 1, INK(y == EDIT_Y ? C_BLUE : C_INK, C_WHITE));
		if (++x > EDIT_X + EDIT_WIDE + 1) {     /* two lines that were made one */
			x = EDIT_X;
			y++;
		}
		if (text[i] == '\n') {
			x = EDIT_X;
			y += 2;
		}
	}
}

static void start_edit(void)                    /* text and text_n are ready */
{
	state = AT_EDIT;
	warned = 0;
	text_at = text_n;
	plat_icon_off(0);
	ui_box(1, 4, 78, 47, C_WHITE);
	draw_text();
	draw_line();
	draw_hints();
	message("", C_INK);
}

static void end_edit(void)
{
	const char *name;
	u8 slot;

	while (text_n && (text[text_n - 1] == '\n' || text[text_n - 1] == ' '))
		text_n--;
	text[text_n] = 0;
	name = skip_word(text);
	if (!*name || warned) {                         /* nothing, or RUN STOP again: it is left as it was */
		draw_page();
		message("", C_INK);
		next_line();
		return;
	}
	if (!word_teach(text)) {
		text_at = wrong_at < text_n ? wrong_at : text_n;
		draw_text();
		show_mistake(text);
		warned = 1;
		return;
	}
	slot = word_find(text);
	draw_page();
	next_line();
	if (!save_words()) {
		message(say(SAY_E_CARD), C_RED);
		return;
	}
	join(join(join(built, say(SAY_LEARNED)), " "), name_of(word_name[slot]));
	message(built, C_GREEN);
	tune(TUNE_DONE);
}

static u8 column_of(u8 at)
{
	u8 n = 0;

	while (at && text[at - 1] != '\n') {
		at--;
		n++;
	}
	return n;
}

static u8 length_of_line(u8 at)
{
	while (text[at] && text[at] != '\n')
		at++;
	return column_of(at);
}

static void put_in(char c)
{
	u8 i, lines = 1;

	for (i = 0; i < text_n; i++)
		lines += text[i] == '\n';
	if (c == '\n' && lines >= EDIT_LINES)
		return;
	if (text_n == WORD_TEXT || (c != '\n' && length_of_line(text_at) >= EDIT_WIDE))
		return;
	for (i = (u8)(text_n + 1); i > text_at; i--)
		text[i] = text[i - 1];
	text[text_at++] = c;
	text_n++;
}

static void take_out(void)                      /* the letter before */
{
	u8 i;

	if (!text_at)
		return;
	text_at--;
	for (i = text_at; i < text_n; i++)
		text[i] = text[i + 1];
	text_n--;
}

/* A letter as it is typed: in Bulgarian, from the phonetic keyboard; { and } are the square brackets there. */
static u8 typed(u8 key)
{
	static const char keys[] = "abwgdevzijklmnoprstufhc`[]yx\\q";
	u8 i;

	if (key < ' ' || key > '~')
		return 0;
	if (!language)
		return key;
	if (key == '{')
		return '[';
	if (key == '}')
		return ']';
	key = small(key);
	for (i = 0; keys[i]; i++)
		if ((u8)keys[i] == key)
			return (u8)(224 + (i < 27 ? i : i == 27 ? 28 : i + 2));
	return key;
}

/* Is "end" all there is in the last line, and has it just been typed?  Then it goes.  (Step by step: oscar64 made one
 * long condition of this wrong.) */
static u8 last_is_end(void)
{
	char word[8];
	u8 from, n;

	if (text_at != text_n)
		return 0;
	from = (u8)(text_n - column_of(text_n));
	n = copy_word(word, text + from, 7);
	if (!n || text[from + n])
		return 0;
	if (keyword_of(word) != SAY_END)
		return 0;
	text_n = from;
	text[from] = 0;
	return 1;
}

static void edit_key(u8 key)
{
	u8 c, k, n;

	switch (key) {
	case KEY_LEFT:
		if (text_at)
			text_at--;
		break;
	case KEY_RIGHT:
		if (text_at < text_n)
			text_at++;
		break;
	case KEY_UP:
		k = column_of(text_at);
		if (k == text_at)
			return;
		text_at = (u8)(text_at - k - 1);        /* the end of the line before */
		n = column_of(text_at);
		if (n > k)
			text_at = (u8)(text_at - (n - k));
		break;
	case KEY_DOWN:
		k = column_of(text_at);
		n = text_at;
		while (text[n] && text[n] != '\n')
			n++;
		if (!text[n])
			return;
		text_at = (u8)(n + 1);
		while (k && text[text_at] && text[text_at] != '\n') {
			text_at++;
			k--;
		}
		break;
	case KEY_BACKSPACE:
		take_out();
		break;
	case KEY_ENTER:
		if (last_is_end()) {
			end_edit();
			return;
		}
		put_in('\n');
		break;
	default:
		c = typed(key);
		if (!c)
			return;
		put_in((char)c);
	}
	warned = 0;
	draw_text();
}

/* ---- a whole line ---- */
static void do_line(void)
{
	const char *l = line;
	u8 what, slot;

	while (*l == ' ')
		l++;
	if (!*l)
		return;
	remember_line();
	if (example) {                                  /* the picture was only to look at */
		example = 0;
		turtle_do(SAY_CLEAR, 0);
		draw_turtle();
	}
	what = logo_order(line);
	switch (what) {
	case SAY_HELP:
		next_line();
		message("", C_INK);
		show_help();
		return;
	case SAY_WORDS:
		next_line();
		message("", C_INK);
		show_words();
		return;
	case SAY_TO:
		text_n = (u8)(join(join(text, l), "\n") - text);
		next_line();
		start_edit();
		return;
	case SAY_EDIT:
	case SAY_FORGET:
		slot = word_find(l);
		if (slot == NAME_NONE) {
			wrong = *skip_word(l) ? SAY_E_WORD : SAY_E_NAME;
			wrong_word = NAME_NONE;
			wrong_at = (u8)(skip_word(l) - line);
			has_gone_wrong();
			return;
		}
		if (what == SAY_FORGET) {
			word_forget(slot);
			next_line();
			message("", C_INK);
			if (!save_words())
				message(say(SAY_E_CARD), C_RED);
			return;
		}
		text_n = (u8)(join(text, word_text[slot]) - text);
		next_line();
		start_edit();
		return;
	}
	run(line);
}

static void line_key(u8 key)
{
	u8 c, i;

	switch (key) {
	case KEY_ENTER:
		do_line();
		return;
	case KEY_TAB:
		show_help();
		return;
	case KEY_LEFT:
		if (line_at)
			line_at--;
		break;
	case KEY_RIGHT:
		if (line_at < line_n)
			line_at++;
		break;
	case KEY_UP:
	case KEY_DOWN:                                  /* the lines before */
		if (key == KEY_UP && before_at < BEFORE && before[before_at][0])
			before_at++;
		else if (key == KEY_DOWN && before_at)
			before_at--;
		else
			return;
		line[0] = 0;
		if (before_at)
			join(line, before[before_at - 1]);
		line_n = line_at = text_length(line);
		break;
	case KEY_BACKSPACE:
		if (!line_at)
			return;
		line_at--;
		for (i = line_at; i < line_n; i++)
			line[i] = line[i + 1];
		line_n--;
		break;
	default:
		c = typed(key);
		if (!c || line_n == LINE_MOST)
			return;
		for (i = (u8)(line_n + 1); i > line_at; i--)
			line[i] = line[i - 1];
		line[line_at++] = (char)c;
		line_n++;
	}
	draw_line();
}

/* ---- the first screen, and the list of pictures ---- */
static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_SPEED, SAY_SOUND, SAY_PICTURES, SAY_START };
	const char *value = NULL;

	if (i == ROW_LANGUAGE)
		value = say(SAY_NAME);
	else if (i == ROW_SPEED)
		value = say((u8)(SAY_SPEED_1 + speed - 1));
	else if (i == ROW_SOUND)
		value = say(quiet ? SAY_OFF : SAY_ON);
	menu_row(i, i == row, say(label[i]), value);
}

static void draw_home(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	page_show(0);
	title_bar(say(SAY_TITLE));
	for (i = 0; i < 3; i++)
		plat_icon(i, (u8)(ICON_TURTLE_0 + 3 + i), (u8)(29 + i * 8), 7, ON_GROUND);
	menu_box(ROWS_HOME);
	for (i = 0; i < ROWS_HOME; i++)
		if (i != row)
			draw_home_row(i);
	draw_home_row(row);                             /* last: its bar reaches over its neighbours */
	draw_hints();
}

static void go_home(void)
{
	state = AT_HOME;
	row = ROW_START;
	draw_home();
}

static void draw_picture_row(u8 i)
{
	u8 y = (u8)(13 + i * 3), k;

	if (i == picture)
		ui_bar(21, y, 38, C_BLUE, C_WHITE);
	else
		for (k = 0; k < 3; k++)
			plat_fill(21, (u8)(y + k - 1), ' ', 38, INK(C_INK, C_WHITE));
	ui_text(24, y, say((u8)(SAY_P1 + i)), i == picture ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
}

static void go_pictures(void)
{
	u8 i;

	state = AT_PICTURES;
	clear_rows(3, ROWS);
	icons_off();
	ui_text(21, 7, say(SAY_PICTURES), INK(C_INK, C_CLEAR));
	ui_box(20, 10, 40, 34, C_WHITE);
	ui_shadow(20, 10, 40, 34);
	for (i = 0; i < PICTURES; i++)
		if (i != picture)
			draw_picture_row(i);
	draw_picture_row(picture);
	draw_hints();
}

static void go_draw(void)
{
	state = AT_LINE;
	line_n = line_at = 0;
	line[0] = 0;
	draw_page();
	message(lesson ? "" : say(SAY_HELLO), C_DIM);
}

static void show_picture(void)
{
	lesson = (u8)(picture + 1);
	example = 1;
	turtle_do(SAY_CLEAR, 0);
	go_draw();
	run(picture_line[picture]);
}

static void home_key(u8 key)
{
	u8 was = row;

	if (key == KEY_ENTER && row == ROW_START) {
		save_settings();
		if (lesson) {                           /* a page of the child's own */
			lesson = example = 0;
			turtle_do(SAY_CLEAR, 0);
		}
		go_draw();
	} else if (key == KEY_ENTER && row == ROW_PICTURES) {
		save_settings();
		go_pictures();
	} else if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_ENTER) {
		if (row == ROW_LANGUAGE) {
			language = language + 1 == LANGUAGES ? 0 : (u8)(language + 1);
			draw_home();
			return;
		}
		if (row == ROW_SPEED)
			speed = key == KEY_LEFT ? (speed == 1 ? 3 : (u8)(speed - 1)) : speed == 3 ? 1 : (u8)(speed + 1);
		else if (row == ROW_SOUND) {
			quiet ^= 1;
			tune(TUNE_RIGHT);
		} else
			return;
		draw_home_row(row);
	} else {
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
	u8 was = picture;

	if (leaves(key))
		switch (state) {
		case AT_HOME:
			return KIT_LEAVE;
		case AT_RUN:
			line_left = 0;
			finished();
			message(say(SAY_STOPPED), C_DIM);
			return KIT_STAY;
		case AT_EDIT:
			end_edit();
			return KIT_STAY;
		case AT_OVER:
			break;
		default:
			go_home();
			return KIT_STAY;
		}
	switch (state) {
	case AT_HOME:
		home_key(key);
		break;
	case AT_LINE:
		line_key(key);
		break;
	case AT_OVER:
		state = AT_LINE;
		draw_page();
		break;
	case AT_EDIT:
		edit_key(key);
		break;
	case AT_PICTURES:
		if (key == KEY_ENTER)
			show_picture();
		else {
			picture = menu_move(picture, PICTURES, key);
			if (picture != was) {
				draw_picture_row(was);
				draw_picture_row(picture);
			}
		}
		break;
	}
	return KIT_STAY;
}

void prog_tick(void)
{
	if (state == AT_RUN && speed < 3 && !example)
		run_some(speed == 1 ? 3 : 14, speed == 1 ? 3 : 5);
}

u8 prog_idle(void)                              /* at once: as fast as it can; 0: nothing to do */
{
	if (state != AT_RUN || (speed < 3 && !example))
		return 0;
	run_some(120, 1);
	return 1;
}

void prog_start(const char *home, u16 seed)
{
	u8 i;

	(void)home;
	chance_from(seed);
	language = quiet = lesson = example = picture = 0;
	speed = 2;
	for (i = 0; i < BEFORE; i++)
		before[i][0] = 0;
	logo_start();
	load_settings();
	load_words();
	turtle_do(SAY_CLEAR, 0);
	go_home();
}
