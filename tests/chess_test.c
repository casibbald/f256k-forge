/* The game's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#define PROG_IDLE
#include "../programs/chess/chess.c"
#include "../programs/chess/rules.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Chess", 1, 0 }, { 0, 0, 0 } };
static const char names[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
void kit_tune(u8 which) { (void)which; }

static void idle(void) { while (prog_idle()) ; }
static void ticks(int n) { while (n--) { prog_tick(); idle(); } }
static void keys(const char *k) { for (; *k; k++) { prog_key((u8)*k); idle(); } }

#define UP      "\020"
#define DOWN    "\016"
#define LEFT    "\002"
#define RIGHT   "\006"
#define ENTER   "\015"
#define BREAK   "\003"
#define BS      "\010"
#define TAB     "\011"

static void set_fen(const char *f)
{
	int r = 7, c = 0;
	u8  k;

	empty_board();
	for (; *f != ' '; f++)
		if (*f == '/') {
			r--;
			c = 0;
		} else if (*f <= '8')
			c += *f - '0';
		else {
			for (k = 1; kind_letter[k] != (*f | 32); k++)
				;
			board[r * 16 + c++] = (u8)(k | (*f < 'a' ? WHITE : BLACK));
		}
	side = f[1] == 'w' ? WHITE : BLACK;
	castling = 0;
	for (f += 3; *f != ' '; f++)
		castling |= *f == 'K' ? 1 : *f == 'Q' ? 2 : *f == 'k' ? 4 : *f == 'q' ? 8 : 0;
	passing = f[1] == '-' ? NOWHERE : (u8)((f[1] - 'a') + (f[2] - '1') * 16);
	clock50 = no_check = 0;
	board_counted();
}

/* How many different games there are, so many moves long. */
static long count_games(int deep, u16 at)
{
	long n = 0;
	u16 end, m;
	int was;

	moves_end = at;
	moves_make(0);
	end = moves_end;
	for (m = at; m < end; m++) {
		was = score;
		move_do(m);
		if (!king_taken(OTHER(side)))
			n += deep == 1 ? 1 : count_games(deep - 1, end);
		move_undo();
		if (was != score)
			CHECK(!"the pieces are counted wrong");
	}
	return n;
}

static u8 at(const char *name) { return (u8)((name[0] - 'a') + (name[1] - '1') * 16); }

/* A child's move, with TAB and RETURN: "e2e4", and "e7e8n" for a knight. */
static int go(const char *move)
{
	int n;

	if (state != AT_PICK)
		return 0;
	for (n = 0; cursor != at(move); n++) {
		if (n > SQUARES)
			return 0;
		keys(TAB);
	}
	keys(ENTER);
	for (n = 0; cursor != at(move + 2); n++) {
		if (n > SQUARES) {
			keys(BS);
			return 0;
		}
		keys(TAB);
	}
	keys(ENTER);
	if (state == AT_PROMOTE) {
		while ("qrbn"[becomes] != move[4])
			keys(DOWN);
		keys(ENTER);
	}
	return 1;
}

static int play(const char *moves)                      /* two players */
{
	char one[8];
	int  n;

	while (sscanf(moves, "%7s%n", one, &n) == 1) {
		if (!go(one)) {
			printf("  %s cannot be played\n", one);
			return 0;
		}
		moves += n;
	}
	return 1;
}

static void new_game(u8 players)
{
	keys(BREAK);
	if (state != AT_HOME)
		keys(BREAK);
	two = (u8)(players - 1);
	while (row != ROW_NEW)
		keys(DOWN);
	keys(ENTER);
}

/* One game between two levels: who won, 0 = nobody. */
static u8 level_game(u8 white, u8 black)
{
	int n;

	board_new();
	backs = 0;
	for (n = 0; n < 200; n++) {
		if (!moves_legal())
			return in_check() ? OTHER(side) : 0;
		if (clock50 >= 100 || too_few() || times_seen() >= 2)
			return 0;
		think_start(side == WHITE ? white : black);
		while (think_some())
			;
		if (undos) {
			CHECK(!"thinking left the board changed");
			return 0;
		}
		remember();
		move_do(think_best);
		move_keep();
	}
	return 0;
}

int main(int argc, char **argv)
{
	/* the published numbers of games of 1, 2 and 3 moves, from positions chosen to be awkward */
	static const struct { const char *fen; long games[4]; } known[] = {
		{ "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -", { 20, 400, 8902, 197281 } },
		{ "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -", { 48, 2039, 97862, 0 } },
		{ "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -", { 14, 191, 2812, 43238 } },
		{ "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq -", { 6, 264, 9467, 0 } },
		{ "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ -", { 44, 1486, 62379, 0 } }
	};
	unsigned r = 9, i, k;
	int won, lost;
	u8  n;

	host_card = card;
	if (argc > 3)
		return run_script("/Applications/Chess", argc, argv);

	for (i = 0; i < 5; i++) {
		set_fen(known[i].fen);
		for (k = 0; k < 4 && known[i].games[k]; k++)
			CHECK(count_games((int)k + 1, 0) == known[i].games[k]);
	}

	/* each level beats the one below it; the hardest mates with a rook */
	chance_from(7);
	for (k = 2; k <= THINK_LEVELS; k++) {
		won = lost = 0;
		for (i = 0; i < (k > 4 ? 6 : 10); i++) {
			n = i & 1 ? level_game((u8)k, (u8)(k - 1)) : level_game((u8)(k - 1), (u8)k);
			won += n == (i & 1 ? WHITE : BLACK);
			lost += n == (i & 1 ? BLACK : WHITE);
		}
		CHECK(k > 4 ? won > lost : won >= lost + 3);
	}
	for (i = 0; i < 3; i++) {
		set_fen(i ? "8/8/8/3k4/8/8/8/R3K3 w - -" : "4k3/8/8/8/3K4/8/8/7R w - -");
		backs = 0;
		for (k = 0; k < 100 && moves_legal(); k++) {
			think_start(side == WHITE ? 6 : 2);
			while (think_some())
				;
			remember();
			move_do(think_best);
			move_keep();
		}
		CHECK(k < 100 && in_check());
	}
	set_fen("6k1/5ppp/8/8/8/8/8/R3K3 w - -");       /* a mate in one is seen by all but those that err */
	think_start(4);
	while (think_some())
		;
	CHECK(m_from[think_best] == 0 && m_to[think_best] == 0x70);

	/* two players: the shortest mate, castling, in passing, a promotion */
	host_forget_files();
	host_put_file("/System/names.txt", names);
	host_clear();
	prog_start("", 5);
	CHECK(state == AT_HOME && row == ROW_NEW && host_sees("Anna") && host_sees("White, and start"));
	new_game(2);
	CHECK(state == AT_PICK && host_page_on && host_sees("White plays"));
	for (i = n = 0; i < SQUARES; i++)
		n += choices[i];
	CHECK(n == 10);
	CHECK(play("f2f3 e7e5 g2g4 d8h4"));
	CHECK(state == AT_OVER && winner == BLACK && host_sees("Black wins!") && host_sees("Checkmate"));
	keys("t");
	CHECK(state == AT_PICK && side == BLACK);
	new_game(2);
	CHECK(play("e2e4 a7a6 e4e5 d7d5 e5d6 c7c6 g1f3 h7h6 f1e2 h6h5 e1g1"));
	CHECK(board[at("d5")] == 0 && board[at("g1")] == (KING | WHITE) && board[at("f1")] == (ROOK | WHITE) && !board[at("h1")]);
	CHECK(castling == 12 && host_sees("e1 - g1"));
	keys("tt");
	CHECK(board[at("e1")] == (KING | WHITE) && castling == 15);
	new_game(2);
	CHECK(play("a2a4 b7b5 a4b5 a7a6 b5a6 b8c6 a6a7 h7h6"));
	CHECK(play("h2h3 a8b8 a7b8n"));
	CHECK(board[at("b8")] == (KNIGHT | WHITE));

	/* check: only what saves the king is offered; and the draws */
	new_game(2);
	CHECK(play("e2e4 e7e5 d1h5 b8c6 h5f7"));
	CHECK(host_sees("Check! Save the king"));
	for (i = n = 0; i < SQUARES; i++)
		n += choices[i];
	CHECK(n == 1 && cursor == at("e8"));
	CHECK(play("e8f7"));
	new_game(2);
	CHECK(play("g1f3 g8f6 f3g1 f6g8 g1f3 g8f6 f3g1"));
	CHECK(state == AT_PICK);
	CHECK(play("f6g8"));
	CHECK(state == AT_OVER && winner == 0 && host_sees("The same for a 3rd time"));
	set_fen("7k/8/8/8/8/8/5q2/7K b - -");
	backs = 0;
	state = AT_PICK;
	next_turn();
	CHECK(play("f2g3") && state == AT_OVER && host_sees("No move, but no check"));
	set_fen("7k/8/8/8/8/8/5qP1/7K b - -");
	state = AT_PICK;
	next_turn();
	CHECK(play("f2f8") && state == AT_PICK);
	set_fen("7k/8/8/8/8/8/6q1/7K w - -");
	state = AT_PICK;
	next_turn();
	CHECK(play("h1g2") && state == AT_OVER && host_sees("Too few pieces"));

	/* a child's game against the K2: it answers; back, hint, turned; leaving keeps it */
	host_put_file("/System/1-chess.txt", "Chess 1\nlevel 3\n");
	prog_start("", 6);
	new_game(1);
	CHECK(state == AT_PICK && host_sees("It is your turn"));
	CHECK(go("e2e4"));
	CHECK(state == AT_SHOW && side == BLACK);
	ticks(20);
	CHECK(state == AT_PICK && side == WHITE && backs == 2);
	keys("h");
	CHECK(state == AT_PICK && host_sees("Try this") && choices[NUMBER(tip_from)]);
	keys("b");
	CHECK(turned);
	keys("t");
	CHECK(backs == 0 && side == WHITE && board[at("e2")] == (PAWN | WHITE));
	CHECK(go("d2d4"));
	ticks(20);
	{
		u8 was[PACKED];

		pack();
		memcpy(was, packed, PACKED);
		keys(BREAK);
		CHECK(state == AT_HOME && row == ROW_GO_ON && !host_page_on);
		prog_start("", 9);
		pack();
		CHECK(playing && !memcmp(was, packed, PACKED));

		/* a lesson in between leaves the game alone */
		while (row != ROW_LESSON)
			keys(UP);
		keys(ENTER);
		CHECK(lesson == PAWN && host_sees("Take all the pawns"));
		CHECK(play("e2e3 e3d4 d4c5 c5d6 d6e7") && state == AT_OVER && host_sees("Well done!") && host_sees("Moves: 5"));
		keys(ENTER);
		CHECK(lesson == KNIGHT && play("g1f3 f3e5 e5c6 c6b8 b8d7") && state == AT_OVER);
		keys(ENTER);
		CHECK(lesson == BISHOP && play("c1g5 g5d8 d8a5 a5e1") && state == AT_OVER);
		keys(ENTER);
		CHECK(lesson == ROOK && play("a1a5 a5f5 f5f2 f2c2 c2c7") && state == AT_OVER);
		keys(ENTER);
		CHECK(lesson == QUEEN && play("d1d5 d5g8 g8g3 g3b8 b8b2") && state == AT_OVER);
		keys(ENTER);
		CHECK(lesson == KING && play("e1e2 e2f3 f3f4 f4e5 e5d6") && state == AT_OVER);
		keys(ENTER);
		pack();
		CHECK(state == AT_HOME && !lesson && playing && !memcmp(was, packed, PACKED));
		start_lesson(PAWN);
		CHECK(play("e2e4 e4e5 e5e6") && state == AT_OVER && host_sees("Again!"));
		keys(ENTER);
		CHECK(lesson == PAWN && state == AT_PICK && lesson_moves == 0);
		keys(BREAK);
		CHECK(!strstr(host_file_text("/System/1-chess.txt"), "board .......................") && playing);
	}

	/* the longest file fits */
	board_new();
	language = quiet = 1;
	level = 6;
	for (i = 0; i < THINK_LEVELS; i++)
		wins[i] = 250;
	playing = 1;
	passing = NOWHERE;
	clock50 = 99;
	save_game();
	CHECK(note_at < READ_ROOM - 1);
	prog_start("", 6);
	CHECK(playing && clock50 == 99 && wins[5] == 250 && castling == 15);

	/* what a person may have done to the file */
	host_put_file("/System/1-chess.txt", "Chess 1\nchild 7\nlevel 9\nwins x\nboard rrrr 1\nboard KK..............................................................  1\n");
	prog_start("", 6);
	CHECK(!playing && level == 1 && child == WHITE && row == ROW_NEW && board[4] == (KING | WHITE));

	/* everything said fits its place */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = SAY_YOUR_TURN; i <= SAY_BECOMES; i++)
			CHECK(strlen(say((u8)i)) <= PANEL_WIDE - (i == SAY_WON ? 4u : i == SAY_THINKS ? 4u : 0u));
		for (i = SAY_BACK; i <= SAY_DOWN; i++)
			CHECK(strlen(say((u8)i)) <= PANEL_WIDE - 6);
		for (i = SAY_PAWN; i <= SAY_KING; i++)
			CHECK(strlen(say((u8)i)) + 2 + strlen(say(SAY_WHERE)) <= PANEL_WIDE);
		CHECK(strlen(say(SAY_LEVEL)) < 10);
		CHECK(strlen(say(SAY_ARROWS)) + strlen(say(SAY_MOVE)) + strlen(say(SAY_CHOOSE)) + strlen(say(SAY_LEAVE)) + 2 + 3 + 9 + 11 + 6 < 80);
	}

	/* a monkey, at the quick levels */
	host_wild = 0;
	host_forget_files();
	host_put_file("/System/names.txt", names);
	prog_start("", 3);
	won = 0;
	for (i = 0; i < 30000; i++) {
		static const char some[] = UP DOWN LEFT RIGHT TAB TAB ENTER ENTER ENTER ENTER ENTER BREAK "tbh" BS;
		u8 key, was = state;

		r = r * 1103515245u + 12345u;
		key = (u8)some[(r >> 19) % (sizeof some - 1)];
		if ((key == KEY_BREAK || key == 'h' || key == 't') && (r >> 11 & 31))
			key = KEY_ENTER;
		prog_key(key);
		if (level > 2)
			level = 1;
		idle();
		ticks((int)(r >> 28));
		won += was != AT_OVER && state == AT_OVER;
		if (state > AT_PROMOTE || backs > BACK_MOST || undos)
			break;
	}
	CHECK(i == 30000 && host_wild == 0 && won > 10);

	/* pictures for the documents, when asked */
	if (argc > 1) {
		host_forget_files();
		host_put_file("/System/names.txt", names);
		host_clear();
		prog_start("", 6);
		host_picture("build/chess-home.ppm");
		new_game(2);
		play("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6");
		two = 0;
		level = 4;
		while (cursor != at("f3"))
			keys(TAB);
		keys(ENTER);
		host_picture("build/chess-knight.ppm");
		keys(BREAK);
		language = 1;
		start_lesson(QUEEN);
		play("d1d5");
		keys(ENTER);
		host_picture("build/chess-lesson.ppm");
		keys(BREAK);
	}
	CHECK_DONE("chess");
}
