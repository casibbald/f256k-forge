#include "four.h"
#include "gen_assets.h"
#include "gen_says.h"

/* ---- where things are, in characters ---- */
#define BOARD_X         4
#define BOARD_Y         13
#define HOLE            6               /* a place on the board: what an icon covers */
#define ABOVE_Y         6               /* the disc that waits */
#define PANEL_X         51
#define PANEL_WIDE      28
#define SLOT_WAITS      42              /* after those on the board */
#define SLOT_TURN       43

/* ---- what is kept for each child ---- */
static u8 language, two, level, child;          /* child: RED or YELLOW, when the K2 plays */
static u8 wins[THINK_LEVELS];
static u8 playing;                              /* there is a game to go on with */

/* ---- the game ---- */
#define AT_HOME         0
#define AT_PICK         1               /* which column */
#define AT_THINK        2
#define AT_HINT         3               /* the same, for the child */
#define AT_SHOW         4               /* the K2 holds its disc over the column */
#define AT_FALL         5
#define AT_OVER         6

#define ROW_LANGUAGE    0
#define ROW_PLAYERS     1
#define ROW_LEVEL       2
#define ROW_YOU         3
#define ROW_SOUND       4
#define ROW_GO_ON       5
#define ROW_NEW         6
#define ROWS_HOME       7

#define NONE            0xff
static u8 state, row, cursor, tip, full;        /* cursor, tip: columns; full: that is what is said */
static u8 fall_y, fall_to, fall_by, fall_at, wait, dots, winner;

static const char *say(u8 what)
{
	return say_words[language][what];
}

/* ---- the child's file ---- */
static void note_number(u8 n)
{
	note_letter(' ');
	note(digits(n));
}

static void save_game(void)
{
	u8 i;

	note_begin();
	note("Four 1\nset");
	note_number(language);
	note_number(two);
	note_number(level);
	note_number(child);
	note_number(quiet);
	note("\nwins");
	for (i = 0; i < THINK_LEVELS; i++)
		note_number(wins[i]);
	if (playing) {                                  /* the columns, 1 to 7, in order */
		note("\ngame ");
		for (i = 0; i < plays; i++)
			note_letter((char)('1' + played[i]));
	}
	note("\n");
	note_save("four");
}

static const char *read_at;

static u8 line_is(const char *line, const char *with)
{
	while (*with) {
		if (*line != *with)
			return 0;
		line++;
		with++;
	}
	read_at = line;
	return 1;
}

static u8 next_number(u8 least, u8 most)        /* what does not fit is the least */
{
	u16 n = 0;

	while (*read_at == ' ')
		read_at++;
	while (*read_at >= '0' && *read_at <= '9' && n < 1000) {
		n = n * 10 + (u16)(*read_at - '0');
		read_at++;
	}
	return n < least || n > most ? least : (u8)n;
}

static void read_game(void)
{
	u8 column;

	board_empty();
	playing = 1;
	while (*read_at >= '1' && *read_at <= '7') {
		column = (u8)(*read_at - '1');
		read_at++;
		if (height[column] == HIGH)
			break;
		drop_in(column);
		if (won_line != NO_LINE || plays == CELLS) {
			board_empty();                  /* a game that is over is no game */
			playing = 0;
			return;
		}
	}
}

static void load_game(void)
{
	const char *line;
	u8 i;

	if (!note_load("four"))
		return;
	for (;;) {
		line = note_line();
		if (line == NULL)
			break;
		if (line_is(line, "set ")) {
			language = next_number(0, LANGUAGES - 1);
			two = next_number(0, 1);
			level = next_number(1, THINK_LEVELS);
			child = next_number(RED, YELLOW);
			quiet = next_number(0, 1);
		} else if (line_is(line, "wins ")) {
			for (i = 0; i < THINK_LEVELS; i++)
				wins[i] = next_number(0, 250);
		} else if (line_is(line, "game "))
			read_game();
	}
}

/* ---- drawing ---- */
static u8 column_x(u8 c)
{
	return (u8)(BOARD_X + c * HOLE);
}

static u8 cell_y(u8 r)
{
	return (u8)(BOARD_Y + (HIGH - 1 - r) * HOLE);
}

static u8 icon_of(u8 who)
{
	return who == RED ? ICON_RED : ICON_YELLOW;
}

static void draw_discs(void)
{
	u8 c, r, at = 0;

	for (r = 0; r < HIGH; r++)
		for (c = 0; c < WIDE; c++) {
			if (cell[at] == NOBODY)
				plat_icon_off(at);
			else
				plat_icon(at, icon_of(cell[at]), column_x(c), cell_y(r), ON_GROUND);
			at++;
		}
}

static void draw_board(void)                    /* blue, with round holes: the discs are behind it */
{
	static const u8 round[3][HOLE] = {
		{ 15, 14, 12, 12, 13, 15 }, { 14, 0, 0, 0, 0, 13 }, { 10, 0, 0, 0, 0, 5 }
	};
	u8 y, x, k, r, blue = INK(C_BLUE, C_CLEAR), quarters;

	for (y = 0; y < HIGH * HOLE; y++) {
		r = y % HOLE;
		for (x = 0; x < HOLE; x++) {
			quarters = round[r < 3 ? r : 5 - r][x];
			if (r > 2)                      /* upside down */
				quarters = (u8)((quarters & 3) << 2 | quarters >> 2);
			for (k = 0; k < WIDE; k++)
				plat_fill((u8)(column_x(k) + x), (u8)(BOARD_Y + y), (u8)(G_QUARTERS + quarters), 1, blue);
		}
		plat_fill(BOARD_X - 1, (u8)(BOARD_Y + y), G_FULL, 1, blue);
		plat_fill(BOARD_X + WIDE * HOLE, (u8)(BOARD_Y + y), G_FULL, 1, blue);
	}
	plat_fill(BOARD_X - 2, BOARD_Y + HIGH * HOLE, G_FULL, WIDE * HOLE + 4, blue);
	for (k = 0; k < WIDE; k++)
		large((u8)(column_x(k) + 1), BOARD_Y + HIGH * HOLE + 2, (u8)('1' + k), INK(C_BLUE, C_CLEAR));
}

static u8 k2_plays(void)
{
	return !two && turn_of() != child;
}

static void draw_waiting(void)                  /* the disc above the board, and the hint */
{
	u8 k;

	if (state == AT_FALL || state == AT_OVER)
		plat_icon_off(SLOT_WAITS);
	else
		plat_icon(SLOT_WAITS, icon_of(turn_of()), column_x(cursor), ABOVE_Y, ON_GROUND);
	for (k = 0; k < WIDE; k++)
		plat_fill((u8)(column_x(k) + 1), BOARD_Y - 1, k == tip ? G_LOWER : ' ', HOLE - 2, INK(C_GREEN, C_CLEAR));
}

static void panel_line(u8 y, const char *text, u8 colour)
{
	plat_fill(PANEL_X, y, ' ', PANEL_WIDE, INK(C_INK, C_CLEAR));
	ui_text(PANEL_X, y, text, colour);
}

static void draw_panel(void)
{
	u8 what, who = turn_of();

	if (state == AT_OVER) {
		if (winner == NOBODY)
			what = SAY_DRAW;
		else if (two)
			what = winner == RED ? SAY_RED_WINS : SAY_YELLOW_WINS;
		else
			what = winner == child ? SAY_YOU_WIN : SAY_K2_WINS;
		who = winner;
	} else if (two)
		what = who == RED ? SAY_RED_TURN : SAY_YELLOW_TURN;
	else
		what = k2_plays() ? SAY_THINKS : SAY_YOUR_TURN;
	if (who == NOBODY)
		plat_icon_off(SLOT_TURN);
	else
		plat_icon(SLOT_TURN, icon_of(who), PANEL_X, 6, ON_GROUND);
	panel_line(14, say(what), state == AT_OVER ? INK(C_GREEN, C_CLEAR) : INK(C_INK, C_CLEAR));
	if (state == AT_HINT)
		panel_line(17, say(SAY_THINKS), INK(C_INK, C_CLEAR));
	else if (full)
		panel_line(17, say(SAY_FULL), INK(C_RED, C_CLEAR));
	else if (tip != NONE)
		panel_line(17, say(SAY_TRY), INK(C_GREEN, C_CLEAR));
	else
		panel_line(17, "", INK(C_INK, C_CLEAR));
	if (two)
		return;
	panel_line(24, say(SAY_LEVEL), INK(C_INK, C_CLEAR));
	number(PANEL_X + 10, 24, level, INK(C_BLUE, C_CLEAR));
	panel_line(26, say(SAY_WON), INK(C_INK, C_CLEAR));
	number((u8)(PANEL_X + 1 + text_length(say(SAY_WON))), 26, wins[level - 1], INK(C_BLUE, C_CLEAR));
}

static void key_line(u8 y, const char *key, u8 what)
{
	plat_fill(PANEL_X, y, G_FULL, (u8)(text_length(key) + 2), INK(C_WHITE, C_WHITE));
	ui_text(PANEL_X + 1, y, key, INK(C_INK, C_WHITE));
	ui_text(PANEL_X + 6, y, say(what), INK(C_INK, C_CLEAR));
}

static void draw_hints(void)
{
	u8 x = 2;

	clear_rows(HINT_ROW, HINT_ROW + 1);
	if (state != AT_OVER)
		x = hint(x, say(SAY_ARROWS), say(SAY_MOVE));
	x = hint(x, "RETURN", say(state == AT_HOME ? SAY_CHOOSE : state == AT_OVER ? SAY_NEXT : SAY_DROP));
	hint(x, "RUN STOP", say(SAY_LEAVE));
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAYERS, SAY_LEVEL, SAY_YOU, SAY_SOUND, SAY_GO_ON, SAY_NEW };
	const char *text = NULL;

	switch (i) {
	case ROW_LANGUAGE:
		text = say(SAY_NAME);
		break;
	case ROW_PLAYERS:
		text = say(two ? SAY_TWO : SAY_ONE);
		break;
	case ROW_LEVEL:
		text = two ? "-" : digits(level);
		break;
	case ROW_YOU:
		text = two ? "-" : say(child == RED ? SAY_YOU_RED : SAY_YOU_YELLOW);
		break;
	case ROW_SOUND:
		text = say(quiet ? SAY_OFF : SAY_ON);
		break;
	case ROW_GO_ON:
		text = playing ? say(SAY_NEXT) : "-";
		break;
	}
	menu_row(i, i == row, say(label[i]), text);
}

static void draw_home_rows(void)
{
	u8 i;

	for (i = 0; i < ROWS_HOME; i++)
		if (i != row)
			draw_home_row(i);
	draw_home_row(row);                             /* last: its bar reaches over its neighbours */
}

static void go_home(void)
{
	u8 i;

	state = AT_HOME;
	row = playing ? ROW_GO_ON : ROW_NEW;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	for (i = 0; i < 4; i++)
		plat_icon(i, icon_of(i & 1), (u8)(25 + i * 8), 7, ON_GROUND);
	menu_box(ROWS_HOME);
	draw_home_rows();
	draw_hints();
}

/* ---- the turns ---- */
static void next_turn(void)
{
	tip = NONE;
	full = 0;
	if (k2_plays()) {
		state = AT_THINK;
		dots = 0;
		cursor = 3;
		think_start(level);
	} else
		state = AT_PICK;
	draw_waiting();
	draw_panel();
}

static void game_over(u8 who)
{
	winner = who;
	state = AT_OVER;
	playing = 0;
	dots = 0;
	if (!two && who == child && wins[level - 1] < 250)
		wins[level - 1]++;
	save_game();
	tune(who == NOBODY ? TUNE_DONE : two || who == child ? TUNE_UP : TUNE_LOST);
	draw_waiting();
	draw_panel();
	draw_hints();
}

static void let_fall(void)
{
	tip = NONE;
	full = 0;
	fall_at = (u8)(height[cursor] * WIDE + cursor);
	fall_to = cell_y(height[cursor]);
	fall_y = ABOVE_Y;
	fall_by = 2;
	plat_icon(fall_at, icon_of(turn_of()), column_x(cursor), fall_y, ON_GROUND);
	state = AT_FALL;
	draw_waiting();
}

static void fallen(void)
{
	u8 who = turn_of();

	drop_in(cursor);
	tune(TUNE_RIGHT);
	if (won_line != NO_LINE)
		game_over(who);
	else if (plays == CELLS)
		game_over(NOBODY);
	else
		next_turn();
}

static void take_back(void)
{
	if (!plays)
		return;
	do
		lift_out();
	while (plays && k2_plays());
	playing = 1;
	draw_discs();
	next_turn();
	draw_hints();
}

static void start_game(u8 fresh)
{
	if (fresh) {
		board_empty();
		playing = 1;
	}
	save_game();
	cursor = 3;
	tip = NONE;
	state = AT_PICK;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	draw_board();
	draw_discs();
	key_line(40, "1-7", SAY_OR);
	key_line(43, "T", SAY_BACK);
	key_line(46, "H", SAY_HINT);
	next_turn();
	draw_hints();
}

/* ---- the first screen ---- */
static void change(u8 up)
{
	switch (row) {
	case ROW_LANGUAGE:
		language = language + 1 == LANGUAGES ? 0 : (u8)(language + 1);
		title_bar(say(SAY_TITLE));
		draw_home_rows();
		draw_hints();
		return;
	case ROW_PLAYERS:
		two ^= 1;
		draw_home_rows();
		return;
	case ROW_LEVEL:
		if (two)
			return;
		if (up)
			level = level == THINK_LEVELS ? 1 : (u8)(level + 1);
		else
			level = level == 1 ? THINK_LEVELS : (u8)(level - 1);
		break;
	case ROW_YOU:
		if (two)
			return;
		child ^= 1;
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

	if (key == KEY_ENTER && row == ROW_NEW)
		start_game(1);
	else if (key == KEY_ENTER && row == ROW_GO_ON) {
		if (playing)
			start_game(0);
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
static void go_over(u8 column)
{
	cursor = column;
	draw_waiting();
	if (full) {
		full = 0;
		draw_panel();
	}
}

u8 prog_key(u8 key)
{
	key = small_letter(key);
	if (key == ' ')
		key = KEY_ENTER;
	if (leaves(key)) {
		if (state == AT_HOME)
			return KIT_LEAVE;
		if (state == AT_THINK || state == AT_HINT)
			think_stop();
		if (state == AT_FALL)                   /* it has been played */
			fallen();
		if (state == AT_THINK)
			think_stop();
		if (state != AT_OVER)
			save_game();
		go_home();
		return KIT_STAY;
	}
	if (state == AT_HOME) {
		home_key(key);
		return KIT_STAY;
	}
	if (key == 't' && (state == AT_PICK || state == AT_OVER)) {
		take_back();
		return KIT_STAY;
	}
	if (state == AT_OVER && key == KEY_ENTER)
		go_home();
	if (state != AT_PICK)
		return KIT_STAY;
	if (key == KEY_LEFT)
		go_over(cursor ? (u8)(cursor - 1) : WIDE - 1);
	else if (key == KEY_RIGHT)
		go_over(cursor + 1 == WIDE ? 0 : (u8)(cursor + 1));
	else if (key >= '1' && key <= '7')
		go_over((u8)(key - '1'));
	else if (key == 'h') {
		state = AT_HINT;
		full = 0;
		tip = NONE;
		think_start(3);
		draw_panel();
	} else if (key == KEY_ENTER || key == KEY_DOWN) {
		if (height[cursor] < HIGH) {
			let_fall();
			return KIT_STAY;
		}
		full = 1;
		tune(TUNE_WRONG);
		draw_panel();
	}
	return KIT_STAY;
}

static void blink(void)                         /* the four that won */
{
	u8 i, at, icon = icon_of(winner);

	if (dots & 8)
		icon++;                                 /* with a star: the next icon */
	at = line_from[won_line];
	for (i = 0; i < 4; i++) {
		plat_icon(at, icon, column_x(at % WIDE), cell_y(at / WIDE), ON_GROUND);
		at += line_step[won_line];
	}
}

void prog_tick(void)
{
	switch (state) {
	case AT_THINK:                                  /* a sign that it does */
		dots++;
		if (!(dots & 7))
			plat_fill((u8)(PANEL_X + text_length(say(SAY_THINKS)) + (dots >> 3 & 3)), 14, dots & 32 ? ' ' : '.', 1, INK(C_INK, C_CLEAR));
		break;
	case AT_SHOW:
		if (--wait == 0)
			let_fall();
		break;
	case AT_FALL:
		fall_y += fall_by;
		fall_by++;
		if (fall_y >= fall_to)
			fall_y = fall_to;
		plat_icon(fall_at, icon_of(turn_of()), column_x(cursor), fall_y, ON_GROUND);
		if (fall_y == fall_to)
			fallen();
		break;
	case AT_OVER:
		dots++;
		if (winner != NOBODY && !(dots & 7))
			blink();
		break;
	}
}

u8 prog_idle(void)                              /* thinks a little; 0: there is nothing to think about */
{
	u8 i;

	if (state != AT_THINK && state != AT_HINT)
		return 0;
	for (i = 0; i < 8; i++)
		if (!think_some())
			break;
	if (i == 8)
		return 1;
	cursor = think_best;
	if (state == AT_THINK) {
		state = AT_SHOW;
		wait = TICKS_A_SECOND / 2;
	} else {
		state = AT_PICK;
		tip = think_best;
		draw_panel();
	}
	draw_waiting();
	return 1;
}

void prog_start(const char *home, u16 seed)
{
	u8 i;

	(void)home;
	chance_from(seed);
	rules_start();
	language = two = quiet = playing = child = full = 0;
	level = 1;
	for (i = 0; i < THINK_LEVELS; i++)
		wins[i] = 0;
	cursor = 3;
	tip = NONE;
	board_empty();
	load_game();
	go_home();
}
