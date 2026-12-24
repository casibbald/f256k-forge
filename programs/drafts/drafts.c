#include "drafts.h"
#include "gen_assets.h"
#include "gen_says.h"

/* ---- where things are ---- */
#define BOARD_X         3
#define BOARD_Y         6
#define CELL            6               /* a square of the board, in characters: what an icon covers */
#define PANEL_X         54
#define PANEL_WIDE      25
#define SLOT_TURN       31              /* the piece in the panel */

/* ---- what is kept for each child ---- */
static u8 language, two, level, child;          /* child: RED or WHITE, when the K2 plays */
static u8 wins[THINK_LEVELS];
static u8 playing;                              /* there is a game to go on with */
static u8 still;                                /* moves of kings without taking anything: too many is a draw */
#define STILL_MOST      80

/* ---- the game ---- */
#define AT_HOME         0
#define AT_PICK         1               /* which piece */
#define AT_GO           2               /* where to */
#define AT_THINK        3
#define AT_HINT         4               /* the same, for the child */
#define AT_HOP          5               /* a move is being shown */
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
static u8  state, row, turned;                  /* turned: white is at the bottom */
static u8  shown[BOARD];                        /* the board as it is on the screen */
static u8  marks[SQUARES], choices[SQUARES];    /* the frames that are on the screen; where the frame can go */
static u8  cursor, picked, hops;                /* squares; how much of the move has been made */
static u8  hop_taken[TAKES_MAX];                /* what it has taken so far */
static u16 hop_move;                            /* the move that is shown */
static u8  hop_wait, last_from, last_to, tip_from, tip_to, winner, dots;

#define BACK_MOST       50
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static u8  back[BACK_MOST][SQUARES + 2];        /* positions to go back to: the board, the side, "still" */
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u8  backs;

static const char *say(u8 what)
{
	return say_words[language][what];
}

/* ---- the child's file ---- */
static const char piece_letter[] = ".rw..RW";

static void note_number(u16 n)
{
	note_letter(' ');
	note(digits(n));
}

static void save_game(void)
{
	u8 i;

	note_begin();
	note("Drafts 1\nwords");
	note_number(language);
	note("\nplayers");
	note_number((u8)(two + 1));
	note("\nlevel");
	note_number(level);
	note("\nchild");
	note_number(child);
	if (quiet)
		note("\nquiet");
	note("\nwins");
	for (i = 0; i < THINK_LEVELS; i++)
		note_number(wins[i]);
	if (playing) {
		note("\nboard ");
		for (i = 0; i < SQUARES; i++)
			note_letter(piece_letter[board[SQUARE(i)]]);
		note_number(side);
		note_number(still);
	}
	note("\n");
	note_save("drafts");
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

static u8 next_number(u8 least, u8 most, u8 otherwise)
{
	u16 n = 0;
	u8  any = 0;

	while (*read_at == ' ')
		read_at++;
	while (*read_at >= '0' && *read_at <= '9' && n < 1000) {
		n = n * 10 + (u16)(*read_at++ - '0');
		any = 1;
	}
	return any && n >= least && n <= most ? (u8)n : otherwise;
}

static void read_board(void)
{
	u8 i, k, piece, at;

	for (i = 0; i < SQUARES; i++) {
		piece = NONE;
		for (k = 0; k < 7; k++)
			if (*read_at == piece_letter[k] && (k < 3 || k > 4))
				piece = k;
		at = SQUARE(i);
		if (piece == NONE || (piece == RED && king_row(at, RED)) || (piece == WHITE && king_row(at, WHITE)))
			return;
		board[at] = piece;
		read_at++;
	}
	side = next_number(RED, WHITE, 0);
	still = next_number(0, STILL_MOST, 0);
	playing = side && moves_make(0);                /* a game that is over is no game */
}

static void load_game(void)
{
	const char *line;
	u8 i;

	if (!note_load("drafts"))
		return;
	for (;;) {
		line = note_line();
		if (line == NULL)
			break;
		if (line_is(line, "words "))
			language = next_number(0, LANGUAGES - 1, 0);
		else if (line_is(line, "players "))
			two = (u8)(next_number(1, 2, 1) - 1);
		else if (line_is(line, "level "))
			level = next_number(1, THINK_LEVELS, 1);
		else if (line_is(line, "child "))
			child = next_number(RED, WHITE, RED);
		else if (same(line, "quiet"))
			quiet = 1;
		else if (line_is(line, "wins ")) {
			for (i = 0; i < THINK_LEVELS; i++)
				wins[i] = next_number(0, 250, 0);
		} else if (line_is(line, "board "))
			read_board();
	}
	if (!playing)
		board_new();
}

/* ---- drawing ---- */
static u8 column(u8 n)                          /* of square n, as it is on the screen */
{
	u8 c = (u8)((n & 3) * 2 + (n >> 2 & 1));

	return turned ? (u8)(7 - c) : c;
}

static u8 line_of(u8 n)
{
	u8 r = n >> 2;

	return turned ? r : (u8)(7 - r);
}

static u8 square_x(u8 n)
{
	return (u8)(BOARD_X + column(n) * CELL);
}

static u8 square_y(u8 n)
{
	return (u8)(BOARD_Y + line_of(n) * CELL);
}

static u8 icon_of(u8 piece)
{
	if (piece & KING)
		return piece & RED ? ICON_RED_KING : ICON_WHITE_KING;
	return piece & RED ? ICON_RED_MAN : ICON_WHITE_MAN;
}

static void draw_pieces(void)
{
	u8 n, slot = 0, piece;

	for (n = 0; n < SQUARES; n++) {
		piece = shown[SQUARE(n)];
		if (piece)
			plat_icon(slot++, icon_of(piece), square_x(n), square_y(n), ON_GROUND);
	}
	for (; slot < 24; slot++)
		plat_icon_off(slot);
}

static void show_board(void)                    /* as it is */
{
	u8 i;

	for (i = 0; i < BOARD; i++)
		shown[i] = board[i];
	draw_pieces();
}

/* A frame round a square, half a character thick; its corners are quarters. */
static void draw_frame(u8 n, u8 colour)
{
	u8 x = square_x(n), y = square_y(n), k, ink = INK(colour, C_CLEAR);

	if (colour == C_CLEAR) {
		for (k = 0; k < CELL; k++)
			plat_fill(x, (u8)(y + k), ' ', CELL, INK(C_INK, C_CLEAR));
		return;
	}
	plat_fill(x, y, G_QUARTERS + 14, 1, ink);
	plat_fill((u8)(x + 1), y, G_QUARTERS + 12, CELL - 2, ink);
	plat_fill((u8)(x + CELL - 1), y, G_QUARTERS + 13, 1, ink);
	for (k = 1; k < CELL - 1; k++) {
		plat_fill(x, (u8)(y + k), G_QUARTERS + 10, 1, ink);
		plat_fill((u8)(x + CELL - 1), (u8)(y + k), G_QUARTERS + 5, 1, ink);
	}
	plat_fill(x, (u8)(y + CELL - 1), G_QUARTERS + 11, 1, ink);
	plat_fill((u8)(x + 1), (u8)(y + CELL - 1), G_QUARTERS + 3, CELL - 2, ink);
	plat_fill((u8)(x + CELL - 1), (u8)(y + CELL - 1), G_QUARTERS + 7, 1, ink);
}

static void draw_marks(void)
{
	u8 n, at, want;

	for (n = 0; n < SQUARES; n++) {
		at = SQUARE(n);
		want = C_CLEAR;
		if (at == last_from || at == last_to)
			want = C_PALE;
		if (at == picked)
			want = C_INK;
		if ((state == AT_PICK || state == AT_GO) && choices[n])
			want = C_AMBER;
		if (at == tip_from || at == tip_to)
			want = C_GREEN;
		if ((state == AT_PICK || state == AT_GO) && at == cursor)
			want = C_BLUE;
		if (marks[n] != want) {
			marks[n] = want;
			draw_frame(n, want);
		}
	}
}

static void draw_squares(void)                  /* the light ones; the others are the ground */
{
	u8 r, c, k;

	for (r = 0; r < 8; r++)
		for (k = 0; k < CELL; k++)
			for (c = 0; c < 8; c++)
				plat_fill((u8)(BOARD_X + c * CELL), (u8)(BOARD_Y + r * CELL + k), ' ', CELL, INK(C_INK, (r + c) & 1 ? C_CLEAR : C_WHITE));
	for (k = 0; k < CELL * 8; k++) {
		plat_fill(BOARD_X - 1, (u8)(BOARD_Y + k), G_QUARTERS + 5, 1, INK(C_INK, C_CLEAR));
		plat_fill(BOARD_X + CELL * 8, (u8)(BOARD_Y + k), G_QUARTERS + 10, 1, INK(C_INK, C_CLEAR));
	}
	plat_fill(BOARD_X, BOARD_Y - 1, G_QUARTERS + 3, CELL * 8, INK(C_INK, C_CLEAR));
	plat_fill(BOARD_X, BOARD_Y + CELL * 8, G_QUARTERS + 12, CELL * 8, INK(C_INK, C_CLEAR));
	for (k = 0; k < SQUARES; k++)
		marks[k] = C_CLEAR;
}

static void panel_line(u8 y, const char *text, u8 colour)
{
	plat_fill(PANEL_X, y, ' ', PANEL_WIDE, INK(C_INK, C_CLEAR));
	ui_text(PANEL_X, y, text, colour);
}

static u8 pieces_of(u8 who)
{
	u8 i, n = 0;

	for (i = 5; i < 41; i++)
		if (shown[i] & who && shown[i] != EDGE)
			n++;
	return n;
}

static u8 k2_plays(void)                        /* is it the K2's turn? */
{
	return !two && side != child;
}

static void draw_panel(void)
{
	u8 what, i, x;

	if (state == AT_OVER) {
		if (!winner)
			what = SAY_DRAW;
		else if (two)
			what = winner == RED ? SAY_RED_WINS : SAY_WHITE_WINS;
		else
			what = winner == child ? SAY_YOU_WIN : SAY_K2_WINS;
	} else if (two)
		what = side == RED ? SAY_RED_TURN : SAY_WHITE_TURN;
	else if (state == AT_THINK)
		what = SAY_THINKS;
	else
		what = k2_plays() ? SAY_K2_PLAYS : SAY_YOUR_TURN;
	i = state == AT_OVER && winner ? winner : side;
	plat_icon(SLOT_TURN, icon_of(i), PANEL_X, 6, ON_GROUND);
	panel_line(14, say(what), state == AT_OVER ? INK(C_GREEN, C_CLEAR) : INK(C_INK, C_CLEAR));
	if (state == AT_HINT)
		panel_line(17, say(SAY_THINKS), INK(C_INK, C_CLEAR));
	else if (tip_from != NONE)
		panel_line(17, say(SAY_TRY), INK(C_GREEN, C_CLEAR));
	else if (state == AT_GO)
		panel_line(17, say(SAY_WHERE), INK(C_BLUE, C_CLEAR));
	else if (state == AT_PICK && must_take)
		panel_line(17, say(SAY_MUST), INK(C_RED, C_CLEAR));
	else
		panel_line(17, "", INK(C_INK, C_CLEAR));
	for (i = RED; i <= WHITE; i++) {
		x = i == RED ? 22 : 24;
		panel_line(x, say(i == RED ? SAY_RED : SAY_WHITE), INK(C_INK, C_CLEAR));
		number(PANEL_X + 10, x, pieces_of(i), INK(C_BLUE, C_CLEAR));
	}
	panel_line(27, "", INK(C_INK, C_CLEAR));
	panel_line(29, "", INK(C_INK, C_CLEAR));
	if (!two) {
		panel_line(27, say(SAY_LEVEL), INK(C_INK, C_CLEAR));
		number(PANEL_X + 10, 27, level, INK(C_BLUE, C_CLEAR));
		panel_line(29, say(SAY_WON), INK(C_INK, C_CLEAR));
		number((u8)(PANEL_X + 1 + text_length(say(SAY_WON))), 29, wins[level - 1], INK(C_BLUE, C_CLEAR));
	}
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
	x = hint(x, "RETURN", say(state == AT_OVER ? SAY_NEXT : SAY_CHOOSE));
	hint(x, "RUN STOP", say(SAY_LEAVE));
}

static void draw_game(void)
{
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	draw_squares();
	draw_pieces();
	draw_marks();
	draw_panel();
	key_line(40, "TAB", SAY_OTHER);
	key_line(43, "BS", SAY_DOWN);
	key_line(46, "T", SAY_BACK);
	key_line(49, "H", SAY_HINT);
	key_line(52, "B", SAY_TURN);
	draw_hints();
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAYERS, SAY_LEVEL, SAY_YOU, SAY_SOUND, SAY_GO_ON, SAY_NEW };
	const char *value = NULL;

	switch (i) {
	case ROW_LANGUAGE:
		value = say(SAY_NAME);
		break;
	case ROW_PLAYERS:
		value = say(two ? SAY_TWO : SAY_ONE);
		break;
	case ROW_LEVEL:
		value = two ? "-" : digits(level);
		break;
	case ROW_YOU:
		value = two ? "-" : say(child == RED ? SAY_YOU_RED : SAY_YOU_WHITE);
		break;
	case ROW_SOUND:
		value = say(quiet ? SAY_OFF : SAY_ON);
		break;
	case ROW_GO_ON:
		value = playing ? say(SAY_NEXT) : "-";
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

static void go_home(void)
{
	state = AT_HOME;
	row = playing ? ROW_GO_ON : ROW_NEW;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	plat_icon(0, ICON_RED_MAN, 25, 7, ON_GROUND);
	plat_icon(1, ICON_WHITE_KING, 33, 7, ON_GROUND);
	plat_icon(2, ICON_RED_KING, 41, 7, ON_GROUND);
	plat_icon(3, ICON_WHITE_MAN, 49, 7, ON_GROUND);
	menu_box(ROWS_HOME);
	draw_home_rows();
	draw_hints();
}

/* ---- choosing: the frame goes only where it may ---- */
static u8 fits(u16 at)                          /* can this move still be the one that is being made? */
{
	u8 i;

	if (moves[at + M_FROM] != picked)
		return 0;
	for (i = 0; i < hops; i++)
		if (moves[at + M_TAKEN + 2 * (u16)i] != hop_taken[i])
			return 0;
	return 1;
}

/* Where a move is after so many hops. */
static u8 place_after(u16 at, u8 n)
{
	u8 now = moves[at + M_FROM], i;

	if (!moves[at + M_TAKES])
		return n ? moves[at + M_TO] : now;
	for (i = 0; i < n; i++)
		now = (u8)(moves[at + M_TAKEN + 2 * (u16)i] * 2 - now);
	return now;
}

static u8 number_of(u8 at)                      /* the other way round than SQUARE() */
{
	return (u8)(at - 5 - at / 9);
}

static u8 find_choices(void)                    /* the first one, or NONE */
{
	u16 at;
	u8  i, first = NONE;

	for (i = 0; i < SQUARES; i++)
		choices[i] = 0;
	for (at = 0; at < moves_end; at = move_next(at)) {
		if (state == AT_PICK)
			i = moves[at + M_FROM];
		else if (fits(at))
			i = place_after(at, (u8)(hops + 1));
		else
			continue;
		choices[number_of(i)] = 1;
		if (first == NONE)
			first = i;
	}
	return first;
}

static void next_choice(void)
{
	u8 n = number_of(cursor);

	do
		n = (u8)((n + 1) & (SQUARES - 1));
	while (!choices[n]);
	cursor = SQUARE(n);
	draw_marks();
}

static void move_cursor(u8 key)                 /* to the nearest choice on that side */
{
	u8 here = number_of(cursor), n, best = NONE, best_far = 255, along, across, x, y, hx = column(here), hy = line_of(here);

	for (n = 0; n < SQUARES; n++) {
		if (!choices[n] || n == here)
			continue;
		x = column(n);
		y = line_of(n);
		if (key == KEY_LEFT) {
			if (x >= hx)
				continue;
			along = (u8)(hx - x);
		} else if (key == KEY_RIGHT) {
			if (x <= hx)
				continue;
			along = (u8)(x - hx);
		} else if (key == KEY_UP) {
			if (y >= hy)
				continue;
			along = (u8)(hy - y);
		} else {
			if (y <= hy)
				continue;
			along = (u8)(y - hy);
		}
		if (key == KEY_LEFT || key == KEY_RIGHT)
			across = y > hy ? (u8)(y - hy) : (u8)(hy - y);
		else
			across = x > hx ? (u8)(x - hx) : (u8)(hx - x);
		across = (u8)(along + 2 * across);
		if (across < best_far) {
			best_far = across;
			best = n;
		}
	}
	if (best == NONE)
		return;
	cursor = SQUARE(best);
	draw_marks();
}

/* ---- the turns ---- */
static void remember(void)
{
	u8 i, k;

	if (backs == BACK_MOST) {                       /* the oldest is forgotten */
		for (i = 1; i < BACK_MOST; i++)
			for (k = 0; k < SQUARES + 2; k++)
				back[i - 1][k] = back[i][k];
		backs--;
	}
	for (k = 0; k < SQUARES; k++)
		back[backs][k] = board[SQUARE(k)];
	back[backs][SQUARES] = side;
	back[backs][SQUARES + 1] = still;
	backs++;
}

static void game_over(u8 who)
{
	winner = who;
	state = AT_OVER;
	playing = 0;
	if (!two && who == child && wins[level - 1] < 250)
		wins[level - 1]++;
	save_game();
	tune(who && (two || who == child) ? TUNE_UP : who ? TUNE_LOST : TUNE_DONE);
	draw_marks();
	draw_panel();
	draw_hints();
}

static void no_marks(void)
{
	picked = tip_from = tip_to = NONE;
	hops = 0;
}

static void next_turn(void)
{
	no_marks();
	if (!moves_make(0)) {
		game_over(OTHER(side));
		return;
	}
	if (still >= STILL_MOST) {
		game_over(0);
		return;
	}
	if (k2_plays()) {
		state = AT_THINK;
		dots = 0;
		think_start(level);
	} else {
		state = AT_PICK;
		cursor = find_choices();
	}
	draw_marks();
	draw_panel();
}

static void show_hop(u16 at)                    /* the next one, on the screen */
{
	u8 from = place_after(at, hops), to = place_after(at, (u8)(hops + 1));

	shown[to] = shown[from];
	shown[from] = EMPTY;
	if (moves[at + M_TAKES]) {
		hop_taken[hops] = moves[at + M_TAKEN + 2 * (u16)hops];
		shown[hop_taken[hops]] = EMPTY;
	}
	hops++;
	draw_pieces();
	tune(moves[at + M_TAKES] ? TUNE_DONE : TUNE_RIGHT);
}

static void move_made(u16 at)
{
	last_from = moves[at + M_FROM];
	last_to = moves[at + M_TO];
	still = moves[at + M_TAKES] || !(moves[at + M_PIECE] & KING) ? 0 : (u8)(still + 1);
	remember();
	move_do(at);
	show_board();
	next_turn();
}

static void start_hops(u16 at)                  /* the K2's move, a hop at a time */
{
	hop_move = at;
	hops = 0;
	hop_wait = TICKS_A_SECOND / 2;
	state = AT_HOP;
	picked = moves[at + M_FROM];
	draw_marks();
	draw_panel();
}

static void go_there(void)                      /* the child has chosen where to */
{
	u16 at;

	for (at = 0; at < moves_end; at = move_next(at))
		if (fits(at) && place_after(at, (u8)(hops + 1)) == cursor)
			break;
	if (at >= moves_end)
		return;
	tip_from = tip_to = NONE;
	show_hop(at);
	if (hops >= moves[at + M_TAKES]) {
		move_made(at);
		return;
	}
	cursor = find_choices();                        /* it goes on taking */
	draw_marks();
	draw_panel();
}

static void put_down(void)
{
	if (hops)                                       /* what has been taken is taken: "T" goes back */
		return;
	cursor = picked;
	picked = NONE;
	state = AT_PICK;
	find_choices();
	draw_marks();
	draw_panel();
}

static void take_back(void)
{
	u8 k;

	if (hops) {                                     /* only the beginning of this one */
		show_board();
		next_turn();
		return;
	}
	if (!backs)
		return;
	do {
		backs--;
		for (k = 0; k < SQUARES; k++)
			board[SQUARE(k)] = back[backs][k];
		side = back[backs][SQUARES];
		still = back[backs][SQUARES + 1];
	} while (backs && k2_plays());
	last_from = last_to = NONE;
	playing = 1;
	show_board();
	next_turn();
	draw_hints();
}

static void start_game(u8 fresh)
{
	if (fresh) {
		board_new();
		still = 0;
		playing = 1;
	}
	save_game();
	backs = 0;
	last_from = last_to = NONE;
	turned = !two && child == WHITE;
	no_marks();
	show_board();
	state = AT_PICK;
	draw_game();
	next_turn();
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
		child = OTHER(child);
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
static void stop_thinking(void)
{
	if (state == AT_THINK || state == AT_HINT)
		think_stop();
}

u8 prog_key(u8 key)
{
	if (leaves(key)) {
		if (state == AT_HOME)
			return KIT_LEAVE;
		stop_thinking();
		if (state != AT_OVER)
			save_game();
		go_home();
		return KIT_STAY;
	}
	if (state == AT_HOME) {
		home_key(key);
		return KIT_STAY;
	}
	if (key == 'b' || key == 'B') {
		turned ^= 1;
		draw_squares();
		draw_pieces();
		draw_marks();
		return KIT_STAY;
	}
	if ((key == 't' || key == 'T') && (state == AT_PICK || state == AT_GO || state == AT_OVER)) {
		take_back();
		return KIT_STAY;
	}
	if (state == AT_OVER) {
		if (key == KEY_ENTER)
			go_home();
		return KIT_STAY;
	}
	if (state != AT_PICK && state != AT_GO)
		return KIT_STAY;
	if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN)
		move_cursor(key);
	else if (key == KEY_TAB)
		next_choice();
	else if (key == KEY_BACKSPACE && state == AT_GO)
		put_down();
	else if ((key == 'h' || key == 'H') && !hops) {
		if (state == AT_GO)
			put_down();
		state = AT_HINT;
		think_start(3);
		draw_marks();
		draw_panel();
	} else if (key == KEY_ENTER && state == AT_PICK) {
		picked = cursor;
		hops = 0;
		state = AT_GO;
		cursor = find_choices();
		draw_marks();
		draw_panel();
	} else if (key == KEY_ENTER)
		go_there();
	return KIT_STAY;
}

void prog_tick(void)
{
	if (state == AT_THINK) {                        /* a sign that it does */
		dots++;
		if (!(dots & 7))
			plat_fill((u8)(PANEL_X + text_length(say(SAY_THINKS)) + (dots >> 3 & 3)), 14, dots & 32 ? ' ' : '.', 1, INK(C_INK, C_CLEAR));
	}
	if (state != AT_HOP || --hop_wait)
		return;
	if (hops && hops >= moves[hop_move + M_TAKES]) {
		move_made(hop_move);
		return;
	}
	hop_wait = TICKS_A_SECOND / 2;
	show_hop(hop_move);
}

u8 prog_idle(void)                              /* thinks a little; 0: there is nothing to think about */
{
	if (state != AT_THINK && state != AT_HINT)
		return 0;
	if (think_some())
		return 1;
	if (state == AT_THINK) {
		start_hops(think_best);
		return 1;
	}
	moves_make(0);                                  /* the thinking has used the room after the list */
	state = AT_PICK;                                /* a hint: the frame goes there too */
	tip_from = cursor = moves[think_best + M_FROM];
	tip_to = moves[think_best + M_TO];
	draw_marks();
	draw_panel();
	return 1;
}

void prog_start(const char *home, u16 seed)
{
	u8 i;

	(void)home;
	chance_from(seed);
	language = two = quiet = playing = still = turned = backs = 0;
	level = 1;
	child = RED;
	for (i = 0; i < THINK_LEVELS; i++)
		wins[i] = 0;
	no_marks();
	last_from = last_to = cursor = NONE;
	board_new();
	load_game();
	go_home();
}
