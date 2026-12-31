/* The program's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#define PROG_KEYS
#include "../programs/editor/gen_assets.h"         /* before src/gen_assets.h can be found */
#include "../programs/kit/kit.c"
#include "../programs/editor/doc.c"
#include "../programs/editor/lang.c"
#include "../programs/editor/files.c"
#include "../programs/editor/view.c"
#include "../programs/editor/editor.c"
#include "../programs/editor/tutor.c"
#include "script.h"
#include <string.h>

/* Instead of run_k2.c and Pascal itself */
static u8 comes = RUN_WELL, ends = RUN_WELL, has_run;
static const char *run_text = "";
static char made[100];
u8  run_kept, run_column;
u8  run_over;
u16 run_line;
u8 run_compile(u8 which, const char *path_, u8 n)
{
	u8 end = 1;

	CHECK(n && path_[0] == '/' && path_[n - 1] == '/');

	doc_whole();
	far_read(PART_LETTERS, doc_length, &end, 1);
	CHECK(!end);
	run_kept = which;
	return comes;
}
u8 run_make(const char *to) { run_text = "made"; strcpy(made, to); return RUN_WELL; }
u8   run_compiled(void) { has_run = 1; return ends; }
void run_back(void) { u8 i; for (i = 0; i < ROWS; i++) plat_fill(0, i, ' ', COLS, INK(C_INK, C_CLEAR)); sheet_open(1, small_kept); }
void run_tell(u8 x, u8 y, u8 colour) { ui_text(x, y, run_text, colour); }

#include <stdlib.h>

static const struct host_file card[] = {
	{ "/Applications", 1, 0 }, { "/Applications/Editor", 1, 0 }, { "/Documents", 1, 0 }, { "/Projects", 1, 0 }, { 0, 0, 0 }
};
/* The folders that tests/k2_random.py's "editor-open" has. */
static const struct host_file script_card[] = { { "/Documents", 1, 0 }, { "/Projects", 1, 0 }, { "/System", 1, 0 }, { 0, 0, 0 } };
static const char names[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
void kit_tune(u8 which) { (void)which; }

static void ticks(int n) { while (n--) prog_tick(); }
static void keys(const char *k) { for (; *k; k++) prog_key((u8)*k); }
static void ctrl(char letter) { prog_key((u8)(KEY_CTRL + letter - 64)); }

#define UP      "\020"
#define DOWN    "\016"
#define LEFT    "\002"
#define RIGHT   "\006"
#define ENTER   "\015"
#define BREAK   "\003"
#define BS      "\010"
#define TAB     "\011"
#define HOME    "\001"

/* The text as the test itself keeps it */
#define PLAIN_ROOM 70000
static u8  plain[PLAIN_ROOM], plain_look[PLAIN_ROOM];
static int plain_n;

static int as_plain(void)                       /* is the text what it should be? */
{
	int at = 0, n, lines = 0, i;

	if (doc_length != plain_n)
		return 0;
	while ((n = doc_read((u16)at, 233)) != 0) {
		if (memcmp(run, plain + at, (size_t)n) || (doc_looks && memcmp(run_look, plain_look + at, (size_t)n)))
			return 0;
		at += n;
	}
	for (i = 0; i < plain_n; i++)
		lines += plain[i] == NEW_LINE;
	return at == plain_n && lines == doc_lines;
}

static const char *whole(void)                  /* the text in letters of ours */
{
	static char out[70000];
	int i;

	for (i = 0; i < doc_length; i++)
		out[i] = (char)doc_letter((u16)i);
	out[i] = 0;
	return out;
}

static void take_plain(void)
{
	int i;

	for (i = 0; i < doc_length; i++) {
		doc_read((u16)i, 1);
		plain[i] = run[0];
		plain_look[i] = run_look[0];
	}
	plain_n = doc_length;
}

static void random_editing(u8 looks, int times)
{
	static u8 kept[41][3000], kept_look[41][3000];
	static int kept_n[41];
	unsigned r = 77 + looks;
	int i, k, steps = 0, at, n;

	doc_empty(looks);
	plain_n = 0;
	for (i = 0; i < times; i++) {
		r = r * 1103515245u + 12345u;
		if (steps == 40 || (steps && (r >> 28) == 0)) {         /* undo them all: each step must be exact */
			while (steps) {
				steps--;
				doc_undo();
				plain_n = kept_n[steps];
				memcpy(plain, kept[steps], (size_t)plain_n);
				memcpy(plain_look, kept_look[steps], (size_t)plain_n);
				if (!as_plain()) {
					CHECK(!"undo is not exact");
					return;
				}
			}
			CHECK(undo_top == 0);
			continue;
		}
		kept_n[steps] = plain_n;
		memcpy(kept[steps], plain, (size_t)plain_n);
		memcpy(kept_look[steps], plain_look, (size_t)plain_n);
		doc_step();
		at = plain_n ? (int)((r >> 8) % (unsigned)(plain_n + 1)) : 0;
		n = (int)((r >> 20) % 200) + 1;
		if ((r >> 5 & 3) < 2 && plain_n + n < 2900) {
			static u8 some[256], some_look[256];

			for (k = 0; k < n; k++) {
				some[k] = (u8)(k % 13 == (int)(r >> 6 & 7) ? NEW_LINE : 'a' + (k * 7 + at) % 26);
				some_look[k] = looks ? (u8)(k / 9 & 7) : 0;
			}
			memmove(plain + at + n, plain + at, (size_t)(plain_n - at));
			memmove(plain_look + at + n, plain_look + at, (size_t)(plain_n - at));
			memcpy(plain + at, some, (size_t)n);
			memcpy(plain_look + at, some_look, (size_t)n);
			plain_n += n;
			CHECK(doc_insert((u16)at, some, some_look, 0, (u8)n));
			steps++;
		} else if (at < plain_n) {
			n = (int)((r >> 12) % 700) + 1;
			if (n > plain_n - at)
				n = plain_n - at;
			if (looks && r & 0x40) {
				for (k = 0; k < n; k++)
					plain_look[at + k] ^= 0, plain_look[at + k] = (u8)(r & 0x80 ? plain_look[at + k] | 2 : plain_look[at + k] & ~2);
				doc_style((u16)at, (u16)n, 2, (u8)(r >> 7 & 1));
			} else {
				memmove(plain + at, plain + at + n, (size_t)(plain_n - at - n));
				memmove(plain_look + at, plain_look + at + n, (size_t)(plain_n - at - n));
				plain_n -= n;
				doc_delete((u16)at, (u16)n);
			}
			steps++;
		}
		if (!as_plain()) {
			CHECK(!"the text is not what it should be");
			return;
		}
	}
	CHECK(1);
}

/* Is the caret on the paper, and are the rows right one after the other? */
static int paper_right(void)
{
	int r;

	if (caret_row() == NO_ROW || caret_column(caret_row()) > wide || caret > doc_length)
		return 0;
	for (r = 0; r + 1 < rows; r++)
		if (row_at[r + 1] <= row_at[r] || row_start(row_at[r + 1]) != row_at[r + 1] || row_long[r] > wide)
			return 0;
	return row_at[rows] == NOWHERE || rows == high;
}

/* Everything on the paper again must change nothing: what was drawn a row at a time was right. */
static int drawn_right(void)
{
	static u8 was[30][40], was_look[30][40], was_char[60][80], was_colour[60][80];
	extern u8 host_sheet[30][40], host_look[30][40];

	memcpy(was, host_sheet, sizeof was);
	memcpy(was_look, host_look, sizeof was_look);
	memcpy(was_char, host_char, sizeof was_char);
	memcpy(was_colour, host_colour, sizeof was_colour);
	view_draw();
	return !memcmp(was, host_sheet, sizeof was) && !memcmp(was_look, host_look, sizeof was_look)
		&& !memcmp(was_char, host_char, sizeof was_char) && !memcmp(was_colour, host_colour, sizeof was_colour);
}

static const char *looks_of(const char *line, u8 what)
{
	static char out[256];
	static const char sign[] = " wqnrpm";
	u8 looks[256], n = (u8)strlen(line), i;

	lang_start(what);
	lang_line((const u8 *)line, looks, n, 0);
	for (i = 0; i < n; i++)
		out[i] = sign[looks[i]];
	out[n] = 0;
	return out;
}

/* The tutor's panel: it comes and goes, answers in steps, and the program is still there. */
static void ask_tutor(const char *question)
{
	keys(question);
	prog_key(KEY_ENTER);
	ticks(120);
	CHECK(!tt_answer);
}

static void test_tutor(void)
{
	const char *const *words;
	int i, j, column, longest = 0;

	small_kept = 0;
	begin_new(KIND_PAGE);
	CHECK(!can(C_TUTOR));
	begin_new(KIND_PASCAL);
	keys("x := 1");
	CHECK(!view_small);
	ctrl('H');
	CHECK(state == AT_TUTOR && view_beside && view_small && host_sees("The tutor") && host_sees("Only a trial") && host_sees("My program"));
	prog_key(KEY_ENTER);
	CHECK(!tt_answer);                              /* nothing was asked */
	ask_tutor("how do i make a LOOP");
	CHECK(host_sees("What should happen") && !host_sees("repeats one"));
	ask_tutor("i still dont get it");
	CHECK(host_sees("repeats one"));
	ask_tutor("more");
	ask_tutor("more");
	CHECK(host_sees("for apple := 1 to 4 do") && host_sees("  writeln(apple);"));
	ask_tutor("what is a variable");
	CHECK(host_sees("computer to remember?"));
	ask_tutor("a big boy hits me");
	CHECK(host_sees("I am glad you told me.") && host_sees("112."));
	ask_tutor("ok");                                /* and does not say it again to everything */
	CHECK(tt_topic == TOPIC_THINK);
	prog_key(KEY_WITH_CTRL + KEY_UP);
	CHECK(!tt_seen || tt_seen < tt_most_seen());
	keys(BREAK);
	CHECK(state == AT_TEXT && view_beside && host_sees("The tutor") && doc_length == 6 && drawn_right());
	comes = RUN_MISTAKE;
	run_text = "A ; is missing";
	run_line = 1;
	ctrl('R');
	CHECK(state == AT_TEXT && host_sees("A ; is missing"));
	ctrl('H');
	ask_tutor("help");
	CHECK(tt_topic == TOPIC_MISTAKE);
	ask_tutor("help");
	ask_tutor("help");
	CHECK(host_sees("Look at line 1, and then"));
	comes = RUN_WELL;
	for (i = 0; i < 40; i++)                        /* more than there is room for, and long words */
		ask_tutor(i & 1 ? "wwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwww" : "random");
	CHECK(tt_many <= TT_LINES && tt_seen == tt_most_seen());
	ctrl('H');
	CHECK(state == AT_TEXT && !view_beside && !view_small && !host_sees("The tutor") && drawn_right());
	doc_changed = 0;

	for (i = 0; i < 2; i++) {                       /* a line of Pascal must fit, and every topic has all its steps */
		words = tutor_words[i];
		for (j = 0; j < TUTORS; j++) {
			const char *at = words[j];

			CHECK(*at);
			for (; (at = strchr(at, '\n')) != NULL; at++)
				if (at[1] == '!') {
					column = (int)strcspn(at + 1, "\n") - 2;
					longest = column > longest ? column : longest;
				}
		}
	}
	CHECK(longest <= TT_WIDE);
	for (i = 0, j = 0; i < TOPICS; i++) {
		CHECK(tt_first[i] >= TUTOR_WORRY1);
		j += tt_steps[i];
	}
	CHECK(j == TUTOR_KNOW_WORRY - TUTOR_WORRY1);
}

int main(int argc, char **argv)
{
	unsigned r = 9, i;
	u16 at;
	int n;

	host_card = card;
	if (argc > 3) {
		host_card = script_card;
		comes = RUN_NO_PASCAL;
		return run_script("/Applications/Editor", argc, argv);
	}

	/* the text, with and without looks, and undo */
	random_editing(0, 3000);
	random_editing(1, 3000);
	doc_empty(0);                                   /* full, and more than undo has room for */
	memset(run, 'x', 256);
	for (i = 0; doc_insert(doc_length, (const u8 *)"0123456789", NULL, 0, 10); i++)
		doc_step();
	CHECK(doc_length == DOC_ROOM && i == DOC_ROOM / 10);
	doc_step();
	doc_delete(10, 40000);
	CHECK(doc_length == 20000);
	doc_step();
	doc_delete(0, 100);
	doc_undo();
	CHECK(doc_length == 20000 && doc_undo() == NOWHERE);

	/* finding, words, lines */
	doc_empty(0);
	doc_insert(0, (const u8 *)"The cat sat.\nThe Dog, the cAt\n\n2 dogs", NULL, 0, 37);
	CHECK(doc_length == 37 && doc_find(0, "CAT") == 4 && doc_find(5, "cat") == 26 && doc_find(27, "cat") == 4 && doc_find(0, "cow") == NOWHERE);
	CHECK(doc_words() == 9 && doc_line_number(0) == 1 && doc_line_number(14) == 2 && doc_line_number(37) == 4);
	CHECK(doc_line_start(20) == 13 && doc_line_end(20) == 29 && doc_line_end(37) == 37);

	/* colours */
	CHECK(!strcmp(looks_of("for i = 1 to 10:print \"Hi\"; a$", KIND_BASIC), "www   m n ww nnmwwwww qqqqm   "));
	CHECK(!strcmp(looks_of("proc greet(who$) ' say it", KIND_BASIC), "wwww pppppm    m rrrrrrrr"));
	CHECK(!strcmp(looks_of("chr$(65) rem no", KIND_BASIC), "wwwwmnnm wwwrrr"));
	CHECK(!strcmp(looks_of("Begin x:='it'; {no} END.", KIND_PASCAL), "wwwww  mmqqqqm rrrr wwwm"));
	CHECK(!strcmp(looks_of("procedure Sort(a1:integer);", KIND_PASCAL), "wwwwwwwww ppppm  mwwwwwwwmm"));
	CHECK(!strcmp(looks_of("x := $FF * 1.5 (* so *)", KIND_PASCAL), "  mm nnn m nnn rrrrrrrr"));
	CHECK(!strcmp(looks_of("n += 1 / 2; // if so", KIND_PASCAL), "  mm n m nm rrrrrrrr"));
	CHECK(!strcmp(looks_of("fortune forint print1", KIND_BASIC), "                     "));

	/* files: written, read again, and the same */
	for (i = 0; i < 4; i++) {
		static const char *const file[4] = { "/Documents/a.rtf", "/Documents/a.txt", "/Projects/a.bas", "/Projects/a.pas" };
		static u8 letters[200], looks[200];
		int k, m;

		doc_empty(i == KIND_PAGE);
		for (k = 0; k < 60; k++) {
			for (m = 0; m < 150; m++) {
				r = r * 1103515245u + 12345u;
				letters[m] = (u8)(r >> 24 & 31 ? ' ' + (r >> 16) % 95 : NEW_LINE);
				if (i != KIND_BASIC && (r >> 9 & 7) == 0)
					letters[m] = (u8)(192 + (r >> 12 & 63));
				looks[m] = i == KIND_PAGE ? (u8)(r >> 27 & 7) : 0;
			}
			if (!k)
				letters[0] = 'x';               /* BASIC: not a number of its own */
			doc_insert(doc_length, letters, looks, 0, 150);
		}
		if (i == KIND_BASIC)
			doc_insert(doc_length, (const u8 *)"\n", NULL, 0, 1);
		if (i == KIND_PAGE)                     /* the look of the end of a line is not kept, nor needed */
			for (at = 0; at < doc_length; at++)
				if (doc_letter(at) == NEW_LINE)
					doc_style(at, 1, 7, 0);
		take_plain();
		CHECK(file_write(file[i], (u8)i) && !doc_changed);
		CHECK(file_read(file[i], (u8)i) == FILE_FINE && !file_strange);
		for (at = 0; at < doc_length && i == KIND_PAGE; at++)
			if (doc_letter(at) == NEW_LINE)
				doc_style(at, 1, 7, 0);
		CHECK(as_plain());
		CHECK(kind_of(file[i]) == i);
	}
	CHECK(kind_of("/a.b") == KINDS && kind_of("/A.BAS") == KIND_BASIC);

	/* SuperBASIC's numbers */
	host_put_file("/Projects/n.bas", "10 cls\n20 '\n30   print \"a\"\r\n40 end\n");
	CHECK(!file_read("/Projects/n.bas", KIND_BASIC) && !strcmp(whole(), "cls\n\n  print \"a\"\nend\n"));
	CHECK(file_write("/Projects/n.bas", KIND_BASIC) && !strcmp(host_file_text("/Projects/n.bas"), "10 cls\n20 '\n30   print \"a\"\n40 end\n"));
	host_put_file("/Projects/n.bas", "10 cls\n20 goto 10\n");
	CHECK(!file_read("/Projects/n.bas", KIND_BASIC) && !strcmp(whole(), "10 cls\n20 goto 10\n"));
	CHECK(file_write("/Projects/n.bas", KIND_BASIC) && !strcmp(host_file_text("/Projects/n.bas"), "10 cls\n20 goto 10\n"));
	host_put_file("/Projects/n.bas", "cls\n\tprint 1\nend");
	CHECK(!file_read("/Projects/n.bas", KIND_BASIC) && !strcmp(whole(), "cls\n    print 1\nend"));

	/* what others write */
	host_put_file("/Documents/w.rtf", "{\\rtf1\\ansi\\ansicpg1251{\\fonttbl{\\f0 Arial;}}{\\colortbl;\\red0;}{\\*\\x junk}\\pard Plain \\b bold\\b0  {\\i in}"
		" \\'c0\\u1073?\\uc0\\u1074 \\{x\\}\\par\nNext\\line x}");
	CHECK(!file_read("/Documents/w.rtf", KIND_PAGE) && file_strange && !strcmp(whole(), "Plain bold in \300\341\342{x}\nNext\nx"));
	CHECK(doc_has_style(6, 4, LOOK_BOLD) && !doc_has_style(5, 2, LOOK_BOLD) && doc_has_style(11, 2, LOOK_ITALIC) && !doc_has_style(13, 1, LOOK_ITALIC));
	host_put_file("/Documents/w.txt", "caf\303\251 \342\200\234yes\342\200\235 \342\200\223 \320\220\321\217\r\nend");
	CHECK(!file_read("/Documents/w.txt", KIND_TEXT) && file_strange && !strcmp(whole(), "caf? \"yes\" - \300\377\nend"));
	CHECK(file_read("/Documents/none.txt", KIND_TEXT) == FILE_NONE);

	/* a child writes a page */
	host_forget_files();
	host_put_file("/System/names.txt", names);
	host_clear();
	prog_start("", 5);
	CHECK(state == AT_HOME && row == ROW_PAGE && host_sees("Editor") && host_sees("Anna") && host_sees("A new page"));
	keys(ENTER);
	CHECK(state == AT_TEXT && kind == KIND_PAGE && host_sees("CTRL B"));
	keys("My book");
	ctrl('B');
	keys(" is good");
	ctrl('B');
	keys("." ENTER "It has pages.");
	CHECK(!strcmp(whole(), "My book is good.\nIt has pages.") && doc_has_style(7, 8, LOOK_BOLD) && !doc_has_style(6, 2, LOOK_BOLD) && !doc_has_style(15, 1, LOOK_BOLD));
	ticks(6);
	CHECK(host_sees("Line 2 of 2") && host_sees("7 words"));
	ctrl('Z');
	CHECK(!strcmp(whole(), "My book is good.\nIt has "));
	ctrl('Z');
	ctrl('Z');
	ctrl('Z');
	CHECK(!strcmp(whole(), "My book is good."));
	ctrl('S');
	CHECK(state == AT_TYPE && host_sees("What is it called?"));
	keys("Whales" ENTER);
	CHECK(state == AT_TEXT && !strcmp(path, "/Documents/Whales.rtf") && host_sees("Whales.rtf") && host_sees("It is on the card"));
	CHECK(strstr(host_file_text("/Documents/Whales.rtf"), "My book\\b  is good\\b0 .}") != NULL);
	CHECK(strstr(host_file_text("/System/1-editor.txt"), "file /Documents/Whales.rtf") != NULL);

	/* choosing, copying, cutting; and it saves by itself */
	prog_key(KEY_WITH_CTRL + KEY_HOME);
	CHECK(caret == 0);
	prog_key(KEY_SHIFTED + KEY_END);
	CHECK(anchor == 0 && caret == 16);
	ctrl('C');
	keys(RIGHT);
	CHECK(anchor == NOWHERE);
	keys(ENTER);
	ctrl('V');
	CHECK(!strcmp(whole(), "My book is good.\nMy book is good.") && doc_has_style(24, 8, LOOK_BOLD));
	ctrl('A');
	ctrl('X');
	CHECK(doc_length == 0);
	ctrl('Z');
	CHECK(doc_length == 33 && doc_changed);
	ticks(46 * TICKS_A_SECOND);
	CHECK(!doc_changed && host_sees("It is on the card"));

	/* leaving, and going on */
	keys(BREAK);
	CHECK(state == AT_MENU && host_sees("Save with another name"));
	keys(UP ENTER);
	CHECK(state == AT_HOME && row == ROW_GO_ON && host_sees("Whales.rtf") && prog_key(KEY_BREAK) == KIT_LEAVE);
	prog_start("", 6);
	keys(ENTER);
	CHECK(state == AT_TEXT && doc_length == 33 && doc_looks && doc_has_style(24, 8, LOOK_BOLD));
	keys("x");
	keys(BREAK ENTER);                              /* New: it has a name, so it is saved without asking */
	CHECK(state == AT_CHOOSE && host_sees("What do you want to write?") && strstr(host_file_text("/Documents/Whales.rtf"), "xMy"));
	keys(DOWN DOWN ENTER);
	CHECK(state == AT_TEXT && kind == KIND_BASIC && !doc_length);

	/* a program: lines go in as far as the one before, and BS goes out a step */
	keys("for i=1 to 3" ENTER TAB "print i" ENTER BS "next" ENTER);
	CHECK(!strcmp(whole(), "for i=1 to 3\n  print i\nnext\n"));
	keys(BREAK UP ENTER);                           /* leaving with something that has no name */
	CHECK(state == AT_CHOOSE && host_sees("This is not on the card yet"));
	keys(ENTER "count" ENTER);
	CHECK(state == AT_HOME && !strcmp(host_file_text("/Projects/count.bas"), "10 for i=1 to 3\n20   print i\n30 next\n"));
	keys(ENTER);
	CHECK(state == AT_TEXT && !strcmp(whole(), "for i=1 to 3\n  print i\nnext\n"));
	ctrl('L');
	keys("30" ENTER);
	CHECK(caret == doc_line_start(doc_find(0, "next")));
	ctrl('F');
	keys("PRINT" ENTER);
	CHECK(anchor == 15 && caret == 20);
	keys("cprint");
	CHECK(!strcmp(whole(), "for i=1 to 3\n  cprint i\nnext\n"));
	ctrl('K');
	CHECK(!view_small && drawn_right());
	ctrl('K');
	CHECK(view_small && host_sees("cprint i") && drawn_right());
	ctrl('B');                                      /* not in a program */
	CHECK(!look_now);
	ctrl('R');
	CHECK(host_sees("BASIC programs cannot be run from here yet"));

	/* opening from the card */
	keys(BREAK DOWN ENTER);
	CHECK(state == AT_LIST && host_sees("Applications") && host_sees("Projects"));
	keys("p" ENTER);
	CHECK(state == AT_LIST && !strcmp(folder, "/Projects") && host_sees("count.bas"));
	keys(BS);
	CHECK(!folder[1]);
	keys("d" ENTER ENTER);
	CHECK(state == AT_TEXT && kind == KIND_PAGE && doc_letter(0) == 'x');

	ctrl('A');                                      /* copied in one, pasted in another */
	ctrl('C');
	ctrl('N');
	keys(ENTER);
	ctrl('V');
	CHECK(kind == KIND_PAGE && doc_length == 34 && doc_has_style(25, 8, LOOK_BOLD));
	ctrl('A');
	keys(BS);

	/* a name that is there already; and a file that would lose something */
	ctrl('N');
	keys(DOWN ENTER "Hello");
	ctrl('S');
	keys("Whales.txt" ENTER);
	CHECK(state == AT_TEXT && !strcmp(path, "/Documents/Whales.txt"));
	keys(BREAK DOWN DOWN DOWN ENTER);
	CHECK(state == AT_TYPE);
	keys("Whales" ENTER);
	CHECK(state == AT_CHOOSE && host_sees("There is one with this name already"));
	keys(DOWN ENTER);
	CHECK(state == AT_TEXT && !strcmp(host_file_text("/Documents/Whales.txt"), "Hello"));
	host_put_file("/Documents/w.txt", "caf\303\251");
	strcpy(kit_told, "/Documents/w.txt");
	prog_start("", 7);
	CHECK(state == AT_TEXT && strange && host_sees("save it with another name"));
	keys("x");
	ctrl('S');
	CHECK(state == AT_TYPE && !strcmp(host_file_text("/Documents/w.txt"), "caf\303\251"));
	keys(BREAK);
	kit_told[0] = 0;

	/* Bulgarian, on both kinds of keys */
	ctrl('A');
	ctrl('T');
	keys("Zdrawej`");
	CHECK(!strcmp(whole(), "\307\344\360\340\342\345\351\367"));
	ctrl('A');
	ctrl('T');
	keys("PO");
	CHECK(!strcmp(whole(), "\307\304"));
	ctrl('T');

	/* everything said fits its place */
	for (language = 0; language < LANGUAGES; language++) {
		for (i = 1; i < COMMANDS; i++)
			CHECK(strlen(say(command_say[i])) < 26);
		for (i = SAY_ASK_NAME; i <= SAY_ASK_KIND; i++)
			CHECK(strlen(say((u8)i)) < 54);
		for (i = SAY_SAVED; i <= SAY_IN_BDS; i++)
			CHECK(strlen(say((u8)i)) < 76);
		CHECK(strlen(say(SAY_SOON)) < 76 && menu_x(MENUS) + 28 < 78);
		for (menu = 0, menu_at = 0; menu < MENUS; menu++) {
			draw_menu();
			CHECK(menu_x(menu) + menu_wide < COLS);
		}
		CHECK(strlen(say(SAY_BOLD)) < 10 && strlen(say(SAY_ITALIC)) < 10 && strlen(say(SAY_UNDERLINE)) < 12);
		CHECK(strlen(say(SAY_GO_ON)) < 17 && strlen(say(SAY_LANGUAGE)) < 17);
	}

	/* a program runs, and what is wrong with it is shown at its place */
	host_forget_files();
	host_put_file("/System/names.txt", names);
	prog_start("", 3);
	begin_new(KIND_PASCAL);
	keys("begin" ENTER "x" ENTER "end." HOME);
	comes = RUN_MISTAKE;
	run_line = 2;
	run_column = 1;
	run_text = "I do not know this word.";
	at = caret;
	ctrl('R');
	CHECK(state == AT_TEXT && caret == 7 && !has_run && host_row(run_text) == 57);
	ticks(1000);
	CHECK(host_row(run_text) == 57);                /* it stays until something is done */
	keys("y");
	CHECK(!strcmp(whole(), "begin\nxy\nend."));
	ticks(300);
	CHECK(host_row(run_text) == -1);
	comes = RUN_WELL;
	prog_key(KEY_F1 + 4);
	CHECK(state == AT_RAN && has_run && host_row(say(SAY_ENDED)) == 28 && host_row(say(SAY_ANY_KEY)) == 28);
	keys(BREAK);
	CHECK(state == AT_TEXT && caret == 8 && host_row(say(SAY_ENDED)) == -1);
	copy_words(path, "/Projects/stars.pas");         /* as a program of its own */
	doc_changed = 0;
	act(C_MAKE);
	CHECK(!strcmp(made, "/Applications/My programs/Stars/Stars.pgz") && host_row(say(SAY_MADE)) >= 0);
	copy_words(path, "/Projects/a very long name for it.pas");
	act(C_MAKE);
	CHECK(!strcmp(made, "/Applications/My programs/A very long name/A very long name.pgz"));
	path[0] = 0;
	doc_changed = 1;
	act(C_MAKE);
	CHECK(!strncmp(made, "/Applications/My programs/A very", 32));
	to_text();
	ends = RUN_BROKE;
	run_line = 3;
	run_column = 0;
	run_text = "one cannot divide by zero.";
	ctrl('R');
	CHECK(state == AT_RAN && host_row(run_text) == 28);
	keys("q");
	CHECK(state == AT_TEXT && caret == 9 && !strcmp(whole(), "begin\nxy\nend.") && host_row(run_text) == 57);
	ends = RUN_WELL;

	/* a monkey writes, chooses, cuts, pastes and goes everywhere, in each kind, large and small */
	host_wild = 0;
	for (n = 0; n < 6; n++) {
		static const u8 some[] = {
			KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_HOME, KEY_ENTER, KEY_BACKSPACE, KEY_BACKSPACE, KEY_DELETE, KEY_TAB, ' ', ' ', ' ', ' ',
			'a', 'b', 'i', 'o', 'm', '"', '\'', '{', '}', '1', '.', 'e',
			KEY_SHIFTED + KEY_UP, KEY_SHIFTED + KEY_DOWN, KEY_SHIFTED + KEY_LEFT, KEY_SHIFTED + KEY_RIGHT, KEY_SHIFTED + KEY_HOME,
			KEY_WITH_CTRL + KEY_LEFT, KEY_WITH_CTRL + KEY_RIGHT, KEY_WITH_CTRL + KEY_UP, KEY_WITH_CTRL + KEY_DOWN, KEY_WITH_CTRL + KEY_HOME,
			KEY_CTRL + 3, KEY_CTRL + 22, KEY_CTRL + 24, KEY_CTRL + 26, KEY_CTRL + 26, KEY_CTRL + 2, KEY_CTRL + 9, KEY_CTRL + 21, KEY_CTRL + 7,
			KEY_CTRL + 18
		};
		int right = 1;

		host_forget_files();
		host_put_file("/System/names.txt", names);
		prog_start("", 3);
		small_kept = n > 3;
		begin_new((u8)(n > 3 ? n - 2 : n));
		strcpy(look_for, "a b");
		for (i = 0; i < 12000 && right; i++) {
			r = r * 1103515245u + 12345u;
			prog_key(some[(r >> 17) % (r >> 13 & 3 ? 26 : sizeof some)]);
			if ((r >> 25 & 3) == 0)
				ticks(1);
			if (doc_length > 20000)
				ctrl('A'), keys(BS);
			if (i % 5 == 0 && state != AT_RAN) {
				view_caret(1);
				right = paper_right() && drawn_right();
			}
		}
		if (!right)
			printf("kind %d, key %u: caret %u of %u, top %u\n", n, i, caret, doc_length, top);
		CHECK(right && host_wild == 0);
	}

	/* pictures for the documents, when asked */
	if (argc > 1) {
		static const char basic[] = "10 cls\n20 input \"Your name? \"; name$\n30 for i = 1 to 5\n40   greet(name$)\n50 next\n60 zap\n70 end\n80 '\n"
			"90 proc greet(who$)\n100   ' say hello\n110   print \"Hello, \"; who$\n120 endproc\n";
		static const char pascal[] = "program Numbers;\n\nvar\n  i, sum: integer;\n\nprocedure Show(n: integer);\nbegin\n  writeln('The sum is ', n)\nend;\n\n"
			"{ Adds the numbers from 1 to 10 }\nbegin\n  sum := 0;\n  for i := 1 to 10 do\n    sum := sum + i;\n  Show(sum)\nend.\n";

		host_forget_files();
		host_put_file("/System/names.txt", names);
		host_put_file("/Projects/hello.bas", basic);
		host_put_file("/Projects/numbers.pas", pascal);
		host_put_file("/Documents/whales.rtf", "{\\rtf1{\\*\\forge1}\\b\\ul Whales\\ulnone\\b0\\par\n\\par\nWhales look like fish, but they are \\b not\\b0  fish. "
			"They breathe air, like us.\\par\n\\par\nThe \\i blue whale\\i0  is the largest animal that has ever lived. It is longer than two buses, and its "
			"heart is as big as a car.\\par\n\\par\nThey sing, and other whales hear them far away.\\par\n\\par\n\\u1050?\\u1080?\\u1090?\\u1098?\\u1090? "
			"\\u1077? \\u1075?\\u1086?\\u1083?\\u1103?\\u1084?.}");
		host_clear();
		strcpy(kit_told, "/Documents/whales.rtf");
		prog_start("", 6);
		go_to(doc_find(0, "The blue"));
		prog_key(KEY_WITH_CTRL + KEY_RIGHT);
		anchor = caret;
		go_to(caret + 10);
		view_draw();
		count();
		host_picture("build/editor-page.ppm");
		strcpy(kit_told, "/Projects/hello.bas");
		prog_start("", 6);
		go_to(doc_find(0, "print") + 5);
		view_draw();
		count();
		host_picture("build/editor-basic.ppm");
		keys(BREAK RIGHT DOWN);
		host_picture("build/editor-menu.ppm");
		keys(BREAK);
		strcpy(kit_told, "/Projects/numbers.pas");
		prog_start("", 6);
		ctrl('K');
		count();
		host_picture("build/editor-small.ppm");
		kit_told[0] = 0;
		small_kept = 0;
		save_settings();
		prog_start("", 6);
		host_picture("build/editor-home.ppm");
	}
	test_tutor();
	CHECK_DONE("editor");
}
