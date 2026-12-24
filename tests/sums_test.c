/* The game's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#include "../programs/sums/sums.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Sums", 1, 0 }, { 0, 0, 0 } };
static const char names[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
static int tunes_played[5];
void kit_tune(u8 which) { tunes_played[which]++; }

static void ticks(int n) { while (n--) prog_tick(); }
static void keys(const char *k) { for (; *k; k++) prog_key((u8)*k); }

#define UP      "\020"
#define DOWN    "\016"
#define LEFT    "\002"
#define RIGHT   "\006"
#define ENTER   "\015"
#define BREAK   "\003"
#define BS      "\010"

static void type(u16 n)                         /* digits() has one place for its text, and drawing uses it */
{
	char text[8];

	strcpy(text, digits(n));
	keys(text);
}

static u16 now_answer(void) { return answer_to(ask_kind[asked], ask_a[asked], ask_b[asked]); }

static void answer(int well)
{
	CHECK(state == AT_PLAY);
	type((u16)(well ? now_answer() : now_answer() == 1 ? 2 : 1));
	keys(ENTER);
	CHECK(state == (well ? AT_RIGHT : AT_WRONG));
}

static void to_row(u8 to) { while (row != to) keys(DOWN); }

int main(int argc, char **argv)
{
	unsigned r = 9, i, n;
	u8 k, hard, only;

	host_card = card;
	if (argc > 3)
		return run_script("/Applications/Sums", argc, argv);
	host_forget_files();
	host_clear();
	prog_start("/Applications/Sums", 1);
	CHECK(state == AT_HOME && host_sees("Sums") && host_sees("Plus") && row == ROW_START);

	/* every kind and level: whole numbers, never below zero, never impossible, and no more than the level says */
	for (k = 0; k < 4; k++)
		for (hard = 1; hard <= LEVELS; hard++)
			for (only = 0; only <= TABLE_MAX; only++) {
				static const u16 most[4] = { 10, 20, 100, 1000 };

				if (only == 1 || (only && k < TIMES))
					continue;
				kind = k;
				level[k] = hard;
				one_table = only;
				for (n = 0; n < 6000; n++) {
					u16 a, b, c;

					make(k);
					a = new_a;
					b = new_b;
					c = answer_to(k, a, b);
					if (!fair(k, a, b) || c < 1)
						break;
					if ((k == PLUS && c > most[hard - 1]) || (k == MINUS && a > most[hard - 1]))
						break;
					if (k == DIVIDE && (c * b != a || (only && b != only)))
						break;
					if (k == TIMES && only && b != only)
						break;
					if (k >= TIMES && !only && hard < 4 && (b > 10 || (k == TIMES && a > 10)))
						break;
				}
				CHECK(n == 6000);
				for (n = 0; n < 40; n++) {      /* ten different ones in a round */
					u8 x, y;

					fill_queue();
					for (x = 0; x < ROUND; x++)
						for (y = 0; y < x; y++)
							if (ask_a[x] == ask_a[y] && ask_b[x] == ask_b[y])
								goto twice;
				}
twice:
				CHECK(n == 40);
			}

	/* the drawing of a wrong answer: the steps add up, for every sort of sum, and stay on the screen */
	prog_start("", 5);
	for (i = 0; i < 4000; i++) {
		k = (u8)(i & 3);
		kind = k;
		level[k] = (u8)(1 + (i >> 2 & 3));
		one_table = 0;
		make(k);
		asked = 0;
		queued = 0;
		queue_new();
		state = AT_WRONG;
		draw_play();
		step_y = 0;
		draw_help();
		if (step_y > HINT_ROW)
			break;
	}
	CHECK(i == 4000 && host_wild == 0);

	/* a guest's round: right, wrong, mended */
	host_forget_files();
	prog_start("", 3);
	keys(ENTER);
	CHECK(state == AT_PLAY && host_sees("Level 1") && host_sees("Sum 1/10"));
	keys(ENTER BS "x");
	CHECK(state == AT_PLAY && !typed_n);
	keys("007");
	CHECK(typed == 7 && typed_n == 1);
	keys(BS);
	CHECK(typed_n == 0);
	keys("9999");
	CHECK(typed_n == room);
	keys(BS BS BS BS);
	answer(1);
	CHECK(tunes_played[TUNE_RIGHT] == 1 && !missed[0]);
	ticks(TICKS_A_SECOND);
	CHECK(asked == 1 && state == AT_PLAY);
	answer(0);
	CHECK(host_sees("Not quite") && queued == 11 && ask_a[10] == ask_a[1] && ask_b[10] == ask_b[1] && agains == 1);
	ticks(500);
	CHECK(state == AT_WRONG);                       /* it waits to be looked at */
	keys(ENTER);
	while (state != AT_END) {
		answer(1);
		keys(ENTER);
	}
	CHECK(host_sees("Right the first time: 9") && host_sees("To practise:") && went_up && level[PLUS] == 2);
	CHECK(agains == 1 && !host_file_text("/System/1-sums.txt"));
	keys(ENTER);
	CHECK(state == AT_HOME && prog_key(KEY_BREAK) == KIT_LEAVE);

	/* a child's: the tables fill in, a wrong one comes back in the next game */
	host_put_file("/System/names.txt", names);
	prog_start("", 77);
	CHECK(host_sees("Anna"));
	to_row(ROW_KIND);
	keys(RIGHT RIGHT);
	CHECK(kind == TIMES && host_sees("No, by the level"));
	to_row(ROW_TABLE);
	keys(RIGHT);
	CHECK(one_table == 2);
	keys(LEFT);
	CHECK(one_table == 0);
	keys(LEFT LEFT LEFT LEFT LEFT LEFT);
	CHECK(one_table == 7);
	to_row(ROW_CLOCK);
	keys(ENTER);
	CHECK(clock_on);
	to_row(ROW_START);
	keys(ENTER);
	CHECK(host_sees("One table 7"));
	ticks(40);
	{
		u16 a = ask_a[0], b = ask_b[0];

		answer(0);
		CHECK(table[place(a, b)] == TO_PRACTISE && table[place(b, a)] == TO_PRACTISE);
		keys(ENTER);
		answer(1);
		CHECK(table[place(ask_a[1], 7)] == NEARLY && table[place(7, ask_a[1])] == NEARLY);
		keys(BREAK);
		CHECK(state == AT_HOME && host_file_text("/System/1-sums.txt"));
		prog_start("", 78);
		CHECK(kind == TIMES && one_table == 7 && clock_on && agains == 1 && table[place(a, b)] == TO_PRACTISE);
		keys(ENTER);
		CHECK(ask_a[0] == a && ask_b[0] == b);
		for (i = 0; state != AT_END; i++) {
			answer(1);
			keys(ENTER);
		}
		CHECK(i == 10 && !agains && !went_up && level[TIMES] == 1 && host_sees("Seconds for a sum: 0") && host_sees("Well done!") == 0);
	}
	host_put_file("/System/names.txt", "Forge names 1\nnow 2\n1 0 Anna\n2 6 Boris\n");
	prog_start("", 5);                              /* the other child starts afresh */
	CHECK(host_sees("Boris") && kind == PLUS && !agains && !table[place(7, 7)]);

	/* the longest file there can be fits */
	for (i = 0; i < KINDS; i++)
		level[i] = 4;
	for (i = 0; i < AGAIN_MAX; i++)
		again_add(MINUS, (u16)(1000 - i), (u16)(900 - i));
	kind = MIX;
	one_table = 12;
	clock_on = quiet = language = 1;
	for (i = 0; i < 144; i++)
		table[i] = (u8)(i % 4);
	save_progress();
	CHECK(note_at < READ_ROOM - 1);
	prog_start("", 5);
	CHECK(agains == AGAIN_MAX && again_a[5] == 995 && again_b[5] == 895 && one_table == 12 && language == 1 && quiet && kind == MIX);
	for (i = 0; i < 144 && table[i] == i % 4; i++)
		;
	CHECK(i == 144);

	/* what a person may have done to the file */
	host_put_file("/System/2-sums.txt", "Sums 1\nwords 7\nwith 9\nlevel 3 x\ntable 1\ntables 5zz\nagain 3 7 2 0 5 5\nagain 1 5 9\nagain 2 3 4 9 9 9\nclock");
	prog_start("", 5);
	CHECK(state == AT_HOME && language == 0 && kind == PLUS && level[PLUS] == 3 && level[MINUS] == 1 && !one_table && clock_on);
	CHECK(agains == 1 && again_kind[0] == TIMES && table[0] == 1 && table[1] == 1 && table[2] == 0);

	/* everything said fits its place, in every language */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = 0; i < SAYS; i++)
			CHECK(strlen(say((u8)i)) <= 42);
		CHECK(strlen(say(SAY_ARROWS)) + strlen(say(SAY_MOVE)) + strlen(say(SAY_CHOOSE)) + strlen(say(SAY_LEAVE)) + 2 + 3 + 9 + 11 + 6 < 80);
		CHECK(strlen(say(SAY_NUMBERS)) + strlen(say(SAY_READY)) + strlen(say(SAY_LEAVE)) + 2 + 6 + 9 + 11 + 6 < 80);
		CHECK(strlen(say(SAY_NEW)) + strlen(say(SAY_AGAIN)) + strlen(say(SAY_NEARLY)) + strlen(say(SAY_KNOWN)) + 6 + 4 * 7 < 80);
		CHECK(strlen(say(SAY_TITLE)) + 4 + KID_LETTERS < 33 && strlen(say(SAY_TABLE)) < 20);
	}
	language = 0;

	/* a monkey */
	host_wild = 0;
	prog_start("", 3);
	for (i = 0; i < 150000; i++) {
		static const char some[] = UP DOWN LEFT RIGHT ENTER ENTER ENTER ENTER BREAK "0123456789" BS;
		u8 key;

		r = r * 1103515245u + 12345u;
		key = (u8)some[(r >> 19) % (sizeof some - 1)];
		if (key == KEY_BREAK && (r >> 12 & 7))
			key = KEY_ENTER;
		if (state == AT_PLAY && (r >> 9 & 3) == 1) {
			while (typed_n)
				keys(BS);
			type(now_answer());
			key = KEY_ENTER;
		}
		prog_key(key);
		ticks((int)(r >> 28));
		if (state > AT_TABLES || queued > QUEUE_MAX || agains > AGAIN_MAX || level[kind] > LEVELS || one_table > 12 || one_table == 1)
			break;
	}
	CHECK(i == 150000 && host_wild == 0);

	/* pictures for the documents, when asked */
	if (argc > 1) {
		host_forget_files();
		host_put_file("/System/names.txt", names);
		host_clear();
		prog_start("", 21);
		kind = TIMES;
		level[TIMES] = 3;
		draw_home();
		host_picture("build/sums-home.ppm");
		keys(ENTER);
		for (i = 0; i < 3; i++) {
			answer(i != 1);
			keys(ENTER);
		}
		ask_a[asked] = 7;
		ask_b[asked] = 8;
		ask();
		keys("5");
		host_picture("build/sums-play.ppm");
		keys("4" ENTER);
		host_picture("build/sums-times.ppm");
		keys(BREAK);
		kind = PLUS;
		level[PLUS] = 4;
		keys(ENTER);
		ask_a[0] = 345;
		ask_b[0] = 278;
		ask();
		keys("613" ENTER);
		host_picture("build/sums-plus.ppm");
		keys(BREAK);
		language = 1;
		level[PLUS] = 2;
		keys(ENTER);
		ask_a[0] = 7;
		ask_b[0] = 8;
		ask();
		keys("16" ENTER);
		host_picture("build/sums-dots.ppm");
		while (state != AT_END) {
			if (state == AT_PLAY)
				answer(asked % 3 != 1);
			keys(ENTER);
		}
		host_picture("build/sums-end.ppm");
		for (i = 0; i < 144; i++) {
			unsigned a = i / 12 + 1, b = i % 12 + 1, big = a > b ? a : b;

			table[i] = (u8)(big <= 5 || a == 10 || b == 10 ? KNOWN : big <= 7 ? NEARLY : big == 8 && (a + b) % 3 == 0 ? TO_PRACTISE : NOT_YET);
		}
		language = 0;
		go_home();
		to_row(ROW_TABLES);
		keys(ENTER);
		host_picture("build/sums-tables.ppm");
	}
	CHECK_DONE("sums");
}
