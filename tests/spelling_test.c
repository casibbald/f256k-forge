/* The game's own insides are looked at too, so it is included, not linked. */
#include "check.h"
#include "plat_host.h"
#include "../programs/spelling-b/spell.c"
#include "../programs/spelling-b/words.c"
#include "../programs/kit/kit.c"
#include "script.h"

#include <string.h>

#define HOME "/Games/Educational/Spelling B"

static const char *const topic_list[] = { "words", "animals", "food", "home", "school", "nature", "body", "people", "travel", "games", "stars", "tales", "hard", "ours" };
static struct host_file card[1500];

/* The card as it is made: two languages, each word but the family's own with its recording. */
static void make_card(void)
{
	static const char *const folder[] = { "/Games", "/Games/Educational", HOME, HOME "/Bulgarian", HOME "/English", HOME "/Empty" };
	static char paths[1500][100];
	int n = 0, l, t, i;

	for (i = 0; i < 6; i++, n++) {
		snprintf(paths[n], 100, "%s", folder[i]);
		card[n].folder = 1;
	}
	for (l = 3; l < 5; l++) {
		for (t = 0; t < 14; t++, n++)
			snprintf(paths[n], 100, "%s/%s.txt", folder[l], topic_list[t]);
		snprintf(paths[n], 100, "%s/voice", folder[l]);
		card[n++].folder = 1;
		for (t = 1; t < 13; t++) {
			snprintf(paths[n], 100, "%s/voice/%s", folder[l], topic_list[t]);
			card[n++].folder = 1;
			for (i = 1; i <= 56; i++, n++)
				snprintf(paths[n], 100, "%s/voice/%s/%02d.mp3", folder[l], topic_list[t], i);
		}
	}
	for (i = 0; i < n; i++)
		card[i].path = paths[i];
}

static const struct host_file no_words[] = { { "/Games", 1, 0 }, { HOME, 1, 0 }, { HOME "/Empty", 1, 0 }, { 0, 0, 0 } };

static int tunes_played[5];
void kit_tune(u8 which) { tunes_played[which]++; }

static char said_last[PATH_MAX_LEN];
static int  said_times;
void voice_say(const char *path)
{
	CHECK(plat_open(path));                         /* the file is really there */
	plat_shut();
	strcpy(said_last, path);
	said_times++;
}

static void ticks(int n) { while (n--) prog_tick(); }
static void keys(const char *k) { for (; *k; k++) prog_key((u8)*k); }

#define UP      "\020"
#define DOWN    "\016"
#define LEFT    "\002"
#define RIGHT   "\006"
#define ENTER   "\015"
#define BREAK   "\003"

static u8 key_for(u8 letter)
{
	u8 i;

	for (i = 0; words_letters()[i]; i++)
		if ((u8)words_letters()[i] == letter)
			return (u8)(alphabet_keys[0] ? alphabet_keys[i] : alphabet[i]);
	return '5';
}

static u8 not_in_word(void)
{
	u8 i;

	for (i = 0; i < letters; i++)
		if (used[i] != 2 && !strchr(word, tile_letter(i)))
			return i;
	return 0xff;
}

static void play_word(int well)
{
	int i;

	if (state == AT_LOOK)
		ticks(400);
	CHECK(state == AT_PLAY);
	for (i = 0; state == AT_PLAY && i < 200; i++) {
		if (way == WAY_MISTAKE) {
			if (well)
				while (place != bad_at)
					keys(RIGHT);
			else
				keys(RIGHT);
		}
		if (well)
			prog_key(key_for((u8)word[place]));
		else if (way == WAY_MIXED) {            /* any tile that is wrong here; when none is, the right one is wrong elsewhere */
			while (used[choice] || deal[choice] == (u8)word[place]) {
				keys(RIGHT);
				if (++i > 190)
					break;
			}
			if (i > 190)
				break;
			keys(ENTER);
		} else
			prog_key(key_for(tile_letter(not_in_word())));
	}
}

static void lose_word(void)                     /* a mixed word of two letters cannot be lost: there the word is given up */
{
	play_word(0);
	if (state == AT_PLAY)
		word_done(0);
	CHECK(state == AT_SHOWN && !won);
}

static void win_word(void)
{
	play_word(1);
	CHECK(state == AT_SHOWN && won);
	ticks(100);
	CHECK(bee_x == BEE_AT_FLOWER);
}

static void start(u8 the_play, u8 the_level)
{
	while (state != AT_HOME)
		keys(BREAK);
	play = the_play;
	kept[language].level = the_level;
	row = ROW_START;
	keys(ENTER);
}

/* ---- the files ---- */
static void check_language(const char *folder, u8 expect_letters)
{
	char path[200], seen[TOPIC_WORDS][WORD_LONGEST + 1];
	int  levels[LEVELS + 1], all = 0, i, k;
	u8   t, w;
	u16  biggest = 0, second = 0;

	snprintf(path, sizeof path, "%s/%s", HOME, folder);
	CHECK(words_language(path));
	CHECK(topics_count() == 13);
	CHECK(strlen(words_letters()) == expect_letters && expect_letters <= LETTERS_MAX);
	CHECK(said_used < SAID - 100);
	CHECK(strlen(words_pairs()) >= 20 && !(strlen(words_pairs()) & 1));
	for (i = 0; words_pairs()[i]; i++)
		CHECK(strchr(words_letters(), words_pairs()[i]) != 0);
	for (i = 0; i < SAYS; i++)
		if (!say_at[i]) {
			printf("  %s does not say number %d\n", folder, i);
			CHECK(0);
		}
	for (t = 0; t < topics_count(); t++) {
		CHECK(strlen(topic_name(t)) <= 14);
		for (k = 0; k < t; k++)                 /* what is kept has only these two */
			CHECK(strncmp(topic_file(t), topic_file((u8)k), 2));
		CHECK(words_load(path, t, NO_TOPIC));
		if (pool_used > biggest) {
			second = biggest;
			biggest = pool_used;
		} else if (pool_used > second)
			second = pool_used;
		memset(levels, 0, sizeof levels);
		for (w = 0; w < words_count(); w++) {
			const char *c = words_word(w), *s = words_clue(w), *gap = strstr(s, "___");

			CHECK(strlen(c) >= 2 && strlen(c) <= WORD_LONGEST);
			CHECK(words_place(w) == w && words_topic(w) == t);
			CHECK(!*s || (gap && !strstr(gap + 3, "_")));
			CHECK(!*s || strlen(s) - 3 + strlen(c) <= 68);          /* it must fit its box, with the word in it */
			levels[words_level(w)]++;
			for (k = 0; k < w; k++) {
				if (!strcmp(seen[k], c))
					CHECK(!"a word that is there twice");
				CHECK(words_hash((u8)k) != words_hash(w));
			}
			strcpy(seen[w], c);
		}
		all += words_count();
		if (strcmp(topic_file(t), "ours")) {
			CHECK(words_count() >= 50);
			for (i = 1; i <= LEVELS; i++)
				CHECK(levels[i] >= 10);
		}
	}
	CHECK(all >= 650);
	CHECK(biggest + second < POOL);
	for (i = 0; i < SAYS; i++)
		CHECK(strlen(words_say((u8)i)) <= (i == SAY_FIX ? 72 : 42));
	/* every letter has a key, and each its own */
	for (i = 0; i < expect_letters; i++)
		CHECK(words_key((u8)(alphabet_keys[0] ? alphabet_keys[i] : alphabet[i])) == i);
	/* a hint line that runs off the screen would be cut */
	CHECK(3 + 3 + (int)strlen(words_say(SAY_ARROWS)) + (int)strlen(words_say(SAY_MOVE)) + 3 + 9 + (int)strlen(words_say(SAY_CHOOSE)) + 3 + 5 + (int)strlen(words_say(SAY_BACK)) + 3 + 11 + (int)strlen(words_say(SAY_LEAVE)) < 78);
	CHECK(3 + 9 + (int)strlen(words_say(SAY_OTHER)) + 3 + 8 + (int)strlen(words_say(SAY_HELP)) + 3 + 5 + (int)strlen(words_say(SAY_BACK)) + 3 + 11 + (int)strlen(words_say(SAY_LEAVE)) < 78);
	CHECK(28 + (int)strlen(words_say(SAY_LEVEL)) + 3 < 42 && 62 + (int)strlen(words_say(SAY_WORD)) + 6 < 78);
	CHECK(48 + 4 + (int)strlen(words_say(SAY_KNOWN)) <= 65);
}

/* ---- crosswords ---- */
static void check_laid(void)
{
	int i, k, c, crossing, letters_there = 0, sum = 0, in_grid = 0;

	for (i = 0; i < GRID_CELLS; i++)
		in_grid += grid[i] != 0;
	for (i = 0; i < laid_n; i++) {
		const char *w = words_word(laid[i].word);

		CHECK(strlen(w) == laid[i].length);
		crossing = 0;
		c = cell_of(laid[i].x, laid[i].y);
		for (k = 0; k < laid[i].length; k++) {
			CHECK(c < GRID_CELLS && grid[c] == (u8)w[k]);
			crossing += grid_ways[c] == 3;
			c += laid[i].down ? GRID_WIDE : 1;
		}
		CHECK(crossing > 0);
		sum += crossing;
		letters_there += laid[i].length;
		for (k = 0; k < i; k++)
			CHECK(laid[k].word != laid[i].word);
	}
	CHECK(letters_there - sum / 2 == in_grid);
	/* what stands side by side is a word: every run of two letters or more has been laid */
	for (i = 0; i < GRID_HIGH; i++)
		for (k = 0; k + 1 < GRID_WIDE; k++)
			if (grid[cell_of((u8)k, (u8)i)] && grid[cell_of((u8)(k + 1), (u8)i)])
				CHECK(grid_ways[cell_of((u8)k, (u8)i)] & grid_ways[cell_of((u8)(k + 1), (u8)i)] & 1);
	for (i = 0; i + 1 < GRID_HIGH; i++)
		for (k = 0; k < GRID_WIDE; k++)
			if (grid[cell_of((u8)k, (u8)i)] && grid[cell_of((u8)k, (u8)(i + 1))])
				CHECK(grid_ways[cell_of((u8)k, (u8)i)] & grid_ways[cell_of((u8)k, (u8)(i + 1))] & 2);
}

static void solve_cross(void)
{
	int i;

	for (i = 0; i < 300 && state == AT_CROSS; i++)
		prog_key(key_for(grid[cell_of(cell_x, cell_y)]));
	CHECK(state == AT_CROSSED);
}

int main(int argc, char **argv)
{
	static const char names[] = "Forge names 1\nnext 3\nnow 1\n1 0 Anna\n2 6 Boris\n";
	unsigned r = 9, i;
	u8 k, few = 99, most = 0;
	u16 was;

	host_mount = HOME;
	host_mounted = argc > 1 ? argv[1] : "programs/spelling-b/languages";
	make_card();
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
	CHECK(state == AT_HOME && languages == 2 && host_sees("Spelling B") && row == ROW_START);
	keys(DOWN RIGHT);
	CHECK(language == 1 && host_sees("English") && host_sees("How to play") && host_sees("A surprise") && host_sees("Egg"));
	keys(UP ENTER);
	CHECK(state != AT_HOME && host_sees("Level 1") && queued == ROUND);

	/* a letter goes to the marked place, and to no other: SHEEP wants its E twice */
	start(WAY_GUESS, 1);
	word = "SHEEP";
	word_length = 5;
	CHECK(in_word && place == 0 && host_sees("___"));
	k = words_key('e');
	keys("e");                                      /* there is an E, but not here: that is said, and costs nothing */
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
	CHECK(state == AT_SHOWN && won && score[0] == 9);
	/* a wrong letter stands there until it is taken back, with what it has cost */
	start(WAY_GUESS, 1);
	word = "SHEEP";
	word_length = 5;
	keys("e" RIGHT RIGHT "z" LEFT "z");
	CHECK(put[2] == words_key('z') + 1 && wrongs == 1 && place == 1 && !put[1]);
	keys("\010");                                   /* nothing here: the nearest before it */
	CHECK(place == 0 && !put[0] && put[2] && wrongs == 1);
	keys("\010");
	CHECK(place == 2 && !put[2] && wrongs == 0 && !used[words_key('z')] && bee_to == BEE_HOME);
	keys("\010\010");
	CHECK(wrongs == 0 && bee_to == BEE_HOME);

	/* a lost word is shown, and comes back at the end */
	start(WAY_GUESS, 1);
	win_word();
	CHECK(!host_sees("___"));
	keys(ENTER);
	CHECK(asked == 1 && state == AT_PLAY && bee_x == BEE_HOME);
	lose_word();
	CHECK(host_sees("Nearly!") && queued == ROUND + 1 && queue[ROUND] == queue[1]);
	keys(ENTER);
	for (i = 2; i < ROUND + 1u; i++) {
		win_word();
		keys(ENTER);
	}
	CHECK(state == AT_END && host_sees("Right the first time: 9") && went_up && kept[language].level == 2);
	CHECK(host_sees("You go up a level!") && !host_file_text("/System/1-spelling.txt"));      /* a guest: nothing is kept */
	CHECK(score[0] == 10 + 10 + 11 + 12 + 13 + 14 + 15 * 4 && rank_now() == 1 && host_sees("Little grub"));
	keys(ENTER);
	CHECK(state == AT_HOME);

	/* every way, at every level, in both languages: right to the end, and wrong to the end */
	for (language = 0; language < 2; language++) {
		CHECK(load_language());
		load_known();
		for (i = 0; i < 25; i++) {
			start((u8)(i % WAYS), (u8)(1 + i / WAYS));
			CHECK(way == i % WAYS && queued == ROUND);
			if (way == WAY_MIXED) {
				CHECK(letters == word_length);
				for (k = 0; k < letters; k++)
					CHECK(strchr(word, deal[k]) != 0);
			}
			if (way == WAY_MISTAKE)
				CHECK(bad_letter != (u8)word[bad_at] && bad_at < word_length && strchr(words_letters(), bad_letter));
			win_word();
			CHECK(score[0] == 10);
			keys(ENTER);
			lose_word();
			CHECK(row_of[0] == 0);
		}
	}
	language = 1;
	load_language();
	load_known();

	/* listen: it is spoken at once and as often as is asked, and after every word that is done */
	said_times = 0;
	start(WAY_LISTEN, 2);
	CHECK(way == WAY_LISTEN && state == AT_PLAY && said_times == 1 && host_sees("Hear it"));
	{
		char should[PATH_MAX_LEN];

		snprintf(should, sizeof should, "%s/English/voice/%s/%02d.mp3", HOME, topic_file(words_topic(queue[0])), words_place(queue[0]) + 1);
		CHECK(!strcmp(should, said_last));
	}
	keys("  ");
	CHECK(said_times == 3 && !open_letters);
	win_word();
	ticks(20);
	CHECK(said_times == 4);
	keys(ENTER);
	CHECK(said_times == 5 && way == WAY_LISTEN);
	start(WAY_GUESS, 2);
	CHECK(said_times == 5);
	keys(" ");
	CHECK(said_times == 5);
	win_word();
	ticks(20);
	CHECK(said_times == 6);
	quiet = 1;                                      /* without sound nothing is spoken, unless listening was asked for */
	start(PLAY_ANY, 2);
	while (state != AT_END) {
		CHECK(way != WAY_LISTEN);
		win_word();
		ticks(20);
		keys(ENTER);
	}
	CHECK(said_times == 6);
	start(WAY_LISTEN, 2);
	CHECK(said_times == 7);
	quiet = 0;
	start(PLAY_ANY, 2);
	for (i = 0; state != AT_END; ) {
		i |= 1u << way;
		win_word();
		keys(ENTER);
	}
	CHECK((i & 1u << WAY_LISTEN) != 0);

	/* find the mistake: a wrong letter anywhere can be taken back; the letter that stands there already does nothing */
	start(WAY_MISTAKE, 3);
	while (place != bad_at)
		keys(RIGHT);
	keys(RIGHT);
	k = place;
	prog_key(key_for((u8)word[k]));
	CHECK(!put[k] && !wrongs);
	prog_key(key_for((u8)(word[k] == 'Q' ? 'X' : 'Q')));
	CHECK(put[k] && wrongs == 2 && bee_to == BEE_HOME - 2 * BEE_STEP);
	prog_key(key_for((u8)(word[k] == 'Z' ? 'X' : 'Z')));
	CHECK(wrongs == 2 && slips == 4);
	keys("\010");
	CHECK(!put[k] && !wrongs && state == AT_PLAY);
	win_word();
	CHECK(score[0] == 6);

	/* mixed: a letter that is there twice is there twice */
	start(WAY_MIXED, 1);
	word = "EGG";
	word_length = letters = 3;
	deal[0] = deal[2] = 'G';
	deal[1] = 'E';
	keys("g");
	CHECK(put[0] == 1 && wrongs == 1 && used[0] == 2);
	keys("e");
	CHECK(shown[0] && used[1] == 1 && used[0] == 0);
	keys("e");
	CHECK(open_letters == 1);
	keys("gg");
	CHECK(state == AT_SHOWN && won);

	/* crosswords */
	for (language = 0; language < 2; language++) {
		CHECK(load_language());
		load_known();
		for (i = 0; i < 300; i++) {
			start(PLAY_CROSS, (u8)(1 + i % LEVELS));
			CHECK(state == AT_CROSS);
			check_laid();
			if (laid_n < few)
				few = laid_n;
			if (laid_n > most)
				most = laid_n;
			if (i % 10 == 0) {
				solve_cross();
				keys(ENTER);
				CHECK(state == AT_END && rounds_right() == laid_n);
			}
		}
	}
	printf("spelling b: crosswords of %d to %d words\n", few, most);
	CHECK(few >= 4 && most == CROSS_MAX);
	language = 1;
	load_language();
	load_known();
	start(PLAY_CROSS, 2);
	k = laid[0].length;
	for (i = 0; i < k; i++)
		prog_key(key_for((u8)(grid[cell_of(cell_x, cell_y)] == 'Q' ? 'X' : 'Q')));
	CHECK(laid[0].slips == 1 && grid_state[cell_of(laid[0].x, laid[0].y)] == CELL_WRONG && laid_now == 0);
	for (i = 0; i < k; i++)
		keys("\010");
	CHECK(!typed_in[cell_of(laid[0].x, laid[0].y)] && cell_x == laid[0].x);
	keys("     ");                                  /* help */
	CHECK(typed_in[cell_of(laid[0].x, laid[0].y)] == grid[cell_of(laid[0].x, laid[0].y)] && laid[0].slips > 1);
	for (i = 0; i < 60; i++)
		keys(i & 1 ? DOWN : i & 2 ? RIGHT ENTER : LEFT);
	CHECK(laid_now < laid_n && in_laid(laid_now, cell_x, cell_y));
	solve_cross();
	CHECK(missed[0] && kept[1].count);
	keys(ENTER BREAK);

	/* the topics */
	row = ROW_TOPIC;
	keys(ENTER);
	CHECK(state == AT_TOPICS && host_sees("Fairy tales") && host_sees("Animals") && host_sees("Our own"));
	keys(RIGHT RIGHT ENTER);
	CHECK(state == AT_HOME && topic_now() == 1 && host_sees("Food") && row == ROW_START);
	start(PLAY_ANY, 5);
	CHECK(words_topic(queue[0]) == 1 && words_level(queue[9]) >= 4);
	keys(BREAK UP UP UP UP UP LEFT LEFT);
	CHECK(topic_now() == NO_TOPIC);
	keys(LEFT);
	CHECK(!strcmp(topic_file(topic_now()), "ours"));
	start(WAY_LISTEN, 1);                           /* nobody has spoken these */
	CHECK(way == WAY_SPELL && state == AT_LOOK);
	start(PLAY_ANY, 1);                             /* only five words, two without a sentence */
	CHECK(queued == 5 && round_size == 5);
	while (state != AT_END) {
		CHECK(host_sees("One of your own words.") == !*words_clue(queue[asked]));
		win_word();
		keys(ENTER);
	}

	/* a child: what went wrong is kept, and asked first the next time; what is known is kept too */
	host_put_file("/System/names.txt", names);
	prog_start(HOME, 77);
	CHECK(host_sees("Anna") && language == 0 && play == PLAY_ANY);
	row = ROW_LANGUAGE;
	keys(RIGHT DOWN RIGHT);
	start(WAY_SPELL, 1);
	CHECK(state == AT_LOOK && language == 1 && topic_now() == 0 && host_sees("Look well"));
	{
		u8 lost = queue[0];

		lose_word();
		keys(ENTER);
		while (state != AT_END) {
			if (asked < 4)
				lose_word();
			else
				win_word();
			keys(ENTER);
		}
		CHECK(!went_up && kept[1].count == 4 && known_in(0) == 6 && !is_known(lost));
		CHECK(!strncmp(host_file_text("/System/1-spelling.txt"), "Spelling B 2\nlast English\nplay 1\ntopic an\nhoney ", 48));
		CHECK(!strncmp(host_file_text("/System/1-spelling-English.txt"), "an", 2) && strlen(host_file_text("/System/1-spelling-English.txt")) == 13);
		was = honey;
		prog_start(HOME, 1234);
		CHECK(language == 1 && play == WAY_SPELL && kept[1].count == 4 && host_sees("Spell: look") && known_in(0) == 6 && honey == was && was);
		keys(ENTER);
		CHECK(queue[0] == lost);
	}
	win_word();
	CHECK(kept[1].count == 3 && known_in(0) == 7);
	keys(BREAK);
	CHECK(state == AT_HOME);
	/* words that are known are not asked while there are others of the level */
	for (i = 0; i < 12; i++)
		known[0][i / 6] |= bit_of((u8)i);
	known[0][0] &= (u8)~3;
	kept[1].count = 0;
	start(WAY_GUESS, 1);
	CHECK(words_place(queue[0]) < 2 && words_place(queue[1]) < 2 && words_level(queue[2]) == 2);
	keys(BREAK);
	/* all of it, in the longest file there can be */
	for (i = 0; i < TOPICS_MAX * KNOWN_LETTERS; i++)
		known[i / KNOWN_LETTERS][i % KNOWN_LETTERS] = 63;
	known_changed = 1;
	save_known();
	honey = 59999;
	kept[0].count = kept[1].count = AGAIN_MAX;
	save_progress();
	prog_start(HOME, 4);
	CHECK(known_in(12) == TOPIC_WORDS && known_all() == 13 * TOPIC_WORDS && kept[1].count == AGAIN_MAX && honey == 59999 && host_sees("Ruler of the hive"));

	/* two players: in turn, each with their own honey */
	row = ROW_PLAYERS;
	keys(RIGHT);
	CHECK(rival == 1 && host_sees("Boris"));
	keys(RIGHT);
	CHECK(rival == RIVAL_FRIEND && host_sees("A friend"));
	keys(RIGHT);
	CHECK(rival == RIVAL_NONE);
	keys(LEFT LEFT);
	CHECK(rival == 1);
	start(WAY_GUESS, 1);
	for (i = 0; i < ROUND; i++) {
		CHECK(turn == (i & 1) && host_sees("Boris") && host_sees("Anna"));
		if (i & 1)
			win_word();
		else
			lose_word();
		CHECK(host_sees("Now it is the turn of") == (i < ROUND - 1));
		keys(ENTER);
	}
	CHECK(state == AT_END && score[0] == 0 && score[1] == 10 + 11 + 12 + 13 + 14 && host_sees("The winner is") && !went_up);
	keys(ENTER);
	start(PLAY_CROSS, 2);
	solve_cross();
	CHECK(score[0] && score[1]);
	keys(ENTER BREAK);

	host_put_file("/System/names.txt", "Forge names 1\nnow 2\n1 0 Anna\n2 6 Boris\n");
	prog_start(HOME, 5);                           /* the other child has a level of his own */
	CHECK(host_sees("Boris") && language == 0 && play == PLAY_ANY && kept[1].count == 0 && !known_all());
	row = ROW_PLAYERS;
	keys(RIGHT);
	CHECK(rival == 0);
	keys(RIGHT);
	CHECK(rival == RIVAL_FRIEND);

	/* what a person may have done to the file, the file of version 1, and cards without words */
	host_put_file("/System/2-spelling.txt", "Spelling B 1\nlast Klingon\nspell\nplay 9\ntopic\nhoney x\n= English 9 zz\n= Bulgarian 3 12 34\n= English 2 1a2b 3c4\n=\n= \n");
	host_put_file("/System/2-spelling-Bulgarian.txt", "\nan\nfo~~~~~\nho1\nzz000\n");
	prog_start(HOME, 5);
	CHECK(state == AT_HOME && kept[1].level == 2 && kept[1].count == 1 && kept[0].level == 3 && kept[0].count == 0 && known_all() == 1);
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
	for (i = 0; i < 250000; i++) {
		static const char some[] = UP DOWN LEFT RIGHT LEFT RIGHT ENTER ENTER ENTER BREAK "aeiourstlnzq[]x7 \001\010\011";

		r = r * 1103515245u + 12345u;
		if ((r >> 16 & 1023) != 5)
			prog_key((u8)some[(r >> 19) % (sizeof some - 1)] == KEY_BREAK && (r >> 12 & 7) ? KEY_ENTER : (u8)some[(r >> 19) % (sizeof some - 1)]);
		ticks((int)(r >> 28));
		if (state > AT_TROUBLE || queued > QUEUE_MAX || kept[language].count > AGAIN_MAX || kept[language].level > LEVELS || !kept[language].level)
			break;
	}
	CHECK(i == 250000 && host_wild == 0);

	/* pictures for the documents, when asked */
	if (argc > 2) {
		host_forget_files();
		host_put_file("/System/names.txt", names);
		host_put_file("/System/1-spelling.txt", "Spelling B 2\nlast English\nplay 6\nhoney 460\n= English 2\n= Bulgarian 2\n");
		host_put_file("/System/1-spelling-English.txt", "anoooooooo00\nfooooo000000\nhooo_0000000\nnaooooo00000\ntaooooooo000\ngao0o0000000\nstoo00000000\nhao000000000\n");
		host_clear();
		prog_start(HOME, 99);
		host_picture("build/spelling-home.ppm");
		row = ROW_TOPIC;
		keys(ENTER RIGHT);
		host_picture("build/spelling-topics.ppm");
		keys(ENTER);
		start(WAY_GUESS, 3);
		prog_key(key_for((u8)word[0]));
		keys(RIGHT);
		prog_key(key_for((u8)word[place]));
		prog_key(key_for(tile_letter(not_in_word())));
		ticks(30);
		host_picture("build/spelling-guess.ppm");
		start(WAY_MISTAKE, 4);
		ticks(30);
		host_picture("build/spelling-mistake.ppm");
		start(WAY_LISTEN, 2);
		prog_key(key_for((u8)word[0]));
		prog_key(key_for((u8)word[1]));
		ticks(30);
		host_picture("build/spelling-listen.ppm");
		start(PLAY_CROSS, 3);
		for (i = 0; i < 21; i++)
			prog_key(key_for(grid[cell_of(cell_x, cell_y)]));
		host_picture("build/spelling-cross.ppm");
		row = ROW_LANGUAGE;
		start(WAY_MIXED, 3);
		keys(BREAK);
		row = ROW_LANGUAGE;
		keys(RIGHT);
		start(WAY_MIXED, 3);
		for (i = 0; i < 3; i++)
			prog_key(key_for((u8)word[place]));
		ticks(30);
		host_picture("build/spelling-bulgarian.ppm");
		row = ROW_LANGUAGE;
		keys(BREAK);
		row = ROW_LANGUAGE;
		keys(RIGHT);
		rival = 1;
		start(PLAY_ANY, 2);
		while (state != AT_END) {
			if (asked == 3 || asked == 7)
				lose_word();
			else
				win_word();
			keys(ENTER);
		}
		host_picture("build/spelling-done.ppm");
	}
	CHECK_DONE("spelling b");
}
