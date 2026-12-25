#include "spell.h"
#include "gen_assets.h"
#include "words.h"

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
#define SAYS_Y          52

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
static u8   in_order;                           /* Spell, not Guess */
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
static u8   used[LETTERS_MAX];                  /* 1 right, and it may be there again; 2 wrong */
static u8   place;                              /* where the next letter goes: never one that is right already */
static u8   in_word;                            /* the arrows move the place, not the choice among the letters */
static u8   put[WORD_LONGEST];                  /* the wrong letter that stands there: its number + 1 */
static u8   cost[WORD_LONGEST];                 /* it has blown the bee back: 1, or 2 if it was right once before */
static u8   bee_x, bee_to, beat;
static u16  look_left;
static u8   went_up, won;

/* ---- keeping what a child has done: a text file, as names.txt is ---- */
static const char hex_digits[] = "0123456789abcdef";
static void write_hash(u16 h)
{
	u8 i;

	note_letter(' ');
	for (i = 0; i < 4; i++) {
		note_letter(hex_digits[h >> 12]);
		h = (u16)(h << 4);
	}
}

static void save_progress(void)
{
	u8 i, k;

	note_begin();
	note("Spelling B 1\nlast ");
	note(kept[language].folder);
	note(in_order ? "\nspell" : "\nguess");
	note(quiet ? "\nquiet" : "");
	for (i = 0; i < languages; i++) {
		note("\n= ");
		note(kept[i].folder);
		note_letter(' ');
		note(digits(kept[i].level));
		for (k = 0; k < kept[i].count; k++)
			write_hash(kept[i].again[k]);
	}
	note("\n");
	note_save("spelling");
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
	const char *line;

	if (!note_load("spelling"))
		return;
	for (;;) {
		line = note_line();
		if (line == NULL)
			return;
		read_kept(line);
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
	if (state == AT_PLAY)
		x = hint(x, "BS", words_say(SAY_BACK));
	hint(x, "RUN STOP", words_say(SAY_LEAVE));
}

static void draw_bar(void)
{
	u8 x;

	title_bar("Spelling B");
	if (state == AT_HOME || state == AT_TROUBLE)
		return;
	ui_text(34, 2, words_say(SAY_LEVEL), INK(C_INK, C_WHITE));
	number((u8)(35 + text_length(words_say(SAY_LEVEL))), 2, kept[language].level, INK(C_INK, C_WHITE));
	if (state == AT_END)
		return;
	ui_text(62, 2, words_say(SAY_WORD), INK(C_INK, C_WHITE));
	x = number((u8)(63 + text_length(words_say(SAY_WORD))), 2, (u8)(asked + 1), INK(C_INK, C_WHITE));
	plat_fill(x, 2, '/', 1, INK(C_DIM, C_WHITE));
	number((u8)(x + 1), 2, queued, INK(C_DIM, C_WHITE));
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAY, SAY_LEVEL, SAY_SOUND, SAY_START };
	const char *value = NULL;

	if (i == ROW_LANGUAGE)
		value = words_say(SAY_NAME);
	else if (i == ROW_PLAY)
		value = words_say(in_order ? SAY_SPELL : SAY_GUESS);
	else if (i == ROW_LEVEL)
		value = digits(kept[language].level);
	else if (i == ROW_SOUND)
		value = words_say(quiet ? SAY_OFF : SAY_ON);
	menu_row(i, i == row, words_say(label[i]), value);
}

static void draw_home(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	plat_icon(SLOT_BEE, ICON_FACE_BEE, 32, 7, ON_GROUND);
	plat_icon(SLOT_FLOWER, ICON_FLOWER, 42, 7, ON_GROUND);
	menu_box(ROWS_HOME);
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
	u8 x = (u8)(centred((u8)(word_length * LETTER_PITCH - 1)) + i * LETTER_PITCH), k, letter = 0;
	u8 here = state == AT_PLAY && i == place, paper = here ? (in_word ? C_BLUE : C_PALE) : C_CLEAR, ink = C_INK;

	if (state == AT_SHOWN)
		ink = shown[i] ? (won ? C_GREEN : C_INK) : C_RED;
	if (shown[i] || state == AT_SHOWN || state == AT_LOOK)
		letter = (u8)word[i];
	else if (put[i]) {
		letter = (u8)words_letters()[put[i] - 1];
		ink = C_RED;
		if (here && in_word) {
			ink = C_WHITE;
			paper = C_RED;
		}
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
	u8 x = (u8)(TILES_X + i % TILES_ACROSS * TILE_PITCH_X), y = (u8)(TILES_Y + i / TILES_ACROSS * TILE_PITCH_Y), k;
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
	open_letters = wrongs = choice = won = place = 0;
	in_word = !in_order;
	for (i = 0; i < WORD_LONGEST; i++)
		shown[i] = put[i] = cost[i] = 0;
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
	if (in_order) {
		for (k = 0; k < letters; k++)           /* a letter wrong here may be right in the next place */
			if (used[k]) {
				used[k] = 0;
				draw_tile(k);
			}
	} else
		used[i] = 1;
	tune(TUNE_RIGHT);
	if (open_letters < word_length)
		place_on(0);
}

static void stands_wrong(u8 i, u8 letter)
{
	put[place] = (u8)(i + 1);
	cost[place] = 0;
	tune(TUNE_WRONG);
	if (!in_order && is_left(letter))               /* it belongs in the word: that costs nothing */
		say_here(words_say(SAY_ELSEWHERE));
	else {
		cost[place] = used[i] == 1 ? 2 : 1;
		used[i] = 2;
		wrongs++;
		bee_to = (u8)(BEE_HOME - wrongs * BEE_STEP);
	}
	draw_letter(place);
}

static void pick(u8 i)                          /* this letter, in the place */
{
	u8 letter = (u8)words_letters()[i], was = choice;

	choice = i;
	say_here(NULL);
	if (was != i)
		draw_tile(was);
	if (used[i] != 2) {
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
		wrongs--;
		bee_to = (u8)(BEE_HOME - wrongs * BEE_STEP);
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
	else if (key == KEY_UP && !in_order) {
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

	if (key == KEY_LEFT || key == KEY_RIGHT)
		change(key);
	else if (key == KEY_ENTER && row != ROW_START)
		change(KEY_RIGHT);
	else if (key == KEY_ENTER) {
		if (load_words()) {                     /* the level may be another now */
			save_progress();
			start_round();
		} else
			trouble();
	} else
		row = menu_move(row, ROWS_HOME, key);
	if (row != was) {
		draw_home_row(was);
		draw_home_row(row);                     /* last: its bar reaches over its neighbours */
	}
}

/* ---- what the machine calls ---- */
u8 prog_key(u8 key)
{
	u8 i;

	if (leaves(key)) {
		if (state == AT_HOME || state == AT_TROUBLE)
			return KIT_LEAVE;
		go_home();
		return KIT_STAY;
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
		if (key == KEY_BACKSPACE || key == KEY_DELETE)
			take_back();
		else if (in_word && (key == KEY_ENTER || key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN))
			word_key(key);
		else if (key == KEY_ENTER)
			pick(choice);
		else if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN)
			move_choice(key);
		else {
			i = words_key(key);
			if (i != 0xff) {
				if (!in_order)
					into_word(1);           /* who types wants the arrows for the word */
				pick(i);
			}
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
	return KIT_STAY;
}

void prog_tick(void)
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

void prog_start(const char *from, u16 seed)
{
	u8 i;

	for (i = 0; from[i] && i < PATH_MAX_LEN - LANGUAGE_NAME - 12; i++)
		home[i] = from[i];
	home[i] = 0;
	chance_from(seed);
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
