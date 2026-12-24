#include "memory.h"
#include "gen_assets.h"
#include "gen_says.h"

/* ---- where things are, in characters ---- */
#define CARD_WIDE       12
#define CARD_HIGH       8
#define PITCH_X         13
#define PITCH_Y         10
#define SCORE_Y         53

/* ---- what is kept for each child ---- */
#define PLAY_ONE        0
#define PLAY_TWO        1
#define PLAY_K2         2
#define SHOW_PICTURES   0
#define SHOW_LETTERS    1
#define SHOW_SUMS       2
#define SIZES           3
#define LEVELS          3
static u8 language, players, level, many, shows;        /* level: how well the K2 remembers; many: which size */
static u8 best[SIZES];                                  /* the fewest tries alone, 0: none yet */

static const u8 wide_of[SIZES] = { 4, 5, 6 };
static const u8 high_of[SIZES] = { 3, 4, 5 };

/* ---- the game ---- */
#define CARDS_MOST      30
#define PAIRS_MOST      15
#define NONE            0xff
#define AT_HOME         0
#define AT_FIRST        1               /* which card to turn */
#define AT_SECOND       2
#define AT_LOOK         3               /* two that do not belong together: look at them */
#define AT_OVER         4

#define ROW_LANGUAGE    0
#define ROW_PLAYERS     1
#define ROW_LEVEL       2
#define ROW_CARDS       3
#define ROW_SHOWS       4
#define ROW_SOUND       5
#define ROW_START       6
#define ROWS_HOME       7

#define DOWN            0               /* how a card lies */
#define UP              1
#define TAKEN           2
static u8 state, row, cards, wide, left_x, top_y;
static u8 pair[CARDS_MOST], half[CARDS_MOST], lies[CARDS_MOST];
static u8 known[CARDS_MOST];                            /* the K2 remembers what is on it */
static u8 value[PAIRS_MOST], first_part[PAIRS_MOST];    /* a picture, a letter, or a sum and its first number */
static u8 cursor, one, other, wait, who, left;          /* who: 0 or 1 plays now; left: pairs on the table */
static u8 tries, got[2];

static const u8 pictures[PAIRS_MOST] = {
	ICON_FACE_CAT, ICON_FACE_OWL, ICON_FACE_FISH, ICON_FACE_ROCKET, ICON_FACE_STAR, ICON_FACE_ROBOT, ICON_FACE_BEE,
	ICON_FACE_FROG, ICON_HEART, ICON_SUN, ICON_TREE, ICON_HOUSE, ICON_BOAT, ICON_CAR, ICON_BUTTERFLY
};

static const char *say(u8 what)
{
	return say_words[language][what];
}

/* ---- the child's file ---- */
static void note_number(u8 n)
{
	note_letter(' ');
	note(digits(n));
}

static void save_settings(void)
{
	u8 i;

	note_begin();
	note("Memory 1\nset");
	note_number(language);
	note_number(players);
	note_number(level);
	note_number(many);
	note_number(shows);
	note_number(quiet);
	note("\nbest");
	for (i = 0; i < SIZES; i++)
		note_number(best[i]);
	note("\n");
	note_save("memory");
}

static const char *read_at;

static u8 next_number(u8 most)                  /* what is too much is 0 */
{
	u16 n = 0;

	while (*read_at == ' ')
		read_at++;
	while (*read_at >= '0' && *read_at <= '9' && n < 1000) {
		n = n * 10 + (u16)(*read_at - '0');
		read_at++;
	}
	return n > most ? 0 : (u8)n;
}

static u8 line_is(const char *line, const char *with)
{
	while (*with) {
		if (*line != *with)
			return 0;
		line++;
		with++;
	}
	read_at = line;
	return 1;
}

static void load_settings(void)
{
	const char *line;
	u8 i;

	if (!note_load("memory"))
		return;
	for (;;) {
		line = note_line();
		if (line == NULL)
			break;
		if (line_is(line, "set ")) {
			language = next_number(LANGUAGES - 1);
			players = next_number(PLAY_K2);
			level = next_number(LEVELS - 1);
			many = next_number(SIZES - 1);
			shows = next_number(SHOW_SUMS);
			quiet = next_number(1);
		} else if (line_is(line, "best ")) {
			for (i = 0; i < SIZES; i++)
				best[i] = next_number(250);
		}
	}
}

/* ---- dealing ---- */
static u8 below(u8 n)                           /* a number from 0 to n - 1 */
{
	return (u8)((roll() >> 3) % n);
}

static u8 letter_number(u8 n)                   /* capitals, but for some that look like another */
{
	if (language)                           /* without the short I, and from the 26th on */
		return (u8)(n < 9 ? 192 + n : 193 + n);
	if (n < 8)                              /* without I and L */
		return (u8)('A' + n);
	return (u8)(n < 10 ? 'B' + n : 'C' + n);
}

static void deal(void)
{
	static u8 from[32];
	u8 i, k, t, n, pairs = cards >> 1;

	if (shows == SHOW_PICTURES)
		n = PAIRS_MOST;
	else if (shows == SHOW_LETTERS)
		n = 24;
	else
		n = (u8)(pairs + 2);                    /* sums from 2, small ones when there are few cards */
	for (i = 0; i < n; i++)
		from[i] = i;
	for (i = 0; i < pairs; i++) {
		k = (u8)(i + below((u8)(n - i)));
		t = from[k];
		from[k] = from[i];
		from[i] = t;
		if (shows == SHOW_PICTURES)
			value[i] = pictures[t];
		else if (shows == SHOW_LETTERS)
			value[i] = letter_number(t);
		else {
			value[i] = (u8)(t + 2);
			if (value[i] < 11)
				first_part[i] = (u8)(1 + below((u8)(value[i] - 1)));
			else
				first_part[i] = (u8)(value[i] - 9 + below((u8)(19 - value[i])));
		}
	}
	for (i = 0; i < cards; i++) {
		pair[i] = i >> 1;
		half[i] = i & 1;
		lies[i] = DOWN;
		known[i] = 0;
	}
	for (i = (u8)(cards - 1); i; i--) {
		k = below((u8)(i + 1));
		t = pair[i];
		pair[i] = pair[k];
		pair[k] = t;
		t = half[i];
		half[i] = half[k];
		half[k] = t;
	}
}

/* ---- drawing ---- */
static u8 column(u8 n)
{
	return n % wide;
}

static u8 line_of(u8 n)
{
	return n / wide;
}

static u8 card_x(u8 n)
{
	return (u8)(left_x + column(n) * PITCH_X);
}

static u8 card_y(u8 n)
{
	return (u8)(top_y + line_of(n) * PITCH_Y);
}

static void draw_back(u8 x, u8 y)
{
	u8 k, i;

	for (k = 0; k < CARD_HIGH; k++) {               /* (in two loops, oscar64 lost the first one's x) */
		plat_fill(x, (u8)(y + k), ' ', CARD_WIDE, INK(C_PALE, C_BLUE));
		if (k == 0 || k == CARD_HIGH - 1)
			continue;
		for (i = (u8)(1 + (k & 1)); i < CARD_WIDE - 1; i += 2)
			plat_fill((u8)(x + i), (u8)(y + k), G_DOT, 1, INK(C_PALE, C_BLUE));
	}
}

static void draw_sum(u8 x, u8 y, u8 p, u8 colour)
{
	large(x, y, (u8)('0' + first_part[p]), colour);
	large((u8)(x + 4), y, '+', colour);
	large((u8)(x + 8), y, (u8)('0' + value[p] - first_part[p]), colour);
}

static void draw_front(u8 n, u8 x, u8 y, u8 paper)
{
	u8 p = pair[n], v = value[p], colour = INK(paper == C_WHITE ? C_INK : C_DIM, paper), k;

	for (k = 0; k < CARD_HIGH; k++)
		plat_fill(x, (u8)(y + k), ' ', CARD_WIDE, INK(C_INK, paper));
	if (shows == SHOW_PICTURES) {
		plat_icon(n, v, (u8)(x + 3), (u8)(y + 1), paper == C_CLEAR ? ON_GROUND : ON_WHITE);
		if (paper != C_CLEAR)                   /* a window in the card */
			for (k = 1; k < CARD_HIGH - 1; k++)
				plat_fill((u8)(x + 3), (u8)(y + k), ' ', 6, INK(C_INK, C_CLEAR));
		return;
	}
	y += 2;
	if (shows == SHOW_LETTERS) {
		if (half[n])
			v += 32;
		large((u8)(x + 4), y, v, colour);
	} else if (half[n]) {
		if (v < 10)
			large((u8)(x + 4), y, (u8)('0' + v), colour);
		else {
			large((u8)(x + 2), y, '1', colour);
			large((u8)(x + 6), y, (u8)('0' + v - 10), colour);
		}
	} else
		draw_sum(x, y, p, colour);
}

static void draw_card(u8 n)
{
	u8 x = card_x(n), y = card_y(n);

	if (lies[n] == DOWN) {
		plat_icon_off(n);
		draw_back(x, y);
	} else
		draw_front(n, x, y, lies[n] == UP ? C_WHITE : shows == SHOW_PICTURES ? C_CLEAR : C_PALE);
}

static void frame(u8 n, u8 colour)              /* round a card, in the space between them */
{
	u8 x = (u8)(card_x(n) - 1), y = (u8)(card_y(n) - 1), k, ink = INK(colour, C_CLEAR);
	u8 across = colour == C_CLEAR ? ' ' : G_FULL;

	plat_fill(x, y, across, CARD_WIDE + 2, ink);
	plat_fill(x, (u8)(y + CARD_HIGH + 1), across, CARD_WIDE + 2, ink);
	for (k = 1; k <= CARD_HIGH; k++) {
		plat_fill(x, (u8)(y + k), across, 1, ink);
		plat_fill((u8)(x + CARD_WIDE + 1), (u8)(y + k), across, 1, ink);
	}
}

static void draw_cursor(u8 on)
{
	if (cursor == NONE)
		return;
	frame(cursor, on ? C_AMBER : C_CLEAR);
}

static u8 k2_plays(void)
{
	return players == PLAY_K2 && who;
}

static void one_score(u8 x, u8 i, u8 what)
{
	u8 on = who == i && state != AT_OVER, k, paper = on ? C_AMBER : C_CLEAR;

	for (k = 0; k < 4; k++)
		plat_fill(x, (u8)(SCORE_Y + k), ' ', 30, INK(C_INK, paper));
	ui_text((u8)(x + 2), SCORE_Y + 1, say(what), INK(C_INK, paper));
	if (got[i] > 9)
		large((u8)(x + 20), SCORE_Y, '1', INK(C_BLUE, paper));
	large((u8)(x + 25), SCORE_Y, (u8)('0' + got[i] % 10), INK(C_BLUE, paper));
}

static void draw_score(void)
{
	const char *text;
	u8 x;

	if (players != PLAY_ONE) {
		one_score(6, 0, players == PLAY_TWO ? SAY_PLAYER_1 : SAY_YOU);
		one_score(44, 1, players == PLAY_TWO ? SAY_PLAYER_2 : SAY_THE_K2);
		return;
	}
	clear_rows(SCORE_Y, SCORE_Y + 4);
	ui_text(20, SCORE_Y + 1, say(SAY_TRIES), INK(C_INK, C_CLEAR));
	x = 28;
	for (text = digits(tries); *text; text++) {
		large(x, SCORE_Y, (u8)*text, INK(C_BLUE, C_CLEAR));
		x += LETTER_PITCH;
	}
	if (best[many]) {
		ui_text(50, SCORE_Y + 1, say(SAY_BEST), INK(C_INK, C_CLEAR));
		number(62, SCORE_Y + 1, best[many], INK(C_BLUE, C_CLEAR));
	}
}

static void draw_hints(void)
{
	u8 x = 2;

	clear_rows(HINT_ROW, HINT_ROW + 1);
	if (state != AT_OVER)
		x = hint(x, say(SAY_ARROWS), say(SAY_MOVE));
	x = hint(x, "RETURN", say(state == AT_HOME ? SAY_CHOOSE : state == AT_OVER ? SAY_AGAIN : SAY_TURN));
	hint(x, "RUN STOP", say(SAY_LEAVE));
}

static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_PLAYERS, SAY_LEVEL, SAY_CARDS, SAY_SHOWS, SAY_SOUND, SAY_START };
	const char *text = NULL;

	switch (i) {
	case ROW_LANGUAGE:
		text = say(SAY_NAME);
		break;
	case ROW_PLAYERS:
		text = say((u8)(SAY_ONE + players));
		break;
	case ROW_LEVEL:
		text = players == PLAY_K2 ? say((u8)(SAY_LITTLE + level)) : "-";
		break;
	case ROW_CARDS:
		text = digits((u16)(wide_of[many] * high_of[many]));
		break;
	case ROW_SHOWS:
		text = say((u8)(SAY_PICTURES + shows));
		break;
	case ROW_SOUND:
		text = say(quiet ? SAY_OFF : SAY_ON);
		break;
	}
	menu_row(i, i == row, say(label[i]), text);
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
	u8 i;

	state = AT_HOME;
	row = ROW_START;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	for (i = 0; i < 6; i++)
		plat_icon(i, pictures[(u8)(i * 2 + (i > 2))], (u8)(17 + i * 8), 7, ON_GROUND);
	menu_box(ROWS_HOME);
	draw_home_rows();
	draw_hints();
}

/* ---- the game ---- */
static void start_game(void)
{
	u8 i;

	save_settings();
	wide = wide_of[many];
	cards = (u8)(wide * high_of[many]);
	left_x = (u8)((COLS + 1 - wide * PITCH_X) / 2);
	top_y = (u8)(4 + (5 - high_of[many]) * (PITCH_Y / 2));
	left = cards >> 1;
	who = tries = got[0] = got[1] = 0;
	one = other = NONE;
	deal();
	state = AT_FIRST;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	for (i = 0; i < cards; i++)
		draw_card(i);
	cursor = 0;
	draw_cursor(1);
	draw_score();
	draw_hints();
}

static void move_cursor(u8 key)                 /* to the nearest card on that side */
{
	u8 n, nearest = NONE, far = 255, along, across, x, y, hx = column(cursor), hy = line_of(cursor);

	for (n = 0; n < cards; n++) {
		if (lies[n] == TAKEN)
			continue;
		x = column(n);
		y = line_of(n);
		if (key == KEY_LEFT) {
			if (x >= hx)
				continue;
			along = (u8)(hx - x);
		} else if (key == KEY_RIGHT) {
			if (x <= hx)
				continue;
			along = (u8)(x - hx);
		} else if (key == KEY_UP) {
			if (y >= hy)
				continue;
			along = (u8)(hy - y);
		} else {
			if (y <= hy)
				continue;
			along = (u8)(y - hy);
		}
		if (key == KEY_LEFT || key == KEY_RIGHT)
			across = y > hy ? (u8)(y - hy) : (u8)(hy - y);
		else
			across = x > hx ? (u8)(x - hx) : (u8)(hx - x);
		across = (u8)(along + 3 * across);
		if (across < far) {
			far = across;
			nearest = n;
		}
	}
	if (nearest == NONE)
		return;
	draw_cursor(0);
	cursor = nearest;
	draw_cursor(1);
}

static void see(u8 n)                           /* the K2 sees every card that is turned, and may remember it */
{
	if (level == 2)
		known[n] = below(10) != 0;
	else if (level)
		known[n] = below(2);
	else
		known[n] = below(4) == 0;
}

static void game_over(void)
{
	u8 what, sub = 0;

	state = AT_OVER;
	if (players == PLAY_ONE) {
		what = SAY_DONE;
		if (!best[many] || tries < best[many]) {
			best[many] = tries;
			sub = 1;
		}
	} else if (got[0] == got[1])
		what = SAY_DRAW;
	else if (players == PLAY_TWO)
		what = got[0] > got[1] ? SAY_WINS_1 : SAY_WINS_2;
	else
		what = got[0] > got[1] ? SAY_YOU_WIN : SAY_K2_WINS;
	save_settings();
	tune(what == SAY_K2_WINS ? TUNE_LOST : TUNE_UP);
	ui_box(6, 22, 68, 12, C_WHITE);
	ui_shadow(6, 22, 68, 12);
	large_words(25, say(what), INK(C_GREEN, C_WHITE));
	if (sub)
		centre(31, say(SAY_NEW_BEST), INK(C_BLUE, C_WHITE));
	draw_score();
	draw_hints();
}

/* The nearest card that is still there, for the frame to be on. */
static void find_cursor(void)
{
	u8 n;

	if (lies[cursor] != TAKEN)
		return;
	for (n = 1; n < cards; n++) {
		if (cursor + n < cards && lies[cursor + n] != TAKEN) {
			cursor += n;
			return;
		}
		if (cursor >= n && lies[cursor - n] != TAKEN) {
			cursor -= n;
			return;
		}
	}
}

static void take_them(void)
{
	lies[one] = lies[other] = TAKEN;
	draw_card(one);
	draw_card(other);
	got[who]++;
	left--;
	one = other = NONE;
	if (!left) {
		cursor = NONE;
		game_over();
		return;
	}
	tune(TUNE_DONE);
	find_cursor();
	state = AT_FIRST;
	wait = TICKS_A_SECOND;
	draw_cursor(1);
	draw_score();
}

static void turn_card(u8 n)
{
	if (lies[n] != DOWN)
		return;
	draw_cursor(0);
	cursor = n;
	lies[n] = UP;
	see(n);
	draw_card(n);
	if (state == AT_FIRST) {
		one = n;
		state = AT_SECOND;
		wait = TICKS_A_SECOND;
		draw_cursor(1);
		tune(TUNE_RIGHT);
		return;
	}
	other = n;
	if (tries < 250)
		tries++;
	if (pair[one] == pair[other]) {
		take_them();
		return;
	}
	state = AT_LOOK;
	wait = TICKS_A_SECOND * 2;
	draw_cursor(1);
	tune(TUNE_WRONG);
	draw_score();
}

static void turn_back(void)
{
	lies[one] = lies[other] = DOWN;
	draw_card(one);
	draw_card(other);
	one = other = NONE;
	if (players != PLAY_ONE)
		who ^= 1;
	state = AT_FIRST;
	wait = TICKS_A_SECOND;
	draw_score();
}

/* ---- the K2's turn: only what it has seen and remembers ---- */
static u8 mate_of(u8 n)                         /* the other one of the pair, if it is remembered */
{
	u8 i;

	for (i = 0; i < cards; i++)
		if (i != n && lies[i] == DOWN && known[i] && pair[i] == pair[n])
			return i;
	return NONE;
}

static u8 any_card(u8 fresh)                    /* one that is not known, if there is any and it is asked for */
{
	u8 i, n = 0, pick;

	for (i = 0; i < cards; i++)
		if (lies[i] == DOWN && !(fresh && known[i]))
			n++;
	if (!n)
		return any_card(0);
	pick = below(n);
	for (i = 0; i < cards; i++) {
		if (lies[i] != DOWN || (fresh && known[i]))
			continue;
		if (!pick)
			return i;
		pick--;
	}
	return NONE;
}

static void k2_turn(void)
{
	u8 i, n = NONE;

	if (state == AT_FIRST) {
		for (i = 0; i < cards; i++)
			if (lies[i] == DOWN && known[i] && mate_of(i) != NONE) {
				n = i;
				break;
			}
	} else
		n = mate_of(one);
	if (n == NONE)
		n = any_card(1);
	turn_card(n);
}

/* ---- the first screen ---- */
static u8 next_of(u8 now, u8 all, u8 up)
{
	if (up)
		return now + 1 == all ? 0 : (u8)(now + 1);
	return now ? (u8)(now - 1) : (u8)(all - 1);
}

static void change(u8 up)
{
	switch (row) {
	case ROW_LANGUAGE:
		language = next_of(language, LANGUAGES, up);
		title_bar(say(SAY_TITLE));
		draw_home_rows();
		draw_hints();
		return;
	case ROW_PLAYERS:
		players = next_of(players, 3, up);
		draw_home_rows();
		return;
	case ROW_LEVEL:
		if (players != PLAY_K2)
			return;
		level = next_of(level, LEVELS, up);
		break;
	case ROW_CARDS:
		many = next_of(many, SIZES, up);
		break;
	case ROW_SHOWS:
		shows = next_of(shows, 3, up);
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

	if (key == ' ')
		key = KEY_ENTER;
	if (key == KEY_ENTER && row == ROW_START)
		start_game();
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
		if (state == AT_HOME)                   /* (nothing is saved now: leaving waits for the key to come up) */
			return KIT_LEAVE;
		go_home();
		return KIT_STAY;
	}
	if (state == AT_HOME) {
		home_key(key);
		return KIT_STAY;
	}
	if (key == ' ')
		key = KEY_ENTER;
	if (state == AT_OVER) {
		if (key == KEY_ENTER)
			start_game();
		return KIT_STAY;
	}
	if (k2_plays())
		return KIT_STAY;
	if (state == AT_LOOK) {                         /* a key is enough, but not at once: they must be seen */
		if (wait < TICKS_A_SECOND)
			turn_back();
		else
			return KIT_STAY;
		if (k2_plays())
			return KIT_STAY;
	}
	if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN)
		move_cursor(key);
	else if (key == KEY_ENTER)
		turn_card(cursor);
	return KIT_STAY;
}

void prog_tick(void)
{
	if (state == AT_HOME || state == AT_OVER)
		return;
	if (wait) {
		wait--;
		return;
	}
	if (state == AT_LOOK)
		turn_back();
	else if (k2_plays())
		k2_turn();
}

void prog_start(const char *home, u16 seed)
{
	u8 i;

	(void)home;
	chance_from(seed);
	language = players = many = shows = quiet = 0;
	level = 1;
	for (i = 0; i < SIZES; i++)
		best[i] = 0;
	cursor = one = other = NONE;
	load_settings();
	go_home();
}
