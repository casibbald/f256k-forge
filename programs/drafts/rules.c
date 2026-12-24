#include "rules.h"

u8  board[BOARD], side;
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
u8  moves[MOVES_ROOM];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
u16 moves_end;
u8  must_take;

/* Ways to go: red men have the first two, white men the last two, kings all.  Minus is 256 less. */
static const u8 way[4] = { 4, 5, 252, 251 };

void board_new(void)
{
	u8 n;

	for (n = 0; n < BOARD; n++)
		board[n] = EDGE;
	for (n = 0; n < SQUARES; n++)
		board[SQUARE(n)] = n < 12 ? RED : n < 20 ? EMPTY : WHITE;
	side = RED;
}

/* (From a table: comparing the number of the square with 8 and 37, oscar64 decided that it could never be.) */
static const u8 king_side[BOARD] = {
	0, 0, 0, 0, 0,  WHITE, WHITE, WHITE, WHITE,  0,  0, 0, 0, 0,  0, 0, 0, 0,  0,  0, 0, 0, 0,
	0, 0, 0, 0,  0,  0, 0, 0, 0,  0, 0, 0, 0,  0,  RED, RED, RED, RED,  0, 0, 0, 0, 0
};

u8 king_row(u8 at, u8 for_side)
{
	return king_side[at] == for_side;
}

u16 move_next(u16 at)
{
	return at + M_TAKEN + 2 * (u16)moves[at + M_TAKES];
}

/* ---- the list of moves ---- */
static u8 jump_at[TAKES_MAX + 1], jump_way[TAKES_MAX + 1], jump_any[TAKES_MAX + 1];
static u8 jump_over[TAKES_MAX + 1], jump_piece[TAKES_MAX + 1];

static u8 can_take(u8 from, u8 piece)           /* can it take anything at all? */
{
	u8 k = piece == WHITE ? 2 : 0, end = piece == RED ? 2 : 4, over, land;

	for (; k < end; k++) {
		over = (u8)(from + way[k]);
		if (board[over] & OTHER(side)) {
			land = (u8)(over + way[k]);
			if (board[land] == EMPTY)
				return 1;
		}
	}
	return 0;
}

static u8 any_takes(void)
{
	u8 at, piece;

	for (at = 5; at < 41; at++) {
		piece = board[at];
		if (piece & side && can_take(at, piece))
			return 1;
	}
	return 0;
}

/* All the ways this piece can take, each to its end.  What has been taken stays in the way until then. */
static u8 add_takes(u8 from, u8 piece)
{
	u8 start = piece == WHITE ? 2 : 0, end = piece == RED ? 2 : 4, enemy = OTHER(side);
	u8 deep = 0, found = 0, over, land, k;

	board[from] = EMPTY;
	jump_at[0] = from;
	jump_way[0] = start;
	jump_any[0] = 0;
	for (;;) {
		if (jump_way[deep] < end) {
			k = jump_way[deep];
			jump_way[deep] = (u8)(k + 1);
			over = (u8)(jump_at[deep] + way[k]);
			if (!(board[over] & enemy))
				continue;
			land = (u8)(over + way[k]);
			if (board[land] != EMPTY || deep == TAKES_MAX)
				continue;
			jump_any[deep] = 1;
			jump_over[deep] = over;
			jump_piece[deep] = board[over];
			board[over] = EDGE;
			deep++;
			jump_at[deep] = land;
			jump_any[deep] = 0;
			jump_way[deep] = !(piece & KING) && king_row(land, side) ? end : start;         /* a new king stops */
			continue;
		}
		if (deep && !jump_any[deep] && moves_end < MOVES_ROOM - 32) {
			moves[moves_end++] = from;
			moves[moves_end++] = jump_at[deep];
			moves[moves_end++] = piece;
			moves[moves_end++] = deep;
			for (k = 0; k < deep; k++) {
				moves[moves_end++] = jump_over[k];
				moves[moves_end++] = jump_piece[k];
			}
			found++;
		}
		if (!deep)
			break;
		deep--;
		board[jump_over[deep]] = jump_piece[deep];
	}
	board[from] = piece;
	return found;
}

u8 moves_make(u16 at)
{
	u8 from, piece, k, end, to, found = 0;

	moves_end = at;
	must_take = any_takes();
	for (from = 5; from < 41; from++) {
		piece = board[from];
		if (!(piece & side))
			continue;
		if (must_take) {
			if (can_take(from, piece))
				found = (u8)(found + add_takes(from, piece));
			continue;
		}
		k = piece == WHITE ? 2 : 0;
		end = piece == RED ? 2 : 4;
		for (; k < end; k++) {
			to = (u8)(from + way[k]);
			if (board[to] != EMPTY || moves_end >= MOVES_ROOM - 32)
				continue;
			moves[moves_end++] = from;
			moves[moves_end++] = to;
			moves[moves_end++] = piece;
			moves[moves_end++] = 0;
			found++;
		}
	}
	return found;
}

void move_do(u16 at)
{
	const u8 *m = moves + at;
	u8 to = m[M_TO], piece = m[M_PIECE], n = m[M_TAKES];

	board[m[M_FROM]] = EMPTY;
	m += M_TAKEN;
	for (; n; n--) {
		board[m[0]] = EMPTY;
		m += 2;
	}
	if (king_row(to, side))
		piece |= KING;
	board[to] = piece;
	side = OTHER(side);
}

void move_undo(u16 at)
{
	const u8 *m = moves + at;
	u8 n = m[M_TAKES];

	side = OTHER(side);
	board[m[M_TO]] = EMPTY;
	board[m[M_FROM]] = m[M_PIECE];
	m += M_TAKEN;
	for (; n; n--) {
		board[m[0]] = m[1];
		m += 2;
	}
}

/* ---- the player: alpha-beta, one position at a time, so that the screen and the keys go on ----
 * It stops after so many positions, not so much time: the same game on every machine. */
#define DEEPEST         20
#define ROOTS_MAX       48
#define LOST            10000
#define NODES_MOST      6000

static u16 node_first[DEEPEST], node_next[DEEPEST], node_end[DEEPEST], node_move[DEEPEST];
static int node_alpha[DEEPEST], node_beta[DEEPEST], node_best[DEEPEST];
static u8  node_left[DEEPEST];
static u16 root[ROOTS_MAX];
static u8  roots, root_now, root_best, ply, entering, depth, depth_most, nodes_matter;
static int value;
u16 think_best, think_nodes;

/* What each square is worth, from red's side: men on, and holding the back row; kings in the middle. */
static const u8 man_worth[BOARD] = {
	0, 0, 0, 0, 0,  35, 32, 35, 32,  0,  32, 32, 32, 32,  32, 33, 33, 32,  0,  34, 35, 35, 33,
	34, 36, 36, 35,  0,  37, 37, 37, 36,  39, 39, 39, 39,  0,  40, 40, 40, 40, 0, 0, 0, 0, 0
};
static const u8 king_worth[BOARD] = {
	0, 0, 0, 0, 0,  50, 48, 48, 48,  0,  50, 50, 50, 49,  50, 53, 53, 51,  0,  53, 54, 53, 50,
	50, 53, 54, 53,  0,  51, 53, 53, 50,  49, 50, 50, 50,  0,  48, 48, 48, 50, 0, 0, 0, 0, 0
};

static int worth(void)                          /* for the side whose turn it is */
{
	int red = 0, white = 0;
	u8  at, piece, count = 0;

	for (at = 5; at < 41; at++) {
		piece = board[at];
		if (!(piece & (RED | WHITE)))
			continue;
		count++;
		if (piece == RED)
			red += man_worth[at];
		else if (piece == WHITE)
			white += man_worth[45 - at];
		else if (piece & RED)
			red += king_worth[at];
		else
			white += king_worth[at];
	}
	red -= white;                                   /* the one ahead likes to swap pieces */
	if (red > 20)
		red += 24 - count;
	else if (red < -20)
		red -= 24 - count;
	return side == RED ? red : -red;
}

static void deepen(void)
{
	ply = 0;
	root_now = 0;
	node_alpha[0] = -LOST - 1;
	node_beta[0] = LOST + 1;
	node_best[0] = -LOST - 1;
	node_left[0] = depth;
	entering = 0;
}

void think_start(u8 level)
{
	static const u8 deep[THINK_LEVELS] = { 1, 2, 4, 12 };
	u16 at = 0, swap;
	u8  i, k;

	roots = moves_make(0);
	if (roots > ROOTS_MAX)
		roots = ROOTS_MAX;
	for (i = 0; i < roots; i++) {
		root[i] = at;
		at = move_next(at);
	}
	node_end[0] = moves_end;
	for (i = roots; i > 1; i--) {                   /* in any order, or every game would be the same */
		k = (u8)(roll() % i);
		swap = root[k];
		root[k] = root[i - 1];
		root[i - 1] = swap;
	}
	think_nodes = 0;
	think_best = root[0];
	depth_most = deep[level - 1];
	nodes_matter = level == THINK_LEVELS;
	k = (u8)(roll() & 15);                          /* the first two make mistakes on purpose */
	if (roots < 2 || (level == 1 && k < 7) || (level == 2 && k < 2))
		depth_most = 0;
	depth = nodes_matter ? 2 : depth_most;
	deepen();
}

/* The value of the position at "ply" is known: tell the one above. */
static void go_up(void)
{
	ply--;
	move_undo(node_move[ply]);
	value = -value;
	if (value > node_best[ply]) {
		node_best[ply] = value;
		if (!ply)
			root_best = (u8)(root_now - 1);
	}
}

static u8 root_done(void)                       /* 0: that was all */
{
	u8  i;
	u16 best = root[root_best];

	think_best = best;
	for (i = root_best; i; i--)                     /* the best goes first the next time */
		root[i] = root[i - 1];
	root[0] = best;
	if (depth >= depth_most || node_best[0] > LOST - 100 || node_best[0] < 100 - LOST)
		return 0;
	depth++;
	deepen();
	return 1;
}

static void put_back(void)
{
	while (ply) {
		ply--;
		move_undo(node_move[ply]);
	}
}

void think_stop(void)                           /* the board is as it was before */
{
	put_back();
	depth_most = 0;
}

u8 think_some(void)
{
	int low;
	u16 at;

	if (!depth_most)
		return 0;
	if (entering) {
		entering = 0;
		think_nodes++;
		if (nodes_matter && think_nodes > NODES_MOST) {
			put_back();
			if (root_now > 1)                       /* what is best so far has been looked at just as deep */
				think_best = root[root_best];
			return 0;
		}
		if (ply == DEEPEST - 1 || (!node_left[ply] && !any_takes())) {
			value = worth();
			go_up();
			return 1;
		}
		at = node_end[ply - 1];
		if (!moves_make(at)) {
			value = ply - LOST;                     /* it cannot move, and has lost */
			go_up();
			return 1;
		}
		node_first[ply] = node_next[ply] = at;
		node_end[ply] = moves_end;
		node_best[ply] = -LOST - 1;
	}
	if (!ply) {
		if (root_now == roots)
			return root_done();
		at = root[root_now++];
	} else {
		if (node_next[ply] == node_end[ply] || node_best[ply] >= node_beta[ply]) {
			value = node_best[ply];
			go_up();
			return 1;
		}
		at = node_next[ply];
		node_next[ply] = move_next(at);
	}
	node_move[ply] = at;
	move_do(at);
	low = node_alpha[ply];
	if (node_best[ply] > low)
		low = node_best[ply];
	ply++;
	node_alpha[ply] = -node_beta[ply - 1];
	node_beta[ply] = -low;
	node_left[ply] = node_left[ply - 1] ? (u8)(node_left[ply - 1] - 1) : 0;
	entering = 1;
	return 1;
}
