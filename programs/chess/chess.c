#include "chess.h"
#include "gen_assets.h"
#include "gen_says.h"

/* ---- where things are ---- */
#define BOARD_X         3
#define BOARD_Y         6
#define CELL            6               /* a square of the board, in characters: what an icon covers */
#define PANEL_X         54
#define PANEL_WIDE      25
#define PROMOTE_Y       32
#define SLOT_TURN       34              /* the piece in the panel */
#define SQUARES         64
#define SQUARE(n)       ((u8)(((n) & 0x38) << 1 | ((n) & 7)))   /* n = 0 to 63: a1, b1 ... h8 */
#define NUMBER(at)      ((u8)(((at) >> 1 & 0x38) | ((at) & 7)))

/* ---- what is kept for each child ---- */
static u8 language, two, level, child;          /* child: WHITE or BLACK, when the K2 plays */
static u8 wins[THINK_LEVELS];
static u8 playing;                              /* there is a game to go on with */

/* ---- the game ---- */
#define AT_HOME         0
#define AT_PICK         1               /* which piece */
#define AT_GO           2               /* where to */
#define AT_THINK        3
#define AT_HINT         4               /* the same, for the child */
#define AT_SHOW         5               /* the K2's move: the piece, a moment, then where it goes */
#define AT_OVER         6
#define AT_PROMOTE      7               /* what a pawn becomes */

#define ROW_LANGUAGE    0
#define ROW_PLAYERS     1
#define ROW_LEVEL       2
#define ROW_YOU         3
#define ROW_SOUND       4
#define ROW_LESSON      5
#define ROW_GO_ON       6
#define ROW_NEW         7
#define ROWS_HOME       8

#define NONE            0xff
static u8  state, row, turned;                  /* turned: black is at the bottom */
static u8  marks[SQUARES], choices[SQUARES];    /* the frames that are on the screen; where the frame can go */
static u8  cursor, picked;                      /* squares */
static u8  show_wait, last_from, last_to, tip_from, tip_to, winner, reason, dots, becomes;
static u16 show_move;
static u8  lesson, lesson_moves;                /* 0, or the piece it is about */

/* Positions, to go back to and to know again: two squares in a byte, then whose turn, castling, in passing, the clock */
#define BACK_MOST       80
#define PACKED          36
#define PACKED_SAME     35                      /* so much of it makes two positions the same */
static u8  back[BACK_MOST][PACKED], packed[PACKED];
static u8  backs;

static const char *say(u8 what)
{
	return say_words[language][what];
}

/* ---- positions ---- */
static void pack(void)
{
	u8 n, a, b, at;

	for (n = 0; n < 32; n++) {
		at = SQUARE(n * 2);
		a = board[at];
		b = board[at + 1];
		packed[n] = (u8)((a & KIND) | (a & BLACK) >> 2 | (b & KIND) << 4 | (b & BLACK) << 2);
	}
	packed[32] = side;
	packed[33] = castling;
	packed[34] = passing;
	packed[35] = clock50;
}

static u8 unpacked(u8 four)
{
	if (!four)
		return 0;
	return (u8)((four & KIND) | (four & 8 ? BLACK : WHITE));
}

static void unpack(const u8 *from)
{
	u8 n, at;

	for (n = 0; n < 32; n++) {
		at = SQUARE(n * 2);
		board[at] = unpacked(from[n] & 15);
		board[at + 1] = unpacked(from[n] >> 4);
	}
	side = from[32];
	castling = from[33];
	passing = from[34];
	clock50 = from[35];
	board_counted();
}

static u8 times_seen(void)                      /* how often this position has been there before */
{
	u8 i, k, n = 0;

	pack();
	for (i = 0; i < backs; i++) {
		for (k = 0; k < PACKED_SAME; k++)
			if (back[i][k] != packed[k])
				break;
		if (k == PACKED_SAME)
			n++;
	}
	return n;
}

u8 seen_before(void)
{
	return times_seen() > 0;
}

static void remember(void)
{
	u8 i, k;

	if (backs == BACK_MOST) {                       /* the oldest is forgotten */
		for (i = 1; i < BACK_MOST; i++)
			for (k = 0; k < PACKED; k++)
				back[i - 1][k] = back[i][k];
		backs--;
	}
	pack();
	for (k = 0; k < PACKED; k++)
		back[backs][k] = packed[k];
	backs++;
}

/* ---- the child's file ---- */
static const char kind_letter[] = ".pnbrqk";

static void note_number(u16 n)
{
	note_letter(' ');
	note(digits(n));
}

static void save_game(void)
{
	u8 i, piece;
	char c;

	note_begin();
	note("Chess 1\nwords");
	note_number(language);
	note("\nplayers");
	note_number((u8)(two + 1));
	note("\nlevel");
	note_number(level);
	note("\nchild");
	note_number(child == WHITE ? 1 : 2);
	if (quiet)
		note("\nquiet");
	note("\nwins");
	for (i = 0; i < THINK_LEVELS; i++)
		note_number(wins[i]);
	if (playing) {
		note("\nboard ");
		for (i = 0; i < SQUARES; i++) {         /* capitals are white, as usual */
			piece = board[SQUARE(i)];
			c = kind_letter[piece & KIND];
			if (piece & WHITE)
				c = (char)(c - 32);
			note_letter(c);
		}
		note_number(side == WHITE ? 1 : 2);
		note_number(castling);
		note_number(passing);
		note_number(clock50);
	}
	note("\n");
	note_save("chess");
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

static void empty_board(void)
{
	u8 i;

	for (i = 0; i < SQUARES; i++)
		board[SQUARE(i)] = 0;
}

static u8 read_board(void)                      /* 0: that is no board */
{
	u8 i, k, colour, kings = 0;
	char c;

	empty_board();
	for (i = 0; i < SQUARES; i++) {
		c = *read_at++;
		colour = BLACK;
		if (c >= 'A' && c <= 'Z') {
			c = (char)(c + 32);
			colour = WHITE;
		}
		for (k = 0; kind_letter[k] != c; k++)
			if (k == KING || !c)
				return 0;
		if (!k)
			continue;
		if (k == PAWN && (i < 8 || i >= 56))
			return 0;
		if (k == KING)
			kings = (u8)(kings + (colour == WHITE ? 1 : 16));
		board[SQUARE(i)] = k | colour;
	}
	if (kings != 17)
		return 0;
	side = next_number(1, 2, 1) == 1 ? WHITE : BLACK;
	castling = next_number(0, 15, 0);
	passing = next_number(0, 127, NOWHERE);
	clock50 = next_number(0, 99, 0);
	if (board[4] != (KING | WHITE))                 /* only with what is where it was at the start */
		castling &= 12;
	if (board[0x74] != (KING | BLACK))
		castling &= 3;
	if (board[7] != (ROOK | WHITE))
		castling &= 14;
	if (board[0] != (ROOK | WHITE))
		castling &= 13;
	if (board[0x77] != (ROOK | BLACK))
		castling &= 11;
	if (board[0x70] != (ROOK | BLACK))
		castling &= 7;
	if (passing != NOWHERE)
		if (passing & 0x88 || (passing & 0x70) != (side == WHITE ? 0x50 : 0x20) || board[passing]
		 || board[side == WHITE ? passing - 16 : passing + 16] != (PAWN | OTHER(side)))
			passing = NOWHERE;
	no_check = 0;
	board_counted();
	side = OTHER(side);                             /* the one who has just moved may not be in check */
	k = in_check();
	side = OTHER(side);
	if (k)
		return 0;
	return moves_legal();
}

static void load_game(void)
{
	const char *line;
	u8 i;

	if (!note_load("chess"))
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
			child = next_number(1, 2, 1) == 1 ? WHITE : BLACK;
		else if (same(line, "quiet"))
			quiet = 1;
		else if (line_is(line, "wins ")) {
			for (i = 0; i < THINK_LEVELS; i++)
				wins[i] = next_number(0, 250, 0);
		} else if (line_is(line, "board "))
			playing = read_board();
	}
	if (!playing)
		board_new();
}

/* ---- drawing ---- */
static u8 column(u8 n)                          /* of square n, as it is on the screen */
{
	return turned ? (u8)(7 - (n & 7)) : (u8)(n & 7);
}

static u8 line_of(u8 n)
{
	return turned ? (u8)(n >> 3) : (u8)(7 - (n >> 3));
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
	return (u8)((piece & WHITE ? ICON_WHITE_PAWN : ICON_BLACK_PAWN) + (piece & KIND) - 1);
}

static void draw_pieces(void)
{
	u8 n, slot = 0, piece;

	for (n = 0; n < SQUARES; n++) {
		piece = board[SQUARE(n)];
		if (piece)
			plat_icon(slot++, icon_of(piece), square_x(n), square_y(n), ON_GROUND);
	}
	for (; slot < 32; slot++)
		plat_icon_off(slot);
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
	u8 n, at, want, choosing = state == AT_PICK || state == AT_GO;

	for (n = 0; n < SQUARES; n++) {
		at = SQUARE(n);
		want = C_CLEAR;
		if (at == last_from || at == last_to)
			want = C_DIM;
		if (at == picked)
			want = C_INK;
		if (choosing && choices[n])
			want = C_AMBER;
		if (at == tip_from || at == tip_to)
			want = C_GREEN;
		if (choosing && at == cursor)
			want = C_BLUE;
		if (marks[n] != want) {
			marks[n] = want;
			draw_frame(n, want);
		}
	}
}

static void draw_names_of_squares(void)
{
	u8 i, k;

	for (i = 0; i < 8; i++) {
		k = turned ? (u8)(7 - i) : i;
		plat_fill((u8)(BOARD_X + i * CELL + 2), BOARD_Y + CELL * 8 + 1, (u8)('a' + k), 1, INK(C_INK, C_CLEAR));
		plat_fill(1, (u8)(BOARD_Y + i * CELL + 2), (u8)('8' - k), 1, INK(C_INK, C_CLEAR));
	}
}

static void draw_board(void)                    /* without the pieces.  The light squares are on the page */
{
	u8 r, c, k;

	page_clear(0);
	for (r = 0; r < 8; r++)
		for (c = 0; c < 8; c++)
			if (!((r + c) & 1))
				page_box((u16)(BOARD_X * 4 + c * CELL * 4), (u8)(BOARD_Y * 4 + r * CELL * 4), CELL * 4, CELL * 4, PAGE_WHITE);
	for (k = 0; k < CELL * 8; k++) {
		plat_fill(BOARD_X - 1, (u8)(BOARD_Y + k), G_QUARTERS + 5, 1, INK(C_INK, C_CLEAR));
		plat_fill(BOARD_X + CELL * 8, (u8)(BOARD_Y + k), G_QUARTERS + 10, 1, INK(C_INK, C_CLEAR));
	}
	plat_fill(BOARD_X, BOARD_Y - 1, G_QUARTERS + 3, CELL * 8, INK(C_INK, C_CLEAR));
	plat_fill(BOARD_X, BOARD_Y + CELL * 8, G_QUARTERS + 12, CELL * 8, INK(C_INK, C_CLEAR));
	draw_names_of_squares();
	for (k = 0; k < SQUARES; k++)
		marks[k] = C_CLEAR;
	page_show(1);
}

static void panel_line(u8 y, const char *text, u8 colour)
{
	plat_fill(PANEL_X, y, ' ', PANEL_WIDE, INK(C_INK, C_CLEAR));
	ui_text(PANEL_X, y, text, colour);
}

static u8 k2_plays(void)                        /* is it the K2's turn? */
{
	return !two && !lesson && side != child;
}

static void draw_square_name(u8 x, u8 y, u8 at)
{
	plat_fill(x, y, (u8)('a' + (at & 7)), 1, INK(C_INK, C_CLEAR));
	plat_fill((u8)(x + 1), y, (u8)('1' + (at >> 4)), 1, INK(C_INK, C_CLEAR));
}

static void draw_panel(void)
{
	u8 what, i, x;

	if (state == AT_OVER) {
		if (lesson)
			what = winner ? SAY_WELL : SAY_STUCK;
		else if (!winner)
			what = SAY_DRAW;
		else if (two)
			what = winner == WHITE ? SAY_WHITE_WINS : SAY_BLACK_WINS;
		else
			what = winner == child ? SAY_YOU_WIN : SAY_K2_WINS;
	} else if (lesson)
		what = SAY_TAKE_ALL;
	else if (two)
		what = side == WHITE ? SAY_WHITE_TURN : SAY_BLACK_TURN;
	else if (state == AT_THINK)
		what = SAY_THINKS;
	else
		what = k2_plays() ? SAY_K2_PLAYS : SAY_YOUR_TURN;
	i = state == AT_OVER && winner ? winner : side;
	plat_icon(SLOT_TURN, icon_of((u8)(i | (lesson ? lesson : KING))), PANEL_X, 6, ON_GROUND);
	panel_line(14, say(what), state == AT_OVER ? INK(C_GREEN, C_CLEAR) : INK(C_INK, C_CLEAR));
	if (state == AT_OVER)
		panel_line(17, lesson ? "" : say(reason), INK(C_INK, C_CLEAR));
	else if (state == AT_HINT)
		panel_line(17, say(SAY_THINKS), INK(C_INK, C_CLEAR));
	else if (tip_from != NONE)
		panel_line(17, say(SAY_TRY), INK(C_GREEN, C_CLEAR));
	else if (state == AT_GO) {                      /* "Knight: where to?" */
		what = (u8)(SAY_PAWN + (board[picked] & KIND) - 1);
		panel_line(17, say(what), INK(C_BLUE, C_CLEAR));
		x = (u8)(PANEL_X + text_length(say(what)));
		plat_fill(x, 17, ':', 1, INK(C_BLUE, C_CLEAR));
		ui_text((u8)(x + 2), 17, say(SAY_WHERE), INK(C_BLUE, C_CLEAR));
	} else if (in_check())
		panel_line(17, say(SAY_CHECK), INK(C_RED, C_CLEAR));
	else
		panel_line(17, "", INK(C_INK, C_CLEAR));
	panel_line(22, "", INK(C_INK, C_CLEAR));
	if (last_from != NONE) {                        /* the last move, as it is written: e2 - e4 */
		draw_square_name(PANEL_X, 22, last_from);
		plat_fill(PANEL_X + 3, 22, '-', 1, INK(C_INK, C_CLEAR));
		draw_square_name(PANEL_X + 5, 22, last_to);
	}
	panel_line(27, "", INK(C_INK, C_CLEAR));
	panel_line(29, "", INK(C_INK, C_CLEAR));
	if (lesson) {
		panel_line(27, say(SAY_MOVES), INK(C_INK, C_CLEAR));
		number((u8)(PANEL_X + 1 + text_length(say(SAY_MOVES))), 27, lesson_moves, INK(C_BLUE, C_CLEAR));
	} else if (!two) {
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
	draw_board();
	draw_pieces();
	draw_marks();
	key_line(42, "TAB", SAY_OTHER);
	key_line(44, "BS", SAY_DOWN);
	key_line(46, "T", SAY_BACK);
	if (!lesson)
		key_line(48, "H", SAY_HINT);
	key_line(50, "B", SAY_TURN);
	draw_hints();
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAYERS, SAY_LEVEL, SAY_YOU, SAY_SOUND, SAY_LESSON, SAY_GO_ON, SAY_NEW };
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
		value = two ? "-" : say(child == WHITE ? SAY_YOU_WHITE : SAY_YOU_BLACK);
		break;
	case ROW_SOUND:
		value = say(quiet ? SAY_OFF : SAY_ON);
		break;
	case ROW_LESSON:
		value = say((u8)(SAY_PAWN + becomes));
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
	u8 i;

	state = AT_HOME;
	becomes = lesson ? (u8)(lesson - 1) : 0;        /* here it is the lesson that is offered */
	row = lesson ? ROW_LESSON : playing ? ROW_GO_ON : ROW_NEW;
	clear_rows(3, ROWS);
	icons_off();
	page_show(0);
	title_bar(say(SAY_TITLE));
	for (i = 0; i < 6; i++)
		plat_icon(i, (u8)((i & 1 ? ICON_BLACK_PAWN : ICON_WHITE_PAWN) + i), (u8)(17 + i * 8), 7, ON_GROUND);
	menu_box(ROWS_HOME);
	draw_home_rows();
	draw_hints();
}

/* ---- choosing: the frame goes only where it may ---- */
static u8 find_choices(void)                    /* the first one, or NONE */
{
	u16 m;
	u8  i, first = NONE;

	for (i = 0; i < SQUARES; i++)
		choices[i] = 0;
	for (m = 0; m < moves_end; m++) {
		if (state == AT_PICK)
			i = m_from[m];
		else if (m_from[m] == picked)
			i = m_to[m];
		else
			continue;
		choices[NUMBER(i)] = 1;
		if (first == NONE)
			first = i;
	}
	return first;
}

static void next_choice(void)
{
	u8 n = NUMBER(cursor);

	do
		n = (u8)((n + 1) & (SQUARES - 1));
	while (!choices[n]);
	cursor = SQUARE(n);
	draw_marks();
}

static void move_cursor(u8 key)                 /* to the nearest choice on that side */
{
	u8 here = NUMBER(cursor), n, best = NONE, best_far = 255, along, across, x, y, hx = column(here), hy = line_of(here);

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
static void no_marks(void)
{
	picked = tip_from = tip_to = NONE;
}

static void game_over(u8 who, u8 why)
{
	winner = who;
	reason = why;
	state = AT_OVER;
	if (!lesson) {
		playing = 0;
		if (!two && who == child && wins[level - 1] < 250)
			wins[level - 1]++;
		save_game();
	}
	if (who)
		tune(two || lesson || who == child ? TUNE_UP : TUNE_LOST);
	else
		tune(TUNE_DONE);
	draw_marks();
	draw_panel();
	draw_hints();
}

static u8 pawns_left(void)                      /* of a lesson */
{
	u8 i;

	for (i = 0; i < SQUARES; i++)
		if (board[SQUARE(i)] & BLACK)
			return 1;
	return 0;
}

static void next_turn(void)
{
	u8 any;

	no_marks();
	if (lesson) {
		side = WHITE;                           /* the pawns only wait */
		passing = NOWHERE;
		if (!pawns_left()) {
			game_over(WHITE, 0);
			return;
		}
	}
	any = moves_legal();
	if (!any) {
		if (lesson)
			game_over(0, 0);
		else if (in_check())
			game_over(OTHER(side), SAY_MATE);
		else
			game_over(0, SAY_STALEMATE);
		return;
	}
	if (!lesson) {
		if (clock50 >= 100) {
			game_over(0, SAY_FIFTY);
			return;
		}
		if (too_few()) {
			game_over(0, SAY_FEW);
			return;
		}
		if (times_seen() >= 2) {
			game_over(0, SAY_AGAIN);
			return;
		}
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

static void make_move(u16 m)
{
	last_from = m_from[m];
	last_to = m_to[m];
	remember();
	move_do(m);
	move_keep();
	if (lesson)
		lesson_moves++;
	draw_pieces();
	next_turn();
	if (state != AT_OVER)
		tune(in_check() ? TUNE_WRONG : TUNE_RIGHT);
}

static void draw_becomes(void)
{
	u8 i, y, on;

	panel_line(PROMOTE_Y - 2, say(SAY_BECOMES), INK(C_BLUE, C_CLEAR));
	for (i = 0; i < 4; i++) {
		y = (u8)(PROMOTE_Y + i * 2);
		on = i == becomes;
		plat_fill(PANEL_X, y, ' ', 14, on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_CLEAR));
		ui_text(PANEL_X + 1, y, say((u8)(SAY_QUEEN - i)), on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_CLEAR));
	}
}

static void clear_becomes(void)
{
	u8 y;

	for (y = PROMOTE_Y - 2; y < PROMOTE_Y + 8; y++)
		panel_line(y, "", INK(C_INK, C_CLEAR));
}

static void go_there(u8 sort)                   /* the child has chosen where to; sort: what a pawn becomes, or 0 */
{
	u16 m;

	for (m = 0; m < moves_end; m++) {
		if (m_from[m] != picked || m_to[m] != cursor)
			continue;
		if (m_sort[m] >= M_PROMOTE && m_sort[m] != sort) {
			if (sort)
				continue;
			state = AT_PROMOTE;
			becomes = 0;
			draw_becomes();
			return;
		}
		make_move(m);
		return;
	}
}

static void put_down(void)
{
	cursor = picked;
	picked = NONE;
	state = AT_PICK;
	find_choices();
	draw_marks();
	draw_panel();
}

static void take_back(void)
{
	if (!backs)
		return;
	do {
		backs--;
		unpack(back[backs]);
	} while (backs && k2_plays());
	last_from = last_to = NONE;
	if (lesson)
		lesson_moves--;
	else
		playing = 1;
	draw_pieces();
	next_turn();
	draw_hints();
}

static void begin(void)
{
	backs = 0;
	last_from = last_to = NONE;
	no_marks();
	state = AT_PICK;
	draw_game();
	next_turn();
}

static void start_game(u8 fresh)
{
	lesson = 0;
	if (fresh) {
		board_new();
		playing = 1;
	}
	save_game();
	turned = !two && child == BLACK;
	begin();
}

/* A board for a piece: where it starts, then the pawns to take, 0xff at the end. */
static const u8 lesson_board[6][8] = {
	{ 0x14, 0x33, 0x42, 0x53, 0x64, 0xff },
	{ 0x06, 0x25, 0x44, 0x52, 0x71, 0x63, 0xff },
	{ 0x02, 0x46, 0x73, 0x40, 0x04, 0xff },
	{ 0x00, 0x40, 0x45, 0x15, 0x12, 0x62, 0xff },
	{ 0x03, 0x43, 0x76, 0x26, 0x71, 0x11, 0xff },
	{ 0x04, 0x14, 0x25, 0x35, 0x44, 0x53, 0xff }
};

static u8 kept[PACKED], kept_playing;           /* the game, during a lesson */

static void start_lesson(u8 kind)
{
	u8 i, at;

	if (!lesson) {
		save_game();
		kept_playing = playing;
		pack();
		for (i = 0; i < PACKED; i++)
			kept[i] = packed[i];
	}
	lesson = kind;
	lesson_moves = 0;
	empty_board();
	for (i = 0; i < 8; i++) {                       /* (not with a pointer: oscar64 put no pawns there) */
		at = lesson_board[kind - 1][i];
		if (at == 0xff)
			break;
		board[at] = i ? PAWN | BLACK : (u8)(kind | WHITE);
	}
	side = WHITE;
	castling = clock50 = 0;
	passing = NOWHERE;
	no_check = 1;
	board_counted();
	turned = 0;
	begin();
}

static void end_lesson(void)                    /* the game is there again */
{
	unpack(kept);
	no_check = 0;
	playing = kept_playing;
	go_home();
	lesson = 0;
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
	case ROW_LESSON:
		if (up)
			becomes = becomes == 5 ? 0 : (u8)(becomes + 1);
		else
			becomes = becomes ? (u8)(becomes - 1) : 5;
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
	else if (key == KEY_ENTER && row == ROW_LESSON)
		start_lesson((u8)(becomes + 1));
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
static void leave_game(void)
{
	if (state == AT_THINK || state == AT_HINT)
		think_stop();
	if (lesson) {
		end_lesson();
		return;
	}
	if (state != AT_OVER)
		save_game();
	go_home();
}

static void over_key(void)                      /* RETURN at the end */
{
	if (!lesson)
		go_home();
	else if (!winner)
		start_lesson(lesson);                   /* once more */
	else if (lesson == KING)
		end_lesson();
	else
		start_lesson((u8)(lesson + 1));
}

static void promote_key(u8 key)
{
	if (key == KEY_UP || key == KEY_DOWN) {
		becomes = menu_move(becomes, 4, key);
		draw_becomes();
	} else if (key == KEY_ENTER) {
		clear_becomes();
		state = AT_GO;
		go_there((u8)(M_PROMOTE + 3 - becomes));
	} else if (key == KEY_BACKSPACE) {
		clear_becomes();
		put_down();
	}
}

u8 prog_key(u8 key)
{
	if (leaves(key)) {
		if (state == AT_HOME)
			return KIT_LEAVE;
		leave_game();
		return KIT_STAY;
	}
	if (state == AT_HOME) {
		home_key(key);
		return KIT_STAY;
	}
	if (state == AT_PROMOTE) {
		promote_key(key);
		return KIT_STAY;
	}
	key = key >= 'A' && key <= 'Z' ? (u8)(key + 32) : key;
	if (key == 'b') {
		turned ^= 1;
		for (key = 0; key < CELL * 8; key++)    /* the frames go; the squares look the same from both sides */
			plat_fill(BOARD_X, (u8)(BOARD_Y + key), ' ', CELL * 8, INK(C_INK, C_CLEAR));
		for (key = 0; key < SQUARES; key++)
			marks[key] = C_CLEAR;
		draw_names_of_squares();
		draw_pieces();
		draw_marks();
		return KIT_STAY;
	}
	if (key == 't') {
		if (state == AT_PICK || state == AT_GO || state == AT_OVER)
			take_back();
		return KIT_STAY;
	}
	if (state == AT_OVER) {
		if (key == KEY_ENTER)
			over_key();
		return KIT_STAY;
	}
	if (state != AT_PICK && state != AT_GO)
		return KIT_STAY;
	switch (key) {
	case KEY_LEFT:
	case KEY_RIGHT:
	case KEY_UP:
	case KEY_DOWN:
		move_cursor(key);
		break;
	case KEY_TAB:
		next_choice();
		break;
	case KEY_BACKSPACE:
		if (state == AT_GO)
			put_down();
		break;
	case 'h':
		if (lesson)
			break;
		if (state == AT_GO)
			put_down();
		state = AT_HINT;
		think_start(4);
		draw_marks();
		draw_panel();
		break;
	case KEY_ENTER:
		if (state == AT_GO) {
			go_there(0);
			break;
		}
		picked = cursor;
		state = AT_GO;
		cursor = find_choices();
		draw_marks();
		draw_panel();
		break;
	}
	return KIT_STAY;
}

void prog_tick(void)
{
	if (state == AT_THINK || state == AT_HINT) {    /* a sign that it does */
		dots++;
		if (!(dots & 7))
			plat_fill((u8)(PANEL_X + text_length(say(SAY_THINKS)) + (dots >> 3 & 3)), state == AT_THINK ? 14 : 17,
				dots & 32 ? ' ' : '.', 1, INK(C_INK, C_CLEAR));
	}
	if (state == AT_SHOW && !--show_wait)
		make_move(show_move);
}

u8 prog_idle(void)                              /* thinks a little; 0: there is nothing to think about */
{
	if (state != AT_THINK && state != AT_HINT)
		return 0;
	if (think_some())
		return 1;
	if (state == AT_THINK) {                        /* the list of moves is as it was: only what comes after it was used */
		show_move = think_best;
		show_wait = TICKS_A_SECOND * 2 / 3;
		state = AT_SHOW;
		picked = m_from[think_best];
	} else {                                        /* a hint: the frame goes there too */
		tip_from = cursor = m_from[think_best];
		tip_to = m_to[think_best];
		moves_legal();
		state = AT_PICK;
	}
	draw_marks();
	draw_panel();
	return 1;
}

void prog_start(const char *home, u16 seed)
{
	u8 i;

	(void)home;
	chance_from(seed);
	language = two = quiet = playing = turned = backs = lesson = becomes = 0;
	level = 1;
	child = WHITE;
	for (i = 0; i < THINK_LEVELS; i++)
		wins[i] = 0;
	no_marks();
	last_from = last_to = cursor = NONE;
	board_new();
	load_game();
	go_home();
}
