#include "rules.h"
#include "kit.h"

u8 cell[CELLS], height[WIDE], played[CELLS], plays, won_line;
u8 line_from[LINES], line_step[LINES];

#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static u8 lines_of[CELLS][13];                  /* the lines a cell is in ... */
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u8 lines_many[CELLS];                    /* ... and how many */
static u8 line_has[2][LINES];                   /* how many discs of each player are in a line */
static int balance;                             /* what the lines are worth: more is better for red */

/* One disc alone in a line, or two.  A line with both colours in it is worth nothing.  Three are worth most when the
 * gap is in the 1st, 3rd or 5th row for red, or in the others for yellow: when the board fills up, that is who gets
 * to play there. */
static const u8 worth[3] = { 0, 1, 5 };
#define THREE           12
#define THREE_GOOD      40

static u8 three(u8 who, u8 gap)
{
	u8 r = 0;

	while (gap >= WIDE) {
		gap -= WIDE;
		r ^= 1;
	}
	return r == who ? THREE_GOOD : THREE;
}

static u8 gap_in(u8 line)                       /* the empty place in it */
{
	u8 at = line_from[line], step = line_step[line];

	while (cell[at] != NOBODY)
		at += step;
	return at;
}

/* What it changes for who has just played at "at" in this line, or is about to take that back: before it there were
 * "mine" of theirs in it, and "theirs" of the other player. */
static u8 gain(u8 line, u8 who, u8 at, u8 mine, u8 theirs)
{
	if (theirs) {
		if (mine)
			return 0;
		return theirs == 3 ? three(who ^ 1, at) : worth[theirs];
	}
	if (mine == 3)
		return 0;                               /* won: that is seen elsewhere */
	if (mine == 2)
		return (u8)(three(who, gap_in(line)) - worth[2]);
	return (u8)(worth[mine + 1] - worth[mine]);
}

static void add_line(u8 n, u8 from, u8 step)
{
	u8 i, at = from, many;

	line_from[n] = from;
	line_step[n] = step;
	for (i = 0; i < 4; i++) {
		many = lines_many[at];
		lines_of[at][many] = n;
		lines_many[at] = (u8)(many + 1);
		at += step;
	}
}

void rules_start(void)
{
	u8 c, r, n = 0, at;

	for (at = 0; at < CELLS; at++)
		lines_many[at] = 0;
	for (r = 0; r < HIGH; r++)
		for (c = 0; c < WIDE; c++) {
			at = (u8)(r * WIDE + c);
			if (c < 4)
				add_line(n++, at, 1);
			if (r < 3) {
				add_line(n++, at, WIDE);
				if (c < 4)
					add_line(n++, at, WIDE + 1);
				if (c > 2)
					add_line(n++, at, WIDE - 1);
			}
		}
}

void board_empty(void)
{
	u8 i;

	for (i = 0; i < CELLS; i++)
		cell[i] = NOBODY;
	for (i = 0; i < WIDE; i++)
		height[i] = 0;
	for (i = 0; i < LINES; i++)
		line_has[0][i] = line_has[1][i] = 0;
	plays = 0;
	balance = 0;
	won_line = NO_LINE;
}

u8 turn_of(void)
{
	return plays & 1;
}

void drop_in(u8 column)
{
	u8 who = plays & 1, at = (u8)(height[column] * WIDE + column), i, n = lines_many[at], line, mine, theirs;
	int more = 0;

	cell[at] = who;
	height[column]++;
	played[plays++] = column;
	for (i = 0; i < n; i++) {
		line = lines_of[at][i];
		mine = line_has[who][line];
		theirs = line_has[who ^ 1][line];
		line_has[who][line] = (u8)(mine + 1);
		more += gain(line, who, at, mine, theirs);
		if (mine == 3)
			won_line = line;
	}
	if (who)
		balance -= more;
	else
		balance += more;
}

void lift_out(void)
{
	u8 column = played[--plays], who = plays & 1, at, i, n, line, mine, theirs;
	int less = 0;

	height[column]--;
	at = (u8)(height[column] * WIDE + column);
	n = lines_many[at];
	won_line = NO_LINE;
	for (i = 0; i < n; i++) {
		line = lines_of[at][i];
		mine = (u8)(line_has[who][line] - 1);
		theirs = line_has[who ^ 1][line];
		line_has[who][line] = mine;
		less += gain(line, who, at, mine, theirs);
	}
	cell[at] = NOBODY;
	if (who)
		balance += less;
	else
		balance -= less;
}

/* ---- thinking: every way it can go, some moves deep; what cannot matter is left out (alpha-beta) ---- */
#define DEEPEST         6
#define VICTORY         2000
#define STEPS_MOST      30000           /* 9 seconds on the K2.  Rarely needed: then the best so far is good enough */
/* Level 1 sees that it can win, and every other time that the other player can.  Level 2 always sees both.  From
 * level 3 on it also knows what a position is worth. */
static const u8 deep_of[THINK_LEVELS] = { 1, 2, 3, 6 };
static const u8 middle_first[WIDE] = { 3, 2, 4, 1, 5, 0, 6 };
static u8  first_order[WIDE];
static u8  deep, ply, next_one[DEEPEST], judges;
static u16 steps;
static int found[DEEPEST], low[DEEPEST], high[DEEPEST];
u8 think_best;

static void ply_start(int from, int to)
{
	next_one[ply] = 0;
	found[ply] = -30000;
	low[ply] = from;
	high[ply] = to;
}

void think_start(u8 level)
{
	u8 i, k, t;

	deep = deep_of[level - 1];
	if (level == 1)
		deep += roll() >> 6 & 1;
	judges = level > 2;
	for (i = 0; i < WIDE; i++)
		first_order[i] = middle_first[i];
	for (i = 1; i < WIDE; i++) {                    /* of equal ones not always the same */
		k = judges ? (u8)(i - (roll() >> 5 & 1)) : (u8)((roll() >> 4) % (i + 1));
		t = first_order[i];
		first_order[i] = first_order[k];
		first_order[k] = t;
	}
	ply = 0;
	steps = 0;
	think_best = WIDE;
	ply_start(-30000, 30000);
}

static void weigh(int value, u8 column)         /* what a move from here is worth to who makes it */
{
	if (value > found[ply]) {
		found[ply] = value;
		if (!ply)
			think_best = column;
	}
	if (value > low[ply])
		low[ply] = value;
	if (low[ply] >= high[ply])
		next_one[ply] = WIDE;                   /* the other player will not let it come to this */
}

u8 think_some(void)
{
	u8 column, who;
	int value;

	if (steps == STEPS_MOST && think_best < WIDE) {
		think_stop();
		return 0;
	}
	if (steps < STEPS_MOST)
		steps++;
	if (next_one[ply] == WIDE) {
		if (!ply)
			return 0;
		value = -found[ply];
		ply--;
		column = played[plays - 1];
		lift_out();
		weigh(value, column);
		return 1;
	}
	column = next_one[ply]++;
	column = ply ? middle_first[column] : first_order[column];
	if (height[column] == HIGH)
		return 1;
	who = plays & 1;
	drop_in(column);
	if (won_line != NO_LINE)
		value = VICTORY - ply;
	else if (plays == CELLS)
		value = 0;
	else if (ply + 1 == deep) {
		value = 0;
		if (judges)
			value = who ? -balance : balance;
	} else {
		value = low[ply];
		ply++;
		ply_start(-high[ply - 1], -value);
		return 1;
	}
	lift_out();
	weigh(value, column);
	return 1;
}

void think_stop(void)
{
	while (ply) {
		ply--;
		lift_out();
	}
}
