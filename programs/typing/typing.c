#include "typing.h"
#include "gen_assets.h"
#include "gen_says.h"
#include "gen_words.h"

/* ---- where things are, in characters ---- */
#define TEXT_Y          6
#define NEXT_Y          12
#define COUNT_Y         16
#define KEYS_Y          20
#define KEY_PITCH       5
#define HANDS_Y         56              /* the row the fingers stand on */

/* ---- the keyboard, as it is on the K2: three rows of letters, and the digits above ---- */
#define KEYS            33              /* 12 + 11 + 10 */
#define NONE            0xff
static const char key_plain[KEYS + 1] = "qwertyuiop[]asdfghjkl;'zxcvbnm,./";
static const char key_shift[KEYS + 1] = "QWERTYUIOP{}ASDFGHJKL:\"ZXCVBNM<>?";
/* BDS, the Bulgarian typewriter's, in the font's code */
#define OLD_E           253             /* a letter it has that Bulgarian does not use */
static const char key_bds[KEYS + 1] =
	",\363\345\350\370\371\352\361\344\347\366;" "\374\377\340\356\346\343\362\355\342\354\367" "\376\351\372\375\364\365\357\360\353\341";
static u8 letter_of[KEYS], learned[KEYS];

/* The lessons: a few keys more each time, then words, then sentences */
#define KEY_LESSONS     16
static const char *const lesson_keys[KEY_LESSONS] = {
	"fj", "dk", "sl", "a;", "gh", "ei", "ru", "ty", "wo", "qp", "vm", "c,", "x.", "z/", "bn", "['"
};

/* ---- what is kept for each child ---- */
#define BOARDS          3
#define ENGLISH         0
#define PHONETIC        1
#define BDS             2
static u8 language, bulgarian;                          /* bulgarian: PHONETIC or BDS */
static u8 lesson[BOARDS], fastest[BOARDS], most_points[BOARDS];

/* ---- the program ---- */
#define AT_HOME         0
#define AT_TYPE         1
#define AT_END          2
#define AT_RAIN         3
#define AT_FLOOD        4               /* the letters are down */

#define ROW_LANGUAGE    0
#define ROW_LETTERS     1
#define ROW_LESSON      2
#define ROW_SOUND       3
#define ROW_RAIN        4
#define ROW_START       5
#define ROWS_HOME       6

#define LINES           6
#define LINE_MOST       15
static u8  state, row, board;
static char text[LINES][LINE_MOST + 1];
static u8  lines, line, at, wrong;                      /* wrong: the last key was */
static u8  right, mistakes, idle, stars, speed;
static u16 ticks;

#define DROPS           6
#define HEARTS          5
#define FLOOR_Y         54
static u8  drop_letter[DROPS], drop_x[DROPS], drop_y[DROPS];    /* letter 0: there is none */
static u8  points, hearts, fall_wait, next_wait;

static const char *say(u8 what)
{
	return say_words[language][what];
}

/* ---- the child's file ---- */
static void note_numbers(const char *what, const u8 *from)
{
	u8 i;

	note(what);
	for (i = 0; i < BOARDS; i++) {
		note_letter(' ');
		note(digits(from[i]));
	}
}

static void save_settings(void)
{
	u8 set[BOARDS];

	set[0] = language;
	set[1] = bulgarian;
	set[2] = quiet;
	note_begin();
	note_numbers("Typing 1\nset", set);
	note_numbers("\nlesson", lesson);
	note_numbers("\nfastest", fastest);
	note_numbers("\npoints", most_points);
	note("\n");
	note_save("typing");
}

static const char *read_at;

static u8 next_number(void)
{
	u16 n = 0;

	while (*read_at == ' ')
		read_at++;
	while (*read_at >= '0' && *read_at <= '9' && n < 1000) {
		n = n * 10 + (u16)(*read_at - '0');
		read_at++;
	}
	return n > 250 ? 0 : (u8)n;
}

static u8 line_is(const char *words, const char *with)
{
	while (*with) {
		if (*words != *with)
			return 0;
		words++;
		with++;
	}
	read_at = words;
	return 1;
}

static u8 lessons(u8 which)                     /* the last two are words and sentences */
{
	return which == ENGLISH ? KEY_LESSONS + 1 : KEY_LESSONS + 2;
}

static void load_settings(void)
{
	const char *words;
	u8 i;

	if (!note_load("typing"))
		return;
	for (;;) {
		words = note_line();
		if (words == NULL)
			break;
		if (line_is(words, "set ")) {
			language = next_number();
			bulgarian = next_number();
			quiet = next_number();
			if (language >= LANGUAGES)
				language = 0;
			if (bulgarian != BDS)
				bulgarian = PHONETIC;
			if (quiet > 1)
				quiet = 0;
		} else if (line_is(words, "lesson ")) {
			for (i = 0; i < BOARDS; i++) {
				lesson[i] = next_number();
				if (lesson[i] >= lessons(i))
					lesson[i] = 0;
			}
		} else if (line_is(words, "fastest ")) {
			for (i = 0; i < BOARDS; i++)
				fastest[i] = next_number();
		} else if (line_is(words, "points ")) {
			for (i = 0; i < BOARDS; i++)
				most_points[i] = next_number();
		}
	}
}

/* ---- keys and letters ---- */
static u8 find_in(const char *list, u8 key)
{
	u8 i;

	for (i = 0; i < KEYS; i++)
		if ((u8)list[i] == key)
			return i;
	return NONE;
}

static void set_board(void)
{
	u8 i;

	board = language ? bulgarian : ENGLISH;
	for (i = 0; i < KEYS; i++)
		letter_of[i] = board == BDS ? (u8)key_bds[i] : letter_typed((u8)key_plain[i], board);
}

static u8 is_letter(u8 key)                     /* one to learn; in English also the marks */
{
	return letter_of[key] >= (language ? 224 : '!') && letter_of[key] != OLD_E;
}

static u8 capital(u8 letter)
{
	return (letter >= 'A' && letter <= 'Z') || (letter >= 192 && letter < 224);
}

static u8 key_for(u8 letter)
{
	u8 i;

	if (capital(letter))
		letter += 32;
	for (i = 0; i < KEYS; i++)
		if (letter_of[i] == letter)
			return i;
	return NONE;
}

static u8 typed_letter(u8 key)                  /* what a key gives on this board */
{
	u8 i;

	if (board == ENGLISH || key == ' ')
		return key;
	i = find_in(key_plain, key);
	if (i != NONE)
		return letter_of[i];
	i = find_in(key_shift, key);
	if (i == NONE)
		return key;
	return letter_of[i] >= 224 ? (u8)(letter_of[i] - 32) : key;
}

static u8 finger_of(u8 key)                     /* 0 to 7 from the left, without the thumbs */
{
	static const u8 finger[12] = { 0, 1, 2, 3, 3, 4, 4, 5, 6, 7, 7, 7 };

	return finger[key < 12 ? key : key < 23 ? key - 12 : key - 23];
}

/* ---- making the lines to type ---- */
static u8 below(u8 n)                           /* a number from 0 to n - 1 */
{
	return (u8)((roll() >> 3) % n);
}

static u8 fresh[4], fresh_many;                 /* the letters this lesson adds */
static u8 all[KEYS], all_many;                  /* all that are learned */

static void learn(void)                         /* up to this lesson */
{
	const char *keys;
	u8 i, k, now = lesson[board];

	for (i = 0; i < KEYS; i++)
		learned[i] = 0;
	fresh_many = all_many = 0;
	for (i = 0; i < KEY_LESSONS; i++) {
		if (i > now && now < lessons(board) - 2)
			break;
		if (i == KEY_LESSONS - 1 && board == ENGLISH)
			break;
		if (i == now)
			fresh_many = 0;
		for (keys = lesson_keys[i]; *keys; keys++) {
			k = find_in(key_plain, (u8)*keys);
			if (!is_letter(k))
				continue;
			learned[k] = 1;
			all[all_many++] = letter_of[k];
			if (i == now)
				fresh[fresh_many++] = letter_of[k];
		}
		if (i == KEY_LESSONS - 1 && board == PHONETIC) {        /* the key beside it, too */
			learned[11] = 1;
			all[all_many++] = letter_of[11];
			if (i == now)
				fresh[fresh_many++] = letter_of[11];
		}
	}
}

static u8 some_letter(void)
{
	if (fresh_many && !(roll() & 0x20))
		return fresh[below(fresh_many)];
	return all[below(all_many)];
}

static u8 can_type(const char *word)
{
	u8 k;

	for (; *word; word++) {
		k = key_for((u8)*word);
		if (k == NONE || !learned[k])
			return 0;
	}
	return 1;
}

static u8 has_fresh(const char *word)
{
	u8 i;

	for (; *word; word++)
		for (i = 0; i < fresh_many; i++)
			if ((u8)*word == fresh[i])
				return 1;
	return 0;
}

static const char *word_number(u8 n)
{
	return language ? bulgarian_words[n] : english_words[n];
}

static const char *some_word(void)              /* one that can be typed, better with a new letter; NULL: none */
{
	const char *word, *second = NULL;
	u8 all_words = language ? BULGARIAN_WORDS : ENGLISH_WORDS, n = below(all_words), i;

	for (i = 0; i < all_words; i++) {
		word = word_number(n);
		if (can_type(word)) {
			if (!fresh_many || has_fresh(word))
				return word;
			if (second == NULL)
				second = word;
		}
		if (++n == all_words)
			n = 0;
	}
	return second;
}

static u8 put_group(u8 to, u8 pos)              /* three letters; where it ends */
{
	u8 i;

	for (i = 0; i < 3; i++)
		text[to][pos++] = (char)some_letter();
	return pos;
}

static void letters_line(u8 to)                 /* four groups of three */
{
	u8 g, pos = 0;

	for (g = 0; g < 4; g++) {
		if (g)
			text[to][pos++] = ' ';
		pos = put_group(to, pos);
	}
	text[to][pos] = 0;
}

static void first_line(u8 to)                   /* fff jjj fjf jfj */
{
	static const u8 order[12] = { 0, 0, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1 };
	u8 i, pos = 0, two[2];

	two[0] = fresh[0];
	two[1] = fresh_many > 1 ? fresh[1] : all[0];
	for (i = 0; i < 12; i++) {
		if (i == 3 || i == 6 || i == 9)
			text[to][pos++] = ' ';
		text[to][pos++] = (char)two[order[i]];
	}
	text[to][pos] = 0;
}

static void words_line(u8 to)
{
	const char *word;
	u8 pos = 0, tries, n;

	for (tries = 0; tries < 6; tries++) {
		word = some_word();
		if (word == NULL) {
			letters_line(to);
			return;
		}
		n = text_length(word);
		if (pos + n + (pos != 0) > LINE_MOST)
			continue;
		if (pos)
			text[to][pos++] = ' ';
		while (*word)
			text[to][pos++] = *word++;
	}
	text[to][pos] = 0;
}

static void sentence_lines(void)                /* as many as there is room for, broken between words */
{
	const char *from, *end;
	u8 all_there = language ? BULGARIAN_SENTENCES : ENGLISH_SENTENCES, n = below(all_there), pos, k;

	while (lines < LINES - 1) {
		from = language ? bulgarian_sentences[n] : english_sentences[n];
		if (++n == all_there)
			n = 0;
		pos = 0;
		while (*from && lines < LINES) {
			end = from;
			while (*end && *end != ' ')
				end++;
			k = (u8)(end - from);
			if (pos && pos + 1 + k > LINE_MOST) {
				text[lines++][pos] = 0;
				pos = 0;
				continue;
			}
			if (pos)
				text[lines][pos++] = ' ';
			while (from != end) {
				if (*from != '.' || board != BDS)       /* there it is on another key */
					text[lines][pos++] = *from;
				from++;
			}
			if (*from)
				from++;
		}
		if (pos && lines < LINES)
			text[lines++][pos] = 0;
	}
}

static void make_lines(void)
{
	u8 i, now = lesson[board], last = lessons(board);

	learn();
	lines = 0;
	if (now + 1 == last) {
		sentence_lines();
		return;
	}
	for (i = 0; i < LINES; i++) {
		if (now + 2 == last || i > 2)
			words_line(i);
		else if (i)
			letters_line(i);
		else
			first_line(i);
	}
	lines = LINES;
}

/* ---- drawing ---- */
static u8 key_x(u8 key)
{
	if (key < 12)
		return (u8)(10 + key * KEY_PITCH);
	if (key < 23)
		return (u8)(12 + (key - 12) * KEY_PITCH);
	return (u8)(14 + (key - 23) * KEY_PITCH);
}

static u8 key_y(u8 key)
{
	return key < 12 ? KEYS_Y + KEY_PITCH : key < 23 ? KEYS_Y + 2 * KEY_PITCH : KEYS_Y + 3 * KEY_PITCH;
}

static void block(u8 x, u8 y, u8 width, u8 paper)
{
	u8 k;

	for (k = 0; k < 4; k++)
		plat_fill(x, (u8)(y + k), ' ', width, INK(C_INK, paper));
}

static void draw_key(u8 key, u8 on)
{
	u8 letter = letter_of[key], paper = on ? C_AMBER : C_WHITE;

	if (letter >= 224 || (letter >= 'a' && letter <= 'z'))
		letter -= 32;                           /* as it is printed on the keys */
	large(key_x(key), key_y(key), letter, INK(learned[key] || on ? C_INK : C_SHADOW, paper));
	if (key == 15 || key == 18)                     /* F and J: the fingers feel where they are */
		plat_fill((u8)(key_x(key) + 1), (u8)(key_y(key) + 4), G_UPPER, 2, INK(C_BLUE, C_CLEAR));
}

static void special(u8 x, u8 y, u8 width, const char *words, u8 paper)
{
	block(x, y, width, paper);
	ui_text((u8)(x + (width - text_length(words)) / 2), (u8)(y + 1), words, INK(C_INK, paper));
}

static void draw_shifts(u8 which)               /* 0: none is wanted, 1: the left one, 2: the right one */
{
	special(7, KEYS_Y + 3 * KEY_PITCH, 6, "SHIFT", which == 1 ? C_AMBER : C_PALE);
	special(64, KEYS_Y + 3 * KEY_PITCH, 6, "SHIFT", which == 2 ? C_AMBER : C_PALE);
}

static void draw_space(u8 on)
{
	block(20, KEYS_Y + 4 * KEY_PITCH, 31, on ? C_AMBER : C_WHITE);
}

static void draw_finger(u8 n, u8 on)            /* 0 to 7, and 8 is both thumbs */
{
	static const u8 x[8] = { 12, 17, 22, 27, 49, 54, 59, 64 };
	static const u8 high[8] = { 6, 8, 9, 8, 8, 9, 8, 6 };
	u8 ink = INK(on ? C_AMBER : C_WHITE, C_CLEAR), from, tall, y;

	if (n == 8) {
		from = 32;
		tall = 4;
	} else {
		from = x[n];
		tall = high[n];
	}
	for (;;) {
		y = (u8)(HANDS_Y - tall + 1);
		plat_fill(from, y, G_QUARTERS + 7, 1, ink);
		plat_fill((u8)(from + 1), y, G_FULL, 2, ink);
		plat_fill((u8)(from + 3), y, G_QUARTERS + 11, 1, ink);
		while (++y <= HANDS_Y)
			plat_fill(from, y, G_FULL, 4, ink);
		if (n != 8 || from != 32)
			break;
		from = 44;
	}
}

static void draw_keyboard(void)
{
	u8 i, y = KEYS_Y;

	special(2, y, 4, "BS", C_PALE);
	for (i = 0; i < 12; i++)
		large((u8)(7 + i * KEY_PITCH), y, (u8)"1234567890-="[i], INK(C_SHADOW, C_WHITE));
	special(67, y, 4, "CLR", C_PALE);
	special(72, y, 4, "DEL", C_PALE);
	y += KEY_PITCH;
	special(2, y, 7, "TAB", C_PALE);
	special(70, y, 6, "", C_PALE);
	y += KEY_PITCH;
	special(3, y, 9, "RUN STOP", C_PALE);
	special(67, y, 9, "RETURN", C_PALE);
	y += KEY_PITCH;
	special(2, y, 4, "", C_PALE);
	draw_shifts(0);
	special(71, y, 4, "", C_PALE);
	y += KEY_PITCH;
	special(2, y, 6, "CTRL", C_PALE);
	special(9, y, 6, "LOCK", C_PALE);
	draw_space(0);
	special(61, y, 4, "ALT", C_PALE);
	special(66, y, 4, "", C_PALE);
	special(71, y, 4, "", C_PALE);
	special(76, y, 4, "", C_PALE);
	for (i = 0; i < KEYS; i++)
		draw_key(i, 0);
	for (i = 0; i < 9; i++)
		draw_finger(i, 0);
}

static void show_key(u8 letter, u8 on)          /* where it is, and with which finger */
{
	u8 key;

	if (letter == ' ') {
		draw_space(on);
		draw_finger(8, on);
		return;
	}
	key = key_for(letter);
	if (key == NONE)
		return;
	draw_key(key, on);
	draw_finger(finger_of(key), on);
	if (capital(letter)) {
		if (!on)
			draw_shifts(0);
		else
			draw_shifts(finger_of(key) < 4 ? 2 : 1);        /* with the other hand */
	}
}

static u8 line_x(void)
{
	return centred((u8)(text_length(text[line]) * LETTER_PITCH - 1));
}

static void draw_letter(u8 i)
{
	u8 colour = INK(C_INK, C_CLEAR);

	if (i < at)
		colour = INK(C_GREEN, C_CLEAR);
	else if (i == at)
		colour = wrong ? INK(C_WHITE, C_RED) : INK(C_INK, C_AMBER);
	large((u8)(line_x() + i * LETTER_PITCH), TEXT_Y, (u8)text[line][i], colour);
}

static void draw_counts(void)
{
	u8 i;

	clear_rows(COUNT_Y, COUNT_Y + 1);
	for (i = 0; i < lines; i++)
		plat_fill((u8)(2 + i * 3), COUNT_Y, G_FULL, 2, INK(i < line ? C_GREEN : i == line ? C_AMBER : C_WHITE, C_CLEAR));
	ui_text(56, COUNT_Y, say(SAY_MISTAKES), INK(C_INK, C_CLEAR));
	number(70, COUNT_Y, mistakes, INK(C_BLUE, C_CLEAR));
}

static void draw_line(void)
{
	u8 i;

	clear_rows(TEXT_Y, TEXT_Y + 4);
	clear_rows(NEXT_Y, NEXT_Y + 1);
	for (i = 0; text[line][i]; i++)
		draw_letter(i);
	if (line + 1 < lines)
		centre(NEXT_Y, text[line + 1], INK(C_DIM, C_CLEAR));
	draw_counts();
	show_key((u8)text[line][at], 1);
}

static void draw_hints(void)
{
	u8 x = 2;

	clear_rows(HINT_ROW, HINT_ROW + 1);
	switch (state) {
	case AT_HOME:
		x = hint(x, say(SAY_ARROWS), say(SAY_MOVE));
		x = hint(x, "RETURN", say(SAY_CHOOSE));
		break;
	case AT_TYPE:
	case AT_RAIN:
		x = hint(x, say(SAY_KEYS), say(SAY_TYPE));
		break;
	case AT_END:
		if (stars > 1) {
			x = hint(x, "RETURN", say(SAY_NEXT));
			x = hint(x, "BS", say(SAY_AGAIN));
			break;
		}
		/* fall through */
	default:
		x = hint(x, "RETURN", say(SAY_AGAIN));
	}
	hint(x, "RUN STOP", say(SAY_LEAVE));
}

/* What a lesson is about: "3   S L" */
static char about[24];

static const char *lesson_name(void)
{
	const char *from;
	u8 now = lesson[board], n = 0, k, letter;

	from = digits((u16)(now + 1));
	while (*from)
		about[n++] = *from++;
	while (n < 4)
		about[n++] = ' ';
	if (now + 2 >= lessons(board)) {
		from = say(now + 1 == lessons(board) ? SAY_SENTENCES : SAY_WORDS);
		while (*from)
			about[n++] = *from++;
	} else
		for (from = lesson_keys[now]; *from; from++) {
			k = find_in(key_plain, (u8)*from);
			if (!is_letter(k))
				continue;
			letter = letter_of[k];
			if (letter >= 224 || (letter >= 'a' && letter <= 'z'))
				letter -= 32;
			about[n++] = (char)letter;
			about[n++] = ' ';
		}
	about[n] = 0;
	return about;
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_LETTERS, SAY_LESSON, SAY_SOUND, SAY_RAIN, SAY_START };
	const char *words = NULL;

	switch (i) {
	case ROW_LANGUAGE:
		words = say(SAY_NAME);
		break;
	case ROW_LETTERS:
		words = board == ENGLISH ? "-" : say(board == BDS ? SAY_BDS : SAY_PHONETIC);
		break;
	case ROW_LESSON:
		words = lesson_name();
		break;
	case ROW_SOUND:
		words = say(quiet ? SAY_OFF : SAY_ON);
		break;
	}
	menu_row(i, i == row, say(label[i]), words);
}

static void draw_home_rows(void)
{
	u8 i;

	for (i = 0; i < ROWS_HOME; i++)
		if (i != row)
			draw_home_row(i);
	draw_home_row(row);                             /* last: its bar reaches over its neighbours */
}

static void go_home(void)
{
	state = AT_HOME;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	plat_icon(0, ICON_APP_KEYS, 29, 7, ON_GROUND);
	plat_icon(1, ICON_FACE_STAR, 37, 7, ON_GROUND);
	plat_icon(2, ICON_APP_KEYS, 45, 7, ON_GROUND);
	menu_box(ROWS_HOME);
	draw_home_rows();
	draw_hints();
}

/* ---- a lesson ---- */
static void start_lesson(void)
{
	save_settings();
	make_lines();
	line = at = wrong = right = mistakes = idle = 0;
	ticks = 0;
	state = AT_TYPE;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	draw_keyboard();
	draw_line();
	draw_hints();
}

static void fact(u8 y, u8 what, u8 n, const char *after)
{
	u8 x;

	ui_text(16, y, say(what), INK(C_INK, C_WHITE));
	x = number(44, y, n, INK(C_BLUE, C_WHITE));
	ui_text((u8)(x + 1), y, after, INK(C_BLUE, C_WHITE));
}

static void end_lesson(void)
{
	u8 percent, i;
	u32 a_minute;

	percent = (u8)((u16)right * 100 / (u16)(right + mistakes));
	a_minute = (u32)right * (60 * TICKS_A_SECOND) / (ticks ? ticks : 1);
	speed = a_minute > 250 ? 250 : (u8)a_minute;
	stars = percent >= 95 ? 3 : percent >= 85 ? 2 : 1;
	i = speed > fastest[board] && stars > 1;
	if (i)
		fastest[board] = speed;
	state = AT_END;
	clear_rows(3, ROWS);
	ui_box(6, 14, 68, 32, C_WHITE);
	ui_shadow(6, 14, 68, 32);
	for (i = 0; i < 3; i++) {
		block((u8)(28 + i * 9), 17, 6, C_CLEAR);
		block((u8)(28 + i * 9), 19, 6, C_CLEAR);
		plat_icon(i, i < stars ? ICON_STAR : ICON_STAR_GREY, (u8)(28 + i * 9), 17, ON_WHITE);
	}
	large_words(26, say(stars > 1 ? SAY_DONE : SAY_SLOWER), INK(stars > 1 ? C_GREEN : C_BLUE, C_WHITE));
	fact(34, SAY_RIGHT, percent, "%");
	fact(37, SAY_MINUTE, speed, "");
	fact(40, SAY_BEST, fastest[board], "");
	if (stars > 1 && lesson[board] + 1 < lessons(board))
		lesson[board]++;
	else if (stars > 1)
		lesson[board] = 0;
	save_settings();
	tune(stars > 1 ? TUNE_UP : TUNE_DONE);
	draw_hints();
}

static void type_key(u8 key)
{
	u8 want = (u8)text[line][at];

	idle = 0;
	if (typed_letter(key) != want) {
		if (mistakes < 250)
			mistakes++;
		wrong = 1;
		tune(TUNE_WRONG);
		draw_letter(at);
		draw_counts();
		return;
	}
	show_key(want, 0);
	right++;
	wrong = 0;
	at++;
	draw_letter((u8)(at - 1));
	if (text[line][at]) {
		draw_letter(at);
		show_key((u8)text[line][at], 1);
		return;
	}
	at = 0;
	if (++line == lines) {
		end_lesson();
		return;
	}
	tune(TUNE_RIGHT);
	draw_line();
}

/* ---- letters that fall ---- */
static void draw_points(void)
{
	u8 x = 40;

	plat_fill(x, BAR_ROW, ' ', 39, INK(C_INK, C_WHITE));
	ui_text(x, BAR_ROW, say(SAY_POINTS), INK(C_INK, C_WHITE));
	number((u8)(x + 8), BAR_ROW, points, INK(C_BLUE, C_WHITE));
	ui_text((u8)(x + 16), BAR_ROW, say(SAY_BEST), INK(C_INK, C_WHITE));
	number((u8)(x + 28), BAR_ROW, most_points[board], INK(C_BLUE, C_WHITE));
}

static void draw_hearts(void)
{
	u8 i;

	for (i = 0; i < HEARTS; i++)
		if (i < hearts)
			plat_icon(i, ICON_HEART, 70, (u8)(6 + i * 8), ON_GROUND);
		else
			plat_icon_off(i);
}

static void start_rain(void)
{
	u8 i;

	save_settings();
	learn();
	for (i = 0; i < DROPS; i++)
		drop_letter[i] = 0;
	points = 0;
	hearts = HEARTS;
	fall_wait = next_wait = 1;
	state = AT_RAIN;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	draw_points();
	draw_hearts();
	plat_fill(2, FLOOR_Y, G_LOWER, 66, INK(C_BLUE, C_CLEAR));
	draw_hints();
}

static void wipe(u8 i)
{
	block(drop_x[i], drop_y[i], LETTER_CELLS, C_CLEAR);
	drop_letter[i] = 0;
}

static void new_drop(void)
{
	u8 i, k, slot = NONE, letter, x;

	for (i = 0; i < DROPS; i++)
		if (!drop_letter[i])
			slot = i;
	if (slot == NONE)
		return;
	letter = some_letter();
	x = (u8)(3 + below(11) * 6);
	for (i = 0; i < DROPS; i++)                     /* not where one is that has just begun, nor the same letter */
		if (drop_letter[i] && (drop_letter[i] == letter || drop_x[i] == x)) {
			k = drop_letter[i] == letter;
			if (k || drop_y[i] < 12)
				return;
		}
	drop_letter[slot] = letter;
	drop_x[slot] = x;
	drop_y[slot] = 4;
	large(x, 4, letter, INK(C_INK, C_CLEAR));
}

static void flood(void)
{
	u8 i;

	state = AT_FLOOD;
	if (points > most_points[board])
		most_points[board] = points;
	save_settings();
	for (i = 0; i < DROPS; i++)
		if (drop_letter[i])
			wipe(i);
	ui_box(6, 20, 62, 18, C_WHITE);
	ui_shadow(6, 20, 62, 18);
	large_words(23, say(points > 9 ? SAY_DONE : SAY_OVER), INK(C_GREEN, C_WHITE));
	fact(31, SAY_POINTS, points, "");
	fact(34, SAY_BEST, most_points[board], "");
	tune(TUNE_UP);
	draw_hints();
}

static void fall(void)
{
	u8 i;

	for (i = 0; i < DROPS; i++) {
		if (!drop_letter[i])
			continue;
		if (drop_y[i] + LETTER_CELLS == FLOOR_Y) {
			wipe(i);
			hearts--;
			draw_hearts();
			tune(TUNE_LOST);
			if (!hearts) {
				flood();
				return;
			}
			continue;
		}
		plat_fill(drop_x[i], drop_y[i], ' ', LETTER_CELLS, INK(C_INK, C_CLEAR));
		drop_y[i]++;
		large(drop_x[i], drop_y[i], drop_letter[i], INK(drop_y[i] > 36 ? C_RED : C_INK, C_CLEAR));
	}
}

static void rain_tick(void)
{
	if (--next_wait == 0) {
		next_wait = points > 60 ? 10 : (u8)(25 - points / 4);
		new_drop();
	}
	if (--fall_wait == 0) {
		fall_wait = points < 12 ? 4 : points < 30 ? 3 : points < 60 ? 2 : 1;
		fall();
	}
}

static void rain_key(u8 key)
{
	u8 letter = typed_letter(small_letter(key)), i, lowest = NONE;

	for (i = 0; i < DROPS; i++)
		if (drop_letter[i] == letter && letter)
			if (lowest == NONE || drop_y[i] > drop_y[lowest])
				lowest = i;
	if (lowest == NONE) {
		tune(TUNE_WRONG);
		return;
	}
	wipe(lowest);
	if (points < 250)
		points++;
	tune(TUNE_RIGHT);
	draw_points();
}

/* ---- the first screen ---- */
static void change(u8 up)
{
	u8 last;

	switch (row) {
	case ROW_LANGUAGE:
		language = language + 1 == LANGUAGES ? 0 : (u8)(language + 1);
		set_board();
		title_bar(say(SAY_TITLE));
		draw_home_rows();
		draw_hints();
		return;
	case ROW_LETTERS:
		if (board == ENGLISH)
			return;
		bulgarian = bulgarian == BDS ? PHONETIC : BDS;
		set_board();
		draw_home_rows();
		return;
	case ROW_LESSON:
		last = (u8)(lessons(board) - 1);
		if (up)
			lesson[board] = lesson[board] == last ? 0 : (u8)(lesson[board] + 1);
		else
			lesson[board] = lesson[board] ? (u8)(lesson[board] - 1) : last;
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

	if (key == KEY_ENTER && row == ROW_START)
		start_lesson();
	else if (key == KEY_ENTER && row == ROW_RAIN)
		start_rain();
	else if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_ENTER)
		change(key != KEY_LEFT);
	else {
		row = menu_move(row, ROWS_HOME, key);
		if (row != was) {
			draw_home_row(was);
			draw_home_row(row);
		}
	}
}

/* ---- what the machine calls ---- */
u8 prog_key(u8 key)
{
	if (leaves(key)) {
		if (state == AT_HOME)
			return KIT_LEAVE;
		go_home();
		return KIT_STAY;
	}
	switch (state) {
	case AT_HOME:
		home_key(key);
		break;
	case AT_TYPE:
		if (key >= ' ' && key < 127)
			type_key(key);
		break;
	case AT_END:
		if (key == KEY_ENTER)
			start_lesson();
		else if (key == KEY_BACKSPACE && stars > 1) {
			lesson[board] = lesson[board] ? (u8)(lesson[board] - 1) : (u8)(lessons(board) - 1);
			start_lesson();
		}
		break;
	case AT_RAIN:
		if (key > ' ' && key < 127)
			rain_key(key);
		break;
	case AT_FLOOD:
		if (key == KEY_ENTER)
			start_rain();
		break;
	}
	return KIT_STAY;
}

void prog_tick(void)
{
	if (state == AT_RAIN)
		rain_tick();
	else if (state == AT_TYPE && (right || mistakes) && idle < 5 * TICKS_A_SECOND) {        /* a rest is not counted */
		idle++;
		if (ticks < 60000)
			ticks++;
	}
}

void prog_start(const char *home, u16 seed)
{
	u8 i;

	(void)home;
	chance_from(seed);
	language = quiet = 0;
	bulgarian = PHONETIC;
	for (i = 0; i < BOARDS; i++)
		lesson[i] = fastest[i] = most_points[i] = 0;
	load_settings();
	set_board();
	row = ROW_START;
	go_home();
}
