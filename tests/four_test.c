/* The game's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#define PROG_IDLE
#include "../programs/four/four.c"
#include "../programs/four/rules.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Four in a Row", 1, 0 }, { 0, 0, 0 } };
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

/* Positions after so many moves, counting each way to come there; a game that is won goes no further. */
static long count_ways(int deep)
{
	long n = 0;
	u8 c;

	for (c = 0; c < WIDE; c++) {
		if (height[c] == HIGH)
			continue;
		drop_in(c);
		if (deep == 1)
			n++;
		else if (won_line == NO_LINE)
			n += count_ways(deep - 1);
		lift_out();
	}
	return n;
}

static int balance_plainly(void)                /* the same as "balance", without the short cuts */
{
	int all = 0, i, k, n[3];

	for (i = 0; i < LINES; i++) {
		n[0] = n[1] = n[2] = 0;
		for (k = 0; k < 4; k++)
			n[cell[line_from[i] + k * line_step[i]]]++;
		if (!n[1])
			all += n[0] == 3 ? gap_in((u8)i) / WIDE % 2 == 0 ? THREE_GOOD : THREE : worth[n[0]];
		if (!n[0])
			all -= n[1] == 3 ? gap_in((u8)i) / WIDE % 2 ? THREE_GOOD : THREE : worth[n[1]];
	}
	return all;
}

static long nodes;
static u8 think(u8 how)
{
	u8 before[CELLS], n = plays;
	long all = 0;

	memcpy(before, cell, CELLS);
	think_start(how);
	while (think_some())
		all++;
	if (all > nodes)
		nodes = all;
	CHECK(n == plays && !memcmp(before, cell, CELLS) && think_best < WIDE && height[think_best] < HIGH);
	return think_best;
}

static u8 play(u8 red, u8 yellow)
{
	board_empty();
	while (plays < 4)                               /* the first two each by chance: not always the same game */
		drop_in((u8)((roll() >> 4) % WIDE));
	while (plays < CELLS) {
		drop_in(think(turn_of() ? yellow : red));
		if (won_line != NO_LINE)
			return turn_of() ^ 1;
	}
	return NOBODY;
}

static void set_game(const char *columns)
{
	board_empty();
	while (*columns)
		drop_in((u8)(*columns++ - '1'));
}

int main(int argc, char **argv)
{
	unsigned r = 9, i;
	u8 k, n;
	int won, lost, over = 0;

	host_card = card;
	if (argc > 3)
		return run_script("/Applications/Four in a Row", argc, argv);

	/* 69 lines; 13 of them through the places in the middle; a game cannot be won before the 7th disc */
	rules_start();
	board_empty();
	for (i = k = 0; i < CELLS; i++)
		k = lines_many[i] > k ? lines_many[i] : k;
	CHECK(k == 13 && line_from[LINES - 1] && lines_many[0] == 3 && lines_many[17] == 13);
	{
		static const long ways[8] = { 7, 49, 343, 2401, 16807, 117649, 823536, 5673234 };

		for (i = 0; i < 8; i++)
			CHECK(count_ways((int)i + 1) == ways[i]);
	}
	CHECK(plays == 0 && balance == 0);

	/* the running balance is right in 300 random games, and taking back is exact */
	for (i = 0; i < 300; i++) {
		board_empty();
		while (plays < CELLS && won_line == NO_LINE) {
			r = r * 1103515245u + 12345u;
			k = (u8)((r >> 16) % WIDE);
			if (height[k] == HIGH)
				continue;
			drop_in(k);
			if (won_line == NO_LINE && balance != balance_plainly())
				break;
		}
		if (won_line == NO_LINE && plays < CELLS)
			CHECK(!"the balance is wrong");
		while (plays)
			lift_out();
		CHECK(balance == 0);
	}

	/* it takes a win, and from level 2 on it stops one */
	for (k = 1; k <= THINK_LEVELS; k++)
		for (i = 0; i < 20; i++) {
			set_game("112233");
			CHECK(think(k) == 3);
			set_game("414243");
			CHECK(think(k) == 3);
			if (k > 1) {
				set_game("1122337");            /* yellow must stop both in the fourth */
				CHECK(think(k) == 3);
				set_game("4142436");
				CHECK(think(k) == 3);
			}
		}
	/* two open ends cannot both be stopped: level 3 sees it coming and plays there first */
	set_game("4433");                               /* red to play: 2 or 5 makes three with both ends open */
	n = think(3);
	CHECK(n == 1 || n == 4);

	/* each level beats the one below it */
	chance_from(7);
	for (k = 2; k <= THINK_LEVELS; k++) {
		won = lost = 0;
		nodes = 0;
		for (i = 0; i < 100; i++) {
			n = i & 1 ? play(k, (u8)(k - 1)) : play((u8)(k - 1), k);
			won += n == (i & 1 ? RED : YELLOW);
			lost += n == (i & 1 ? YELLOW : RED);
		}
		printf("four: level %d wins %d and loses %d of 100 against level %d; at most %ld steps for a move\n", k, won, lost, k - 1, nodes);
		CHECK(won > 60 && lost < 30);
	}

	/* a child's game */
	host_forget_files();
	host_put_file("/System/names.txt", names);
	host_clear();
	prog_start("", 5);
	CHECK(state == AT_HOME && row == ROW_NEW && host_sees("Anna") && host_sees("Red, and start"));
	keys(ENTER);
	CHECK(state == AT_PICK && playing && cursor == 3 && host_sees("It is your turn"));
	keys(LEFT LEFT LEFT LEFT);
	CHECK(cursor == 6);
	keys(RIGHT);
	CHECK(cursor == 0);
	keys("5" DOWN);
	CHECK(state == AT_FALL && cell[4] == NOBODY);
	ticks(10);
	CHECK(cell[4] == RED && host_sees("The K2 thinks"));
	ticks(30);
	CHECK(state == AT_PICK && plays == 2 && turn_of() == RED);
	keys("h");
	CHECK(state == AT_PICK && tip == cursor && host_sees("Try this"));
	keys("t");
	CHECK(plays == 0 && state == AT_PICK);

	/* leaving keeps it, also while a disc falls; the next time it goes on */
	keys("1" ENTER BREAK);
	CHECK(state == AT_HOME && row == ROW_GO_ON && plays == 1 && prog_key(KEY_BREAK) == KIT_LEAVE);
	prog_start("", 6);
	CHECK(playing && row == ROW_GO_ON && plays == 1 && cell[0] == RED);
	keys(ENTER);
	ticks(30);
	CHECK(state == AT_PICK && plays == 2);

	/* winning, a full column, and taking the win back */
	host_put_file("/System/1-four.txt", "Four 1\nset 0 0 2 0 0\nwins 0 4 0 0\ngame 17171726\n");
	prog_start("", 6);
	keys(ENTER "1");
	CHECK(level == 2 && height[6] == 3 && height[0] == 3);
	keys(ENTER);
	ticks(12);
	CHECK(state == AT_OVER && winner == RED && host_sees("You win!") && wins[1] == 5 && !playing);
	ticks(40);
	CHECK(strstr(host_file_text("/System/1-four.txt"), "wins 0 5 0 0") && !strstr(host_file_text("/System/1-four.txt"), "game"));
	keys("t");
	CHECK(state == AT_PICK && playing && plays == 8);
	set_game("111111");
	keys("1" ENTER);
	CHECK(state == AT_PICK && host_sees("This one is full"));
	keys(RIGHT);
	CHECK(!host_sees("This one is full"));

	/* what a person may have done to the file */
	host_put_file("/System/1-four.txt", "Four 1\nset 7 7 9 9 9\nwins x\ngame 11111111\ngame 1212121\n");
	prog_start("", 6);
	CHECK(!playing && level == 1 && child == RED && !language && row == ROW_NEW && plays == 0);

	/* everything said fits its place */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = SAY_YOUR_TURN; i <= SAY_WON; i++)
			CHECK(strlen(say((u8)i)) <= PANEL_WIDE - (i == SAY_WON || i == SAY_THINKS ? 4 : 0));
		for (i = SAY_BACK; i <= SAY_OR; i++)
			CHECK(strlen(say((u8)i)) <= PANEL_WIDE - 6);
		CHECK(strlen(say(SAY_LEVEL)) < 10);
		for (i = 0; i < ROWS_HOME; i++) {
			static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAYERS, SAY_LEVEL, SAY_YOU, SAY_SOUND, SAY_GO_ON, SAY_NEW };

			CHECK(strlen(say(label[i])) < 17);
		}
		CHECK(strlen(say(SAY_ARROWS)) + strlen(say(SAY_MOVE)) + strlen(say(SAY_DROP)) + strlen(say(SAY_LEAVE)) + 2 + 3 + 9 + 11 + 6 < 80);
	}

	/* a monkey */
	host_wild = 0;
	host_forget_files();
	host_put_file("/System/names.txt", names);
	prog_start("", 3);
	for (i = 0; i < 60000; i++) {
		static const char some[] = UP DOWN LEFT RIGHT ENTER ENTER ENTER ENTER ENTER BREAK "th1234567";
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
		over += was != AT_OVER && state == AT_OVER;
		if (state > AT_OVER || plays > CELLS || cursor >= WIDE)
			break;
	}
	CHECK(i == 60000 && host_wild == 0 && over > 100);

	/* pictures for the documents, when asked */
	if (argc > 1) {
		host_put_file("/System/1-four.txt", "Four 1\nset 0 0 3 0 0\nwins 8 4 1 0\ngame 443543556623\n");
		host_clear();
		prog_start("", 6);
		host_picture("build/four-home.ppm");
		keys(ENTER "h");
		host_picture("build/four-hint.ppm");
		keys("2" ENTER);
		ticks(5);
		host_picture("build/four-falls.ppm");
		host_put_file("/System/1-four.txt", "Four 1\nset 1 0 2 0 0\nwins 8 4 1 0\ngame 4435235665472\n");
		prog_start("", 6);
		if (turn_of() != RED)
			lift_out();
		keys(ENTER);
		ticks(20);
		set_game("172737");
		draw_discs();
		keys("4" ENTER);
		ticks(17);
		host_picture("build/four-over.ppm");
	}
	CHECK_DONE("four");
}
