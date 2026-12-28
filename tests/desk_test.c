#include "check.h"
#include "sample_card.h"
#include "../src/desk.h"

#include <string.h>

/* Keys, one after the other; what the last of them asks for. */
static u8 press(const char *keys)
{
	u8 action = DO_NOTHING;

	for (; *keys; keys++)
		action = desk_key((u8)*keys);
	return action;
}

#define UP      "\020"
#define DOWN    "\016"
#define LEFT    "\002"
#define RIGHT   "\006"
#define ENTER   "\015"
#define BREAK   "\003"
#define BACK    "\010"
#define TAB     "\011"

static void bare_start(const struct host_file *card)
{
	host_card = card;
	host_clear();
	desk_start();
}

static void start(const struct host_file *card)         /* with the card's window open */
{
	bare_start(card);
	press(BREAK ENTER);
}

/* What the children have. */
static const struct host_file full_card[] = {
	{ "/Games", 1, 0 },
	{ "/Games/Action", 1, 0 },
	{ "/Games/Action/Xenon 2", 1, 0 }, { "/Games/Action/Xenon 2/p.pgz", 0, 9 },
	{ "/Games/Board Games", 1, 0 },
	{ "/Games/Board Games/Chess", 1, 0 }, { "/Games/Board Games/Chess/p.pgz", 0, 9 },
	{ "/Games/Board Games/Drafts", 1, 0 }, { "/Games/Board Games/Drafts/p.pgz", 0, 9 },
	{ "/Games/Board Games/Four in a Row", 1, 0 }, { "/Games/Board Games/Four in a Row/p.pgz", 0, 9 },
	{ "/Games/Educational", 1, 0 },
	{ "/Games/Educational/Piano Coach", 1, 0 }, { "/Games/Educational/Piano Coach/p.pgz", 0, 9 },
	{ "/Games/Educational/Spelling B", 1, 0 }, { "/Games/Educational/Spelling B/p.pgz", 0, 9 },
	{ "/Games/Educational/Sums", 1, 0 }, { "/Games/Educational/Sums/p.pgz", 0, 9 },
	{ "/Games/Educational/Typing", 1, 0 }, { "/Games/Educational/Typing/p.pgz", 0, 9 },
	{ "/Games/Platform", 1, 0 },
	{ "/Games/Platform/Gods", 1, 0 }, { "/Games/Platform/Gods/p.pgz", 0, 9 },
	{ "/Games/Platform/Prince of Persia", 1, 0 }, { "/Games/Platform/Prince of Persia/p.pgz", 0, 9 },
	{ "/Games/Puzzles", 1, 0 },
	{ "/Games/Puzzles/Memory", 1, 0 }, { "/Games/Puzzles/Memory/p.pgz", 0, 9 },
	{ "/Applications", 1, 0 },
	{ "/Applications/Creativity", 1, 0 },
	{ "/Applications/Creativity/Paint", 1, 0 }, { "/Applications/Creativity/Paint/p.pgz", 0, 9 },
	{ "/Applications/Productivity", 1, 0 },
	{ "/Applications/Productivity/Editor", 1, 0 }, { "/Applications/Productivity/Editor/p.pgz", 0, 9 },
	{ "/Applications/Programming", 1, 0 },
	{ "/Applications/Programming/Pascal", 1, 0 }, { "/Applications/Programming/Pascal/p.pgz", 0, 9 },
	{ "/Applications/Programming/Turtle", 1, 0 }, { "/Applications/Programming/Turtle/p.pgz", 0, 9 },
	{ "/Applications/Utilities", 1, 0 },
	{ "/Applications/Utilities/Update Forge", 1, 0 }, { "/Applications/Utilities/Update Forge/p.pgz", 0, 9 },
	{ "/Applications/Utilities/Wi-Fi Test", 1, 0 }, { "/Applications/Utilities/Wi-Fi Test/p.pgz", 0, 9 },
	{ 0, 0, 0 }
};

static const struct host_file editor_card[] = {
	{ "/Applications", 1, 0 }, { "/Applications/Editor", 1, 0 }, { "/Applications/Editor/editor.pgz", 0, 9 },
	{ "/Projects", 1, 0 }, { "/Projects/play.bas", 0, 1 },
	{ 0, 0, 0 }
};
static const struct host_file no_editor_card[] = { { "/Projects", 1, 0 }, { "/Projects/play.rtf", 0, 1 }, { 0, 0, 0 } };

int main(int argc, char **argv)
{
	unsigned roll = 1, i;
	u8 action;

	(void)argv;

	/* what is there at first */
	start(sample_card);
	desk_clock(15, 45);
	CHECK(host_sees("Desktop") && host_sees("15:45") && host_sees("C:/ ") && host_sees("Applications"));
	CHECK(host_sees("C: SD card") && !host_sees("BASIC") && !host_sees("Piano Coach") && host_sees("GB free"));
	CHECK(!host_sees("Spotlight"));

	/* into folders and out again */
	press(RIGHT RIGHT RIGHT RIGHT ENTER);
	CHECK(host_sees("C:/Projects") && host_sees("hello.bas") && host_sees("numbers.pas"));
	press(ENTER);
	CHECK(host_sees("C:/Projects/Examples") && host_sees("a.txt"));
	press(DOWN DOWN DOWN);
	CHECK(host_sees("a very long name indeed.txt") == 0 && host_sees("i.txt") && !host_sees("a.txt"));
	press("a");
	CHECK(host_sees("a.txt") || host_sees("a very long name indeed.txt"));
	press(BACK);
	CHECK(host_sees("C:/Projects ") && host_sees("hello.bas"));
	press(BACK);
	CHECK(host_sees("C:/ "));
	press(BACK);                                    /* from the top: the window closes, and RETURN opens it */
	CHECK(!host_sees("C:/ "));
	press(BACK ENTER);
	CHECK(host_sees("C:/ "));

	/* a program from the window */
	press("a" ENTER);
	CHECK(host_sees("C:/Applications"));
	press("p" ENTER);
	CHECK(host_sees("Coach.PGZ"));
	action = press("c");
	action = press("c" ENTER);
	if (action != DO_RUN)
		action = press("\001" RIGHT ENTER);     /* the other name that starts with c */
	CHECK(action == DO_RUN && !strcmp(desk_run_path(), "/Applications/Piano Coach/Coach.PGZ"));

	/* the menu of games is open at first; there are no programs on the desktop, and the menus do everything */
	bare_start(sample_card);
	CHECK(!host_sees("C:/") && host_sees("C: SD card") && host_sees("Action") && host_sees("Puzzles") && host_sees("Loose") && !host_sees("Snake"));
	CHECK(!host_sees("Invaders") && !host_sees("Piano Coach"));
	press(ENTER);
	CHECK(host_sees("Invaders") && host_sees("Snake") && host_sees("Puzzles"));
	CHECK(press(DOWN ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Games/Action/Snake/play.pgz"));
	bare_start(sample_card);
	press(BREAK);
	CHECK(!host_sees("Action") && host_sees("Games") && host_sees("C: SD card") && press(BREAK) == DO_NOTHING && host_sees("Action"));
	press(RIGHT RIGHT);                             /* into Action, and on to the next menu in the bar */
	CHECK(host_sees("Programming") && host_sees("Piano Coach") && host_sees("Terminal") && host_sees("Files") && !host_sees("SuperBASIC"));
	press(ENTER);
	CHECK(host_sees("Turtle") && host_sees("SuperBASIC"));
	press(LEFT);
	CHECK(!host_sees("Turtle") && host_sees("Programming"));
	press(LEFT);
	CHECK(host_sees("Puzzles") && !host_sees("Programming"));
	press(LEFT);
	CHECK(host_sees("About this K2") && host_sees("Restart"));
	press(TAB TAB);                                 /* TAB goes along the bar */
	CHECK(host_sees("Programming"));
	press(TAB "s");
	CHECK(host_sees("Go up a folder"));
	bare_start(sample_card);                        /* a letter finds a name; the picture of the program is on the desktop */
	CHECK(press("l" ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Games/Loose/loose.pgz"));
	bare_start(sample_card);
	press("P" ENTER);
	CHECK(host_sees("Mazes") && press("m" "zz" ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Games/Puzzles/Mazes/mazes.pgz"));
	bare_start(sample_card);
	press(TAB DOWN);
	CHECK(press(ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Applications/Piano Coach/Coach.PGZ"));
	bare_start(sample_card);
	press(TAB "f" ENTER);                           /* Files: the window with the card */
	CHECK(host_sees("C:/ ") && host_sees("Documents"));
	bare_start(sample_card);
	CHECK(press(TAB ENTER UP ENTER) == DO_NOTHING && host_sees("/forge"));
	CHECK(press(" ") == DO_BASIC);
	press(BREAK TAB ENTER UP ENTER);
	CHECK(press(BREAK) == DO_NOTHING && press("x") == DO_NOTHING);  /* thought better of it */
	press(BREAK LEFT LEFT);
	CHECK(host_sees("Read the card again"));
	press(LEFT);
	CHECK(host_sees("Go up a folder"));
	press(BREAK);
	CHECK(!host_sees("Go up a folder"));
	press(BREAK LEFT LEFT LEFT ENTER);              /* File: open the card */
	CHECK(host_sees("C:/ "));
	press("p" BREAK LEFT LEFT LEFT DOWN ENTER);          /* open what is chosen */
	CHECK(host_sees("C:/Projects "));
	press(BREAK LEFT LEFT LEFT DOWN DOWN ENTER);         /* up a folder */
	CHECK(host_sees("C:/ "));
	press(BREAK LEFT LEFT LEFT UP ENTER);                /* close the window */
	CHECK(!host_sees("C:/"));
	CHECK(press(BREAK LEFT UP ENTER) == DO_RESTART);
	press(BREAK LEFT ENTER);
	CHECK(host_sees("Forge, first desktop"));
	press(" ");
	CHECK(!host_sees("Forge, first desktop"));

	/* the drive opens the window */
	start(sample_card);
	press(BREAK LEFT LEFT LEFT UP ENTER);           /* close the window */
	CHECK(!host_sees("C:/ "));
	press(ENTER);
	CHECK(host_sees("C:/ "));

	/* a page or a program opens in the Editor */
	bare_start(no_editor_card);
	press(BREAK BREAK LEFT LEFT LEFT ENTER);
	press("p" ENTER ENTER);
	CHECK(host_sees("There is no Editor on this card"));
	bare_start(editor_card);
	press(TAB);
	CHECK(host_sees("Editor") && host_sees("Terminal") && host_sees("SuperBASIC"));
	press(BREAK BREAK LEFT LEFT LEFT ENTER);
	press("p" ENTER);
	CHECK(press("p" ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Applications/Editor/editor.pgz") && !strcmp(desk_told_path(), "/Projects/play.bas"));
	bare_start(editor_card);
	CHECK(press(TAB ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Applications/Editor/editor.pgz") && !*desk_told_path());

	/* all that the children have, by its kind */
	bare_start(full_card);
	CHECK(host_sees("Action") && host_sees("Board Games") && host_sees("Educational") && host_sees("Platform") && host_sees("Puzzles") && !host_sees("Chess"));
	CHECK(press("p" ENTER "p" ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Games/Platform/Prince of Persia/p.pgz"));
	bare_start(full_card);
	press(TAB);
	CHECK(host_sees("Creativity") && host_sees("Productivity") && host_sees("Programming") && host_sees("Utilities") && !host_sees("SuperBASIC"));
	CHECK(press("p" ENTER ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Applications/Productivity/Editor/p.pgz"));
	if (argc > 1) {
		bare_start(full_card);
		host_put_file("/System/names.txt", "Forge names 1\nnow 2\n1 0 Anna\n2 6 Boris\n3 3 Mila\n");
		bare_start(full_card);
		desk_clock(15, 45);
		press("e" ENTER DOWN);
		host_picture("build/desktop.ppm");
		press(TAB "p" "p" ENTER DOWN);
		host_picture("build/menus.ppm");
		host_forget_files();
	}

	/* no card, and an empty one */
	start(0);
	CHECK(host_sees("There is no card") && host_sees("No card"));
	CHECK(press(ENTER) == DO_NOTHING);
	press(DOWN UP BACK "x");
	start(bare_card);
	CHECK(host_sees("Nothing here yet"));

	/* the card goes away while a folder is open */
	start(sample_card);
	press("p" ENTER);
	host_card = 0;
	press(BACK);
	CHECK(host_sees("There is no card"));
	bare_start(0);
	CHECK(host_sees("There is no card") && press(ENTER DOWN "a") == DO_NOTHING);
	press(TAB);
	CHECK(host_sees("SuperBASIC") && press("s" ENTER " ") == DO_BASIC);
	bare_start(bare_card);
	CHECK(host_sees("No games yet"));

	/* the mouse */
	start(sample_card);
	CHECK(desk_click(3, 1) == DO_NOTHING && host_sees("About this K2"));
	desk_click(24, 1);
	CHECK(host_sees("Piano Coach") && host_sees("Programming"));
	desk_click(16, 1);
	CHECK(host_sees("Puzzles") && !host_sees("Programming"));
	desk_click(70, 40);
	CHECK(!host_sees("About this K2"));
	desk_click(6, 21);
	CHECK(!host_sees("C:/ "));
	desk_click(72, 8);
	desk_click(72, 8);
	CHECK(host_sees("C:/ "));

	/* the keys are named as they are on the keyboard */
	start(sample_card);
	CHECK(host_sees("RUN STOP") && host_sees("RETURN") && host_sees("BS"));
	press(BREAK);
	CHECK(host_sees("Next menu") && host_sees("Close"));

	/* the window moves: with the keys, and by its title */
	start(sample_card);
	i = host_row("C:/ ");
	press(BREAK LEFT LEFT DOWN ENTER);
	CHECK(host_sees("Move the window"));
	press(UP UP);
	CHECK(host_row("C:/ ") == (int)i - 4);
	press("\001");
	CHECK(host_row("C:/ ") == (int)i);
	press(DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN DOWN);
	CHECK(host_row("C:/ ") > (int)i && host_sees("RUN STOP") == 0);
	press("\001" ENTER);
	CHECK(!host_sees("Move the window"));
	desk_click(20, 21);
	desk_drag(30, 15);
	CHECK(host_row("C:/ ") == (int)i - 6);
	desk_drop();
	desk_drag(20, 21);
	CHECK(host_row("C:/ ") == (int)i - 6);
	press(TAB TAB);
	CHECK(host_sees("C:/ "));
	desk_click(20, 15);
	desk_drag(20, 21);
	desk_drag(10, 21);
	desk_drop();
	CHECK(host_row("C:/ ") == (int)i);

	/* who is here */
	host_forget_files();
	bare_start(sample_card);
	CHECK(host_sees("Who is here?"));
	press(BREAK);
	CHECK(host_row("Who is here?") == 2);          /* in the bar, and nothing else on the desktop */
	desk_click(60, 1);
	CHECK(host_sees("New") && !host_sees("that is me"));
	press(ENTER);
	CHECK(host_sees("What is your name?"));
	press(ENTER " " "anna" BACK "a Marinaaaa" ENTER);
	CHECK(host_sees("Choose a picture"));
	press(DOWN RIGHT ENTER);
	CHECK(host_sees("Anna Marin") && !host_sees("Who is here?"));
	CHECK(!strcmp(host_file_text("/System/names.txt"), "Forge names 1\nnext 2\nnow 1\n1 5 Anna Marin\n"));
	bare_start(sample_card);                        /* and still, after the K2 has been off */
	CHECK(host_sees("Anna Marin"));
	press(LEFT DOWN ENTER RIGHT ENTER "Ben" ENTER ENTER);      /* from the menu */
	CHECK(host_sees("Ben") && !host_sees("Anna Marin"));
	press(BREAK LEFT DOWN ENTER LEFT ENTER);
	CHECK(host_sees("Anna Marin"));
	host_put_file("/System/1-spelling.txt", "x");
	host_put_file("/System/1-sums.txt", "x");
	host_put_file("/System/2-sums.txt", "x");
	press(BREAK LEFT DOWN ENTER "dn");
	CHECK(host_sees("Anna Marin") && host_sees("take off the list"));
	press("dy");
	CHECK(!host_sees("Anna Marin") && !host_file_text("/System/1-spelling.txt") && !host_file_text("/System/1-sums.txt"));
	CHECK(host_file_text("/System/2-sums.txt") != 0);
	press(BREAK);
	CHECK(host_sees("Who is here?"));
	desk_click(60, 1);
	desk_click(18, 20);                             /* Ben, with the mouse */
	CHECK(host_sees("Ben") && !host_sees("Who is here?"));
	host_locked = 1;
	press(BREAK LEFT DOWN ENTER ENTER);
	CHECK(host_sees("That could not be kept"));
	host_locked = 0;
	host_put_file("/System/names.txt", "rubbish");
	bare_start(sample_card);
	press(LEFT DOWN ENTER);
	CHECK(host_sees("The names cannot be read"));
	press(" ");
	bare_start(0);
	press(LEFT DOWN ENTER);
	CHECK(host_sees("nothing can be kept"));
	press(" ");
	host_forget_files();

	/* odd cards */
	start(odd_card);
	CHECK(host_sees("elise.dat") && host_sees(" ? "));
	press("e");
	CHECK(host_sees("0 KB"));
	press(ENTER);
	CHECK(host_sees("Forge does not know what it is"));
	press(" " "v" ENTER);
	CHECK(host_sees("game.pgz"));

	/* a monkey: nothing is ever drawn off the screen, and nothing crashes */
	for (i = 0; i < 200000; i++) {
		static const char keys[] = UP DOWN LEFT RIGHT ENTER ENTER BREAK BACK TAB "pagzedy\001\005";

		roll = roll * 1103515245u + 12345u;
		if (roll >> 16 & 7)
			desk_key((u8)keys[(roll >> 19) % (sizeof keys - 1)]);
		else
			desk_click((u8)((roll >> 8) % 80), (u8)((roll >> 20) % 60));
		if ((roll >> 16 & 31) == 5)
			desk_drag((u8)((roll >> 9) % 80), (u8)((roll >> 21) % 60));
		if ((roll >> 16 & 63) == 9)
			desk_drop();
		if (i % 5000 == 0)
			host_card = i % 15000 ? sample_card : 0;
	}
	CHECK(host_wild == 0);
	CHECK_DONE("desk");
}
