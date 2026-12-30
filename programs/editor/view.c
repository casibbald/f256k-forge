#include "editor.h"

u16 caret, anchor;
u8  view_small, view_beside;
static u8  wide, high, wraps, coloured, kind_shown;
static u16 top, left;                           /* the first row's place in the text; left: letters not shown before it */
#ifdef __OSCAR64C__
#pragma bss(tables)                             /* never given to far_...() or sheet_row(), which use that place */
#endif
static u16 row_at[SHEET_HIGH_SMALL + 1];        /* where each row begins, and what comes after the last one */
static u8  row_long[SHEET_HIGH_SMALL], row_inside[SHEET_HIGH_SMALL + 1];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u8  rows, row_letters[SHEET_WIDE_SMALL + 8], row_looks[SHEET_WIDE_SMALL + 8];
static u8  goal, caret_on;
static u16 drawn_top, drawn_left, drawn_lines;
static u8  drawn_row;                           /* the caret's */

#define NO_ROW          0xff
#define NO_GOAL         0xff

void view_open(u8 kind)
{
	kind_shown = kind;
	coloured = kind >= KIND_BASIC;
	wraps = !coloured;
	if (kind == KIND_PAGE)
		view_small = 0;                         /* only large letters can be bold */
	wide = view_beside ? TUTOR_PAPER : view_small ? SHEET_WIDE_SMALL : SHEET_WIDE;
	high = view_small ? SHEET_HIGH_SMALL : SHEET_HIGH;
	top = left = 0;
	goal = NO_GOAL;
	if (coloured)
		lang_start(kind);
	sheet_open(coloured, view_small);
}

void view_goal_off(void)
{
	goal = NO_GOAL;
}

/* ---- rows ---- */
static u16 next_row;

static u8 measure(u16 from)                     /* how long the row is that begins here; next_row: the one after it */
{
	u8 n = doc_read(from, (u8)(wide + 1)), i, space = 0;

	for (i = 0; i < n; i++) {
		if (run[i] == NEW_LINE) {
			next_row = from + i + 1;
			return i;
		}
		if (i == wide)
			break;
		if (run[i] == ' ')
			space = i + 1;
	}
	if (i == n && n <= wide) {
		next_row = NOWHERE;
		return n;
	}
	if (!wraps) {
		next_row = doc_line_end(from + wide);
		if (next_row == doc_length)
			next_row = NOWHERE;
		else
			next_row++;
		return wide;
	}
	if (run[wide] == ' ') {                         /* the space after a row that is just full is not seen */
		next_row = from + wide + 1;
		return wide;
	}
	if (!space)
		space = wide;                           /* one long word */
	next_row = from + space;
	return space;
}

static u16 row_start(u16 at)                    /* of the row that this is in */
{
	u16 from = doc_line_start(at);

	if (!wraps)
		return from;
	for (;;) {
		measure(from);
		if (next_row == NOWHERE || next_row > at)
			return from;
		from = next_row;
	}
}

static void lay_out(void)
{
	u16 at = top;

	rows = 0;
	while (rows < high) {
		row_at[rows] = at;
		row_long[rows] = measure(at);
		rows++;
		at = next_row;
		if (at == NOWHERE)
			break;
	}
	row_at[rows] = at;                              /* NOWHERE: the end of the text is on the paper */
}

static u8 caret_row(void)
{
	u8 r;

	if (caret < top)
		return NO_ROW;
	if (row_at[rows] != NOWHERE && caret >= row_at[rows])
		return NO_ROW;
	for (r = 1; r < rows; r++)
		if (caret < row_at[r])
			break;
	return (u8)(r - 1);
}

static void show_caret(void)                    /* the paper moves until the caret is on it */
{
	u16 col;
	u8  i;

	if (caret < top)
		top = row_start(caret);
	lay_out();
	if (caret_row() == NO_ROW) {
		if (caret - row_at[rows] < 200)
			while (caret_row() == NO_ROW) {
				top = row_at[1];
				lay_out();
			}
		else {
			top = row_start(caret);
			for (i = high / 2; i && top; i--)
				top = row_start(top - 1);
			lay_out();
		}
	}
	if (wraps)
		return;
	col = caret - row_at[caret_row()];
	if (col < left)
		left = col > 8 ? col - 8 : 0;
	if (col >= left + wide)
		left = col - wide + 8;
}

/* ---- drawing ---- */
u16 chosen_from(void)
{
	return anchor < caret ? anchor : caret;
}

u16 chosen_to(void)
{
	return anchor == NOWHERE || anchor < caret ? caret : anchor;
}

static u8 caret_column(u8 r)
{
	u16 col = caret - row_at[r] - left;

	return col > wide ? wide : (u8)col;
}

static u8 remark_before(u16 at)                 /* Pascal: is the top of the paper inside a remark? */
{
	u16 least = at > 4000 ? at - 4000 : 0;
	u8  n, i, c, before;

	while (at > least) {
		n = at > 100 ? 100 : (u8)at;
		at -= n;
		doc_read(at, n);
		for (i = n; i; i--) {
			c = run[i - 1];
			before = i > 1 ? run[i - 2] : 0;
			if (c == '}' || (c == ')' && before == '*'))
				return 0;
			if (c == '{')
				return 1;
			if (c == '*' && before == '(')
				return 2;
		}
	}
	return 0;
}

static void draw_row(u8 r)
{
	u8  n = 0, i, from = 0, shown = 0;
	u16 at, first, last;

	if (r < rows) {
		at = row_at[r];
		if (coloured) {
			n = doc_read(at, 250);
			for (i = 0; i < n; i++)
				if (run[i] == NEW_LINE)
					break;
			n = i;
			row_inside[r + 1] = lang_line(run, run_look, n, row_inside[r]);
			from = left > 250 ? 250 : (u8)left;
			at += left;
			n = n > from ? (u8)(n - from) : 0;
			if (n > wide)
				n = wide;
		} else
			n = doc_read(at, row_long[r]);
		for (i = 0; i < n; i++) {
			row_letters[i] = run[from + i];
			row_looks[i] = coloured || doc_looks ? run_look[from + i] : 0;
		}
		shown = n;
		if (anchor != NOWHERE) {
			first = chosen_from();
			last = chosen_to();
			if (n < wide) {                 /* the end of the line can be chosen, too */
				row_letters[n] = ' ';
				row_looks[n] = 0;
				n++;
			}
			for (i = 0; i < n; i++)
				if (at + i >= first && at + i < last)
					row_looks[i] |= LOOK_CHOSEN;
			shown = n;
		}
	}
	for (i = shown; i < wide; i++) {
		row_letters[i] = ' ';
		row_looks[i] = 0;
	}
	if (view_small && caret_on && r < rows && r == caret_row()) {
		i = caret_column(r);
		row_looks[i < wide ? i : wide - 1] = LOOK_CARET;
	}
	sheet_row(0, r, row_letters, row_looks, wide);
}

void view_caret(u8 on)
{
	u8 r = caret_row();

	caret_on = on;
	if (r == NO_ROW)
		return;
	if (view_small)
		draw_row(r);
	else
		sheet_caret(caret_column(r), r, on);
}

static void drawn(void)
{
	drawn_top = top;
	drawn_left = left;
	drawn_lines = doc_lines;
	view_caret(1);
	drawn_row = caret_row();
}

void view_moved(void)                           /* only the caret has */
{
	show_caret();
	if (top != drawn_top || left != drawn_left) {
		view_draw();
		return;
	}
	if (view_small && drawn_row < rows && drawn_row != caret_row())
		draw_row(drawn_row);
	drawn();
}

void view_draw(void)
{
	u8 r;

	show_caret();
	caret_on = 1;
	row_inside[0] = kind_shown == KIND_PASCAL ? remark_before(top) : 0;
	for (r = 0; r < high; r++)
		draw_row(r);
	drawn();
}

void view_typed(void)
{
	u8 r, inside;

	show_caret();
	if (top != drawn_top || left != drawn_left || doc_lines != drawn_lines) {
		view_draw();
		return;
	}
	caret_on = 1;
	r = caret_row();
	if (coloured) {
		inside = row_inside[r + 1];
		draw_row(r);
		if (row_inside[r + 1] == inside) {
			drawn();
			return;
		}
	} else if (r)                                   /* a word may have gone up to the row before */
		r--;
	for (; r < high; r++)
		draw_row(r);
	drawn();
}

/* ---- the caret goes by rows ---- */
static u16 place_in(u16 from, u8 col)           /* that column of the row that begins there, or its end */
{
	u8 n = measure(from);
	u16 end;

	if (wraps) {
		if (next_row != NOWHERE && next_row == from + n)
			n--;                            /* the end of this one is the beginning of the next */
	} else {
		end = doc_line_end(from);
		n = end - from > 250 ? 250 : (u8)(end - from);
	}
	return from + (col < n ? col : n);
}

void view_up(u8 many, u8 up)
{
	u16 from = row_start(caret);

	if (goal == NO_GOAL)
		goal = caret - from > 250 ? 250 : (u8)(caret - from);
	for (; many; many--) {
		if (up) {
			if (!from)
				break;
			from = row_start(from - 1);
		} else {
			measure(from);
			if (next_row == NOWHERE)
				break;
			from = next_row;
		}
	}
	caret = place_in(from, goal);
}

void view_home(void)                            /* at the beginning already: to the end */
{
	u16 from = row_start(caret);

	if (caret == from)
		view_end();
	else
		caret = from;
}

void view_end(void)
{
	caret = place_in(row_start(caret), 250);
}

u8 view_rows(void)
{
	return high;
}
