/* The tutor's panel: what was said, and a place to ask.  It only pretends as yet: pretend_answer() picks one of the fixed answers in
 * tutor_says.txt by the words of the question, one step further each time the same thing is asked.  A real tutor takes its place
 * there; ../../../f256k-pascal/tutor/PLAN.md says how. */
#include "tutor.h"
#include "gen_tutor.h"

#define TT_LEFT         (TUTOR_X + 2)
#define TT_WIDE         27
#define TT_TOP          3               /* the panel's first row, and the one after its last */
#define TT_END          57
#define TT_LOG          7               /* what was said */
#define TT_LOG_ROWS     43
#define TT_ASK          52              /* the question being typed */
#define TT_ASK_ROWS     4
#define TT_LINES        100
#define TT_DROP         20              /* so many go when there is no more room */
#define TT_MOST         100             /* letters in a question */
#define TT_THINKS       12              /* ticks */

#define LINE_EMPTY      0
#define LINE_CHILD      1
#define LINE_TUTOR      2
#define LINE_CODE       3
#define LINE_NOTE       4
static const u8 tt_colour[5] = { INK(C_INK, C_WHITE), INK(C_BLUE, C_PALE), INK(C_INK, C_WHITE), INK(C_GREEN, C_WHITE), INK(C_DIM, C_WHITE) };

static u8   tt_text[TT_LINES][TT_WIDE], tt_kind[TT_LINES];
static u8   tt_many, tt_seen, tt_language, tt_focus;    /* tt_seen: the first line that is on the screen */
static u8   tt_ask[TT_MOST + 1], tt_long;
static u16  tt_mistake;
static const u8 *tt_answer;                             /* the rest of what the tutor is saying; NULL: it is silent */
static u8   tt_wait, tt_column, tt_code;                /* ticks before it begins; where the next word goes; within a line of code */
static u8   tt_topic, tt_step;

static const char *tt_say(u8 what)
{
	return tutor_words[tt_language][what];
}

/* ---- the lines ---- */
static u8 tt_most_seen(void)                    /* the last place to scroll to */
{
	return tt_many > TT_LOG_ROWS ? (u8)(tt_many - TT_LOG_ROWS) : 0;
}

static void tt_draw_line(u8 i)                  /* by its place on the screen */
{
	u8 at = (u8)(tt_seen + i), x, kind = at < tt_many ? tt_kind[at] : LINE_EMPTY;

	for (x = 0; x < TT_WIDE; x++)
		plat_fill((u8)(TT_LEFT + x), (u8)(TT_LOG + i), kind ? tt_text[at][x] : ' ', 1, tt_colour[kind]);
}

static void tt_draw_log(void)
{
	u8 i, colour = tt_focus ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_PALE);

	for (i = 0; i < TT_LOG_ROWS; i++)
		tt_draw_line(i);
	plat_fill(TT_LEFT + TT_WIDE - 3, TT_TOP + 1, tt_seen ? G_UP : ' ', 1, colour);
	plat_fill(TT_LEFT + TT_WIDE - 1, TT_TOP + 1, tt_seen < tt_most_seen() ? G_DOWN : ' ', 1, colour);
}

static void tt_to_end(void)
{
	tt_seen = tt_most_seen();
	tt_draw_log();
}

static void tt_new_line(u8 kind)
{
	u8 i, x;

	if (tt_many == TT_LINES) {
		for (i = TT_DROP; i < TT_LINES; i++) {
			tt_kind[i - TT_DROP] = tt_kind[i];
			for (x = 0; x < TT_WIDE; x++)
				tt_text[i - TT_DROP][x] = tt_text[i][x];
		}
		tt_many -= TT_DROP;
		tt_seen = tt_seen > TT_DROP ? (u8)(tt_seen - TT_DROP) : 0;
	}
	for (x = 0; x < TT_WIDE; x++)
		tt_text[tt_many][x] = ' ';
	tt_kind[tt_many] = kind;
	tt_many++;
	tt_column = 0;
}

static u8 tt_word(const u8 *from)               /* how long the word is that begins here */
{
	u8 n = 0;

	while (from[n] > ' ')
		n++;
	return n;
}

static void tt_put(u8 c)
{
	if (tt_column < TT_WIDE)
		tt_text[tt_many - 1][tt_column] = c;
	tt_column++;
}

/* One word more, on the line that has room for it.  A % is the line of the mistake. */
static const u8 *tt_put_word(const u8 *from, u8 kind)
{
	u8  n, i, digits[5], many = 0;
	u16 rest = tt_mistake;

	if (*from == '\n') {
		from++;
		tt_code = *from == '!';
		if (tt_code)
			from += 2;
		tt_new_line(tt_code ? LINE_CODE : kind);
	}
	while (*from == ' ') {
		if (tt_code)
			tt_put(' ');
		from++;
	}
	n = tt_word(from);
	if (!tt_code && tt_column) {
		if (tt_column + 1 + n > TT_WIDE)
			tt_new_line(kind);
		else
			tt_column++;
	}
	for (i = 0; i < n; i++) {
		if (tt_column == TT_WIDE)               /* a word longer than the panel */
			tt_new_line(kind);
		if (from[i] != '%') {
			tt_put(from[i]);
			continue;
		}
		do {
			digits[many++] = (u8)('0' + rest % 10);
			rest /= 10;
		} while (rest);
		while (many)
			tt_put(digits[--many]);
	}
	from += n;
	if (tt_code && *from == ' ')                    /* spaces in a program are its own */
		return from;
	while (*from == ' ')
		from++;
	return from;
}

static void tt_begin_part(u8 kind)
{
	if (tt_many)
		tt_new_line(LINE_EMPTY);
	tt_new_line(kind);
	tt_code = 0;
}

static void tt_write(const u8 *words, u8 kind)
{
	tt_begin_part(kind);
	while (*words)
		words = tt_put_word(words, kind);
}

/* ---- the question ---- */
static u8 tt_ask_row(u8 from)                   /* how many letters stand in the row that begins with this one */
{
	u8 i, space = 0;

	for (i = 0; i < TT_WIDE; i++) {
		if (from + i >= tt_long)
			return i;
		if (tt_ask[from + i] == ' ')
			space = (u8)(i + 1);
	}
	if (from + i == tt_long)
		return i;
	return space ? space : TT_WIDE;
}

static u8 tt_ask_fits(void)                     /* and there is a place for the caret */
{
	u8 row, at = 0, n = 0;

	for (row = 0; row < TT_ASK_ROWS; row++) {
		n = tt_ask_row(at);
		at += n;
		if (at == tt_long)
			return row + 1 < TT_ASK_ROWS || n < TT_WIDE;
	}
	return 0;
}

static void tt_draw_ask(void)
{
	u8 row, x, n, at = 0, caret = !tt_focus, paper = tt_focus ? C_PALE : C_WHITE;

	for (row = 0; row < TT_ASK_ROWS; row++) {
		n = tt_ask_row(at);
		for (x = 0; x < TT_WIDE; x++)
			plat_fill((u8)(TT_LEFT + x), (u8)(TT_ASK + row), x < n ? tt_ask[at + x] : ' ', 1, INK(C_INK, paper));
		at += n;
		if (!caret && at == tt_long && n < TT_WIDE) {
			plat_fill((u8)(TT_LEFT + n), (u8)(TT_ASK + row), ' ', 1, INK(C_INK, C_AMBER));
			caret = 1;
		}
	}
	if (!tt_long)
		plat_put(TT_LEFT + 1, TT_ASK, tt_say(TUTOR_TYPE), text_length(tt_say(TUTOR_TYPE)), INK(C_DIM, paper));
}

/* ---- the pretended tutor ---- */
#define TOPICS          11
#define NO_TOPIC        TOPICS
#define TOPIC_MISTAKE   9               /* these two when no word is known */
#define TOPIC_THINK     10
static const u8 tt_first[TOPICS] = {            /* in the order of KNOW_... */
	TUTOR_WORRY1, TUTOR_DOIT1, TUTOR_DONE1, TUTOR_SEMI1, TUTOR_STOP1, TUTOR_DICE1, TUTOR_DRAW1, TUTOR_LOOP1, TUTOR_VARI1, TUTOR_MIST1, TUTOR_THNK1
};
static const u8 tt_steps[TOPICS] = { 1, 2, 1, 4, 4, 4, 4, 4, 4, 4, 4 };

static u8 tt_small(u8 c)
{
	return (c >= 'A' && c <= 'Z') || (c >= 192 && c < 224) ? (u8)(c + 32) : c;
}

static u8 tt_begins(u8 at, const char *with)    /* up to its end or a + */
{
	while (*with && *with != '+') {
		if (tt_small(tt_ask[at]) != (u8)*with)
			return 0;
		at++;
		with++;
	}
	return 1;
}

static u8 tt_asked(const char *words)           /* is one of them in the question, as the beginning of a word? */
{
	u8 at;

	for (;;) {
		for (at = 0; at < tt_long; at++)
			if ((!at || tt_ask[at - 1] == ' ' || *words == ';') && tt_begins(at, words))
				return 1;
		while (*words && *words != '+')
			words++;
		if (!*words)
			return 0;
		words++;
	}
}

static u8 pretend_answer(void)
{
	u8 topic;

	for (topic = 0; topic < TOPIC_MISTAKE; topic++)
		if (tt_asked(tt_say((u8)(TUTOR_KNOW_WORRY + topic))))
			break;
	if (topic == TOPIC_MISTAKE) {                   /* "I still do not get it": more about the same */
		topic = tt_topic;
		if (topic == NO_TOPIC || tt_steps[topic] == 1 || (topic >= TOPIC_MISTAKE && (topic == TOPIC_MISTAKE) != (tt_mistake != 0)))
			topic = tt_mistake ? TOPIC_MISTAKE : TOPIC_THINK;
	}
	if (topic != tt_topic)
		tt_step = 0;
	else if (tt_step + 1 < tt_steps[topic])
		tt_step++;
	tt_topic = topic;
	if (!tt_mistake && topic == 3 && tt_step == 2)  /* (it speaks of the line) */
		tt_step++;
	return (u8)(tt_first[topic] + tt_step);
}

/* ---- what the Editor calls ---- */
static void tt_draw(void)
{
	u8 y, colour = tt_focus ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_PALE);

	for (y = TT_TOP; y < TT_END; y++) {
		plat_fill(TUTOR_X, y, G_LINE_LEFT, 1, INK(C_INK, C_WHITE));
		plat_fill(TUTOR_X + 1, y, ' ', COLS - TUTOR_X - 1, INK(C_INK, C_WHITE));
	}
	for (y = TT_TOP; y < TT_TOP + 3; y++)
		plat_fill(TUTOR_X + 1, y, ' ', COLS - TUTOR_X - 1, colour);
	plat_put(TT_LEFT, TT_TOP + 1, tt_say(TUTOR_TITLE), text_length(tt_say(TUTOR_TITLE)), colour);
	plat_fill(TUTOR_X, TT_ASK - 1, G_RULE_LEFT, 1, INK(C_INK, C_WHITE));
	plat_fill(TUTOR_X + 1, TT_ASK - 1, G_RULE, COLS - TUTOR_X - 1, INK(C_INK, C_WHITE));
	tt_draw_log();
	tt_draw_ask();
}

static void tt_send(void)
{
	while (tt_long && tt_ask[tt_long - 1] == ' ')
		tt_long--;
	tt_ask[tt_long] = 0;
	if (!tt_long || tt_answer)
		return;
	tt_write(tt_ask, LINE_CHILD);
	tt_answer = (const u8 *)tt_say(pretend_answer());
	tt_wait = TT_THINKS;
	tt_long = 0;
	tt_ask[0] = 0;
	tt_begin_part(LINE_NOTE);
	tt_put_word((const u8 *)tt_say(TUTOR_THINKS), LINE_NOTE);
	tt_to_end();
	tt_draw_ask();
}

static void tt_tick(void)
{
	u8 was = tt_many, at_end = tt_seen == tt_most_seen();

	if (!tt_answer)
		return;
	if (tt_wait) {                                  /* Thinking... */
		tt_wait--;
		if (tt_wait) {
			if ((tt_wait & 3) == 0) {
				tt_put('.');
				if (at_end)
					tt_draw_log();
			}
			return;
		}
		tt_many -= 2;
		tt_begin_part(LINE_TUTOR);
	}
	tt_answer = tt_put_word(tt_answer, LINE_TUTOR);
	if (!*tt_answer)
		tt_answer = NULL;
	if (!at_end)                                    /* the child reads something above */
		tt_draw_log();
	else if (tt_seen != tt_most_seen() || tt_many < was)
		tt_to_end();
	else
		for (was = tt_many > 2 ? (u8)(tt_many - 2) : 0; was < tt_many; was++)
			if (was >= tt_seen)
				tt_draw_line((u8)(was - tt_seen));
}

static void tt_key(u8 key)
{
	u8 step = key == KEY_UP || key == KEY_DOWN ? 1 : TT_LOG_ROWS - 4;

	switch (key) {
	case KEY_ENTER:
		tt_send();
		return;
	case KEY_BACKSPACE:
		if (tt_long)
			tt_long--;
		tt_draw_ask();
		return;
	case KEY_UP:
	case KEY_WITH_CTRL + KEY_UP:
		tt_seen = tt_seen > step ? (u8)(tt_seen - step) : 0;
		break;
	case KEY_DOWN:
	case KEY_WITH_CTRL + KEY_DOWN:
		tt_seen = tt_most_seen() - tt_seen > step ? (u8)(tt_seen + step) : tt_most_seen();
		break;
	default:
		return;
	}
	tt_draw_log();
}

void tutor(u8 what, u8 x, u8 y)
{
	switch (what) {
	case TUTOR_BEGIN:
		tt_language = x;
		tt_many = tt_seen = tt_long = tt_focus = tt_step = 0;
		tt_topic = NO_TOPIC;
		tt_mistake = 0;
		tt_answer = NULL;
		tt_write((const u8 *)tt_say(TUTOR_HELLO), LINE_TUTOR);
		tt_write((const u8 *)tt_say(TUTOR_MOCK), LINE_NOTE);
		break;
	case TUTOR_DRAW:
		tt_focus = x;
		tt_language = y;
		tt_draw();
		break;
	case TUTOR_LETTER:
		if (tt_long == TT_MOST || (x == ' ' && !tt_long))
			return;
		tt_ask[tt_long++] = x;
		if (!tt_ask_fits())
			tt_long--;
		tt_draw_ask();
		break;
	case TUTOR_KEY:
		tt_key(x);
		break;
	case TUTOR_TICK:
		tt_tick();
		break;
	case TUTOR_MISTAKE:
		tt_mistake = (u16)(y << 8 | x);
		break;
	}
}
