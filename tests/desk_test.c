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
	press(TAB ENTER);
}

int main(void)
{
	unsigned roll = 1, i;
	u8 action;

	/* what is there at first */
	start(sample_card);
	desk_clock(15, 45);
	CHECK(host_sees("Desktop") && host_sees("15:45") && host_sees("C:/ ") && host_sees("Applications"));
	CHECK(host_sees("C: SD card") && host_sees("BASIC") && host_sees("Piano Coach") && host_sees("GB free"));
	CHECK(!host_sees("Spotlight"));

	/* into folders and out again */
	press(RIGHT RIGHT RIGHT ENTER);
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

	/* the desktop is clear at first, and the top menu does everything */
	bare_start(sample_card);
	CHECK(!host_sees("C:/") && host_sees("C: SD card") && host_sees("Applications") && !host_sees("Close"));
	CHECK(press(ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Applications/Piano Coach/Coach.PGZ"));
	bare_start(sample_card);
	press(BREAK);
	CHECK(host_sees("About this K2") && host_sees("Restart"));
	press(RIGHT);
	CHECK(host_sees("Games") && host_sees("SuperBASIC") && host_sees("Editor") && host_sees("Terminal") && !host_sees("About this K2"));
	press(RIGHT);
	CHECK(host_sees("Invaders") && host_sees("Snake"));
	action = press(DOWN ENTER);
	CHECK(action == DO_RUN && !strcmp(desk_run_path(), "/Applications/Games/Snake/snake.pgz"));
	CHECK(!host_sees("SuperBASIC"));
	CHECK(press(BREAK RIGHT DOWN ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Applications/Piano Coach/Coach.PGZ"));
	CHECK(press(BREAK RIGHT UP ENTER) == DO_BASIC);
	press(BREAK LEFT);
	CHECK(host_sees("Read the card again"));
	press(LEFT);
	CHECK(host_sees("Go up a folder"));
	press(BREAK);
	CHECK(!host_sees("Go up a folder"));
	press(BREAK LEFT LEFT ENTER);                   /* File: open the card */
	CHECK(host_sees("C:/ "));
	press("p" BREAK LEFT LEFT DOWN ENTER);          /* open what is chosen */
	CHECK(host_sees("C:/Projects "));
	press(BREAK LEFT LEFT DOWN DOWN ENTER);         /* up a folder */
	CHECK(host_sees("C:/ "));
	press(BREAK LEFT LEFT UP ENTER);                /* close the window */
	CHECK(!host_sees("C:/"));
	CHECK(press(BREAK UP ENTER) == DO_RESTART);
	press(BREAK ENTER);
	CHECK(host_sees("Forge, first desktop"));
	press(" ");
	CHECK(!host_sees("Forge, first desktop"));

	/* the row of programs, and the drive */
	start(sample_card);
	press(TAB);
	CHECK(press(ENTER) == DO_RUN && !strcmp(desk_run_path(), "/Applications/Piano Coach/Coach.PGZ"));
	CHECK(press(RIGHT RIGHT RIGHT RIGHT ENTER) == DO_BASIC);
	press(BREAK LEFT LEFT UP ENTER);                /* close the window */
	CHECK(!host_sees("C:/ "));
	press(TAB ENTER);
	CHECK(host_sees("C:/ "));

	/* no card, and an empty one */
	start(0);
	CHECK(host_sees("There is no card") && host_sees("No card") && host_sees("BASIC"));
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

	/* the mouse */
	start(sample_card);
	CHECK(desk_click(1, 1) == DO_NOTHING && host_sees("About this K2"));
	desk_click(16, 1);
	CHECK(host_sees("Piano Coach") && host_sees("Games"));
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
	CHECK(host_sees("Close the menu"));

	/* the window moves: with the keys, and by its title */
	start(sample_card);
	i = host_row("C:/ ");
	press(BREAK LEFT DOWN ENTER);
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
	press(TAB TAB TAB);
	CHECK(host_sees("C:/ "));
	desk_click(20, 15);
	desk_drag(20, 21);
	desk_drag(10, 21);
	desk_drop();
	CHECK(host_row("C:/ ") == (int)i);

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
		static const char keys[] = UP DOWN LEFT RIGHT ENTER ENTER BREAK BACK TAB "pagze\001\005";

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
