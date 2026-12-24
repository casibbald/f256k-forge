#include "rules.h"

u8  board[128], side, castling, passing, clock50, no_check;
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
u8  m_from[MOVES_ROOM], m_to[MOVES_ROOM], m_sort[MOVES_ROOM];
static u8 m_order[MOVES_ROOM];                  /* the higher, the sooner it is looked at */
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
u16 moves_end;

static u8  king_at[2];                          /* white's, black's */
static int score;                               /* white's pieces less black's, and where they stand */
static u8  officers;                            /* what else there is than pawns: knight 1, rook 2, queen 4 */

static const u8 worth[7] = { 0, 20, 65, 67, 100, 190, 0 };
static const u8 weight[7] = { 0, 0, 1, 1, 2, 4, 0 };
static const u8 place_worth[6][64] = {          /* by rank from its own side; 16 is nothing */
	{	/* pawn */
		16, 16, 16, 16, 16, 16, 16, 16,
		18, 18, 16, 12, 12, 18, 18, 18,
		17, 17, 17, 19, 19, 17, 17, 17,
		19, 19, 19, 23, 23, 19, 19, 19,
		23, 23, 23, 27, 27, 23, 23, 23,
		29, 29, 29, 29, 29, 29, 29, 29,
		40, 40, 40, 40, 40, 40, 40, 40,
		16, 16, 16, 16, 16, 16, 16, 16
	},
	{	/* knight */
		 7,  7,  7,  7,  7,  7,  7,  7,
		 9, 16, 16, 16, 16, 16, 16,  9,
		 9, 16, 21, 21, 21, 21, 16,  9,
		 9, 16, 21, 23, 23, 21, 16,  9,
		 9, 16, 21, 23, 23, 21, 16,  9,
		 9, 16, 21, 21, 21, 21, 16,  9,
		 9, 16, 16, 16, 16, 16, 16,  9,
		 9,  9,  9,  9,  9,  9,  9,  9
	},
	{	/* bishop */
		12, 12, 12, 12, 12, 12, 12, 12,
		16, 20, 18, 18, 18, 18, 20, 16,
		16, 18, 20, 20, 20, 20, 18, 16,
		16, 18, 20, 20, 20, 20, 18, 16,
		16, 18, 20, 20, 20, 20, 18, 16,
		16, 18, 20, 20, 20, 20, 18, 16,
		16, 18, 18, 18, 18, 18, 18, 16,
		16, 16, 16, 16, 16, 16, 16, 16
	},
	{	/* rook */
		16, 16, 16, 18, 18, 16, 16, 16,
		15, 16, 16, 16, 16, 16, 16, 15,
		15, 16, 16, 16, 16, 16, 16, 15,
		15, 16, 16, 16, 16, 16, 16, 15,
		15, 16, 16, 16, 16, 16, 16, 15,
		15, 16, 16, 16, 16, 16, 16, 15,
		20, 21, 21, 21, 21, 21, 21, 20,
		15, 16, 16, 16, 16, 16, 16, 15
	},
	{	/* queen */
		15, 15, 15, 15, 15, 15, 15, 15,
		16, 17, 17, 17, 17, 17, 17, 16,
		16, 17, 18, 18, 18, 18, 17, 16,
		16, 17, 18, 18, 18, 18, 17, 16,
		16, 17, 18, 18, 18, 18, 17, 16,
		16, 17, 18, 18, 18, 18, 17, 16,
		16, 17, 17, 17, 17, 17, 17, 16,
		16, 16, 16, 16, 16, 16, 16, 16
	},
	{	/* king */
		20, 24, 19, 14, 15, 15, 25, 21,
		10, 10,  8,  8,  8,  8,  8, 10,
		 4,  4,  4,  4,  4,  4,  4,  4,
		 0,  0,  0,  0,  0,  0,  0,  0,
		 0,  0,  0,  0,  0,  0,  0,  0,
		 0,  0,  0,  0,  0,  0,  0,  0,
		 0,  0,  0,  0,  0,  0,  0,  0,
		 0,  0,  0,  0,  0,  0,  0,  0
	}
};

/* ---- putting pieces on the board and taking them off, and counting ---- */
static int worth_of(u8 piece, u8 at)
{
	u8 kind = piece & KIND;

	if (kind == KING)                               /* that depends on what else there is: king_worth() */
		return 0;
	if (piece & BLACK)
		at ^= 0x70;
	return worth[kind] + place_worth[kind - 1][(at >> 1 & 0x38) | (at & 7)] - 16;
}

static void put(u8 at, u8 piece)
{
	board[at] = piece;
	if (piece & WHITE)
		score += worth_of(piece, at);
	else
		score -= worth_of(piece, at);
	officers = (u8)(officers + weight[piece & KIND]);
	if ((piece & KIND) == KING)
		king_at[piece >> 5] = at;
}

static void take(u8 at)
{
	u8 piece = board[at];

	board[at] = 0;
	if (piece & WHITE)
		score -= worth_of(piece, at);
	else
		score += worth_of(piece, at);
	officers = (u8)(officers - weight[piece & KIND]);
}

static u8 undos;

void board_counted(void)
{
	u8 at, piece;

	score = 0;
	officers = undos = 0;
	king_at[0] = king_at[1] = NOWHERE;
	for (at = 0; at < 128; at++) {
		if (at & 0x88)
			continue;
		piece = board[at];
		if (piece)
			put(at, piece);
	}
}

void board_new(void)
{
	static const u8 first[8] = { ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK };
	u8 at;

	for (at = 0; at < 128; at++)
		board[at] = 0;
	for (at = 0; at < 8; at++) {
		board[at] = first[at] | WHITE;
		board[0x10 + at] = PAWN | WHITE;
		board[0x60 + at] = PAWN | BLACK;
		board[0x70 + at] = first[at] | BLACK;
	}
	side = WHITE;
	castling = 15;
	passing = NOWHERE;
	clock50 = no_check = 0;
	board_counted();
}

/* ---- where pieces go ---- */
static const u8 jumps[8] = { 14, 18, 31, 33, 242, 238, 225, 223 };
static const u8 ways[8] = { 1, 255, 16, 240, 15, 17, 241, 239 };        /* first four: straight; then aslant */

u8 attacked(u8 at, u8 by)
{
	u8 k, to, piece, far;

	k = by == WHITE ? (u8)(at - 15) : (u8)(at + 15);
	if (!(k & 0x88) && board[k] == (PAWN | by))
		return 1;
	k = by == WHITE ? (u8)(at - 17) : (u8)(at + 17);
	if (!(k & 0x88) && board[k] == (PAWN | by))
		return 1;
	for (k = 0; k < 8; k++) {
		to = (u8)(at + jumps[k]);
		if (!(to & 0x88) && board[to] == (KNIGHT | by))
			return 1;
	}
	for (k = 0; k < 8; k++) {
		far = 0;
		to = at;
		for (;;) {
			to = (u8)(to + ways[k]);
			if (to & 0x88)
				break;
			far++;
			piece = board[to];
			if (!piece)
				continue;
			if (piece & by) {
				piece &= KIND;
				if (piece == QUEEN)
					return 1;
				if (piece == (k < 4 ? ROOK : BISHOP))
					return 1;
				if (piece == KING && far == 1)
					return 1;
			}
			break;
		}
	}
	return 0;
}

static u8 king_taken(u8 whose)                  /* could the king of that side be taken now? */
{
	u8 at = king_at[whose >> 5];

	if (no_check || at == NOWHERE)
		return 0;
	return attacked(at, OTHER(whose));
}

u8 in_check(void)
{
	return king_taken(side);
}

static void add(u8 from, u8 to, u8 sort)
{
	u8 order = 40, victim = board[to];

	if (moves_end >= MOVES_ROOM)
		return;
	if (victim)                                     /* the best piece, with the least */
		order = (u8)(100 + (victim & KIND) * 16 - (board[from] & KIND));
	else if (sort == M_PASSING)
		order = 115;
	else if (sort == M_CASTLE)
		order = 60;
	if (sort >= M_PROMOTE)
		order = sort == M_PROMOTE + 3 ? 220 : 1;
	m_from[moves_end] = from;
	m_to[moves_end] = to;
	m_sort[moves_end] = sort;
	m_order[moves_end++] = order;
}

static void add_pawn(u8 from, u8 to, u8 sort)
{
	u8 rank = to & 0x70, k;

	if (rank == 0 || rank == 0x70) {
		for (k = 4; k; k--)
			add(from, to, (u8)(M_PROMOTE + k - 1));
		return;
	}
	add(from, to, sort);
}

static void pawn_moves(u8 from, u8 only_takes)
{
	u8 ahead = side == WHITE ? 16 : 240, to = (u8)(from + ahead), k, last;

	last = (to & 0x70) == (side == WHITE ? 0x70 : 0);
	if (!(to & 0x88) && !board[to] && (!only_takes || last)) {
		add_pawn(from, to, M_PLAIN);
		if (!only_takes && (from & 0x70) == (side == WHITE ? 0x10 : 0x60)) {
			k = (u8)(to + ahead);
			if (!board[k])
				add(from, k, M_DOUBLE);
		}
	}
	for (k = 0; k < 2; k++) {
		to = (u8)(from + ahead + (k ? 1 : 255));
		if (to & 0x88)
			continue;
		if (board[to] & OTHER(side))
			add_pawn(from, to, M_PLAIN);
		else if (to == passing)
			add(from, to, M_PASSING);
	}
}

static void castle_moves(u8 king)
{
	u8 rights = side == WHITE ? castling : (u8)(castling >> 2), enemy = OTHER(side);

	if (!(rights & 3) || attacked(king, enemy))
		return;
	if (rights & CASTLE_K && !board[king + 1] && !board[king + 2] && !attacked((u8)(king + 1), enemy))
		add(king, (u8)(king + 2), M_CASTLE);
	if (rights & CASTLE_Q && !board[king - 1] && !board[king - 2])
		if (!board[king - 3] && !attacked((u8)(king - 1), enemy))
			add(king, (u8)(king - 2), M_CASTLE);
}

/* All moves, from moves_end on, also those that leave the king to be taken. */
static void moves_make(u8 only_takes)
{
	u8 from, kind, piece, k, end, to, other;

	for (from = 0; from < 120; from++) {
		if (from & 0x88)
			continue;
		piece = board[from];
		if (!(piece & side))
			continue;
		kind = piece & KIND;
		if (kind == PAWN) {
			pawn_moves(from, only_takes);
			continue;
		}
		if (kind == KNIGHT) {
			for (k = 0; k < 8; k++) {
				to = (u8)(from + jumps[k]);
				if (to & 0x88)
					continue;
				other = board[to];
				if (other ? !(other & side) : !only_takes)
					add(from, to, M_PLAIN);
			}
			continue;
		}
		k = kind == BISHOP ? 4 : 0;
		end = kind == ROOK ? 4 : 8;
		for (; k < end; k++) {
			to = from;
			for (;;) {
				to = (u8)(to + ways[k]);
				if (to & 0x88)
					break;
				other = board[to];
				if (other) {
					if (!(other & side))
						add(from, to, M_PLAIN);
					break;
				}
				if (!only_takes)
					add(from, to, M_PLAIN);
				if (kind == KING)
					break;
			}
		}
		if (kind == KING && !only_takes && !no_check)
			castle_moves(from);
	}
}

/* ---- doing a move ---- */
#define DEEPEST         24
static u8  undo_from[DEEPEST], undo_to[DEEPEST], undo_sort[DEEPEST], undo_piece[DEEPEST], undo_taken[DEEPEST];
static u8  undo_castling[DEEPEST], undo_passing[DEEPEST], undo_clock[DEEPEST], undo_officers[DEEPEST];
static int undo_score[DEEPEST];

static u8 castle_lost(u8 at)                    /* what cannot be done any more when something leaves or comes here */
{
	switch (at) {
	case 0x00: return CASTLE_Q;
	case 0x04: return CASTLE_K | CASTLE_Q;
	case 0x07: return CASTLE_K;
	case 0x70: return CASTLE_q;
	case 0x74: return CASTLE_k | CASTLE_q;
	case 0x77: return CASTLE_k;
	}
	return 0;
}

static u8 pawn_beside(u8 at)                    /* one of the other side's */
{
	u8 want = PAWN | OTHER(side), by = (u8)(at + 1);

	if (!(by & 0x88) && board[by] == want)
		return 1;
	by = (u8)(at - 1);
	return !(by & 0x88) && board[by] == want;
}

void move_do(u16 m)
{
	u8 from = m_from[m], to = m_to[m], sort = m_sort[m], piece = board[from], n = undos;

	undo_from[n] = from;
	undo_to[n] = to;
	undo_sort[n] = sort;
	undo_piece[n] = piece;
	undo_taken[n] = board[to];
	undo_castling[n] = castling;
	undo_passing[n] = passing;
	undo_clock[n] = clock50;
	undo_officers[n] = officers;
	undo_score[n] = score;
	undos = (u8)(n + 1);

	clock50++;
	if (board[to]) {
		take(to);
		clock50 = 0;
	}
	if ((piece & KIND) == PAWN)
		clock50 = 0;
	take(from);
	put(to, sort >= M_PROMOTE ? (u8)(side | (sort - M_PROMOTE + KNIGHT)) : piece);
	if (castling)
		castling &= (u8)~(castle_lost(from) | castle_lost(to));
	passing = NOWHERE;
	if (sort == M_DOUBLE) {
		if (pawn_beside(to))                    /* only when it matters: then two positions are the same or not */
			passing = side == WHITE ? (u8)(to - 16) : (u8)(to + 16);
	} else if (sort == M_PASSING)
		take(side == WHITE ? (u8)(to - 16) : (u8)(to + 16));
	else if (sort == M_CASTLE) {
		if (to > from) {
			take((u8)(from + 3));
			put((u8)(from + 1), ROOK | side);
		} else {
			take((u8)(from - 4));
			put((u8)(from - 1), ROOK | side);
		}
	}
	side = OTHER(side);
}

void move_undo(void)
{
	u8 n = (u8)(undos - 1), from, to, sort;

	undos = n;
	side = OTHER(side);
	from = undo_from[n];
	to = undo_to[n];
	sort = undo_sort[n];
	board[to] = undo_taken[n];
	board[from] = undo_piece[n];
	if ((undo_piece[n] & KIND) == KING)
		king_at[side >> 5] = from;
	if (sort == M_PASSING)
		board[side == WHITE ? to - 16 : to + 16] = PAWN | OTHER(side);
	else if (sort == M_CASTLE) {
		if (to > from) {
			board[from + 1] = 0;
			board[from + 3] = ROOK | side;
		} else {
			board[from - 1] = 0;
			board[from - 4] = ROOK | side;
		}
	}
	castling = undo_castling[n];
	passing = undo_passing[n];
	clock50 = undo_clock[n];
	officers = undo_officers[n];
	score = undo_score[n];
}

void move_keep(void)
{
	undos = 0;
}

static void copy_move(u16 to, u16 from)
{
	m_from[to] = m_from[from];
	m_to[to] = m_to[from];
	m_sort[to] = m_sort[from];
	m_order[to] = m_order[from];
}

u8 moves_legal(void)
{
	u16 m, end, kept = 0;
	u8  bad;

	moves_end = 0;
	moves_make(0);
	end = moves_end;
	for (m = 0; m < end; m++) {
		move_do(m);
		bad = king_taken(OTHER(side));
		move_undo();
		if (bad)
			continue;
		copy_move(kept, m);
		kept++;
	}
	moves_end = kept;
	return kept > 0;
}

u8 too_few(void)                                /* kings alone, or with one knight or bishop */
{
	u8 at, piece;

	if (officers > 1)
		return 0;
	for (at = 0; at < 120; at++)
		if (!(at & 0x88)) {
			piece = board[at] & KIND;
			if (piece == PAWN || piece == ROOK || piece == QUEEN)
				return 0;
		}
	return 1;
}

/* ---- the player: alpha-beta, one position at a time, so that the screen and the keys go on ----
 * It stops after so many positions, not so much time: the same game on every machine. */
#define LOST            10000

static u16 node_next[DEEPEST], node_end[DEEPEST];
static int node_alpha[DEEPEST], node_beta[DEEPEST], node_best[DEEPEST];
static u8  node_left[DEEPEST], node_quiet[DEEPEST], node_check[DEEPEST], node_legal[DEEPEST];
static u8  killer_from[DEEPEST], killer_to[DEEPEST];
#define ROOTS_MAX       100
static u8  root[ROOTS_MAX], root_draw[ROOTS_MAX], root_noise[ROOTS_MAX];        /* moves, by their numbers */
static u8  roots, root_now, root_best, ply, entering, depth, depth_most, no_quiet, thinking;
static u16 nodes_most;
static int value;
u16 think_best, think_nodes;

/* How safe a king is, or how near the middle it is when there is little left to fear. */
static const u8 middle[8] = { 0, 1, 2, 3, 3, 2, 1, 0 };

static int king_worth(u8 at, u8 black)
{
	if (officers > 8)
		return place_worth[KING - 1][((black ? at ^ 0x70 : at) >> 1 & 0x38) | (at & 7)] - 16;
	return (middle[at & 7] + middle[at >> 4]) * 2;
}

static u8 apart(u8 a, u8 b)                     /* how many steps of a king */
{
	u8 files = (a & 7) > (b & 7) ? (u8)((a & 7) - (b & 7)) : (u8)((b & 7) - (a & 7));
	u8 ranks = (a >> 4) > (b >> 4) ? (u8)((a >> 4) - (b >> 4)) : (u8)((b >> 4) - (a >> 4));

	return files > ranks ? files : ranks;
}

static int worth_now(void)                      /* for the side whose turn it is */
{
	int n = score;
	u8  white = king_at[0], black = king_at[1], weak;

	if (officers <= 8 && (n > 60 || n < -60)) {     /* to win: their king to the edge, and mine near it */
		weak = n > 0 ? black : white;
		weak = (u8)(12 - 2 * (middle[weak & 7] + middle[weak >> 4]) + 2 * (7 - apart(white, black)));
		if (n > 0)
			n += weak;
		else
			n -= weak;
	} else
		n += king_worth(white, 0) - king_worth(black, 1);
	return side == WHITE ? n : -n;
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
	static const u8  deep[THINK_LEVELS] = { 1, 1, 2, 3, 9, 9 };
	static const u8  errs[THINK_LEVELS] = { 6, 3, 1, 0, 0, 0 };     /* of 16 */
	static const u16 most[THINK_LEVELS] = { 2000, 2000, 2000, 3000, 4000, 12000 };
	u8 i, k, swap;

	moves_legal();
	roots = moves_end > ROOTS_MAX ? ROOTS_MAX : (u8)moves_end;
	for (i = 0; i < roots; i++)
		root[i] = i;
	for (i = roots; i > 1; i--) {                   /* in any order, or every game would be the same */
		k = (u8)(roll() % i);
		swap = root[k];
		root[k] = root[i - 1];
		root[i - 1] = swap;
	}
	for (i = 0; i < roots; i++) {
		root_noise[i] = (u8)(roll() & 3);
		move_do(i);
		root_draw[i] = seen_before();
		move_undo();
	}
	for (i = 0; i < DEEPEST; i++)
		killer_from[i] = NOWHERE;
	think_nodes = 0;
	think_best = root[0];
	node_end[0] = moves_end;
	depth_most = deep[level - 1];
	nodes_most = most[level - 1];
	no_quiet = level == 1;
	thinking = roots > 1 && (u8)(roll() & 15) >= errs[level - 1];   /* the first ones err on purpose */
	depth = depth_most > 2 ? 1 : depth_most;
	deepen();
}

/* The value of the position at "ply" is known: tell the one above. */
static void go_up(void)
{
	u8 i;

	ply--;
	move_undo();
	value = -value;
	if (!ply) {
		i = root[root_now - 1];
		if (root_draw[i] && value > -LOST / 2)
			value = 0;
		else if (value < LOST / 2 && value > -LOST / 2)
			value += root_noise[i];
	}
	if (value > node_best[ply]) {
		node_best[ply] = value;
		if (!ply)
			root_best = (u8)(root_now - 1);
		else if (value >= node_beta[ply] && !undo_taken[undos]) {
			killer_from[ply] = undo_from[undos];
			killer_to[ply] = undo_to[undos];
		}
	}
}

static u8 root_done(void)                       /* 0: that was all */
{
	u8 i, best = root[root_best];

	think_best = best;
	for (i = root_best; i; i--)                     /* the best goes first the next time */
		root[i] = root[i - 1];
	root[0] = best;
	if (depth >= depth_most || node_best[0] > LOST - 100 || node_best[0] < 100 - LOST)
		return 0;
	if (think_nodes > (nodes_most >> 1))            /* the next one would not be finished */
		return 0;
	depth++;
	deepen();
	return 1;
}

void think_stop(void)                           /* the board is as it was before */
{
	while (ply) {
		ply--;
		move_undo();
	}
	thinking = 0;
}

static u8 enter(void)                           /* a position that has not been looked at; 0: its value is known */
{
	u16 m;
	u8  left = node_left[ply], check;

	check = in_check();
	node_check[ply] = check;
	node_quiet[ply] = 0;
	node_legal[ply] = 0;
	node_best[ply] = -LOST - 1;
	if (ply >= DEEPEST - 2) {
		value = worth_now();
		return 0;
	}
	if (!left && check && ply < 10)                 /* not in the middle of a check */
		left = node_left[ply] = 1;
	moves_end = node_end[ply - 1];
	if (!left) {                                    /* only what is taken is looked at any more */
		value = worth_now();
		if (no_quiet || value >= node_beta[ply])
			return 0;
		node_quiet[ply] = 1;
		node_best[ply] = value;
		moves_make(1);
	} else
		moves_make(0);
	m = node_end[ply - 1];
	node_next[ply] = m;
	node_end[ply] = moves_end;
	for (; m < moves_end; m++)
		if (m_from[m] == killer_from[ply] && m_to[m] == killer_to[ply] && m_order[m] < 95)
			m_order[m] = 95;
	return 1;
}

static u16 pick(void)                           /* the most promising of those that are left, to the front */
{
	u16 at = node_next[ply], end = node_end[ply], m, best = at;
	u8  most = m_order[at], a;

	for (m = at + 1; m < end; m++)
		if (m_order[m] > most) {
			most = m_order[m];
			best = m;
		}
	if (best != at) {
		a = m_from[at]; m_from[at] = m_from[best]; m_from[best] = a;
		a = m_to[at]; m_to[at] = m_to[best]; m_to[best] = a;
		a = m_sort[at]; m_sort[at] = m_sort[best]; m_sort[best] = a;
		m_order[best] = m_order[at];
		m_order[at] = most;
	}
	node_next[ply] = at + 1;
	return at;
}

u8 think_some(void)
{
	int low;
	u16 m;

	if (!thinking)
		return 0;
	if (entering) {
		entering = 0;
		think_nodes++;
		if (think_nodes > nodes_most) {
			think_stop();
			if (root_now > 1)                       /* what is best so far has been looked at just as deep */
				think_best = root[root_best];
			return 0;
		}
		if (!enter()) {
			go_up();
			return 1;
		}
	}
	if (!ply) {
		if (root_now == roots) {
			thinking = root_done();
			return thinking;
		}
		m = root[root_now++];
		move_do(m);
	} else {
		if (node_next[ply] == node_end[ply] || node_best[ply] >= node_beta[ply]) {
			value = node_best[ply];
			if (!node_quiet[ply] && !node_legal[ply])
				value = node_check[ply] ? ply - LOST : 0;       /* mate, or stalemate */
			go_up();
			return 1;
		}
		m = pick();
		move_do(m);
		if (king_taken(OTHER(side))) {
			move_undo();
			return 1;
		}
		node_legal[ply] = 1;
	}
	low = node_alpha[ply];
	if (node_best[ply] > low)
		low = node_best[ply];
	if (!ply)                                       /* it must be better even without what chance will add to it */
		low -= root_noise[root[root_now - 1]];
	ply++;
	node_alpha[ply] = -node_beta[ply - 1];
	node_beta[ply] = -low;
	node_left[ply] = node_left[ply - 1] ? (u8)(node_left[ply - 1] - 1) : 0;
	entering = 1;
	return 1;
}
