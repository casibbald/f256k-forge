/* The game's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#define PROG_IDLE
#include "../programs/drafts/drafts.c"
#include "../programs/drafts/rules.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Drafts", 1, 0 }, { 0, 0, 0 } };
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

/* How many different games there are, so many moves long. */
static long count_games(int deep, u16 at)
{
	long n = 0;
	u16 end, m;

	if (!moves_make(at))
		return 0;
	end = moves_end;
	for (m = at; m < end; m = move_next(m)) {
		if (deep == 1) {
			n++;
			continue;
		}
		move_do(m);
		n += count_games(deep - 1, end);
		move_undo(m);
	}
	return n;
}

static void set_board(const char *squares, u8 who)      /* from the top, as it is printed: 8 rows of 4 */
{
	int i, k;

	board_new();
	for (i = 0; i < SQUARES; i++)
		for (k = 0; k < 7; k++)
			if (squares[(7 - i / 4) * 5 + i % 4] == piece_letter[k] && k != 3 && k != 4)
				board[SQUARE(i)] = (u8)k;
	side = who;
}

/* One game between two levels: who won, 0 = nobody. */
static u8 play(u8 red, u8 white, unsigned *most)
{
	u8 before[BOARD], quiet_moves = 0;

	board_new();
	while (moves_make(0)) {
		if (quiet_moves > STILL_MOST)
			return 0;
		memcpy(before, board, BOARD);
		think_start(side == RED ? red : white);
		while (think_some())
			;
		if (think_nodes > *most)
			*most = think_nodes;
		if (memcmp(before, board, BOARD)) {
			CHECK(!"thinking left the board changed");
			return 0;
		}
		quiet_moves = moves[think_best + M_TAKES] || !(moves[think_best + M_PIECE] & KING) ? 0 : (u8)(quiet_moves + 1);
		move_do(think_best);
	}
	return OTHER(side);
}

int main(int argc, char **argv)
{
	/* the published numbers of games of 1, 2, 3... moves */
	static const long games[8] = { 7, 49, 302, 1469, 7361, 36768, 179740, 845931 };
	unsigned r = 9, i, most = 0;
	u8 k, n;
	int won, lost;

	host_card = card;
	if (argc > 3)
		return run_script("/Applications/Drafts", argc, argv);

	board_new();
	for (i = 0; i < 8; i++)
		CHECK(count_games((int)i + 1, 0) == games[i]);
	for (k = 0; k < SQUARES; k++)
		CHECK(number_of(SQUARE(k)) == k);

	for (k = 5; k < 41; k++)
		if (board[k] != EDGE)
			CHECK(king_row(k, RED) == (k >= 37) && king_row(k, WHITE) == (k <= 8));

	/* a king that goes round takes four and ends where it began; a man that becomes a king stops */
	set_board(".... .... .r.. .rr. .... .rr. W... ....", WHITE);
	(void)n;
	n = moves_make(0);
	CHECK(must_take && n >= 1);
	set_board(".... r... .w.. .... .... .... .... ....", RED);
	CHECK(moves_make(0) && !must_take);

	/* each level beats the one below it, and level 4 nearly always beats level 1 */
	chance_from(7);
	for (k = 2; k <= 4; k++) {
		won = lost = 0;
		for (i = 0; i < 20; i++) {
			n = i & 1 ? play(k, 1, &most) : play(1, k, &most);
			won += n == (i & 1 ? RED : WHITE);
			lost += n == (i & 1 ? WHITE : RED);
		}
		CHECK(won >= 17 && lost <= 1);
	}
	CHECK(most <= NODES_MOST + 1);

	/* a child's game: only pieces that can go are offered, the K2 answers, back and hint */
	host_forget_files();
	host_put_file("/System/names.txt", names);
	host_clear();
	prog_start("", 5);
	CHECK(state == AT_HOME && row == ROW_NEW && host_sees("Anna") && host_sees("Red, and start"));
	keys(ENTER);
	CHECK(state == AT_PICK && playing && host_sees("It is your turn"));
	for (i = n = 0; i < SQUARES; i++)
		n += choices[i];
	CHECK(n == 4 && choices[number_of(cursor)]);
	keys(TAB RIGHT RIGHT RIGHT RIGHT);
	CHECK(cursor == SQUARE(11));
	keys(ENTER);
	CHECK(state == AT_GO && host_sees("Where to?") && picked == SQUARE(11));
	keys(BS);
	CHECK(state == AT_PICK && picked == NONE);
	keys(ENTER ENTER);
	CHECK(state == AT_HOP && side == WHITE && backs == 1);
	ticks(30);
	CHECK(state == AT_PICK && side == RED && backs == 2);
	keys("h");
	CHECK(state == AT_PICK && host_sees("Try this") && tip_from == cursor && choices[number_of(tip_from)]);
	keys("t");
	CHECK(backs == 0 && side == RED);
	board_new();
	CHECK(!memcmp(shown, board, BOARD));

	/* leaving keeps it; the next time it goes on */
	keys(ENTER ENTER);
	ticks(30);
	{
		u8 was[BOARD];

		memcpy(was, board, BOARD);
		keys(BREAK);
		CHECK(state == AT_HOME && row == ROW_GO_ON && prog_key(KEY_BREAK) == KIT_LEAVE);
		prog_start("", 6);
		CHECK(playing && row == ROW_GO_ON && !memcmp(was, board, BOARD) && side == RED);
		keys(ENTER);
		CHECK(state == AT_PICK);
	}

	/* taking two, one at a time, and winning with it */
	host_put_file("/System/1-drafts.txt", "Drafts 1\nchild 1\nlevel 2\nwins 0 4 0 0\nboard r...w.......w................... 1 0\n");
	prog_start("", 6);
	keys(ENTER);
	CHECK(must_take && host_sees("You must take!") && cursor == SQUARE(0));
	keys(ENTER ENTER);
	CHECK(state == AT_GO && hops == 1 && !shown[SQUARE(4)] && board[SQUARE(4)] == WHITE);
	keys(BS);
	CHECK(state == AT_GO);                          /* it must go on */
	keys(ENTER);
	CHECK(state == AT_OVER && winner == RED && host_sees("You win!") && wins[1] == 5 && !playing);
	CHECK(strstr(host_file_text("/System/1-drafts.txt"), "wins 0 5 0 0") && !strstr(host_file_text("/System/1-drafts.txt"), "board"));
	keys("t");
	CHECK(state == AT_PICK && playing && must_take);

	/* what a person may have done to the file */
	host_put_file("/System/1-drafts.txt", "Drafts 1\nchild 7\nlevel 9\nwins x\nboard rrrr 1\nboard rrrrrrrrrrrr........wwwwwwwwwwwr 1 0\n");
	prog_start("", 6);
	CHECK(!playing && level == 1 && child == RED && row == ROW_NEW && board[5] == RED);

	/* everything said fits its place */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = SAY_YOUR_TURN; i <= SAY_WON; i++)
			CHECK(strlen(say((u8)i)) <= PANEL_WIDE - (i == SAY_WON ? 4 : 0));
		for (i = SAY_BACK; i <= SAY_DOWN; i++)
			CHECK(strlen(say((u8)i)) <= PANEL_WIDE - 6);
		CHECK(strlen(say(SAY_RED)) < 10 && strlen(say(SAY_WHITE)) < 10 && strlen(say(SAY_LEVEL)) < 10);
		for (i = 0; i < ROWS_HOME; i++) {               /* a label ends before its value */
			static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAYERS, SAY_LEVEL, SAY_YOU, SAY_SOUND, SAY_GO_ON, SAY_NEW };

			CHECK(strlen(say(label[i])) < 17);
		}
		CHECK(strlen(say(SAY_ARROWS)) + strlen(say(SAY_MOVE)) + strlen(say(SAY_CHOOSE)) + strlen(say(SAY_LEAVE)) + 2 + 3 + 9 + 11 + 6 < 80);
	}

	/* a monkey, at the quick levels */
	host_wild = 0;
	host_forget_files();
	host_put_file("/System/names.txt", names);
	prog_start("", 3);
	won = 0;
	for (i = 0; i < 60000; i++) {
		static const char some[] = UP DOWN LEFT RIGHT TAB ENTER ENTER ENTER ENTER ENTER BREAK "tbh" BS;
		u8 key, was = state;

		r = r * 1103515245u + 12345u;
		key = (u8)some[(r >> 19) % (sizeof some - 1)];
		if ((key == KEY_BREAK || key == 'h' || key == 't') && (r >> 11 & 15))
			key = KEY_ENTER;
		prog_key(key);
		if (level > 2)
			level = 1;
		idle();
		ticks((int)(r >> 28));
		won += was != AT_OVER && state == AT_OVER;
		if (state > AT_OVER || backs > BACK_MOST || (state != AT_HOME && state != AT_OVER && state != AT_GO && memcmp(shown, board, BOARD) && state != AT_HOP))
			break;
	}
	CHECK(i == 60000 && host_wild == 0 && won > 20);

	/* pictures for the documents, when asked */
	if (argc > 1) {
		host_put_file("/System/1-drafts.txt", "Drafts 1\nchild 1\nlevel 3\nwins 6 4 1 0\nboard r.rrrr.r.r..r.w.....w...wwwww.Rw 1 0\n");
		host_clear();
		prog_start("", 6);
		host_picture("build/drafts-home.ppm");
		keys(ENTER);
		host_picture("build/drafts-must.ppm");
		host_put_file("/System/1-drafts.txt", "Drafts 1\nwords 1\nchild 2\nlevel 2\nwins 6 4 1 0\n");
		prog_start("", 6);
		keys(ENTER);
		ticks(40);
		keys(ENTER ENTER);
		ticks(40);
		keys("h");
		host_picture("build/drafts-hint.ppm");
	}
	CHECK_DONE("drafts");
}
