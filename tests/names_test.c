#include "check.h"
#include "sample_card.h"
#include "../src/names.h"

#include <string.h>

int main(void)
{
	struct kids k, l;
	char path[PATH_MAX_LEN];
	unsigned roll = 7, i, j;

	host_card = sample_card;
	host_forget_files();
	(void)odd_card;
	CHECK(names_load(&k) == NAMES_NEW && k.count == 0 && k.now == KID_NONE && k.next == 1);
	CHECK(names_add(&k, "Anna", 0) && names_add(&k, "Ben the Third", 5));
	CHECK(k.count == 2 && k.now == 1 && !strcmp(k.kid[1].name, "Ben the Th"));
	CHECK(names_save(&k));
	CHECK(!strcmp(host_file_text(NAMES_PATH), "Forge names 1\nnext 3\nnow 2\n1 0 Anna\n2 5 Ben the Th\n"));
	CHECK(names_load(&l) == NAMES_FINE && l.count == 2 && l.now == 1 && l.next == 3 && l.kid[1].face == 5);

	/* a number is never used again, not even the last one's */
	names_remove(&l, 1);
	CHECK(l.count == 1 && l.now == KID_NONE && names_save(&l) && names_load(&k) == NAMES_FINE);
	CHECK(names_add(&k, "Cat", 1) && k.kid[1].number == 3);
	names_remove(&k, 0);
	CHECK(k.count == 1 && k.now == 0 && !strcmp(k.kid[0].name, "Cat"));
	names_remove(&k, 5);
	CHECK(k.count == 1);

	/* no more than eight, and all eight with the longest names fit the file */
	host_forget_files();
	names_load(&k);
	k.next = 91;
	for (i = 0; i < 8; i++)
		CHECK(names_add(&k, "WWWWWWWWWW", 7));
	CHECK(!names_add(&k, "Nine", 1) && names_save(&k) && names_load(&l) == NAMES_FINE);
	CHECK(l.count == 8 && l.now == 7 && l.kid[7].number == 98);

	/* what a person may have done to the file */
	host_put_file(NAMES_PATH, "Forge names 1\r\nnow 7\r\n7 3 Eva\r\n\r\n7 1 Twice\r\n0 1 Zero\r\n100 1 Big\r\n8 9\r\nhello\r\n9 12 Zoe");
	CHECK(names_load(&k) == NAMES_FINE && k.count == 2 && !strcmp(k.kid[0].name, "Eva") && k.now == 0);
	CHECK(!strcmp(k.kid[1].name, "Zoe") && k.kid[1].face < FACES && k.next == 10);
	host_put_file(NAMES_PATH, "something else");
	CHECK(names_load(&k) == NAMES_TROUBLE && k.count == 0 && k.now == KID_NONE);
	host_put_file(NAMES_PATH, "");
	CHECK(names_load(&k) == NAMES_TROUBLE);
	for (i = 0; i < 20000; i++) {                   /* rubbish never does harm */
		char text[256] = "Forge names 1\n";

		for (j = 14; j < 60 + i % 180; j++) {
			roll = roll * 1103515245u + 12345u;
			text[j] = "0123456789 \n\nnowext Az\r\t\377"[(roll >> 16) % 25];
		}
		host_put_file(NAMES_PATH, text);
		names_load(&k);
		if (k.count > KIDS_MAX || (k.now != KID_NONE && k.now >= k.count))
			break;
	}
	CHECK(i == 20000);

	/* results */
	names_file(path, 3, "spelling");
	CHECK(!strcmp(path, "/System/3-spelling.txt"));
	names_file(path, 42, "sums");
	CHECK(!strcmp(path, "/System/42-sums.txt"));
	CHECK(names_is_file("3-spelling.txt", 3) && !names_is_file("33-spelling.txt", 3) && !names_is_file("names.txt", 3));
	CHECK(!names_is_file("-x", 3) && !names_is_file("3", 3));
	CHECK_DONE("names");
}
