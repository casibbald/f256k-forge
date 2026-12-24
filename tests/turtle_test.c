/* The program's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#define PROG_IDLE
#include "../programs/turtle/turtle.c"
#include "../programs/turtle/logo.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

static const struct host_file card[] = { { "/Applications", 1, 0 }, { "/Applications/Turtle", 1, 0 }, { 0, 0, 0 } };
static const char names_file_text[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
void kit_tune(u8 which) { (void)which; }

static void idle(void) { int n = 0; while (n++ < 200000 && prog_idle()) ; }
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

static u8 kept_page[240][320];
static void keep_page(void) { memcpy(kept_page, host_page, sizeof kept_page); }
static int  same_page(void) { return !memcmp(kept_page, host_page, sizeof kept_page); }
static int  ink(void) { int n = 0, x, y; for (y = 0; y < 240; y++) for (x = 0; x < 320; x++) n += host_page[y][x] > PAGE_WHITE; return n; }

/* An order, whatever letters it has, done at once. */
static void give(const char *order)
{
	join(line, order);
	line_n = line_at = text_length(line);
	speed = 3;
	do_line();
	idle();
	speed = 3;
}

static void teach(const char *body)
{
	join(text, body);
	text_n = text_length(text);
	state = AT_EDIT;
	warned = 0;
	end_edit();
}

static int is_wrong(const char *order, u8 what, u8 at)
{
	int well;

	give("clear");
	give(order);
	well = state == AT_LINE && wrong == what && wrong_at == at && line_at == at && !strcmp(line, order);
	if (!well)
		printf("  \"%s\": %s at %d\n", order, wrong ? say(wrong) : "nothing", wrong_at);
	keys(BREAK ENTER);
	return well;
}

static int dot(int x, int y) { return host_page[MIDDLE_Y - y][MIDDLE_X + x]; }

int main(int argc, char **argv)
{
	unsigned r = 9, i;
	u8 k;

	host_card = card;
	if (argc > 3)
		return run_script("/Applications/Turtle", argc, argv);

	host_forget_files();
	host_clear();
	prog_start("", 7);
	CHECK(state == AT_HOME && host_sees("Pictures to copy") && !host_page_on);
	keys(ENTER);
	CHECK(state == AT_LINE && host_page_on && host_sees("Type an order") && ink() == 0);

	/* typed, walked slowly: 50 dots and the first */
	keys("forward 50" ENTER);
	CHECK(state == AT_RUN);
	ticks(2);
	CHECK(state == AT_RUN && ink() > 20 && ink() < 45);
	ticks(10);
	CHECK(state == AT_LINE && ink() == 51 && dot(0, 50) == 2 && dot(0, 0) == 2 && line_n == 0);
	keys("right 90 fd 30" ENTER);
	ticks(20);
	CHECK(ink() == 81 && dot(30, 50) == 2);
	keys(UP);
	CHECK(!strcmp(line, "right 90 fd 30"));
	keys(UP);
	CHECK(!strcmp(line, "forward 50"));
	keys(DOWN DOWN);
	CHECK(line_n == 0);
	keys("aab" LEFT BS LEFT RIGHT "x");
	CHECK(!strcmp(line, "axb"));
	keys(BREAK);
	CHECK(state == AT_HOME && !host_page_on);
	keys(ENTER);
	CHECK(host_page_on && ink() == 81);             /* the drawing is still there */

	/* it comes back to where it began: every closed figure, at every size */
	for (i = 3; i <= 12; i++) {
		char order[80];

		if (360 % i)
			continue;
		snprintf(order, sizeof order, "clear repeat %u [forward %u right %u]", i, 200 / i, 360 / i);
		give(order);
		CHECK(state == AT_LINE && !wrong && dot_x == MIDDLE_X && dot_y == MIDDLE_Y && heading == 0);
	}
	give("clear penup forward 40 pendown width 3 colour red back 1");
	CHECK(ink() == 12 && dot(0, 40) == 3);
	give("clear repeat 3 [colour count forward 10]");
	CHECK(dot(0, 5) == 2 && dot(0, 15) == 3 && dot(0, 25) == 4);
	give("clear colour white forward 10");
	CHECK(ink() == 0);

	/* numbers */
	give("clear let a 2 + 3 * 4 - 6 / 2 let b (2 + 3) * -4 let c a > b");
	CHECK(name_value[name_find("a")] == 11 && name_value[name_find("b")] == -20 && name_value[name_find("c")] == 1);
	give("let a 0 repeat 5 [if count > 3 [let a a + 1] else [let a a + 10]]");
	CHECK(name_value[name_find("a")] == 32);
	give("let a 0 repeat 5 [if count > 3 [stop] let a a + 1]");
	CHECK(name_value[name_find("a")] == 3);
	give("let a 0 repeat 99 [let r random 6 if (r<1)+(r>6) [let a 1]]");
	CHECK(name_value[name_find("a")] == 0);
	give("let a 0 repeat 0 [let a 1] if 0 [let a 2]");
	CHECK(name_value[name_find("a")] == 0 && !wrong);

	/* mistakes, each at its place */
	CHECK(is_wrong("forward", SAY_E_NUMBER, 7));
	CHECK(is_wrong("foward 50", SAY_E_WORD, 0));
	CHECK(is_wrong("forward fifty", SAY_E_WORD, 8));
	CHECK(is_wrong("forward right 90", SAY_E_NUMBER, 8));
	CHECK(is_wrong("50", SAY_E_ORDER, 0));
	CHECK(is_wrong("repeat 4 forward 50", SAY_E_BLOCK, 9));
	CHECK(is_wrong("repeat 4 [forward 50", SAY_E_CLOSE, 9));
	CHECK(is_wrong("forward 50 ]", SAY_E_OPEN, 11));
	CHECK(is_wrong("repeat 4 (forward 5]", SAY_E_CLOSE, 9));
	CHECK(is_wrong("forward 99999", SAY_E_BIG, 8));
	CHECK(is_wrong("forward 300 * 300", SAY_E_BIG, 12));
	CHECK(is_wrong("forward 5 / 0", SAY_E_ZERO, 10));
	CHECK(is_wrong("right 90 repeat 9 [forward 900]", SAY_E_FAR, 19));
	CHECK(is_wrong("forward 5 % 2", SAY_E_SIGN, 10));
	CHECK(is_wrong("let 5", SAY_E_NAME, 4));
	CHECK(is_wrong("let red 5", SAY_E_TAKEN, 4));
	CHECK(is_wrong("edit nothing", SAY_E_WORD, 5));
	CHECK(is_wrong("forget", SAY_E_NAME, 6));

	/* a word, written in the editor, used, mended, kept */
	host_put_file("/System/names.txt", names_file_text);
	prog_start("", 7);
	keys(ENTER "to square size" ENTER);
	CHECK(state == AT_EDIT && host_sees("to square size"));
	keys("repeat 4 [forward size right 90" ENTER BREAK);
	CHECK(state == AT_EDIT && host_sees("never closed") && text[text_at] == '[');
	while (text[text_at])
		keys(RIGHT);
	keys("]" ENTER "end" ENTER);
	CHECK(state == AT_LINE && host_sees("I know a new word: square") && !strcmp(word_text[0], "to square size\nrepeat 4 [forward size right 90]"));
	CHECK(!strcmp(host_file_text("/Projects/1-Anna-turtle.txt"), "to square size\nrepeat 4 [forward size right 90]\nend\n\n"));
	give("clear square 20 square 40");
	CHECK(!wrong && ink() == 4 * 40 + 2 * 20 - 1 && !name_has[name_find("size")]);
	CHECK(is_wrong("square", SAY_E_NUMBER, 6));
	teach("to flower\nrepeat 6 [square 30 right 60]");
	give("clear flower");
	CHECK(!wrong && ink() > 400);
	teach("to bad\nforward 5\nfoward 9");
	give("bad");
	CHECK(wrong == SAY_E_WORD && host_sees("In the word bad: I do not know this word: foward"));
	teach("to bad\nforward 5");
	give("clear bad");
	CHECK(!wrong && ink() == 6);
	give("words");
	CHECK(state == AT_OVER && host_sees("to square size") && host_sees("to flower") && host_sees("to bad"));
	keys(" ");
	CHECK(state == AT_LINE);
	give("forget bad");
	CHECK(word_find("to bad") == NAME_NONE && !strstr(host_file_text("/Projects/1-Anna-turtle.txt"), "bad"));
	teach("to forward");
	CHECK(state == AT_EDIT && wrong == SAY_E_TAKEN);
	keys(BREAK);
	CHECK(state == AT_LINE);

	/* round and round: at the end of a word for ever, elsewhere only so deep; RUN STOP always stops it */
	teach("to spiral n\nforward n right 89\nif n > 90 [stop]\nspiral n + 1");
	give("clear spiral 1");
	CHECK(!wrong && ink() > 3000 && state == AT_LINE);
	teach("to round\nforward 1 right 1\nround");
	speed = 1;
	keys("round" ENTER);
	ticks(3000);
	CHECK(state == AT_RUN && !wrong);
	keys(BREAK);
	CHECK(state == AT_LINE && host_sees("Stopped"));
	teach("to deep n\ndeep n + 1\nforward 1");
	give("deep 1");
	CHECK(wrong == SAY_E_DEEP && !frames && !name_has[name_find("n")]);
	teach("to tree n\nif n < 4 [stop]\nforward n left 30 tree n * 2 / 3 right 60 tree n * 2 / 3 left 30 back n");
	give("clear tree 45");
	CHECK(!wrong && dot_x == MIDDLE_X && dot_y == MIDDLE_Y && ink() > 300);

	/* the next time, they are all still there; and in Bulgarian, typed on the phonetic keys */
	prog_start("", 8);
	CHECK(word_find("to square") != NAME_NONE && word_find("to tree") != NAME_NONE && !strcmp(word_text[word_find("to flower")], "to flower\nrepeat 6 [square 30 right 60]"));
	language = 1;
	keys(ENTER "clear naprad 5" ENTER);             /* not a word */
	CHECK(state == AT_LINE && wrong == SAY_E_WORD);
	keys(UP);
	while (line_n)
		keys(BS);
	speed = 3;
	keys("iz`isti cwqt `erweno powtori 4 (napred 50 nadqsno 90)" ENTER);
	CHECK(!wrong && ink() == 200 && dot(0, 20) == 3);
	keys("nau`i kwadrat strana" ENTER);
	CHECK(state == AT_EDIT);
	keys("powtori 4 {napred strana nadqsno 90}" ENTER "kraj" ENTER);
	CHECK(state == AT_LINE && !wrong);
	keep_page();
	keys("iz`isti kwadrat 50" ENTER);
	CHECK(!wrong && ink() == 200);
	prog_start("", 8);
	CHECK(language == 1);
	keys(ENTER);
	give("clear");
	speed = 3;
	keys("kwadrat 50" ENTER);
	CHECK(!wrong && ink() == 200);
	language = 0;

	/* the pictures: the same in every language, on the page, and typed as shown they are drawn again */
	for (k = 0; k < PICTURES; k++) {
		static char shown_text[200];

		keys(BREAK);
		if (state == AT_HOME) {
			while (row != ROW_PICTURES)
				keys(UP);
			keys(ENTER);
		}
		CHECK(state == AT_PICTURES);
		while (picture != k)
			keys(DOWN);
		language = k & 1;
		keys(ENTER);
		CHECK(state == AT_LINE && !wrong && example && ink() > 150 && host_sees(say(SAY_COPY)));
		translate(picture_line[k]);
		CHECK(host_sees(strrchr(built, ' ') + 1));       /* to its end, above the line to type on */
		CHECK(host_row(strrchr(built, ' ') + 1) < TYPE_TOP);
		for (i = 0; i < 320; i++)               /* not under the lesson, nor over the edge */
			CHECK(host_page[LESSON_Y * 4 - 1][i] == PAGE_WHITE && host_page[PAGE_TOP][i] == PAGE_WHITE);
		keep_page();
		for (language = 0; language < LANGUAGES; language++) {
			translate(picture_line[k]);
			strcpy(shown_text, built);
			turtle_do(SAY_CLEAR, 0);
			CHECK(logo_do(shown_text));
			state = AT_RUN;
			speed = 3;
			idle();
			CHECK(!wrong && same_page());
		}
		language = 0;
		keys("forward 1" ENTER);
		CHECK(!example && ink() == 2 && lesson == k + 1);
	}

	/* everything said fits its place */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = SAY_H1; i <= SAY_H13; i++)
			CHECK(strlen(say((u8)i)) <= 75);
		for (i = SAY_E_WORD; i <= SAY_E_CARD; i++)
			CHECK(strlen(say((u8)i)) + strlen(say(SAY_IN)) + 2 * NAME_LONGEST + 5 <= 77);
		for (i = SAY_FORWARD; i <= SAY_GREY; i++) {
			char word[80];

			strcpy(word, say((u8)i));
			CHECK(strlen(word) - 0 < 40 && keyword_of(strtok(word, " ")) == i);     /* no two are the same */
		}
		for (i = 0; i < PICTURES; i++) {
			translate(picture_line[i]);
			CHECK(strlen(built) < 3 * 70);
		}
		CHECK(strlen(say(SAY_DO)) + strlen(say(SAY_SHOW_HELP)) + strlen(say(SAY_LEAVE)) + 2 + 9 + 6 + 11 + 6 < 80);
	}
	language = 0;

	/* a monkey */
	host_wild = 0;
	for (i = 0; i < 60000; i++) {
		static const char *const some[] = { UP, DOWN, LEFT, RIGHT, ENTER, ENTER, ENTER, BREAK, TAB, BS, "forward ", "right ", "repeat 3 [", "]", "square ", "50 ", "7 ",
			"to ", "zig ", "end", "if ", "> ", "colour ", "edit ", "forget ", "let n ", "n ", "count ", "(", ")", "-", "random 9 ", "width 4 ", "home ", "clear ", "x", "words" };

		r = r * 1103515245u + 12345u;
		k = (u8)((r >> 19) % (sizeof some / sizeof *some));
		if (k == 7 && (r >> 12 & 3))
			k = 4;
		keys(some[k]);
		ticks((int)(r >> 29));
		if (state > AT_PICTURES || line_n > LINE_MOST || text_n > WORD_TEXT || frames > DEPTH || saves > SAVES || pieces > PIECES || names > NAMES)
			break;
	}
	if (i < 60000)
		printf("  the monkey: state %d line %d text %d frames %d saves %d pieces %d names %d\n", state, line_n, text_n, frames, saves, pieces, names);
	CHECK(i == 60000 && host_wild == 0);

	/* pictures for the documents, when asked */
	if (argc > 1) {
		host_forget_files();
		host_put_file("/System/names.txt", names_file_text);
		host_clear();
		prog_start("", 6);
		keys(UP ENTER);
		while (picture != 9)
			keys(DOWN);
		keys(ENTER);
		host_picture("build/turtle-picture.ppm");
		keys(BREAK UP ENTER);
		language = 1;
		while (picture != 7)
			keys(DOWN);
		keys(ENTER);
		host_picture("build/turtle-bulgarian.ppm");
		language = 0;
		keys(BREAK ENTER);
		keys("to tree size" ENTER "if size < 4 [stop]" ENTER "forward size left 30" ENTER "tree size * 2 / 3" ENTER "right 60 tree size * 2 / 3" ENTER "left 30 back size");
		host_picture("build/turtle-word.ppm");
		keys(BREAK);
		speed = 3;
		keys("penup back 60 pendown colour green tree 50" ENTER);
		keys("foward 20" ENTER);
		host_picture("build/turtle-tree.ppm");
		keys(TAB);
		host_picture("build/turtle-help.ppm");
	}
	CHECK_DONE("turtle");
}
