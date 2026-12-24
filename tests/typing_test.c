/* The program's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#include "../programs/typing/typing.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Typing", 1, 0 }, { 0, 0, 0 } };
static const char names[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
void kit_tune(u8 which) { (void)which; }

static void wait_ticks(int n) { while (n--) prog_tick(); }
static void keys(const char *k) { for (; *k; k++) prog_key((u8)*k); }

#define UP      "\020"
#define DOWN    "\016"
#define LEFT    "\002"
#define RIGHT   "\006"
#define ENTER   "\015"
#define BREAK   "\003"
#define BS      "\010"

static u8 key_that_types(u8 letter)             /* by trying them all */
{
	int k, found = 0, n = 0;

	for (k = ' '; k < 127; k++)
		if (typed_letter((u8)k) == letter) {
			found = k;
			n++;
		}
	if (n != 1)
		printf("letter %d, board %d: %d keys\n", letter, board, n);
	CHECK(n == 1);
	return (u8)found;
}

static void type_it(int slow)                   /* the whole lesson */
{
	while (state == AT_TYPE) {
		prog_key(key_that_types((u8)text[line][at]));
		wait_ticks(slow);
	}
}

int main(int argc, char **argv)
{
	unsigned r = 9, i;
	u8 k, n;
	int floods = 0, ends = 0;

	host_card = card;
	if (argc > 3)
		return run_script("/Applications/Typing", argc, argv);

	host_forget_files();
	host_put_file("/System/names.txt", names);
	host_clear();
	prog_start("", 5);
	CHECK(state == AT_HOME && row == ROW_START && host_sees("Anna") && host_sees("1   F J"));

	/* every lesson of every board, many times: each letter has a key that is learned, and lines fit */
	for (i = 0; i < 6000; i++) {
		int total = 0, used = 0;

		language = i % 3 != 0;
		bulgarian = i % 3 == 2 ? BDS : PHONETIC;
		set_board();
		lesson[board] = (u8)(i / 3 % lessons(board));
		make_lines();
		CHECK(lines >= 4 && lines <= LINES);
		for (k = 0; k < lines; k++) {
			n = (u8)strlen(text[k]);
			total += n;
			CHECK(n > 2 && n <= LINE_MOST && text[k][0] != ' ' && text[k][n - 1] != ' ');
			for (n = 0; text[k][n]; n++) {
				u8 c = (u8)text[k][n], key = key_for(c);

				CHECK(c == ' ' || (key != NONE && (learned[key] || c == '.')));
				if (c != ' ')
					key_that_types(c);
				for (int f = 0; f < fresh_many; f++)
					used += c == fresh[f];
			}
		}
		CHECK(total >= 40);
		if (lesson[board] + 2 < lessons(board))
			CHECK(fresh_many >= 1 && used >= 10);
		else
			CHECK(!fresh_many);
	}
	for (i = 0; i < BULGARIAN_SENTENCES; i++) {     /* all of them on the phonetic keys */
		language = 1;
		bulgarian = PHONETIC;
		set_board();
		for (k = 0; bulgarian_sentences[i][k]; k++)
			CHECK(bulgarian_sentences[i][k] == ' ' || key_for((u8)bulgarian_sentences[i][k]) != NONE);
	}
	bulgarian = BDS;
	set_board();
	for (i = 0; i < BULGARIAN_WORDS; i++)           /* and every word on the typewriter's */
		for (k = 0; bulgarian_words[i][k]; k++)
			CHECK(key_for((u8)bulgarian_words[i][k]) != NONE);
	CHECK(finger_of(find_in(key_plain, 'f')) == 3 && finger_of(find_in(key_plain, 'j')) == 4 && finger_of(find_in(key_plain, 'p')) == 7
		&& finger_of(find_in(key_plain, 'z')) == 0 && finger_of(find_in(key_plain, 'm')) == 4 && finger_of(find_in(key_plain, ',')) == 5);

	/* the first lesson, without a mistake: three stars, the next lesson, and it is kept */
	host_forget_files();
	host_put_file("/System/names.txt", names);
	prog_start("", 5);
	keys(ENTER);
	CHECK(state == AT_TYPE && !strcmp(text[0], "fff jjj fjf jfj") && host_sees("Mistakes"));
	wait_ticks(200);
	CHECK(ticks == 0);
	type_it(5);                                     /* three letters a second */
	CHECK(state == AT_END && stars == 3 && speed > 170 && speed <= 190 && lesson[0] == 1 && host_sees("%"));
	CHECK(strstr(host_file_text("/System/1-typing.txt"), "lesson 1 0 0"));
	keys(BS);
	CHECK(state == AT_TYPE && lesson[0] == 0);
	/* many mistakes: one star, and the same lesson again */
	for (i = 0; i < 40; i++)
		keys("q");
	CHECK(mistakes == 40 && at == 0 && line == 0);
	type_it(1);
	CHECK(state == AT_END && stars == 1 && lesson[0] == 0 && host_sees("A little slower") == 0);
	keys(ENTER BREAK);
	CHECK(state == AT_HOME && prog_key(KEY_BREAK) == KIT_LEAVE);

	/* to the end and round again, on each board, in capitals too */
	for (n = 0; n < BOARDS; n++) {
		language = n != 0;
		if (n)
			bulgarian = n;
		set_board();
		lesson[board] = 0;
		for (i = 0; i < lessons(board); i++) {
			CHECK(lesson[board] == i);
			start_lesson();
			type_it(2);
			CHECK(state == AT_END && stars == 3);
		}
		CHECK(lesson[board] == 0);
	}

	/* letters fall: who types them all goes on, who does not loses five hearts */
	host_put_file("/System/1-typing.txt", "Typing 1\n");
	prog_start("", 7);
	keys(UP ENTER);
	CHECK(state == AT_RAIN && hearts == 5);
	for (i = 0; i < 4000 && state == AT_RAIN && points < 90; i++) {
		prog_tick();
		if (i % 5 == 0)
			for (k = 0; k < DROPS; k++)
				if (drop_letter[k]) {
					prog_key(key_that_types(drop_letter[k]));
					break;
				}
	}
	CHECK(state == AT_RAIN && points == 90 && hearts == 5);
	wait_ticks(3000);
	CHECK(state == AT_FLOOD && most_points[0] == 90 && host_sees("Points"));
	CHECK(strstr(host_file_text("/System/1-typing.txt"), "points 90 0 0"));

	/* what a person may have done to the file */
	host_put_file("/System/1-typing.txt", "Typing 1\nset 9 9 9\nlesson 99 17 18\nfastest 900 x\npoints\nfoo");
	prog_start("", 6);
	CHECK(!language && bulgarian == PHONETIC && !quiet && !lesson[0] && lesson[1] == 17 && !lesson[2] && !fastest[0]);

	/* everything said fits its place */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = 0; i < ROWS_HOME; i++) {
			static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_LETTERS, SAY_LESSON, SAY_SOUND, SAY_RAIN, SAY_START };

			CHECK(strlen(say(label[i])) < 17);
		}
		CHECK(strlen(say(SAY_MISTAKES)) < 13 && strlen(say(SAY_POINTS)) < 8 && strlen(say(SAY_BEST)) < 12 && strlen(say(SAY_MINUTE)) < 27);
		CHECK(strlen(say(SAY_NEXT)) + strlen(say(SAY_AGAIN)) + strlen(say(SAY_LEAVE)) + 2 + 9 + 5 + 11 + 6 < 80);
		CHECK(strlen(say(SAY_OVER)) <= 12);
	}

	/* a monkey */
	host_wild = 0;
	host_forget_files();
	host_put_file("/System/names.txt", names);
	prog_start("", 3);
	for (i = 0; i < 200000; i++) {
		static const char some[] = UP DOWN LEFT RIGHT ENTER ENTER ENTER BS BREAK " azQ;";
		u8 key, was = state;

		r = r * 1103515245u + 12345u;
		key = (u8)some[(r >> 19) % (sizeof some - 1)];
		if (key == KEY_BREAK && (r >> 9 & 15))
			key = KEY_ENTER;
		if (state == AT_TYPE && (r >> 13 & 3))
			key = key_that_types((u8)text[line][at]);
		prog_key(key);
		wait_ticks((int)(r >> 28));
		floods += was == AT_RAIN && state == AT_FLOOD;
		ends += was == AT_TYPE && state == AT_END;
		if (state > AT_FLOOD || (state == AT_TYPE && line >= lines) || lesson[board] >= lessons(board))
			break;
	}
	CHECK(i == 200000 && host_wild == 0 && floods > 20 && ends > 20);

	/* pictures for the documents, when asked */
	if (argc > 1) {
		host_put_file("/System/1-typing.txt", "Typing 1\nset 0 1 0\nlesson 5 16 17\nfastest 60 0 0\npoints 24 0 0\n");
		host_clear();
		prog_start("", 6);
		host_picture("build/typing-home.ppm");
		keys(ENTER);
		for (i = 0; i < 21; i++)
			prog_key(key_that_types((u8)text[line][at]));
		host_picture("build/typing-lesson.ppm");
		type_it(8);
		host_picture("build/typing-end.ppm");
		keys(BREAK UP ENTER);
		row = ROW_START;
		points = 14;
		for (i = 0; i < 160; i++)
			prog_tick();
		host_picture("build/typing-rain.ppm");
		keys(BREAK);
		language = 1;
		bulgarian = BDS;
		set_board();
		start_lesson();
		host_picture("build/typing-bulgarian.ppm");
	}
	CHECK_DONE("typing");
}
