#include "check.h"
#include "sample_card.h"
#include "../src/card.h"

#include <string.h>

static struct listing l;
static struct apps a;

int main(void)
{
	char path[PATH_MAX_LEN], out[40];
	u8 i;

	/* paths */
	strcpy(path, "/");
	CHECK(path_add(path, "Projects") && !strcmp(path, "/Projects"));
	CHECK(path_add(path, "Examples") && !strcmp(path, "/Projects/Examples"));
	path_up(path);
	CHECK(!strcmp(path, "/Projects"));
	path_up(path);
	CHECK(!strcmp(path, "/"));
	path_up(path);
	CHECK(!strcmp(path, "/"));
	for (i = 0; i < 40 && path_add(path, "abcdefgh"); i++)
		;
	CHECK(i == 12 && strlen(path) == 108);          /* full: left as it was */
	CHECK(!path_add(path, "abc") && path_add(path, "ab") && strlen(path) == PATH_MAX_LEN - 1);

	/* names */
	CHECK(same_name("Coach.PGZ", "coach.pgz") && !same_name("coach", "coac"));
	CHECK(ends_with("A.Pgz", ".pgz") && !ends_with(".pgz", ".pgz") && !ends_with("z", ".pgz"));
	shorten(out, "numbers.pas", 13);
	CHECK(!strcmp(out, "numbers.pas"));
	shorten(out, "a very long name", 13);
	CHECK(!strcmp(out, "a very long ~"));
	shorten(out, "exactly13long", 13);
	CHECK(!strcmp(out, "exactly13long"));

	/* sizes */
	CHECK(size_words(out, 0) == 4 && !strcmp(out, "0 KB"));
	size_words(out, 1);
	CHECK(!strcmp(out, "1 KB"));
	size_words(out, 124);
	CHECK(!strcmp(out, "62 KB"));
	size_words(out, 20480);
	CHECK(!strcmp(out, "10 MB"));
	size_words(out, 0xffff);
	CHECK(!strcmp(out, "over 32 MB"));
	free_words(out, 31247360ul);
	CHECK(!strcmp(out, "29.7 GB free"));
	free_words(out, 2048);
	CHECK(!strcmp(out, "2 MB free"));

	/* listing */
	CHECK(!card_list("/", &l));                     /* no card */
	host_card = sample_card;
	CHECK(card_list("/", &l));
	CHECK(l.count == 7 && !l.more);                 /* hidden ones are not there */
	CHECK(!strcmp(list_name(&l, 0), "Applications") && !strcmp(list_name(&l, 4), "Projects"));
	CHECK(!strcmp(list_name(&l, 5), "System") && l.kind[5] == KIND_FOLDER);
	CHECK(card_list("/Projects", &l) && l.count == 3);
	CHECK(!strcmp(list_name(&l, 0), "Examples") && !strcmp(list_name(&l, 1), "hello.bas") && l.kind[1] == KIND_TEXT);
	CHECK(card_list("/Projects/Examples", &l) && l.sectors[0] == 0xffff);
	CHECK(!card_list("/nowhere", &l) && !l.count);

	/* programs */
	card_apps(&a, &l);
	CHECK(a.count == 7 && a.groups == 3);
	CHECK(!strcmp(a.group[0], "Action") && a.group_in[0] == IN_GAMES && !strcmp(a.group[1], "Puzzles") && a.group_in[1] == IN_GAMES);
	CHECK(!strcmp(a.group[2], "Programming") && a.group_in[2] == IN_APPS);
	CHECK(!strcmp(a.app[0].name, "Loose") && a.app[0].group == IN_GAMES && !strcmp(app_path(&a, 0), "/Games/Loose/loose.pgz"));
	CHECK(!strcmp(a.app[1].name, "Piano Coach") && a.app[1].group == IN_APPS && !strcmp(app_path(&a, 1), "/Applications/Piano Coach/Coach.PGZ"));
	CHECK(!strcmp(a.app[2].name, "Invaders") && a.app[2].group == 0);
	CHECK(!strcmp(a.app[3].name, "Snake") && !strcmp(app_path(&a, 3), "/Games/Action/Snake/play.pgz"));    /* the first of two by name */
	CHECK(!strcmp(a.app[6].name, "old") && a.app[6].group == IN_APPS && !strcmp(app_path(&a, 6), "/old/old.pgz"));

	/* more than there is room for */
	{
		static char names[120][12];
		static struct host_file many[121];

		for (i = 0; i < 120; i++) {
			snprintf(names[i], sizeof(names[i]), "/f%03d", 119 - i);
			many[i].path = names[i];
		}
		host_card = many;
		CHECK(card_list("/", &l) && l.count == LIST_MAX && l.more);
		for (i = 1; i < l.count; i++)
			CHECK(strcmp(list_name(&l, i - 1), list_name(&l, i)) < 0);
	}
	/* more programs than there is room for, with long paths */
	{
		static char dir[160][64], pgz[160][96];
		static struct host_file lots[400];
		u16 n = 0, k;

		lots[n++].path = "/Games";
		lots[0].folder = 1;
		for (k = 0; k < 140; k++) {
			if (k % 10 == 0) {
				snprintf(dir[k / 10], sizeof(dir[0]), "/Games/Kind of game %02d", k / 10);
				lots[n].path = dir[k / 10];
				lots[n++].folder = 1;
			}
			snprintf(dir[20 + k], sizeof(dir[0]), "/Games/Kind of game %02d/Game number %03d", k / 10, k);
			lots[n].path = dir[20 + k];
			lots[n++].folder = 1;
			snprintf(pgz[k], sizeof(pgz[0]), "%s/a_name_that_is_long.pgz", dir[20 + k]);
			lots[n++].path = pgz[k];
		}
		host_card = lots;
		card_apps(&a, &l);
		CHECK(a.groups == 14 && a.count > 30 && a.count <= APPS_MAX && a.used <= PATHS_ROOM);
		for (i = 0; i < a.count; i++)
			CHECK(ends_with(app_path(&a, i), "a_name_that_is_long.pgz"));
	}
	CHECK_DONE("card");
}
