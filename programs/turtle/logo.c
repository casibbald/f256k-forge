#include "logo.h"
#include "gen_says.h"

#define KEYWORD_FIRST   SAY_FORWARD
#define KEYWORD_LAST    SAY_GREY
#define BIGGEST         30000
#define PARAMS          5

u8 wrong, wrong_at, wrong_word;

/* ---- names ---- */
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static char name_text[NAMES][NAME_LONGEST + 1];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static int  name_value[NAMES];
static u8   name_has[NAMES];                    /* it is a number with a name */
static u8   name_word[NAMES];                   /* it is a word, in this slot; NAME_NONE = it is not */
static u8   names;
char word_text[WORDS][WORD_TEXT + 1];
u8   word_name[WORDS];

/* ---- the text, cut into pieces ---- */
#define T_END           0
#define T_NUMBER        1
#define T_WORD          2                       /* a keyword */
#define T_NAME          3
#define T_OPEN          4                       /* its value: where the one that closes it is */
#define T_CLOSE         5
#define T_ROUND         6                       /* ( also opens a block, where one is due */
#define T_ROUND_END     7
#define T_SIGN          8

#define PIECES          1300
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static u8   piece[PIECES], piece_at[PIECES];
static int  piece_value[PIECES];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u16  pieces, words_end;                  /* the words come first, then the line */
static u16  word_code[WORDS];
static u8   word_params[WORDS];

/* ---- doing it ---- */
#define DEPTH           60
#define SAVES           120
#define F_BLOCK         0                       /* of "if" */
#define F_REPEAT        1
#define F_CALL          2
#define F_ELSE          3
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static u8   frame_kind[DEPTH], frame_slot[DEPTH], frame_saves[DEPTH];
static u16  frame_back[DEPTH];
static int  frame_left[DEPTH], frame_count[DEPTH];
static int  save_value[SAVES];
static u8   save_has[SAVES];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u8   frames, saves;
static u16  pc;

static u8 mistake(u8 what, u8 at)
{
	if (!wrong) {
		wrong = what;
		wrong_at = at;
	}
	return 0;
}

/* ---- letters and words ---- */
u8 small(u8 letter)
{
	return (u8)((letter >= 'A' && letter <= 'Z') || (letter >= 192 && letter < 224) ? letter + 32 : letter);
}

u8 is_letter(u8 letter)
{
	letter = small(letter);
	return (letter >= 'a' && letter <= 'z') || letter >= 224;
}

static u8 is_digit(u8 letter)
{
	return letter >= '0' && letter <= '9';
}

u8 copy_word(char *into, const char *from, u8 room)
{
	u8 n = 0;

	while (is_letter((u8)from[n]) || (n && is_digit((u8)from[n]))) {
		if (n < room)
			into[n] = (char)small((u8)from[n]);
		n++;
	}
	into[n < room ? n : room] = 0;
	return n;
}

const char *skip_word(const char *text)
{
	while (*text && *text != ' ' && *text != '\n')
		text++;
	while (*text == ' ')
		text++;
	return text;
}

/* Is the word one of those in the list, which has spaces between? */
static u8 in_list(const char *list, const char *word)
{
	u8 i;

	while (*list) {
		i = 0;
		while (word[i] && list[i] == word[i])
			i++;
		if (!word[i] && (!list[i] || list[i] == ' '))
			return 1;
		while (*list && *list != ' ')
			list++;
		if (*list)
			list++;
	}
	return 0;
}

u8 keyword_of(const char *word)
{
	u8 i, k;

	for (k = 0; k < LANGUAGES; k++)
		for (i = KEYWORD_FIRST; i <= KEYWORD_LAST; i++)
			if (say_words[k][i][0] == word[0] && in_list(say_words[k][i], word))
				return i;
	return 0;
}

static u8 name_find(const char *word)
{
	u8 n, i;

	for (n = 0; n < names; n++) {
		i = 0;
		while (word[i] && name_text[n][i] == word[i])
			i++;
		if (name_text[n][i] == word[i])
			return n;
	}
	return NAME_NONE;
}

static u8 is_used(u8 name)                      /* somewhere in what has been cut */
{
	u16 i;

	for (i = 0; i < pieces; i++)
		if (piece[i] == T_NAME && piece_value[i] == name)
			return 1;
	return 0;
}

static u8 name_add(const char *word)
{
	u8 n = name_find(word), i;

	if (n != NAME_NONE)
		return n;
	if (names < NAMES)
		n = names++;
	else {                                          /* one that is nothing now */
		for (n = 0; n < NAMES; n++)
			if (!name_has[n] && name_word[n] == NAME_NONE && !is_used(n))
				break;
		if (n == NAMES)
			return NAME_NONE;
	}
	for (i = 0; word[i]; i++)
		name_text[n][i] = word[i];
	name_text[n][i] = 0;
	name_has[n] = 0;
	name_word[n] = NAME_NONE;
	return n;
}

const char *name_of(u8 name)
{
	return name_text[name];
}

/* ---- cutting a text into pieces, from "pieces" on ---- */
#define OPEN_MOST       16

static u8 add_piece(u8 kind, int value, u8 at)
{
	if (pieces == PIECES)
		return mistake(SAY_E_ROOM, at);
	piece[pieces] = kind;
	piece_value[pieces] = value;
	piece_at[pieces++] = at;
	return 1;
}

static u8 cut(const char *text)
{
	char word[NAME_LONGEST + 1];
	u16  open[OPEN_MOST], other;
	u8   opened = 0, at = 0, c, n, kind;
	int  value;

	for (;;) {
		c = (u8)text[at];
		if (!c)
			break;
		if (c == ' ' || c == '\n' || c == ':' || c == ',' || c == ';') {
			at++;
			continue;
		}
		if (is_digit(c)) {
			value = 0;
			for (n = at; is_digit((u8)text[n]); n++) {
				if (value > BIGGEST / 10)
					return mistake(SAY_E_BIG, at);
				value = value * 10 + (text[n] - '0');
			}
			if (value > BIGGEST)
				return mistake(SAY_E_BIG, at);
			if (!add_piece(T_NUMBER, value, at))
				return 0;
			at = n;
			continue;
		}
		if (is_letter(c)) {
			n = copy_word(word, text + at, NAME_LONGEST);
			kind = keyword_of(word);
			if (kind) {
				if (!add_piece(T_WORD, kind, at))
					return 0;
			} else {
				kind = name_add(word);
				if (kind == NAME_NONE)
					return mistake(SAY_E_ROOM, at);
				if (!add_piece(T_NAME, kind, at))
					return 0;
			}
			at = (u8)(at + n);
			continue;
		}
		if (c == '[' || c == '{' || c == '(') {
			if (opened == OPEN_MOST)
				return mistake(SAY_E_DEEP, at);
			open[opened++] = pieces;
			if (!add_piece(c == '(' ? T_ROUND : T_OPEN, 0, at))
				return 0;
		} else if (c == ']' || c == '}' || c == ')') {
			kind = c == ')' ? T_ROUND : T_OPEN;
			if (!opened)
				return mistake(SAY_E_OPEN, at);
			other = open[--opened];
			if (piece[other] != kind)
				return mistake(SAY_E_CLOSE, piece_at[other]);
			piece_value[other] = (int)pieces;
			if (!add_piece(c == ')' ? T_ROUND_END : T_CLOSE, 0, at))
				return 0;
		} else if (c == '+' || c == '-' || c == '*' || c == '/' || c == '<' || c == '>' || c == '=') {
			if (!add_piece(T_SIGN, c, at))
				return 0;
		} else
			return mistake(SAY_E_SIGN, at);
		at++;
	}
	if (opened)
		return mistake(SAY_E_CLOSE, piece_at[open[opened - 1]]);
	return add_piece(T_END, 0, at);
}

/* ---- words ---- */

/* The first line: "to square size".  The slot is ready for calls when all is well. */
static u8 cut_word(u8 slot)
{
	const char *text = word_text[slot];
	u16 from = pieces, at;
	u8  line = 0, n;

	while (text[line] && text[line] != '\n')
		line++;
	if (!cut(text))
		return 0;
	at = from + 1;                                  /* after "to" */
	if (piece[at] == T_WORD)
		return mistake(SAY_E_TAKEN, piece_at[at]);
	if (piece[at] != T_NAME || piece_at[at] >= line)
		return mistake(SAY_E_NAME, piece_at[at]);
	word_name[slot] = (u8)piece_value[at];
	name_word[word_name[slot]] = slot;
	at++;
	word_code[slot] = at;
	for (n = 0; piece[at] != T_END && piece_at[at] < line; n++) {
		if (piece[at] == T_WORD)
			return mistake(SAY_E_TAKEN, piece_at[at]);
		if (piece[at] != T_NAME || n == PARAMS)
			return mistake(SAY_E_NAME, piece_at[at]);
		at++;
	}
	word_params[slot] = n;
	return 1;
}

static u8 cut_words(void)                       /* all of them again */
{
	u8 slot, n;

	pieces = 0;
	for (n = 0; n < names; n++)
		name_word[n] = NAME_NONE;
	for (slot = 0; slot < WORDS; slot++) {
		word_name[slot] = NAME_NONE;
		if (word_text[slot][0] && !cut_word(slot))
			return 0;
	}
	words_end = pieces;
	return 1;
}

u8 word_find(const char *text)
{
	char word[NAME_LONGEST + 1];
	u8   n;

	copy_word(word, skip_word(text), NAME_LONGEST);
	n = name_find(word);
	return n == NAME_NONE || !word[0] ? NAME_NONE : name_word[n];
}

#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static char old_text[WORD_TEXT + 1];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif

static void copy_text(char *into, const char *from)
{
	while (*from)
		*into++ = *from++;
	*into = 0;
}

u8 word_teach(const char *text)
{
	u8 slot = word_find(text);

	wrong = 0;
	wrong_word = NAME_NONE;
	if (slot == NAME_NONE)
		for (slot = 0; slot < WORDS && word_text[slot][0]; slot++)
			;
	if (slot == WORDS)
		return mistake(SAY_E_ROOM, 0);
	copy_text(old_text, word_text[slot]);
	copy_text(word_text[slot], text);
	if (cut_words())
		return 1;
	copy_text(word_text[slot], old_text);
	slot = wrong;                                   /* the others were right before */
	cut_words();
	wrong = slot;
	return 0;
}

void word_forget(u8 slot)
{
	word_text[slot][0] = 0;
	cut_words();
}

void logo_start(void)
{
	u8 i;

	names = frames = saves = wrong = 0;
	wrong_word = NAME_NONE;
	for (i = 0; i < WORDS; i++)
		word_text[i][0] = 0;
	cut_words();
}

u8 logo_order(const char *text)
{
	char word[NAME_LONGEST + 1];

	while (*text == ' ')
		text++;
	copy_word(word, text, NAME_LONGEST);
	return word[0] ? keyword_of(word) : 0;
}

/* ---- numbers ---- */
static int compared(void);

static int fit(long n, u16 at)
{
	if (n > BIGGEST || n < -BIGGEST) {
		mistake(SAY_E_BIG, piece_at[at]);
		return 0;
	}
	return (int)n;
}

static int one_number(void)
{
	u16 at = pc;
	u8  kind = piece[at], i;
	int value = piece_value[at];

	if (kind == T_NUMBER) {
		pc++;
		return value;
	}
	if (kind == T_SIGN && value == '-') {
		pc++;
		return -one_number();
	}
	if (kind == T_ROUND) {
		pc++;
		value = compared();
		if (!wrong && piece[pc] != T_ROUND_END)
			mistake(SAY_E_NUMBER, piece_at[pc]);
		pc++;
		return value;
	}
	if (kind == T_NAME && name_has[value]) {
		pc++;
		return name_value[value];
	}
	if (kind == T_NAME && name_word[value] == NAME_NONE) {
		mistake(SAY_E_WORD, piece_at[at]);
		return 0;
	}
	if (kind == T_WORD && value == SAY_RANDOM) {
		pc++;
		value = one_number();
		return value > 0 ? (int)(roll() % (u16)value) + 1 : 0;
	}
	if (kind == T_WORD && value == SAY_COUNT) {
		pc++;
		for (i = frames; i; i--)
			if (frame_kind[i - 1] == F_REPEAT)
				return frame_count[i - 1];
		return 0;
	}
	if (kind == T_WORD && value >= SAY_WHITE && value <= SAY_GREY) {
		pc++;
		return value - SAY_WHITE;
	}
	mistake(SAY_E_NUMBER, piece_at[at]);
	return 0;
}

static int multiplied(void)
{
	int a = one_number(), b;
	u16 at;
	u8  sign;

	while (!wrong && piece[pc] == T_SIGN && (piece_value[pc] == '*' || piece_value[pc] == '/')) {
		at = pc;
		sign = (u8)piece_value[pc++];
		b = one_number();
		if (wrong)
			break;
		if (sign == '*')
			a = fit((long)a * b, at);
		else if (b)
			a = a / b;
		else
			mistake(SAY_E_ZERO, piece_at[at]);
	}
	return a;
}

static int added(void)
{
	int a = multiplied(), b;
	u16 at;
	u8  sign;

	while (!wrong && piece[pc] == T_SIGN && (piece_value[pc] == '+' || piece_value[pc] == '-')) {
		at = pc;
		sign = (u8)piece_value[pc++];
		b = multiplied();
		if (sign == '-')
			b = -b;
		a = fit((long)a + b, at);
	}
	return a;
}

static int compared(void)
{
	int a = added(), b;
	u8  sign;

	if (wrong || piece[pc] != T_SIGN)
		return a;
	sign = (u8)piece_value[pc];
	if (sign != '<' && sign != '>' && sign != '=')
		return a;
	pc++;
	b = added();
	if (sign == '<')
		return a < b;
	if (sign == '>')
		return a > b;
	return a == b;
}

/* ---- orders ---- */
static u8 push(u8 kind, u16 back)
{
	if (frames == DEPTH)
		return mistake(SAY_E_DEEP, piece_at[pc]);
	frame_kind[frames] = kind;
	frame_back[frames++] = back;
	return 1;
}

static u8 is_block(void)
{
	if (piece[pc] == T_OPEN || piece[pc] == T_ROUND)
		return 1;
	return mistake(SAY_E_BLOCK, piece_at[pc]);
}

static void leave_word(void)                    /* the numbers with names are what they were before */
{
	u8 slot, i;
	u16 at;

	frames--;
	slot = frame_slot[frames];
	pc = frame_back[frames];
	saves = frame_saves[frames];
	at = word_code[slot];
	for (i = 0; i < word_params[slot]; i++) {
		name_has[piece_value[at]] = save_has[saves + i];
		name_value[piece_value[at]] = save_value[saves + i];
		at++;
	}
}

static u8 whose(u16 at)                         /* the word that this piece is in, for a mistake */
{
	u8 slot, best = NAME_NONE;

	if (at >= words_end)
		return NAME_NONE;
	for (slot = 0; slot < WORDS; slot++)
		if (word_text[slot][0] && word_code[slot] <= at && (best == NAME_NONE || word_code[slot] > word_code[best]))
			best = slot;
	return best == NAME_NONE ? NAME_NONE : word_name[best];
}

static void call_word(u8 name)
{
	int values[PARAMS];
	u8  slot = name_word[name], i, n;
	u16 at, here = pc;

	if (slot == NAME_NONE) {
		mistake(name_has[name] ? SAY_E_ORDER : SAY_E_WORD, piece_at[pc]);
		return;
	}
	pc++;
	n = word_params[slot];
	for (i = 0; i < n; i++) {
		values[i] = compared();
		if (wrong)
			return;
	}
	at = word_code[slot];
	/* a word that ends by calling itself goes round, as long as it likes */
	if (!(piece[pc] == T_END && frames && frame_kind[frames - 1] == F_CALL && frame_slot[frames - 1] == slot)) {
		if (saves + n > SAVES) {
			mistake(SAY_E_DEEP, piece_at[here]);
			return;
		}
		if (!push(F_CALL, pc))
			return;
		frame_slot[frames - 1] = slot;
		frame_saves[frames - 1] = saves;
		for (i = 0; i < n; i++) {
			save_has[saves] = name_has[piece_value[at + i]];
			save_value[saves++] = name_value[piece_value[at + i]];
		}
	}
	for (i = 0; i < n; i++) {
		name_has[piece_value[at]] = 1;
		name_value[piece_value[at]] = values[i];
		at++;
	}
	pc = at;
}

static void close_block(void)
{
	u8 f = (u8)(frames - 1);

	if (frame_kind[f] == F_REPEAT && --frame_left[f] > 0) {
		frame_count[f]++;
		pc = frame_back[f];
		return;
	}
	frames--;
	pc++;
	if (frame_kind[f] == F_BLOCK && piece[pc] == T_WORD && piece_value[pc] == SAY_ELSE) {
		pc++;
		if (is_block())
			pc = (u16)piece_value[pc] + 1;
	}
}

static u8 order(u8 what)
{
	int n;
	u16 end;

	end = pc++;
	switch (what) {
	case SAY_FORWARD:
	case SAY_BACK:
		n = compared();
		if (!wrong && !turtle_go(what == SAY_FORWARD ? n : -n))
			mistake(SAY_E_FAR, piece_at[end]);
		return LOGO_MOVED;
	case SAY_LEFT:
	case SAY_RIGHT:
		n = compared();
		if (!wrong)
			turtle_turn(what == SAY_RIGHT ? n : -n);
		return LOGO_MOVED;
	case SAY_COLOUR:
	case SAY_WIDTH:
		n = compared();
		if (!wrong)
			turtle_do(what, n);
		return LOGO_GOES_ON;
	case SAY_PENUP:
	case SAY_PENDOWN:
	case SAY_HIDE:
	case SAY_SHOW:
	case SAY_SLOW:
	case SAY_QUICK:
	case SAY_FAST:
		turtle_do(what, 0);
		return LOGO_GOES_ON;
	case SAY_HOME:
	case SAY_CLEAR:
		turtle_do(what, 0);
		return LOGO_MOVED;
	case SAY_REPEAT:
		n = compared();
		if (wrong || !is_block())
			return LOGO_WRONG;
		if (n < 1) {
			pc = (u16)piece_value[pc] + 1;
			return LOGO_GOES_ON;
		}
		pc++;
		if (push(F_REPEAT, pc)) {
			frame_left[frames - 1] = n;
			frame_count[frames - 1] = 1;
		}
		return LOGO_GOES_ON;
	case SAY_IF:
		n = compared();
		if (wrong || !is_block())
			return LOGO_WRONG;
		if (n) {
			pc++;
			push(F_BLOCK, 0);
			return LOGO_GOES_ON;
		}
		end = (u16)piece_value[pc];
		pc = end + 1;
		if (piece[pc] == T_WORD && piece_value[pc] == SAY_ELSE) {
			pc++;
			if (is_block()) {
				pc++;
				push(F_ELSE, 0);
			}
		}
		return LOGO_GOES_ON;
	case SAY_STOP:                                  /* leaves the word, or the line */
		while (frames && frame_kind[frames - 1] != F_CALL)
			frames--;
		if (!frames)
			return LOGO_DONE;
		leave_word();
		return LOGO_GOES_ON;
	case SAY_LET:
		if (piece[pc] != T_NAME) {
			mistake(piece[pc] == T_WORD ? SAY_E_TAKEN : SAY_E_NAME, piece_at[pc]);
			return LOGO_WRONG;
		}
		what = (u8)piece_value[pc++];
		if (name_word[what] != NAME_NONE) {
			mistake(SAY_E_TAKEN, piece_at[pc - 1]);
			return LOGO_WRONG;
		}
		n = compared();
		if (!wrong) {
			name_value[what] = n;
			name_has[what] = 1;
		}
		return LOGO_GOES_ON;
	}
	mistake(SAY_E_ORDER, piece_at[pc - 1]);
	return LOGO_WRONG;
}

u8 logo_do(const char *line)
{
	wrong = 0;
	wrong_word = NAME_NONE;
	frames = saves = 0;
	pieces = words_end;
	if (!cut(line))
		return 0;
	pc = words_end;
	return 1;
}

u8 logo_step(void)
{
	u8  what = LOGO_GOES_ON;
	u16 here = pc;

	switch (piece[pc]) {
	case T_END:
		if (!frames)
			return LOGO_DONE;
		leave_word();
		break;
	case T_CLOSE:
	case T_ROUND_END:
		close_block();
		break;
	case T_WORD:
		what = order((u8)piece_value[pc]);
		break;
	case T_NAME:
		call_word((u8)piece_value[pc]);
		break;
	default:
		mistake(SAY_E_ORDER, piece_at[pc]);
	}
	if (!wrong)
		return what;
	wrong_word = whose(here);
	while (frames)                                  /* the numbers are what they were */
		if (frame_kind[frames - 1] == F_CALL)
			leave_word();
		else
			frames--;
	return LOGO_WRONG;
}
