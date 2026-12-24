/* The game's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#include "../programs/memory/memory.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Memory", 1, 0 }, { 0, 0, 0 } };
static const char names[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
void kit_tune(u8 which) { (void)which; }

static void ticks(int n) { while (n--) prog_tick(); }
static void keys(const char *k) { for (; *k; k++) prog_key((u8)*k); }

#define UP_     "\020"
#define DOWN_   "\016"
#define LEFT_   "\002"
#define RIGHT_  "\006"
#define ENTER   "\015"
#define BREAK   "\003"

static u8 mate(u8 n)
{
	u8 i;

	for (i = 0; i < cards; i++)
		if (i != n && pair[i] == pair[n])
			return i;
	return NONE;
}

static void go_to(u8 n)                         /* with the arrows alone */
{
	int i;

	for (i = 0; i < 60 && cursor != n; i++) {
		if (line_of(cursor) != line_of(n))
			prog_key(line_of(cursor) < line_of(n) ? KEY_DOWN : KEY_UP);
		if (cursor != n && column(cursor) != column(n))
			prog_key(column(cursor) < column(n) ? KEY_RIGHT : KEY_LEFT);
	}
	CHECK(cursor == n);
}

static u8 first_down(void)
{
	u8 i;

	for (i = 0; i < cards && lies[i] != DOWN; i++)
		;
	return i;
}

static int right_table(void)                    /* every pair is there twice, with both halves, and no two are alike */
{
	int i, k, n;

	for (i = 0; i < cards / 2; i++) {
		for (k = n = 0; k < cards; k++)
			if (pair[k] == i)
				n += half[k] ? 100 : 1;
		if (n != 101)
			return 0;
		for (k = 0; k < i; k++)
			if (value[k] == value[i])
				return 0;
		if (shows == SHOW_SUMS && (first_part[i] < 1 || first_part[i] > 9 || value[i] - first_part[i] < 1 || value[i] - first_part[i] > 9))
			return 0;
	}
	return 1;
}

/* The K2 alone at a table of 20: how many tries it needs, on average. */
static int k2_tries(u8 how)
{
	int i, all = 0;

	players = PLAY_K2;
	level = how;
	many = 1;
	for (i = 0; i < 60; i++) {
		start_game();
		while (state != AT_OVER) {
			who = 1;
			prog_tick();
		}
		all += tries;
	}
	return all / 60;
}

int main(int argc, char **argv)
{
	unsigned r = 9, i;
	u8 k, n;
	int won[3], over = 0;

	host_card = card;
	if (argc > 3)
		return run_script("/Applications/Memory", argc, argv);

	host_forget_files();
	host_put_file("/System/names.txt", names);
	host_clear();
	prog_start("", 5);
	CHECK(state == AT_HOME && row == ROW_START && host_sees("Anna") && host_sees("Pictures"));

	/* every way to deal, often */
	for (i = 0; i < 1800; i++) {
		language = i & 1;
		shows = (u8)(i / 2 % 3);
		many = (u8)(i / 6 % 3);
		cards = (u8)(wide_of[many] * high_of[many]);
		deal();
		CHECK(right_table());
		if (shows == SHOW_LETTERS)
			for (k = 0; k < cards / 2; k++)
				CHECK(language ? value[k] >= 192 && value[k] < 217 && value[k] != 201
					: value[k] >= 'A' && value[k] <= 'Z' && value[k] != 'I' && value[k] != 'L');
	}

	/* a child alone, who knows everything: six tries, and the first best */
	host_clear();
	prog_start("", 5);
	keys(ENTER);
	CHECK(state == AT_FIRST && cards == 12 && left == 6 && host_sees("Tries"));
	for (k = 0; k < 6; k++) {
		n = first_down();
		go_to(n);
		keys(ENTER);
		CHECK(state == AT_SECOND && lies[n] == UP);
		keys(ENTER);                            /* the same card again: nothing */
		CHECK(state == AT_SECOND);
		go_to(mate(n));
		keys(ENTER);
		CHECK(lies[n] == TAKEN && lies[mate(n)] == TAKEN);
	}
	CHECK(state == AT_OVER && tries == 6 && best[0] == 6 && host_sees("Your best so far!"));
	CHECK(strstr(host_file_text("/System/1-memory.txt"), "best 6 0 0"));

	/* two that do not belong together are seen for a while, and turned back */
	keys(ENTER);
	CHECK(state == AT_FIRST && tries == 0);
	keys(ENTER);
	for (n = 1; n == mate(0); n++)
		;
	go_to(n);
	keys(ENTER);
	CHECK(state == AT_LOOK && lies[0] == UP && lies[n] == UP && tries == 1);
	keys(ENTER RIGHT_ ENTER);
	CHECK(state == AT_LOOK);
	ticks(TICKS_A_SECOND * 2 + 1);
	CHECK(state == AT_FIRST && lies[0] == DOWN && lies[n] == DOWN);
	keys(BREAK);
	CHECK(state == AT_HOME && prog_key(KEY_BREAK) == KIT_LEAVE);

	/* two players: who finds a pair goes on, who does not gives the turn away */
	prog_start("", 8);
	CHECK(best[0] == 6);
	players = PLAY_TWO;
	keys(ENTER);
	CHECK(who == 0 && host_sees("Player 2"));
	n = mate(0);
	keys(ENTER);
	go_to(n);
	keys(ENTER);
	CHECK(who == 0 && got[0] == 1);
	n = first_down();
	go_to(n);
	keys(ENTER);
	for (k = 0; lies[k] != DOWN || k == mate(n); k++)
		;
	go_to(k);
	keys(ENTER);
	ticks(TICKS_A_SECOND * 2 + 1);
	CHECK(who == 1 && got[0] == 1 && got[1] == 0);

	/* the better the K2 remembers, the fewer tries it needs; and it does not look at what it has not seen */
	for (k = 0; k < 3; k++)
		won[k] = k2_tries(k);
	printf("memory: the K2 needs %d, %d and %d tries for 10 pairs\n", won[0], won[1], won[2]);
	CHECK(won[0] > won[1] + 2 && won[1] > won[2] + 1);
	start_game();
	who = 1;
	for (i = k = 0; i < 300; i++) {
		static u8 seen[CARDS_MOST];

		memset(known, 0, sizeof known);
		memset(lies, DOWN, sizeof lies);
		state = AT_FIRST;
		one = other = NONE;
		k2_turn();
		seen[one]++;
		memset(known, 0, sizeof known);
		k2_turn();
		k += state == AT_FIRST || state == AT_OVER;     /* a pair by luck: 1 in 19 */
		left = 9;
	}
	CHECK(k > 3 && k < 35);

	/* what a person may have done to the file */
	host_put_file("/System/1-memory.txt", "Memory 1\nset 9 9 9 9 9 9\nbest 700 x\nset\nfoo");
	prog_start("", 6);
	CHECK(!language && !players && !level && !many && !shows && !quiet && !best[0]);

	/* everything said fits its place */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = SAY_LANGUAGE; i <= SAY_START; i++)
			CHECK(strlen(say((u8)i)) < 40);
		for (i = 0; i < ROWS_HOME; i++) {
			static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAYERS, SAY_LEVEL, SAY_CARDS, SAY_SHOWS, SAY_SOUND, SAY_START };

			CHECK(strlen(say(label[i])) < 17);
		}
		for (i = SAY_PLAYER_1; i <= SAY_THE_K2; i++)
			CHECK(strlen(say((u8)i)) < 17);
		CHECK(strlen(say(SAY_TRIES)) < 10 && strlen(say(SAY_BEST)) < 12);
		for (i = SAY_DONE; i <= SAY_DRAW; i++)
			CHECK(strlen(say((u8)i)) <= 64);
		CHECK(strlen(say(SAY_ARROWS)) + strlen(say(SAY_MOVE)) + strlen(say(SAY_TURN)) + strlen(say(SAY_LEAVE)) + 2 + 3 + 9 + 11 + 6 < 80);
	}

	/* a monkey */
	host_wild = 0;
	host_forget_files();
	host_put_file("/System/names.txt", names);
	prog_start("", 3);
	for (i = 0; i < 200000; i++) {
		static const char some[] = UP_ DOWN_ LEFT_ RIGHT_ UP_ DOWN_ LEFT_ RIGHT_ ENTER ENTER ENTER " " BREAK "x";
		u8 key, was = state;

		r = r * 1103515245u + 12345u;
		key = (u8)some[(r >> 19) % (sizeof some - 1)];
		if (key == KEY_BREAK && (r >> 9 & 31))
			key = KEY_ENTER;
		prog_key(key);
		ticks((int)(r >> 29));
		over += was != AT_OVER && state == AT_OVER;
		if (state > AT_OVER || (state != AT_HOME && state != AT_OVER && (cursor >= cards || lies[cursor] == TAKEN)))
			break;
	}
	CHECK(i == 200000 && host_wild == 0 && over > 100);

	/* pictures for the documents, when asked */
	if (argc > 1) {
		for (k = 0; k < 4; k++) {
			static const char *const file[4] = { "build/memory-pictures.ppm", "build/memory-letters.ppm", "build/memory-sums.ppm", "build/memory-over.ppm" };

			host_put_file("/System/1-memory.txt", "Memory 1\nset 0 0 1 1 0 0\nbest 9 14 0\n");
			host_clear();
			prog_start("", (u16)(6 + k));
			if (!k)
				host_picture("build/memory-home.ppm");
			language = k == 1;
			shows = k == 3 ? 0 : k;
			many = k == 0 ? 2 : k == 3 ? 0 : 1;
			players = k == 0 ? PLAY_ONE : k == 1 ? PLAY_TWO : PLAY_K2;
			start_game();
			for (i = 0; i < (k == 3 ? 6 : 3); i++) {
				n = first_down();
				turn_card(n);
				turn_card(mate(n));
			}
			if (k != 3) {
				n = (u8)(cards - 3);
				while (lies[n] != DOWN)
					n--;
				turn_card(n);
				for (i = cards / 2; lies[i] != DOWN || i == mate(n); i++)
					;
				turn_card((u8)i);
			}
			host_picture(file[k]);
		}
	}
	CHECK_DONE("memory");
}
