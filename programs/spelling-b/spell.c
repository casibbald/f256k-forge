#include "spell.h"
#include "gen_assets.h"
#include "words.h"
#include "../kit/voice.h"
#ifndef __OSCAR64C__
#define __noinline                      /* only the K2's compiler has it, and needs it */
#endif

/* ---- where things are ---- */
#define LANE_Y          5               /* the bee and its flower */
#define FLOWER_X        70
#define BEE_AT_FLOWER   63
#define BEE_HOME        50
#define BEE_STEP        7               /* a wrong letter blows it this far back */
#define WRONG_MAX       7
#define WAY_Y           12
#define CLUE_Y          14
#define WORD_Y          22
#define TILES_X         5
#define TILES_Y         32
#define TILES_ACROSS    10
#define TILE_PITCH_X    7
#define TILE_PITCH_Y    6
#define SAYS_Y          52
#define TOPICS_ACROSS   5
#define TOPIC_X         3
#define TOPIC_WIDE      15
#define TOPIC_Y         5
#define TOPIC_HIGH      17
#define TOPIC_FULL      50              /* so many known words make its bar full */

#define SLOT_BEE        0
#define SLOT_FLOWER     1
#define SLOT_SCORE      2

/* ---- the ways to play, a word at a time but for the crossword ---- */
#define WAY_GUESS       0               /* its letters in any order */
#define WAY_SPELL       1               /* it is shown first, and written from memory */
#define WAY_MIXED       2               /* its letters are there, but not in order */
#define WAY_MISTAKE     3               /* one of its letters is wrong */
#define WAY_LISTEN      4               /* it is spoken, and written in order */
#define WAYS            5
#define PLAY_CROSS      5
#define PLAY_ANY        6               /* the five ways, by chance */

#include "progress.c"

/* ---- the game ---- */
#define AT_HOME         0
#define AT_LOOK         1               /* Spell: the word is shown */
#define AT_PLAY         2
#define AT_SHOWN        3               /* the word is done: well or not */
#define AT_END          4
#define AT_TOPICS       5
#define AT_CROSS        6
#define AT_CROSSED      7               /* the crossword is done */
#define AT_TROUBLE      8

#define ROUND           10
#define QUEUE_MAX       24              /* a crossword chooses from more than it uses */
#define ROUND_MAX       14              /* with the words that came back */

#define ROW_LANGUAGE    0
#define ROW_TOPIC       1
#define ROW_PLAY        2
#define ROW_LEVEL       3
#define ROW_PLAYERS     4
#define ROW_SOUND       5
#define ROW_START       6
#define ROWS_HOME       7

#define RIVAL_NONE      0xff            /* one player */
#define RIVAL_FRIEND    KIDS_MAX        /* somebody without a name here; less: that child */

static char home[PATH_MAX_LEN];
static u8   state, row;
static u8   queue[QUEUE_MAX], queued, asked;    /* the round's words; which is asked now */
static u8   round_size;                         /* so many flowers can be won */
static u8   missed[ROUND];                      /* of the first ten: not right the first time */
static const char *word;
static u8   way;
static u8   word_length, open_letters, wrongs, choice, letters;
static u8   slips;                              /* wrong letters, those that were taken back too */
static u8   shown[WORD_LONGEST];                /* which of its letters stand there */
static u8   used[LETTERS_MAX];                  /* 1 right, and it may be there again; 2 wrong */
static u8   place;                              /* where the next letter goes: never one that is right already */
static u8   in_word;                            /* the arrows move the place, not the choice among the letters */
static u8   put[WORD_LONGEST];                  /* the wrong letter that stands there: its number + 1 */
static u8   cost[WORD_LONGEST];                 /* it has blown the bee back: 1, or 2 if it was right once before */
static u8   deal[WORD_LONGEST];                 /* WAY_MIXED: the letters as they lie there */
static u8   bad_at, bad_letter;                 /* WAY_MISTAKE */
static u8   bee_x, bee_to, beat;
static u16  look_left;
static u8   went_up, won;
static u8   rival, turn;                        /* turn: 0 the child who is here, 1 the other */
static u8   row_of[2];                          /* words well done, one after the other */
static u16  score[2];
static u8   rank_was;
static u8   say_in, say_what;                   /* so many ticks until this word is spoken; 0: nothing waits */
static u8   topic_at;                           /* on the screen with the topics: 0 is the surprise */

static u8 in_order(void)
{
	return way == WAY_SPELL || way == WAY_MIXED || way == WAY_LISTEN;
}

static u8 tile_letter(u8 i)
{
	return way == WAY_MIXED ? deal[i] : (u8)words_letters()[i];
}

static const char *clue_of(u8 i)
{
	const char *c = words_clue(i);

	return *c ? c : words_say(SAY_OURS);
}

static u8 topic_now(void)                       /* NO_TOPIC: a surprise */
{
	u8 t;

	if (topic_kept[0])
		for (t = 0; t < topics_count(); t++)
			if (topic_file(t)[0] == topic_kept[0] && topic_file(t)[1] == topic_kept[1])
				return t;
	return NO_TOPIC;
}

static const char *player(u8 which)
{
	if (which)
		return rival < family.count ? family.kid[rival].name : words_say(SAY_FRIEND);
	return family.now != KID_NONE ? family.kid[family.now].name : "1";
}

/* Honey for a word: ten drops, less for wrong letters, more when the words before it were right too. */
static void reward(u8 word_i, u8 wrong, u8 well)
{
	u8 drops;

	(void)word_i;
	if (!well) {
		row_of[turn] = 0;
		return;
	}
	drops = wrong < 8 ? (u8)(10 - wrong) : 2;
	if (wrong)
		row_of[turn] = 0;
	else {
		drops += row_of[turn];
		if (row_of[turn] < 5)
			row_of[turn]++;
	}
	score[turn] += drops;
	if (!turn && honey < 60000)
		honey += drops;
}

/* ---- drawing ---- */
static void draw_hints(void)
{
	u8 x = 2;

	clear_rows(HINT_ROW, HINT_ROW + 1);
	if (state == AT_CROSS) {
		x = hint(x, "RETURN", words_say(SAY_OTHER));
		x = hint(x, "SPACE", words_say(SAY_HELP));
		x = hint(x, "BS", words_say(SAY_BACK));
	} else if (state == AT_HOME || state == AT_PLAY || state == AT_TOPICS) {
		if (state == AT_PLAY && way == WAY_LISTEN)
			x = hint(x, "SPACE", words_say(SAY_HEAR));
		else
			x = hint(x, words_say(SAY_ARROWS), words_say(SAY_MOVE));
		x = hint(x, "RETURN", words_say(SAY_CHOOSE));
	} else if (state != AT_TROUBLE)
		x = hint(x, "RETURN", words_say(SAY_NEXT));
	if (state == AT_PLAY)
		x = hint(x, "BS", words_say(SAY_BACK));
	hint(x, "RUN STOP", words_say(SAY_LEAVE));
}

static void draw_player(u8 which, u8 x)
{
	u8 colour = turn == which && state != AT_END ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE);

	plat_fill(x, BAR_ROW, ' ', 17, colour);
	ui_text((u8)(x + 1), BAR_ROW, player(which), colour);
	number((u8)(x + 13), BAR_ROW, score[which], colour);
}

static void draw_bar(void)
{
	u8 x;

	title_bar("Spelling B");
	if (state == AT_HOME || state == AT_TROUBLE || state == AT_TOPICS)
		return;
	if (rival != RIVAL_NONE) {
		draw_player(0, 16);
		draw_player(1, 35);
	} else {
		ui_text(28, BAR_ROW, words_say(SAY_LEVEL), INK(C_INK, C_WHITE));
		number((u8)(29 + text_length(words_say(SAY_LEVEL))), BAR_ROW, kept[language].level, INK(C_INK, C_WHITE));
		ui_text(42, BAR_ROW, words_say(SAY_HONEY), INK(C_INK, C_WHITE));
		number((u8)(43 + text_length(words_say(SAY_HONEY))), BAR_ROW, honey, INK(C_BROWN, C_WHITE));
	}
	if (state == AT_END || state == AT_CROSS || state == AT_CROSSED)
		return;
	ui_text(62, BAR_ROW, words_say(SAY_WORD), INK(C_INK, C_WHITE));
	x = number((u8)(63 + text_length(words_say(SAY_WORD))), BAR_ROW, (u8)(asked + 1), INK(C_INK, C_WHITE));
	plat_fill(x, BAR_ROW, '/', 1, INK(C_DIM, C_WHITE));
	number((u8)(x + 1), BAR_ROW, queued, INK(C_DIM, C_WHITE));
}

/* A bar that fills: "of" is all of it. */
static void draw_part(u8 x, u8 y, u8 width, u16 part, u16 of, u8 paper)
{
	u8 n = 0;

	while (n < width && (u32)part * width >= (u32)of * (n + 1))
		n++;
	plat_fill(x, y, ' ', width, INK(C_INK, C_WHITE));
	if (n)
		plat_fill(x, y, ' ', n, INK(C_INK, paper));
}

static void draw_rank(u8 y)                     /* what the bee is called, and how far it is to the next name */
{
	u8 r = rank_now(), x;

	plat_icon(SLOT_BEE, ICON_FACE_BEE, 8, y, ON_GROUND);
	plat_icon(SLOT_FLOWER, ICON_JAR, 65, y, ON_GROUND);
	ui_text(18, y, words_say((u8)(SAY_RANK + r)), INK(C_BLUE, C_CLEAR));
	ui_text(18, (u8)(y + 2), words_say(SAY_HONEY), INK(C_INK, C_CLEAR));
	number((u8)(19 + text_length(words_say(SAY_HONEY))), (u8)(y + 2), honey, INK(C_INK, C_CLEAR));
	x = number(48, (u8)(y + 2), known_all(), INK(C_INK, C_CLEAR));
	ui_text((u8)(x + 1), (u8)(y + 2), words_say(SAY_KNOWN), INK(C_INK, C_CLEAR));
	if (r + 1 < RANKS) {
		draw_part(18, (u8)(y + 4), 44, (u16)(honey - rank_from[r]), (u16)(rank_from[r + 1] - rank_from[r]), C_AMBER);
		ui_text(18, (u8)(y + 5), words_say(SAY_UNTIL), INK(C_INK, C_CLEAR));
		number((u8)(19 + text_length(words_say(SAY_UNTIL))), (u8)(y + 5), (u16)(rank_from[r + 1] - honey), INK(C_INK, C_CLEAR));
	} else
		draw_part(18, (u8)(y + 4), 44, 1, 1, C_AMBER);
}

static const char *play_name(void)
{
	static const u8 names[] = { SAY_GUESS, SAY_SPELL, SAY_MIXED, SAY_MISTAKE, SAY_LISTEN, SAY_CROSS, SAY_MIXTURE };

	return words_say(names[play]);
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_TOPIC, SAY_PLAY, SAY_LEVEL, SAY_PLAYERS, SAY_SOUND, SAY_START };
	const char *value = NULL;

	switch (i) {
	case ROW_LANGUAGE:
		value = words_say(SAY_NAME);
		break;
	case ROW_TOPIC:
		value = topic_now() == NO_TOPIC ? words_say(SAY_ANY) : topic_name(topic_now());
		break;
	case ROW_PLAY:
		value = play_name();
		break;
	case ROW_LEVEL:
		value = digits(kept[language].level);
		break;
	case ROW_PLAYERS:
		value = rival == RIVAL_NONE ? words_say(SAY_ONE) : player(1);
		break;
	case ROW_SOUND:
		value = words_say(quiet ? SAY_OFF : SAY_ON);
		break;
	}
	menu_row(i, i == row, words_say(label[i]), value);
}

static void draw_home(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	draw_rank(6);
	menu_box(ROWS_HOME);
	for (i = 0; i < ROWS_HOME; i++)
		if (i != row)
			draw_home_row(i);
	draw_home_row(row);
	draw_hints();
}

/* ---- the topics ---- */
static u8 topic_icon(u8 t)
{
	static const char files[] = "anfohoscnabopetrgasttahaou";
	static const u8 icons[] = {
		ICON_FACE_CAT, ICON_APPLE, ICON_HOUSE, ICON_BOOK, ICON_SUN, ICON_HEART, ICON_PEOPLE, ICON_CAR, ICON_BALL, ICON_FACE_STAR,
		ICON_CROWN, ICON_HARD, ICON_PENCIL
	};
	u8 i;

	for (i = 0; files[i * 2]; i++)
		if (files[i * 2] == topic_file(t)[0] && files[i * 2 + 1] == topic_file(t)[1])
			return icons[i];
	return ICON_PENCIL;
}

static void draw_topic(u8 i)
{
	u8 x = (u8)(TOPIC_X + i % TOPICS_ACROSS * TOPIC_WIDE), y = (u8)(TOPIC_Y + i / TOPICS_ACROSS * TOPIC_HIGH), n;
	u8 colour = i == topic_at ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE);
	const char *name = i ? topic_name((u8)(i - 1)) : words_say(SAY_ANY);

	plat_fill(x, (u8)(y + 8), ' ', 14, colour);
	plat_fill(x, (u8)(y + 9), ' ', 14, colour);
	plat_fill(x, (u8)(y + 10), ' ', 14, colour);
	n = text_length(name);
	ui_text((u8)(x + (n < 14 ? (14 - n) / 2 : 0)), (u8)(y + 9), name, colour);
	if (!i)
		return;
	n = known_in((u8)(i - 1));
	draw_part(x, (u8)(y + 12), 11, n, TOPIC_FULL, n >= TOPIC_FULL ? C_AMBER : C_GREEN);
	number((u8)(x + 12), (u8)(y + 12), n, INK(C_INK, C_CLEAR));
}

static void draw_topics(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	for (i = 0; i <= topics_count(); i++) {
		plat_icon(i, i ? topic_icon((u8)(i - 1)) : ICON_GIFT, (u8)(TOPIC_X + 4 + i % TOPICS_ACROSS * TOPIC_WIDE),
			(u8)(TOPIC_Y + 1 + i / TOPICS_ACROSS * TOPIC_HIGH), ON_GROUND);
		draw_topic(i);
	}
	draw_hints();
}

/* ---- a word ---- */
/* The sentence; when the word is done, with the word in it. */
static void draw_clue(void)
{
	const char *c = clue_of(queue[asked]);
	u8 n = text_length(c), x, whole = state == AT_SHOWN, at = 0;

	ui_box(4, CLUE_Y, 72, 5, C_WHITE);
	if (whole && *words_clue(queue[asked]))
		n = (u8)(n - 3 + word_length);
	x = centred(n);
	while (*c) {
		if (c[0] == '_' && c[1] == '_' && c[2] == '_' && !at) {
			at = 1;
			if (whole) {
				ui_text(x, CLUE_Y + 2, word, INK(won ? C_GREEN : C_RED, C_WHITE));
				x = (u8)(x + word_length);
				c += 3;
				continue;
			}
		}
		plat_put(x++, CLUE_Y + 2, c, 1, INK(C_INK, C_WHITE));
		c++;
	}
}

static void draw_letter(u8 i)
{
	u8 x = (u8)(centred((u8)(word_length * LETTER_PITCH - 1)) + i * LETTER_PITCH), k, letter = 0;
	u8 here = state == AT_PLAY && i == place, paper = here ? (in_word ? C_BLUE : C_PALE) : C_CLEAR, ink = C_INK;

	if (state == AT_SHOWN)
		ink = shown[i] ? (won ? C_GREEN : C_INK) : C_RED;
	if (shown[i] || state == AT_SHOWN || state == AT_LOOK)
		letter = (u8)word[i];
	else if (put[i]) {
		letter = tile_letter((u8)(put[i] - 1));
		ink = C_RED;
		if (here && in_word) {
			ink = C_WHITE;
			paper = C_RED;
		}
	} else if (way == WAY_MISTAKE) {
		letter = i == bad_at ? bad_letter : (u8)word[i];
		if (here && in_word)
			ink = C_WHITE;
	}
	for (k = 0; k < LETTER_CELLS; k++)
		plat_fill(x, (u8)(WORD_Y + k), ' ', LETTER_CELLS, INK(C_INK, paper));
	if (letter)
		large(x, WORD_Y, letter, INK(ink, paper));
	plat_fill(x, WORD_Y + LETTER_CELLS, here ? G_FULL : G_UPPER, LETTER_CELLS, INK(here ? C_BLUE : C_INK, C_CLEAR));
}

static void draw_word(void)
{
	u8 i;

	for (i = 0; i < word_length; i++)
		draw_letter(i);
}

static void draw_tile(u8 i)
{
	u8 left = letters < TILES_ACROSS ? centred((u8)(letters * TILE_PITCH_X - 1)) : TILES_X;
	u8 x = (u8)(left + i % TILES_ACROSS * TILE_PITCH_X), y = (u8)(TILES_Y + i / TILES_ACROSS * TILE_PITCH_Y), k;
	u8 paper = C_WHITE, letter = C_INK;

	if (used[i] == 1) {
		paper = C_PALE;
		letter = C_GREEN;
	} else if (used[i] == 2) {
		paper = C_PALE;
		letter = C_SHADOW;
	}
	if (i == choice && !in_word) {
		paper = C_BLUE;
		letter = used[i] == 2 ? C_SHADOW : C_WHITE;     /* tried already */
	}
	for (k = 0; k < 5; k++)
		plat_fill(x, (u8)(y + k), ' ', 6, INK(C_INK, paper));
	large((u8)(x + 1), (u8)(y + 1), tile_letter(i), INK(letter, paper));
}

static const u8 way_names[] = { SAY_GUESS, SAY_SPELL, SAY_MIXED, SAY_MISTAKE, SAY_LISTEN };

static void draw_play(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	plat_icon(SLOT_BEE, ICON_FACE_BEE, bee_x, LANE_Y, ON_GROUND);
	plat_icon(SLOT_FLOWER, ICON_FLOWER, FLOWER_X, LANE_Y, ON_GROUND);
	if (state == AT_PLAY && way == WAY_MISTAKE)
		centre(WAY_Y, words_say(SAY_FIX), INK(C_BLUE, C_CLEAR));
	else
		centre(WAY_Y, words_say(way_names[way]), INK(C_BLUE, C_CLEAR));
	draw_clue();
	draw_word();
	if (state == AT_LOOK)
		centre(TILES_Y + 6, words_say(SAY_LOOK), INK(C_BLUE, C_CLEAR));
	else
		for (i = 0; i < letters; i++)
			draw_tile(i);
	draw_hints();
}

static u8 ui_words(u8 x, u8 y, const char *words)              /* where the next word goes */
{
	ui_text(x, y, words, INK(C_INK, C_CLEAR));
	return (u8)(x + text_length(words) + 1);
}

static void draw_shown(void)
{
	draw_bar();
	draw_clue();
	draw_word();
	clear_rows(TILES_Y, HINT_ROW);
	if (won)
		large_words(TILES_Y + 5, words_say(SAY_RIGHT), INK(C_GREEN, C_CLEAR));
	else
		ui_label(COLS / 2, TILES_Y + 6, words_say(SAY_WAS), C_BLUE, C_WHITE, C_CLEAR);
	if (rival != RIVAL_NONE && asked + 1 < queued)
		ui_text(ui_words(24, 46, words_say(SAY_TURN)), 46, player(turn), INK(C_BLUE, C_CLEAR));
	draw_hints();
}

static u8 rounds_right(void)
{
	u8 i, right = 0;

	for (i = 0; i < round_size && i < ROUND; i++)
		right += !missed[i];
	return right;
}

static void draw_end(void)
{
	u8 i, right = rounds_right(), x;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	x = centred((u8)(round_size * 7 - 1));
	for (i = 0; i < round_size && i < ROUND; i++)
		plat_icon((u8)(SLOT_SCORE + i), missed[i] ? ICON_BUD : ICON_FLOWER, (u8)(x + i * 7), 9, ON_GROUND);
	x = centred((u8)(text_length(words_say(SAY_SCORE)) + 3));
	number(ui_words(x, 18, words_say(SAY_SCORE)), 18, right, INK(C_BLUE, C_CLEAR));
	if (went_up)
		ui_label(COLS / 2, 22, words_say(SAY_UP), C_GREEN, C_WHITE, C_CLEAR);
	else if (right < round_size)
		centre(22, words_say(SAY_AGAIN), INK(C_INK, C_CLEAR));
	if (rival != RIVAL_NONE) {
		if (score[0] == score[1])
			centre(28, words_say(SAY_DRAW), INK(C_BLUE, C_CLEAR));
		else {
			centre(27, words_say(SAY_WINS), INK(C_INK, C_CLEAR));
			large_words(30, player(score[1] > score[0]), INK(C_PURPLE, C_CLEAR));
		}
	} else {
		x = centred((u8)(text_length(words_say(SAY_HONEY)) + 5));
		x = ui_words(x, 28, words_say(SAY_HONEY));
		plat_fill(x, 28, '+', 1, INK(C_BROWN, C_CLEAR));
		number((u8)(x + 1), 28, score[0], INK(C_BROWN, C_CLEAR));
	}
	if (rank_now() != rank_was)
		large_words(37, words_say((u8)(SAY_RANK + rank_now())), INK(C_BLUE, C_CLEAR));
	draw_rank(45);
	draw_hints();
}

static void choose_words(u8 wanted, u8 longest);
static void folder_path(char *path);

/* ---- spoken words ---- */
static void say_word(u8 i)
{
	char path[PATH_MAX_LEN];

	if (!words_spoken(i))
		return;
	folder_path(path);
	words_voice(path, text_length(path), i);
	voice_say(path);
}

static void say_soon(u8 i)                      /* after the tune */
{
	if (quiet)
		return;
	say_what = i;
	say_in = TICKS_A_SECOND;
}

#include "cross.c"

/* ---- a round ---- */
static void folder_path(char *path)
{
	path_add(path, path_add(path, path_add(path, 0, home), "/"), kept[language].folder);
}

static u8 load_language(void)
{
	char path[PATH_MAX_LEN];

	folder_path(path);
	return words_language(path);
}

static __noinline u8 another_topic(u8 topic)   /* (by itself: within load_words() oscar64 forgot it) */
{
	u8 n = (u8)(topics_count() - 1), other;

	if (!n)
		return NO_TOPIC;
	other = (u8)(roll() % n);
	return other < topic ? other : (u8)(other + 1);
}

static u8 load_words(void)                      /* of the topic; for a surprise, of two */
{
	char path[PATH_MAX_LEN];
	u8   topic = topic_now(), other = NO_TOPIC;

	if (topic == NO_TOPIC) {
		topic = (u8)(roll() % topics_count());
		other = another_topic(topic);
	}
	folder_path(path);
	return words_load(path, topic, other);
}

static void trouble(void)
{
	state = AT_TROUBLE;
	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	ui_box(10, 20, 60, 11, C_WHITE);
	ui_text(13, 23, "There are no words to play with.", INK(C_INK, C_WHITE));
	ui_text(13, 25, "The folders English and Bulgarian must be", INK(C_INK, C_WHITE));
	ui_text(13, 27, "beside the program, each with words.txt and the topics.", INK(C_INK, C_WHITE));
	draw_hints();
}

static u8 is_queued(u8 i)
{
	u8 k;

	for (k = 0; k < queued; k++)
		if (queue[k] == i)
			return 1;
	return 0;
}

/* Which words suit best: 0 of this level and new, 1 new and near it, 2 of this level but known, 3 any. */
static u8 suits(u8 i)
{
	u8 l = words_level(i), here = kept[language].level;

	if (!l || l == here)
		return is_known(i) ? 2 : 0;
	return !is_known(i) && (l + 1 == here || here + 1 == l) ? 1 : 3;
}

static void choose_words(u8 wanted, u8 longest)
{
	u8 i, k, best, n, suit;

	queued = 0;
	for (k = 0; k < kept[language].count && queued < wanted; k++)   /* what went wrong before comes first */
		for (i = 0; i < words_count(); i++)
			if (words_hash(i) == kept[language].again[k] && !is_queued(i) && queued < wanted && text_length(words_word(i)) <= longest)
				queue[queued++] = i;
	for (best = 0; best < 4 && queued < wanted;) {
		n = 0;
		for (i = 0; i < words_count(); i++)
			if (suits(i) == best && !is_queued(i) && text_length(words_word(i)) <= longest)
				n++;
		if (!n) {
			best++;
			continue;
		}
		n = (u8)(roll() % n);
		for (i = 0; ; i++) {
			suit = suits(i);
			if (suit == best && !is_queued(i) && text_length(words_word(i)) <= longest) {
				if (!n)
					break;
				n--;
			}
		}
		queue[queued++] = i;
	}
}

static void mix_letters(void)                   /* never as they should be, if there is another way */
{
	u8 i, k, t, tries, same_again;

	for (tries = 0; tries < 12; tries++) {
		for (i = 0; i < word_length; i++)
			deal[i] = (u8)word[i];
		for (i = (u8)(word_length - 1); i; i--) {
			k = (u8)(roll() % (i + 1));
			t = deal[i];
			deal[i] = deal[k];
			deal[k] = t;
		}
		same_again = 1;
		for (i = 0; i < word_length; i++)
			if (deal[i] != (u8)word[i])
				same_again = 0;
		if (!same_again)
			return;
	}
}

static void make_mistake(void)                  /* one that a child may make */
{
	const char *pairs = words_pairs();
	u8 n = text_length(pairs) & 0xfe, k, i, j, start;

	bad_at = (u8)(roll() % word_length);
	for (k = 0; k < word_length; k++) {
		start = n ? (u8)(roll() % n) : 0;
		for (i = 0; i < n; i++) {
			j = (u8)(start + i);
			if (j >= n)
				j -= n;
			if (pairs[j] == word[bad_at]) {
				bad_letter = (u8)pairs[j ^ 1];
				return;
			}
		}
		bad_at = bad_at + 1 == word_length ? 0 : (u8)(bad_at + 1);
	}
	do
		bad_letter = (u8)words_letters()[roll() % text_length(words_letters())];
	while (bad_letter == (u8)word[bad_at]);
}

static __noinline u8 can_be(u8 w, u8 i)         /* this way, with this word? */
{
	return w != WAY_LISTEN || (words_spoken(i) && !quiet);
}

static u8 next_way(void)
{
	u8 w;

	if (play == WAY_LISTEN)                         /* even when the sound is off: it was asked for */
		return words_spoken(queue[asked]) ? WAY_LISTEN : WAY_SPELL;
	if (play != PLAY_ANY)
		return play;
	w = (u8)(roll() % WAYS);
	while ((asked && w == way) || !can_be(w, queue[asked]))
		w = w + 1 == WAYS ? 0 : (u8)(w + 1);
	return w;
}

static void ask(void)
{
	u8 i;

	way = next_way();
	word = words_word(queue[asked]);
	word_length = text_length(word);
	open_letters = wrongs = slips = choice = won = place = 0;
	turn = rival != RIVAL_NONE ? asked & 1 : 0;
	in_word = !in_order();
	for (i = 0; i < WORD_LONGEST; i++)
		shown[i] = put[i] = cost[i] = 0;
	for (i = 0; i < LETTERS_MAX; i++)
		used[i] = 0;
	letters = text_length(words_letters());
	if (way == WAY_MIXED) {
		mix_letters();
		letters = word_length;
	} else if (way == WAY_MISTAKE)
		make_mistake();
	bee_x = bee_to = BEE_HOME;
	state = way == WAY_SPELL ? AT_LOOK : AT_PLAY;
	look_left = (u16)(2 * TICKS_A_SECOND + word_length * 5);
	say_in = 0;
	draw_play();
	if (way == WAY_LISTEN)
		say_word(queue[asked]);
}

static void start_round(void)
{
	u8 i;

	asked = went_up = turn = 0;
	score[0] = score[1] = 0;
	row_of[0] = row_of[1] = 0;
	rank_was = rank_now();
	if (play == PLAY_CROSS) {
		choose_words(QUEUE_MAX, CROSS_LONGEST);
		if (queued) {
			start_cross();
			return;
		}
	}
	choose_words(ROUND, WORD_LONGEST);
	round_size = queued;
	for (i = 0; i < ROUND; i++)
		missed[i] = 1;
	if (play == PLAY_CROSS)                         /* no word is short enough for one */
		play = PLAY_ANY;
	ask();
}

static void word_done(u8 well)
{
	u8 i, before = 0, now = queue[asked];

	won = well;
	state = AT_SHOWN;
	bee_to = well ? BEE_AT_FLOWER : 0;
	if (way == WAY_MISTAKE)
		for (i = 0; i < word_length; i++)
			shown[i] = i != bad_at;
	for (i = 0; i < asked; i++)
		if (queue[i] == now)
			before = 1;                     /* it came back: right or wrong, it stays to be practised */
	reward(now, slips, well);
	if (well && !before && asked < ROUND)
		missed[asked] = 0;
	if (!turn) {                                    /* the other child's words are not kept here */
		if (well && !before) {
			again_drop(words_hash(now));
			if (slips < 3)
				now_known(now);
		} else
			again_add(words_hash(now));
	}
	if (!well && !before && queued < ROUND_MAX && rival == RIVAL_NONE)
		queue[queued++] = now;
	if (rival != RIVAL_NONE)
		turn ^= 1;
	tune(well ? TUNE_DONE : TUNE_LOST);
	draw_shown();
	say_soon(now);
}

static void end_round(void)
{
	if (rounds_right() * 5 >= round_size * 4 && round_size > 3 && kept[language].level < LEVELS && rival == RIVAL_NONE) {
		went_up = 1;
		kept[language].level++;
	}
	save_progress();
	save_known();
	state = AT_END;
	tune(went_up || rank_now() != rank_was ? TUNE_UP : TUNE_DONE);
	draw_end();
}

static void say_here(const char *words)
{
	clear_rows(SAYS_Y, SAYS_Y + 1);
	if (words)
		centre(SAYS_Y, words, INK(C_BLUE, C_CLEAR));
}

static u8 is_left(u8 letter)                    /* a place where it belongs, and does not stand yet */
{
	u8 k;

	for (k = 0; k < word_length; k++)
		if ((u8)word[k] == letter && !shown[k])
			return 1;
	return 0;
}

static void place_to(u8 to)
{
	u8 was = place;

	place = to;
	draw_letter(was);
	draw_letter(place);
}

static void place_on(u8 back)                   /* the next one that is not right yet */
{
	u8 k = place, n;

	for (n = 0; n < word_length; n++) {
		if (back)
			k = k ? (u8)(k - 1) : (u8)(word_length - 1);
		else
			k = k + 1 == word_length ? 0 : (u8)(k + 1);
		if (!shown[k])
			break;
	}
	place_to(k);
}

static void into_word(u8 now)                   /* the arrows are for the word, or for the letters */
{
	if (in_word == now)
		return;
	in_word = now;
	draw_letter(place);
	draw_tile(choice);
}

static void stands_right(u8 i)
{
	u8 k;

	shown[place] = 1;
	put[place] = cost[place] = 0;
	open_letters++;
	if (in_order()) {
		for (k = 0; k < letters; k++)           /* a letter wrong here may be right in the next place */
			if (used[k] == 2) {
				used[k] = 0;
				draw_tile(k);
			}
	}
	used[i] = way == WAY_GUESS || way == WAY_MIXED;
	tune(TUNE_RIGHT);
	if (open_letters < word_length)
		place_on(0);
}

static void blown_back(void)                    /* as far as the wrong letters make it */
{
	u8 far = (u8)(wrongs * BEE_STEP);

	bee_to = far < BEE_HOME ? (u8)(BEE_HOME - far) : 0;
}

static void stands_wrong(u8 i, u8 letter)
{
	put[place] = (u8)(i + 1);
	cost[place] = 0;
	tune(TUNE_WRONG);
	if (way == WAY_GUESS && is_left(letter))        /* it belongs in the word: that costs nothing */
		say_here(words_say(SAY_ELSEWHERE));
	else {
		cost[place] = used[i] == 1 ? 2 : 1;
		used[i] = 2;
		wrongs++;
		slips++;
		blown_back();
	}
	draw_letter(place);
}

/* WAY_MISTAKE: a letter over the one that stands there.  Two wrong ones cost as much as four of the others. */
static void mend(u8 i)
{
	u8 letter = tile_letter(i);

	if (place == bad_at && letter == (u8)word[place]) {
		put[place] = 0;
		word_done(1);
		return;
	}
	if (put[place] == i + 1 || letter == (place == bad_at ? bad_letter : (u8)word[place]))
		return;
	if (!cost[place])
		wrongs += 2;
	cost[place] = 1;
	put[place] = (u8)(i + 1);
	slips += 2;
	tune(TUNE_WRONG);
	blown_back();
	draw_letter(place);
	if (wrongs >= WRONG_MAX)
		word_done(0);
}

static void pick(u8 i)                          /* this letter, in the place */
{
	u8 letter = tile_letter(i), was = choice;

	choice = i;
	say_here(NULL);
	if (was != i)
		draw_tile(was);
	if (way == WAY_MISTAKE) {
		draw_tile(i);
		mend(i);
		return;
	}
	if (used[i] != 2 && !(way == WAY_MIXED && used[i])) {
		if ((u8)word[place] == letter)
			stands_right(i);
		else if (put[place] != i + 1)
			stands_wrong(i, letter);
	}
	draw_tile(i);
	if (open_letters == word_length)
		word_done(1);
	else if (wrongs == WRONG_MAX)
		word_done(0);
}

static void typed(u8 key)                       /* a letter's key */
{
	u8 i = words_key(key), k, letter;

	if (i == 0xff)
		return;
	if (way != WAY_MIXED) {
		if (!in_order())
			into_word(1);                   /* who types wants the arrows for the word */
		pick(i);
		return;
	}
	letter = (u8)words_letters()[i];
	for (k = 0; k < letters; k++)
		if (deal[k] == letter && !used[k]) {
			pick(k);
			return;
		}
}

static void take_back(void)                     /* the wrong letter in the place, or else the nearest one before it */
{
	u8 k = place, n, i;

	say_here(NULL);
	for (n = 0; n < word_length && !put[k]; n++)
		k = k ? (u8)(k - 1) : (u8)(word_length - 1);
	if (!put[k])
		return;
	i = (u8)(put[k] - 1);
	if (cost[k]) {
		if (used[i] == 2)
			used[i] = (u8)(cost[k] - 1);
		wrongs -= way == WAY_MISTAKE ? 2 : 1;
		blown_back();
	}
	put[k] = cost[k] = 0;
	place_to(k);
	draw_tile(i);
}

static void word_key(u8 key)                    /* the arrows, in the word */
{
	if (key == KEY_LEFT || key == KEY_RIGHT)
		place_on(key == KEY_LEFT);
	else if (key == KEY_DOWN || key == KEY_ENTER)
		into_word(0);
}

static void move_choice(u8 key)
{
	u8 was = choice;

	if (key == KEY_LEFT)
		choice = choice ? (u8)(choice - 1) : (u8)(letters - 1);
	else if (key == KEY_RIGHT)
		choice = choice + 1 == letters ? 0 : (u8)(choice + 1);
	else if (key == KEY_UP && choice >= TILES_ACROSS)
		choice -= TILES_ACROSS;
	else if (key == KEY_UP && !in_order()) {
		into_word(1);
		return;
	} else if (key == KEY_DOWN && choice + TILES_ACROSS < letters)
		choice += TILES_ACROSS;
	else if (key == KEY_DOWN && choice / TILES_ACROSS < (letters - 1) / TILES_ACROSS)
		choice = (u8)(letters - 1);
	if (choice != was) {
		draw_tile(was);
		draw_tile(choice);
	}
}

/* ---- the first screen, and the topics ---- */
static void go_home(void)
{
	say_in = 0;
	state = AT_HOME;
	draw_home();
}

static void set_topic(u8 t)                     /* NO_TOPIC: a surprise */
{
	topic_kept[0] = t == NO_TOPIC ? 0 : topic_file(t)[0];
	topic_kept[1] = t == NO_TOPIC ? 0 : topic_file(t)[1];
}

static void go_topics(void)
{
	state = AT_TOPICS;
	topic_at = (u8)(topic_now() + 1);               /* NO_TOPIC + 1 = 0 */
	draw_topics();
}

static void topics_key(u8 key)
{
	u8 was = topic_at, n = (u8)(topics_count() + 1);

	switch (key) {
	case KEY_LEFT:
		topic_at = topic_at ? (u8)(topic_at - 1) : (u8)(n - 1);
		break;
	case KEY_RIGHT:
		topic_at = topic_at + 1 == n ? 0 : (u8)(topic_at + 1);
		break;
	case KEY_UP:
		if (topic_at >= TOPICS_ACROSS)
			topic_at -= TOPICS_ACROSS;
		break;
	case KEY_DOWN:
		if (topic_at + TOPICS_ACROSS < n)
			topic_at += TOPICS_ACROSS;
		break;
	case KEY_ENTER:
		set_topic(topic_at ? (u8)(topic_at - 1) : NO_TOPIC);
		row = ROW_START;
		go_home();
		return;
	}
	if (was != topic_at) {
		draw_topic(was);
		draw_topic(topic_at);
	}
}

static u8 around(u8 at, u8 n, u8 up)            /* the next of n, or the one before */
{
	if (up)
		return at + 1 == n ? 0 : (u8)(at + 1);
	return at ? (u8)(at - 1) : (u8)(n - 1);
}

static void change_players(u8 up)               /* one, each of the other children, a friend */
{
	do {
		if (rival == RIVAL_NONE)
			rival = up ? 0 : RIVAL_FRIEND;
		else if (rival == RIVAL_FRIEND)
			rival = up ? RIVAL_NONE : (u8)(family.count - 1);
		else if (up)
			rival++;
		else
			rival--;                        /* 0 - 1 = RIVAL_NONE */
		if (up && rival != RIVAL_NONE && rival >= family.count)
			rival = RIVAL_FRIEND;
	} while (rival < RIVAL_FRIEND && rival == family.now);
}

static void change(u8 key)
{
	u8 up = key == KEY_RIGHT;

	switch (row) {
	case ROW_LANGUAGE:
		if (languages < 2)
			return;
		save_known();
		language = around(language, languages, up);
		if (!load_language()) {
			trouble();
			return;
		}
		load_known();
		draw_home();
		return;
	case ROW_TOPIC:
		set_topic((u8)(around((u8)(topic_now() + 1), (u8)(topics_count() + 1), up) - 1));
		break;
	case ROW_PLAY:
		play = around(play, PLAY_ANY + 1, up);
		break;
	case ROW_LEVEL:
		kept[language].level = (u8)(around((u8)(kept[language].level - 1), LEVELS, up) + 1);
		break;
	case ROW_PLAYERS:
		change_players(up);
		break;
	case ROW_SOUND:
		quiet ^= 1;
		tune(TUNE_RIGHT);
		break;
	default:
		return;
	}
	draw_home_row(row);
}

static void home_key(u8 key)
{
	u8 was = row;

	if (key == KEY_LEFT || key == KEY_RIGHT)
		change(key);
	else if (key == KEY_ENTER && row == ROW_TOPIC)
		go_topics();
	else if (key == KEY_ENTER && row != ROW_START)
		change(KEY_RIGHT);
	else if (key == KEY_ENTER) {
		if (load_words()) {
			save_progress();
			start_round();
		} else
			trouble();
	} else
		row = menu_move(row, ROWS_HOME, key);
	if (row != was && state == AT_HOME) {
		draw_home_row(was);
		draw_home_row(row);                     /* last: its bar reaches over its neighbours */
	}
}

/* ---- what the machine calls ---- */
static void play_key(u8 key)
{
	u8 arrow = key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN;

	if (key == ' ' && way == WAY_LISTEN)
		say_word(queue[asked]);
	else if (key == KEY_BACKSPACE || key == KEY_DELETE)
		take_back();
	else if (in_word && (key == KEY_ENTER || arrow))
		word_key(key);
	else if (key == KEY_ENTER)
		pick(choice);
	else if (arrow)
		move_choice(key);
	else
		typed(key);
}

u8 prog_key(u8 key)
{
	if (leaves(key)) {
		if (state == AT_HOME || state == AT_TROUBLE)
			return KIT_LEAVE;
		if (state != AT_TOPICS && state != AT_END) {    /* what was won so far stays */
			save_progress();
			save_known();
		}
		row = state == AT_TOPICS ? ROW_TOPIC : ROW_START;
		go_home();
		return KIT_STAY;
	}
	switch (state) {
	case AT_HOME:
		home_key(key);
		break;
	case AT_TOPICS:
		topics_key(key);
		break;
	case AT_LOOK:
		if (key == KEY_ENTER)
			look_left = 1;
		break;
	case AT_PLAY:
		play_key(key);
		break;
	case AT_SHOWN:
		if (key != KEY_ENTER)
			break;
		asked++;
		if (asked == queued)
			end_round();
		else
			ask();
		break;
	case AT_CROSS:
		cross_key(key);
		break;
	case AT_CROSSED:
		if (key == KEY_ENTER)
			end_round();
		break;
	case AT_END:
		if (key == KEY_ENTER) {
			row = ROW_START;
			go_home();
		}
		break;
	}
	return KIT_STAY;
}

void prog_tick(void)
{
	beat++;
	if (say_in && !--say_in)
		say_word(say_what);
	if (state == AT_LOOK && !--look_left) {
		state = AT_PLAY;
		draw_play();
	}
	if (state != AT_PLAY && state != AT_SHOWN && state != AT_LOOK)
		return;
	if (bee_x < bee_to)
		bee_x++;
	else if (bee_x > bee_to)
		bee_x--;
	else if (beat & 7)                              /* where it wants to be, it only bobs */
		return;
	plat_icon(SLOT_BEE, ICON_FACE_BEE, bee_x, (u8)(LANE_Y + (beat >> 3 & 1)), ON_GROUND);
}

static void find_languages(void)
{
	char name[NAME_MAX_LEN + 1];
	u32  sectors;
	u8   is_folder, i, n;

	languages = 0;
	if (!plat_dir_open(home))
		return;
	while (plat_dir_next(name, &is_folder, &sectors)) {
		n = text_length(name);
		if (!is_folder || languages == LANGUAGES_MAX || n >= LANGUAGE_NAME || name[0] == '.')
			continue;
		for (i = 0; i <= n; i++)
			kept[languages].folder[i] = name[i];
		kept[languages].level = 1;
		kept[languages].count = 0;
		languages++;
	}
	plat_dir_close();
	/* only those with words in them */
	for (language = 0; language < languages;) {
		if (load_language()) {
			language++;
			continue;
		}
		languages--;
		for (i = 0; i < LANGUAGE_NAME; i++)
			kept[language].folder[i] = kept[languages].folder[i];
	}
	language = 0;
}

void prog_start(const char *from, u16 seed)
{
	u8 i;

	for (i = 0; from[i] && i < PATH_MAX_LEN - LANGUAGE_NAME - 16; i++)
		home[i] = from[i];
	home[i] = 0;
	chance_from(seed);
	quiet = beat = way = turn = known_changed = say_in = 0;
	play = PLAY_ANY;
	rival = RIVAL_NONE;
	honey = 0;
	topic_kept[0] = topic_kept[1] = 0;
	family.now = KID_NONE;
	family.count = 0;
	state = AT_HOME;
	row = ROW_START;
	find_languages();
	load_progress();
	if (!languages || !load_language()) {
		trouble();
		return;
	}
	load_known();
	go_home();
}
