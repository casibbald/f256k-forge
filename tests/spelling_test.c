/* The game's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#include "../programs/spelling-b/spell.c"
#include "../programs/spelling-b/words.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

#define HOME "/Applications/Spelling B"

static const struct host_file card[] = {
	{ "/Applications", 1, 0 }, { HOME, 1, 0 }, { HOME "/spelling.pgz", 0, 60 },
	{ HOME "/Bulgarian", 1, 0 }, { HOME "/English", 1, 0 }, { HOME "/Empty", 1, 0 }, { 0, 0, 0 }
};
static const struct host_file no_words[] = { { "/Applications", 1, 0 }, { HOME, 1, 0 }, { HOME "/Empty", 1, 0 }, { 0, 0, 0 } };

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

static u8 place_of(u8 letter)
{
	u8 i;

	for (i = 0; words_letters()[i]; i++)
		if ((u8)words_letters()[i] == letter)
			return i;
	return 0xff;
}

/* Go to a letter with the arrows and take it. */
static void take(u8 i)
{
	if (in_word)
		prog_key(KEY_DOWN);
	while (choice != i)
		prog_key(KEY_RIGHT);
	prog_key(KEY_ENTER);
}

static u8 not_in_word(void)
{
	u8 i;

	for (i = 0; i < letters; i++)
		if (!used[i] && !strchr(word, words_letters()[i]))
			return i;
	return 0xff;
}

static void play_word(int well)
{
	u8 i;

	if (state == AT_LOOK)
		ticks(400);
	CHECK(state == AT_PLAY);
	for (i = 0; state == AT_PLAY && i < 60; i++)
		if (!well)
			take(not_in_word());
		else
			take(place_of((u8)word[place]));
	CHECK(state == AT_SHOWN && won == well);
	ticks(100);
	CHECK(bee_x == (well ? BEE_AT_FLOWER : 0));
}

static void check_language(const char *folder, u8 expect_letters)
{
	char path[200], seen[400][WORD_LONGEST + 1];
	int  n = 0, i, k;
	u8   level, w;

	for (level = 1; level <= LEVELS; level++) {
		snprintf(path, sizeof path, "%s/%s", HOME, folder);
		CHECK(words_load(path, level));
		CHECK(words_count() >= 60);
		CHECK(strlen(words_letters()) == expect_letters && expect_letters <= LETTERS_MAX);
		CHECK(pool_used < POOL - 400);
		for (i = 0; i < SAYS; i++)
			if (!say_at[i]) {
				printf("  %s does not say \"%s\"\n", folder, say_name[i]);
				CHECK(0);
			}
		for (w = 0; w < words_count(); w++) {
			const char *c = words_word(w), *s = words_clue(w), *gap = strstr(s, "___");

			CHECK(strlen(c) >= 2 && strlen(c) <= WORD_LONGEST);
			CHECK(gap && !strstr(gap + 3, "_"));
			CHECK(strlen(s) - 3 + strlen(c) <= 68);         /* it must fit its box, with the word in it */
			for (k = 0; k < n; k++)
				if (!strcmp(seen[k], c))
					CHECK(!"a word that is there twice");
			strcpy(seen[n++], c);
			for (k = 0; k < w; k++)
				CHECK(words_hash((u8)k) != words_hash(w));
		}
	}
	CHECK(words_load(path, 9) == 0);
	for (i = 0; i < SAYS; i++)
		CHECK(strlen(words_say((u8)i)) <= 42);
	/* every letter has a key, and each its own */
	words_load(path, 1);
	for (i = 0; i < expect_letters; i++)
		CHECK(words_key((u8)(alphabet_keys[0] ? alphabet_keys[i] : alphabet[i])) == i);
	/* a hint line that runs off the screen would be cut */
	CHECK(2 + 3 + (int)strlen(words_say(SAY_ARROWS)) + (int)strlen(words_say(SAY_MOVE)) + 3 + 9 + (int)strlen(words_say(SAY_CHOOSE)) + 3 + 5 + (int)strlen(words_say(SAY_BACK)) + 3 + 11 + (int)strlen(words_say(SAY_LEAVE)) < 78);
}

int main(int argc, char **argv)
{
	static const char names[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
	unsigned r = 9, i;
	u8 k, lost;

	host_mount = HOME;
	host_mounted = argc > 1 ? argv[1] : "programs/spelling-b/languages";
	host_card = card;
	if (argc > 3) {
		host_mounted = "programs/spelling-b/languages";
		return run_script(HOME, argc, argv);
	}
	check_language("English", 26);
	check_language("Bulgarian", 30);
	CHECK(words_key('a') == 0 && words_key('Q') == 29 && words_key('`') == 23 && words_key('5') == 0xff);

	/* a guest: English comes second on this card, and the folder without words is passed over */
	host_forget_files();
	host_clear();
	prog_start(HOME, 1);
	CHECK(state == AT_HOME && languages == 2 && host_sees("Spelling B"));
	CHECK(row == ROW_START);
	keys(DOWN RIGHT);
	CHECK(language == 1 && host_sees("English") && host_sees("How to play"));
	keys(UP ENTER);
	CHECK(state == AT_PLAY && host_sees("___") && host_sees("Level 1") && queued == ROUND);

	/* a letter goes to the marked place, and to no other: SHEEP wants its E twice */
	word = "SHEEP";
	word_length = 5;
	CHECK(in_word && place == 0);
	k = place_of('E');
	take(k);                                        /* there is an E, but not here: that is said, and costs nothing */
	CHECK(put[0] == k + 1 && !shown[2] && !shown[3] && wrongs == 0 && used[k] == 0 && host_sees("not here"));
	keys("\010");
	CHECK(!put[0] && !host_sees("not here"));
	keys("s");
	CHECK(shown[0] && place == 1);
	keys(UP);
	CHECK(in_word);
	keys(RIGHT);
	CHECK(place == 2);
	keys("e");
	CHECK(shown[2] && !shown[3] && place == 3 && used[k] == 1 && open_letters == 2);
	keys(LEFT);                                     /* over the one that is right already */
	CHECK(place == 1);
	keys(RIGHT "e" LEFT "eh");                      /* there is none left for another E: wrong; then H over it */
	CHECK(shown[3] && shown[1] && wrongs == 1 && place == 4 && !put[1] && used[k] == 2);
	keys("p");
	CHECK(state == AT_SHOWN && won);
	keys(BREAK ENTER);
	/* a wrong letter stands there until it is taken back, with what it has cost */
	word = "SHEEP";
	word_length = 5;
	keys("e" RIGHT RIGHT "z" LEFT "z");
	CHECK(put[2] == place_of('Z') + 1 && wrongs == 1 && place == 1 && !put[1]);
	keys("\010");                                   /* nothing here: the nearest before it */
	CHECK(place == 0 && !put[0] && put[2] && wrongs == 1);
	keys("\010");
	CHECK(place == 2 && !put[2] && wrongs == 0 && !used[place_of('Z')] && bee_to == BEE_HOME);
	keys(BREAK ENTER);
	tunes_played[TUNE_WRONG] = 0;

	/* a word guessed well: a wrong letter blows the bee back, the same again does nothing */
	take(not_in_word());
	CHECK(wrongs == 1 && bee_to == BEE_HOME - BEE_STEP && tunes_played[TUNE_WRONG] == 1);
	keys(ENTER ENTER);
	CHECK(wrongs == 1);
	/* BS takes it back, and more often than there is something to take it does nothing */
	k = choice;
	CHECK(put[0] == k + 1);
	keys("\010");
	CHECK(wrongs == 0 && !used[k] && !put[0] && bee_to == BEE_HOME);
	keys("\010\010");
	CHECK(wrongs == 0 && bee_to == BEE_HOME);
	for (i = 0; i < WRONG_MAX - 1; i++)
		take(not_in_word());
	CHECK(wrongs == WRONG_MAX - 1 && state == AT_PLAY);
	keys("\010\010\010");                       /* only the last stands there: the others were written over */
	CHECK(wrongs == WRONG_MAX - 2);
	wrongs = 1;
	bee_to = BEE_HOME - BEE_STEP;
	play_word(1);
	CHECK(!host_sees("___"));
	keys(ENTER);
	CHECK(asked == 1 && state == AT_PLAY && bee_x == BEE_HOME);

	/* a lost word is shown, and comes back at the end */
	play_word(0);
	CHECK(host_sees("Nearly!") && queued == ROUND + 1 && queue[ROUND] == queue[1]);
	keys(ENTER);
	for (i = 2; i < ROUND + 1u; i++) {
		play_word(1);
		keys(ENTER);
	}
	CHECK(state == AT_END && host_sees("Right the first time: 9") && went_up && kept[language].level == 2);
	CHECK(host_sees("You go up a level!") && !host_file_text("/System/1-spelling.txt"));      /* a guest: nothing is kept */
	keys(ENTER);
	CHECK(state == AT_HOME);
	CHECK(prog_key(KEY_BREAK) == KIT_LEAVE);

	/* a child: what went wrong is kept, and asked first the next time */
	host_put_file("/System/names.txt", names);
	prog_start(HOME, 77);
	CHECK(host_sees("Anna"));
	keys(UP UP UP UP RIGHT DOWN RIGHT DOWN DOWN DOWN ENTER);         /* English, Spell */
	CHECK(state == AT_LOOK && in_order && language == 1 && host_sees("Look well"));
	lost = queue[0];
	play_word(0);
	keys(ENTER);
	while (state != AT_END) {
		play_word(asked < 4 ? 0 : 1);
		keys(ENTER);
	}
	CHECK(!went_up && kept[1].count == 4 && host_file_text("/System/1-spelling.txt"));
	CHECK(!strncmp(host_file_text("/System/1-spelling.txt"), "Spelling B 1\nlast English\nspell\n= Bulgarian 1\n= English 1 ", 57));
	prog_start(HOME, 1234);
	CHECK(language == 1 && in_order && kept[1].count == 4 && host_sees("Spell: the letters"));
	keys(ENTER);
	CHECK(queue[0] == lost);
	play_word(1);
	CHECK(kept[1].count == 3);
	keys(BREAK);
	CHECK(state == AT_HOME);
	host_put_file("/System/names.txt", "Forge names 1\nnow 2\n1 0 Anna\n2 6 Boris\n");
	prog_start(HOME, 5);                           /* the other child has a level of his own */
	CHECK(host_sees("Boris") && language == 0 && !in_order && kept[1].count == 0);

	/* in order: a right letter in the wrong place is wrong, and may be used again later */
	keys(UP UP UP UP RIGHT DOWN RIGHT DOWN DOWN DOWN ENTER);
	ticks(400);
	k = place_of((u8)word[1]);
	if (word[0] != word[1]) {
		take(k);
		CHECK(wrongs == 1 && used[k] == 2);
		take(place_of((u8)word[0]));
		CHECK(!used[k] && open_letters == 1);
		take(k);
		CHECK(open_letters >= 2 || state == AT_SHOWN);
	}

	/* typed letters, Bulgarian by the phonetic keys */
	keys(BREAK UP UP UP UP RIGHT DOWN RIGHT DOWN DOWN DOWN ENTER);
	CHECK(language == 0 && state == AT_PLAY);
	for (i = 0; state == AT_PLAY && i < WORD_LONGEST; i++) {
		if (word[i])
			prog_key((u8)alphabet_keys[place_of((u8)word[i])]);
	}
	CHECK(state == AT_SHOWN && won);

	/* what a person may have done to the file, and cards without words */
	host_put_file("/System/2-spelling.txt", "Spelling B 1\nlast Klingon\n= English 9 zz\n= Bulgarian 3 12 34\n= English 2 1a2b 3c4\n=\n= \n");
	prog_start(HOME, 5);
	CHECK(state == AT_HOME && kept[1].level == 2 && kept[1].count == 1 && kept[0].level == 3 && kept[0].count == 0);
	host_card = no_words;
	prog_start(HOME, 5);
	CHECK(state == AT_TROUBLE && host_sees("There are no words") && prog_key(KEY_BREAK) == KIT_LEAVE);
	host_card = 0;
	prog_start(HOME, 5);
	CHECK(state == AT_TROUBLE);

	/* a monkey */
	host_card = card;
	host_wild = 0;
	prog_start(HOME, 3);
	for (i = 0; i < 150000; i++) {
		static const char some[] = UP DOWN LEFT RIGHT ENTER ENTER ENTER BREAK "aeiourstlnzq[]x7\001\010";

		r = r * 1103515245u + 12345u;
		if ((r >> 16 & 1023) != 5)
			prog_key((u8)some[(r >> 19) % (sizeof some - 1)] == KEY_BREAK && (r >> 12 & 7) ? KEY_ENTER : (u8)some[(r >> 19) % (sizeof some - 1)]);
		ticks((int)(r >> 28));
		if (state > AT_TROUBLE || queued > QUEUE_MAX || kept[language].count > AGAIN_MAX || kept[language].level > LEVELS)
			break;
	}
	CHECK(i == 150000 && host_wild == 0);

	/* pictures for the documents, when asked */
	if (argc > 2) {
		host_put_file("/System/names.txt", names);
		host_put_file("/System/1-spelling.txt", "Spelling B 1\nlast English\nguess\n= English 2\n= Bulgarian 2\n");
		host_clear();
		prog_start(HOME, 99);
		host_picture("build/spelling-home.ppm");
		keys(ENTER "s" RIGHT "epn");
		ticks(30);
		host_picture("build/spelling-guess.ppm");
		keys(BREAK UP UP UP UP RIGHT DOWN DOWN DOWN DOWN ENTER);
		for (i = 0; i < 2; i++)
			prog_key((u8)alphabet_keys[place_of((u8)word[i])]);
		take(not_in_word());
		ticks(30);
		host_picture("build/spelling-bulgarian.ppm");
		play_word(1);
		host_picture("build/spelling-done.ppm");
	}
	CHECK_DONE("spelling b");
}
