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
	CHECK(l.count == 6 && !l.more);                 /* hidden ones are not there */
	CHECK(!strcmp(list_name(&l, 0), "Applications") && !strcmp(list_name(&l, 3), "Projects"));
	CHECK(!strcmp(list_name(&l, 4), "System") && l.kind[4] == KIND_FOLDER);
	CHECK(card_list("/Projects", &l) && l.count == 3);
	CHECK(!strcmp(list_name(&l, 0), "Examples") && !strcmp(list_name(&l, 1), "hello.bas") && l.kind[1] == KIND_TEXT);
	CHECK(card_list("/Projects/Examples", &l) && l.sectors[0] == 0xffff);
	CHECK(!card_list("/nowhere", &l) && !l.count);

	/* programs */
	card_apps(&a, &l);
	CHECK(a.count == 4 && a.groups == 1 && !strcmp(a.group[0], "Games"));
	CHECK(!strcmp(a.app[0].name, "Piano Coach") && !strcmp(a.app[0].path, "/Applications/Piano Coach/Coach.PGZ"));
	CHECK(a.app[0].group == GROUP_NONE);
	CHECK(!strcmp(a.app[1].name, "Invaders") && a.app[1].group == 0);
	CHECK(!strcmp(a.app[3].name, "old") && !strcmp(a.app[3].path, "/old/old.pgz"));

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
	CHECK_DONE("card");
}
