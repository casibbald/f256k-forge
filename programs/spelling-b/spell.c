#include "spell.h"
#include "gen_assets.h"
#include "keys.h"
#include "names.h"
#include "ui.h"
#include "words.h"

#include <stddef.h>

/* ---- where things are ---- */
#define LANE_Y          5               /* the bee and its flower */
#define FLOWER_X        70
#define BEE_AT_FLOWER   63
#define BEE_HOME        50
#define BEE_STEP        7               /* a wrong letter blows it this far back */
#define WRONG_MAX       7
#define CLUE_Y          14
#define WORD_Y          22
#define TILES_X         5
#define TILES_Y         32
#define TILES_ACROSS    10
#define TILE_PITCH_X    7
#define TILE_PITCH_Y    6
#define SAYS_Y          51
#define HINT_ROW        58
#define LETTER_CELLS    4
#define LETTER_PITCH    5

#define SLOT_BEE        0
#define SLOT_FLOWER     1
#define SLOT_SCORE      2

/* ---- what is kept for each child ---- */
#define LANGUAGES_MAX   4
#define LANGUAGE_NAME   12
#define AGAIN_MAX       6

struct progress
{
	char folder[LANGUAGE_NAME];
	u8   level, count;
	u16  again[AGAIN_MAX];                  /* words that went wrong */
};

static struct progress kept[LANGUAGES_MAX];
static u8   languages, language;                /* how many there are; which is being played */
static u8   in_order, quiet;                    /* Spell, not Guess; no sound */
static struct kids family;
static char home[PATH_MAX_LEN];

/* ---- the game ---- */
#define AT_HOME         0
#define AT_LOOK         1               /* Spell: the word is shown */
#define AT_PLAY         2
#define AT_SHOWN        3               /* the word is done: well or not */
#define AT_END          4
#define AT_TROUBLE      5

#define ROUND           10
#define QUEUE_MAX       14

#define ROW_LANGUAGE    0
#define ROW_PLAY        1
#define ROW_LEVEL       2
#define ROW_SOUND       3
#define ROW_START       4
#define ROWS_HOME       5

static u8   state, row;
static u8   queue[QUEUE_MAX], queued, asked;    /* the round's words; which is asked now */
static u8   missed[ROUND];                      /* of the first ten: not right the first time */
static const char *word;
static u8   word_length, open_letters, wrongs, choice, letters;
static u8   shown[WORD_LONGEST];                /* which of its letters stand there */
static u8   used[LETTERS_MAX];                  /* 1 right, 2 wrong */
static u8   bee_x, bee_to, beat;
static u16  look_left, dice;
static u8   went_up, won;

static u16 roll(void)
{
	dice ^= (u16)(dice << 7);
	dice ^= dice >> 9;
	dice ^= (u16)(dice << 8);
	return dice;
}

static void tune(u8 which)
{
	if (!quiet)
		spell_tune(which);
}

/* ---- keeping what a child has done: a text file, as names.txt is ---- */
static const char hex_digits[] = "0123456789abcdef";
static char kept_text[READ_ROOM];
static u8   kept_at;

static void write_words(const char *words)
{
	while (*words && kept_at < READ_ROOM - 1)
		kept_text[kept_at++] = *words++;
}

static void write_hash(u16 h)
{
	u8 i;

	write_words(" ");
	for (i = 0; i < 4 && kept_at < READ_ROOM - 1; i++) {
		kept_text[kept_at++] = hex_digits[h >> 12];
		h = (u16)(h << 4);
	}
}

static u8 same(const char *a, const char *b)
{
	while (*a && *a == *b) {
		a++;
		b++;
	}
	return *a == *b;
}

static void save_progress(void)
{
	char path[PATH_MAX_LEN], one[2];
	u8   i, k;

	if (family.now == KID_NONE)
		return;
	one[1] = 0;
	kept_at = 0;
	write_words("Spelling B 1\nlast ");
	write_words(kept[language].folder);
	write_words(in_order ? "\nspell" : "\nguess");
	write_words(quiet ? "\nquiet" : "");
	for (i = 0; i < languages; i++) {
		write_words("\n= ");
		write_words(kept[i].folder);
		one[0] = (char)('0' + kept[i].level);
		write_words(" ");
		write_words(one);
		for (k = 0; k < kept[i].count; k++)
			write_hash(kept[i].again[k]);
	}
	write_words("\n");
	names_file(path, family.kid[family.now].number, "spelling");
	plat_save(path, kept_text, kept_at);
}

static u8 hex(char c)
{
	return c >= '0' && c <= '9' ? (u8)(c - '0') : c >= 'a' && c <= 'f' ? (u8)(c - 'a' + 10) : 0xff;
}

/* A line of the file: "= English 2 1a2b 3c4d" and the others */
static void read_kept(const char *text)
{
	char folder[LANGUAGE_NAME];
	u8   i, n = 0, d, k;
	u16  h;

	if (same(text, "spell"))
		in_order = 1;
	if (same(text, "quiet"))
		quiet = 1;
	if (text[0] == 'l' && text[1] == 'a')
		text += 5;
	else if (text[0] == '=' && text[1] == ' ')
		text += 2;
	else
		return;
	while (*text > ' ' && n < LANGUAGE_NAME - 1)
		folder[n++] = *text++;
	folder[n] = 0;
	for (i = 0; i < languages && !same(kept[i].folder, folder); i++)
		;
	if (i == languages)
		return;
	if (!*text) {
		language = i;
		return;
	}
	text++;
	if (*text < '1' || *text > '0' + LEVELS)
		return;
	kept[i].level = (u8)(*text++ - '0');
	while (*text == ' ' && kept[i].count < AGAIN_MAX) {
		h = 0;
		for (k = 0; k < 4; k++) {
			text++;
			d = hex(*text);
			if (d == 0xff)
				return;
			h = (u16)(h << 4 | d);
		}
		text++;
		kept[i].again[kept[i].count++] = h;
	}
}

static void load_progress(void)
{
	char path[PATH_MAX_LEN];
	u8   length, i, from = 0;

	names_load(&family);
	if (family.now == KID_NONE)
		return;
	names_file(path, family.kid[family.now].number, "spelling");
	length = plat_load(path, kept_text, READ_ROOM - 1);
	if (length >= READ_ROOM)
		return;
	kept_text[length] = 0;
	for (i = 0; i <= length; i++)
		if ((u8)kept_text[i] < ' ') {
			kept_text[i] = 0;
			read_kept(kept_text + from);
			from = (u8)(i + 1);
		}
}

static void again_add(u16 h)
{
	struct progress *p = &kept[language];
	u8 i;

	for (i = 0; i < p->count; i++)
		if (p->again[i] == h)
			return;
	if (p->count == AGAIN_MAX) {                    /* the oldest makes room */
		for (i = 1; i < AGAIN_MAX; i++)
			p->again[i - 1] = p->again[i];
		p->count--;
	}
	p->again[p->count++] = h;
}

static void again_drop(u16 h)
{
	struct progress *p = &kept[language];
	u8 i, to = 0;

	for (i = 0; i < p->count; i++)
		if (p->again[i] != h)
			p->again[to++] = p->again[i];
	p->count = to;
}

/* ---- drawing ---- */
static void clear_rows(u8 from, u8 to)
{
	for (; from < to; from++)
		plat_fill(0, from, ' ', COLS, INK(C_INK, C_CLEAR));
}

static u8 centred(u8 length)
{
	return (u8)((COLS - length) / 2);
}

static void centre(u8 y, const char *text, u8 colour)
{
	ui_text(centred(text_length(text)), y, text, colour);
}

/* A letter four times as wide and high as the others, from quarters of a cell. */
static void large(u8 x, u8 y, u8 letter, u8 colour)
{
	const unsigned char *from = gen_font + (u16)letter * 8;
	u8 up, down, i, k;

	for (k = 0; k < LETTER_CELLS; k++) {
		up = *from++;
		down = *from++;
		for (i = 0; i < LETTER_CELLS; i++) {
			plat_fill((u8)(x + i), (u8)(y + k), (u8)(G_QUARTERS + (up >> 6 << 2 | down >> 6)), 1, colour);
			up = (u8)(up << 2);
			down = (u8)(down << 2);
		}
	}
}

static void large_words(u8 y, const char *text, u8 colour)
{
	u8 n = text_length(text), x;

	if (n > COLS / LETTER_PITCH) {
		centre(y, text, colour);
		return;
	}
	for (x = centred((u8)(n * LETTER_PITCH - 1)); *text; x += LETTER_PITCH)
		large(x, y, (u8)*text++, colour);
}

static u8 hint(u8 x, const char *key, const char *words)
{
	u8 n = text_length(key);

	plat_fill(x, HINT_ROW, G_FULL, (u8)(n + 2), INK(C_WHITE, C_WHITE));
	ui_text((u8)(x + 1), HINT_ROW, key, INK(C_INK, C_WHITE));
	x = (u8)(x + n + 3);
	ui_text(x, HINT_ROW, words, INK(C_INK, C_CLEAR));
	return (u8)(x + text_length(words) + 3);
}

static void draw_hints(void)
{
	u8 x = 2;

	clear_rows(HINT_ROW, HINT_ROW + 1);
	if (state == AT_HOME || state == AT_PLAY)
		x = hint(x, words_say(SAY_ARROWS), words_say(SAY_MOVE));
	if (state == AT_HOME || state == AT_PLAY)
		x = hint(x, "RETURN", words_say(SAY_CHOOSE));
	else if (state != AT_TROUBLE)
		x = hint(x, "RETURN", words_say(SAY_NEXT));
	hint(x, "RUN STOP", words_say(SAY_LEAVE));
}

/* (One letter at a time: putting them in an array first crashed oscar64.) */
static u8 number(u8 x, u8 y, u8 n, u8 colour)
{
	if (n > 9)
		plat_fill(x++, y, (u8)('0' + n / 10), 1, colour);
	plat_fill(x++, y, (u8)('0' + n % 10), 1, colour);
	return x;
}

static void draw_bar(void)
{
	u8 x;

	plat_fill(0, 0, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, 1, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, 2, G_LINE_BOTTOM, COLS, INK(C_INK, C_WHITE));
	ui_text(1, 1, "Spelling B", INK(C_BLUE, C_WHITE));
	if (family.now != KID_NONE)
		ui_text(14, 1, family.kid[family.now].name, INK(C_INK, C_WHITE));
	if (state == AT_HOME || state == AT_TROUBLE)
		return;
	ui_text(34, 1, words_say(SAY_LEVEL), INK(C_INK, C_WHITE));
	number((u8)(35 + text_length(words_say(SAY_LEVEL))), 1, kept[language].level, INK(C_INK, C_WHITE));
	if (state == AT_END)
		return;
	ui_text(62, 1, words_say(SAY_WORD), INK(C_INK, C_WHITE));
	x = number((u8)(63 + text_length(words_say(SAY_WORD))), 1, (u8)(asked + 1), INK(C_INK, C_WHITE));
	plat_fill(x, 1, '/', 1, INK(C_DIM, C_WHITE));
	number((u8)(x + 1), 1, queued, INK(C_DIM, C_WHITE));
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAY, SAY_LEVEL, SAY_SOUND, SAY_START };
	u8 y = (u8)(19 + i * 4), on = i == row, colour = on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE), x = 28;

	if (on)
		ui_bar(7, y, 66, C_BLUE, C_WHITE);
	else {
		plat_fill(7, (u8)(y - 1), ' ', 66, INK(C_INK, C_WHITE));
		plat_fill(7, y, ' ', 66, INK(C_INK, C_WHITE));
		plat_fill(7, (u8)(y + 1), ' ', 66, INK(C_INK, C_WHITE));
	}
	ui_text(9, y, words_say(label[i]), colour);
	if (i == ROW_START)
		return;
	if (on)
		plat_fill(26, y, '<', 1, colour);
	if (i == ROW_LANGUAGE)
		ui_text(x, y, words_say(SAY_NAME), colour);
	else if (i == ROW_PLAY)
		ui_text(x, y, words_say(in_order ? SAY_SPELL : SAY_GUESS), colour);
	else if (i == ROW_LEVEL)
		number(x, y, kept[language].level, colour);
	else
		ui_text(x, y, words_say(quiet ? SAY_OFF : SAY_ON), colour);
	if (on)
		plat_fill(71, y, '>', 1, colour);
}

static void icons_off(void)
{
	u8 i;

	for (i = 0; i < SLOT_SCORE + ROUND; i++)
		plat_icon_off(i);
}

static void draw_home(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	plat_icon(SLOT_BEE, ICON_FACE_BEE, 32, 7, ON_GROUND);
	plat_icon(SLOT_FLOWER, ICON_FLOWER, 42, 7, ON_GROUND);
	ui_box(6, 16, 68, 22, C_WHITE);
	ui_shadow(6, 16, 68, 22);
	for (i = 0; i < ROWS_HOME; i++)
		if (i != row)
			draw_home_row(i);
	draw_home_row(row);
	draw_hints();
}

/* The sentence; when the word is done, with the word in it. */
static void draw_clue(void)
{
	const char *c = words_clue(queue[asked]);
	u8 n = text_length(c), x, whole = state == AT_SHOWN, at = 0;

	ui_box(4, CLUE_Y, 72, 5, C_WHITE);
	if (whole)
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
	u8 x = (u8)(centred((u8)(word_length * LETTER_PITCH - 1)) + i * LETTER_PITCH), k;
	u8 colour = INK(C_INK, C_CLEAR);

	if (state == AT_SHOWN)
		colour = shown[i] ? INK(won ? C_GREEN : C_INK, C_CLEAR) : INK(C_RED, C_CLEAR);
	if (shown[i] || state == AT_SHOWN || state == AT_LOOK)
		large(x, WORD_Y, (u8)word[i], colour);
	else
		for (k = 0; k < LETTER_CELLS; k++)
			plat_fill(x, (u8)(WORD_Y + k), ' ', LETTER_CELLS, colour);
	plat_fill(x, WORD_Y + LETTER_CELLS, G_UPPER, LETTER_CELLS, INK(C_INK, C_CLEAR));
}

static void draw_word(void)
{
	u8 i;

	for (i = 0; i < word_length; i++)
		draw_letter(i);
}

static void draw_tile(u8 i)
{
	u8 x = (u8)(TILES_X + i % TILES_ACROSS * TILE_PITCH_X), y = (u8)(TILES_Y + i / TILES_ACROSS * TILE_PITCH_Y), k;
	u8 paper = C_WHITE, letter = C_INK;

	if (used[i] == 1) {
		paper = C_PALE;
		letter = C_GREEN;
	} else if (used[i] == 2) {
		paper = C_PALE;
		letter = C_SHADOW;
	}
	if (i == choice) {
		paper = C_BLUE;
		letter = used[i] ? C_SHADOW : C_WHITE;  /* tried already */
	}
	for (k = 0; k < 5; k++)
		plat_fill(x, (u8)(y + k), ' ', 6, INK(C_INK, paper));
	large((u8)(x + 1), (u8)(y + 1), (u8)words_letters()[i], INK(letter, paper));
}

static void draw_play(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	plat_icon(SLOT_BEE, ICON_FACE_BEE, bee_x, LANE_Y, ON_GROUND);
	plat_icon(SLOT_FLOWER, ICON_FLOWER, FLOWER_X, LANE_Y, ON_GROUND);
	draw_clue();
	draw_word();
	if (state == AT_LOOK)
		centre(TILES_Y + 6, words_say(SAY_LOOK), INK(C_BLUE, C_CLEAR));
	else
		for (i = 0; i < letters; i++)
			draw_tile(i);
	draw_hints();
}

static void draw_shown(void)
{
	draw_clue();
	draw_word();
	clear_rows(TILES_Y, HINT_ROW);
	if (won)
		large_words(TILES_Y + 5, words_say(SAY_RIGHT), INK(C_GREEN, C_CLEAR));
	else
		ui_label(COLS / 2, TILES_Y + 6, words_say(SAY_WAS), C_BLUE, C_WHITE, C_CLEAR);
	draw_hints();
}

static void draw_end(void)
{
	u8 i, right = 0, x;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	for (i = 0; i < ROUND; i++) {
		if (!missed[i])
			right++;
		plat_icon((u8)(SLOT_SCORE + i), missed[i] ? ICON_BUD : ICON_FLOWER, (u8)(6 + i * 7), 20, ON_GROUND);
	}
	x = centred((u8)(text_length(words_say(SAY_SCORE)) + 3));
	ui_text(x, 31, words_say(SAY_SCORE), INK(C_INK, C_CLEAR));
	number((u8)(x + text_length(words_say(SAY_SCORE)) + 1), 31, right, INK(C_BLUE, C_CLEAR));
	if (went_up)
		ui_label(COLS / 2, 36, words_say(SAY_UP), C_GREEN, C_WHITE, C_CLEAR);
	else if (right < ROUND)
		centre(36, words_say(SAY_AGAIN), INK(C_INK, C_CLEAR));
	draw_hints();
}

/* ---- playing ---- */
static u8 load_words(void)
{
	char path[PATH_MAX_LEN];
	u8   i, k = 0;

	for (i = 0; home[i]; i++)
		path[i] = home[i];
	path[i++] = '/';
	do
		path[i++] = kept[language].folder[k];
	while (kept[language].folder[k++]);
	return words_load(path, kept[language].level);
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
	ui_text(13, 27, "beside the program, each with its words.txt.", INK(C_INK, C_WHITE));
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

static void ask(void)
{
	u8 i;

	word = words_word(queue[asked]);
	word_length = text_length(word);
	open_letters = wrongs = choice = won = 0;
	for (i = 0; i < WORD_LONGEST; i++)
		shown[i] = 0;
	for (i = 0; i < LETTERS_MAX; i++)
		used[i] = 0;
	bee_x = bee_to = BEE_HOME;
	state = in_order ? AT_LOOK : AT_PLAY;
	look_left = (u16)(3 * TICKS_A_SECOND + word_length * 6);
	draw_play();
}

static void start_round(void)
{
	u8 i, k, wanted = words_count() < ROUND ? words_count() : ROUND;

	queued = asked = went_up = 0;
	letters = text_length(words_letters());
	for (k = 0; k < kept[language].count && queued < wanted; k++)   /* what went wrong before comes first */
		for (i = 0; i < words_count(); i++)
			if (words_hash(i) == kept[language].again[k] && !is_queued(i) && queued < wanted)
				queue[queued++] = i;
	while (queued < wanted) {
		i = (u8)(roll() % words_count());
		while (is_queued(i))
			i = i + 1 == words_count() ? 0 : (u8)(i + 1);
		queue[queued++] = i;
	}
	for (i = 0; i < ROUND; i++)
		missed[i] = 1;
	ask();
}

static void word_done(u8 well)
{
	u8 i, before = 0;

	won = well;
	state = AT_SHOWN;
	bee_to = well ? BEE_AT_FLOWER : 0;
	for (i = 0; i < asked; i++)
		if (queue[i] == queue[asked])
			before = 1;                     /* it came back: right or wrong, it stays to be practised */
	if (well && !before) {
		if (asked < ROUND)
			missed[asked] = 0;
		again_drop(words_hash(queue[asked]));
	} else {
		again_add(words_hash(queue[asked]));
		if (!well && !before && queued < QUEUE_MAX)
			queue[queued++] = queue[asked];
	}
	tune(well ? TUNE_DONE : TUNE_LOST);
	draw_shown();
}

static void end_round(void)
{
	u8 i, right = 0;

	for (i = 0; i < ROUND; i++)
		right += !missed[i];
	if (right >= 8 && kept[language].level < LEVELS) {
		went_up = 1;
		kept[language].level++;
	}
	save_progress();
	state = AT_END;
	tune(went_up ? TUNE_UP : TUNE_DONE);
	draw_end();
}

static void pick(u8 i)
{
	u8 k, found = 0, letter = (u8)words_letters()[i], was = choice;

	choice = i;
	if (was != i)
		draw_tile(was);
	if (used[i]) {
		draw_tile(i);
		return;
	}
	if (in_order) {
		if ((u8)word[open_letters] == letter) {
			shown[open_letters] = found = 1;
			draw_letter(open_letters);
			open_letters++;
			for (k = 0; k < letters; k++)           /* a letter wrong here may be right in the next place */
				if (used[k]) {
					used[k] = 0;
					draw_tile(k);
				}
		}
	} else
		for (k = 0; k < word_length; k++)
			if ((u8)word[k] == letter) {
				shown[k] = found = 1;
				open_letters++;
				draw_letter(k);
			}
	if (found) {
		if (!in_order)
			used[i] = 1;
		tune(TUNE_RIGHT);
	} else {
		used[i] = 2;
		wrongs++;
		bee_to = (u8)(BEE_HOME - wrongs * BEE_STEP);
		tune(TUNE_WRONG);
	}
	draw_tile(i);
	if (open_letters == word_length)
		word_done(1);
	else if (wrongs == WRONG_MAX)
		word_done(0);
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
	else if (key == KEY_DOWN && choice + TILES_ACROSS < letters)
		choice += TILES_ACROSS;
	else if (key == KEY_DOWN && choice / TILES_ACROSS < (letters - 1) / TILES_ACROSS)
		choice = (u8)(letters - 1);
	if (choice != was) {
		draw_tile(was);
		draw_tile(choice);
	}
}

/* ---- the first screen ---- */
static void change(u8 key)
{
	u8 up = key == KEY_RIGHT, level = kept[language].level;

	switch (row) {
	case ROW_LANGUAGE:
		if (languages < 2)
			return;
		language = up ? (language + 1 == languages ? 0 : (u8)(language + 1)) : language ? (u8)(language - 1) : (u8)(languages - 1);
		break;
	case ROW_PLAY:
		in_order ^= 1;
		break;
	case ROW_LEVEL:
		if (up)
			level = level == LEVELS ? 1 : (u8)(level + 1);
		else
			level = level == 1 ? LEVELS : (u8)(level - 1);
		kept[language].level = level;
		break;
	case ROW_SOUND:
		quiet ^= 1;
		tune(TUNE_RIGHT);
		break;
	default:
		return;
	}
	if (row == ROW_LANGUAGE) {
		if (!load_words()) {
			trouble();
			return;
		}
		draw_home();
	} else
		draw_home_row(row);
}

static void go_home(void)
{
	state = AT_HOME;
	row = ROW_START;
	draw_home();
}

static void home_key(u8 key)
{
	u8 was = row;

	if (key == KEY_UP)
		row = row ? (u8)(row - 1) : ROWS_HOME - 1;
	else if (key == KEY_DOWN)
		row = row + 1 == ROWS_HOME ? 0 : (u8)(row + 1);
	else if (key == KEY_LEFT || key == KEY_RIGHT)
		change(key);
	else if (key == KEY_ENTER && row != ROW_START)
		change(KEY_RIGHT);
	else if (key == KEY_ENTER) {
		if (load_words()) {                     /* the level may be another now */
			save_progress();
			start_round();
		} else
			trouble();
	}
	if (row != was) {
		draw_home_row(was);
		draw_home_row(row);                     /* last: its bar reaches over its neighbours */
	}
}

/* ---- what the machine calls ---- */
static u8 leaves(u8 key)
{
	return key == KEY_BREAK || key == KEY_ESC;
}

u8 spell_key(u8 key)
{
	u8 i;

	if (leaves(key)) {
		if (state == AT_HOME || state == AT_TROUBLE)
			return SPELL_LEAVE;
		go_home();
		return SPELL_STAY;
	}
	switch (state) {
	case AT_HOME:
		home_key(key);
		break;
	case AT_LOOK:
		if (key == KEY_ENTER)
			look_left = 1;
		break;
	case AT_PLAY:
		if (key == KEY_ENTER)
			pick(choice);
		else if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN)
			move_choice(key);
		else {
			i = words_key(key);
			if (i != 0xff)
				pick(i);
		}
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
	case AT_END:
		if (key == KEY_ENTER)
			go_home();
		break;
	}
	return SPELL_STAY;
}

void spell_tick(void)
{
	beat++;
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
		if (load_words()) {
			language++;
			continue;
		}
		languages--;
		for (i = 0; i < LANGUAGE_NAME; i++)
			kept[language].folder[i] = kept[languages].folder[i];
	}
	language = 0;
}

void spell_start(const char *from, u16 seed)
{
	u8 i;

	for (i = 0; from[i] && i < PATH_MAX_LEN - LANGUAGE_NAME - 12; i++)
		home[i] = from[i];
	home[i] = 0;
	dice = seed ? seed : 1;
	in_order = quiet = beat = 0;
	family.now = KID_NONE;
	state = AT_HOME;
	find_languages();
	load_progress();
	if (!languages || !load_words())
		trouble();
	else
		go_home();
}
