/* The crossword: five to seven words of the round, laid out anew each time.  Letters are typed in; the sentence of the word
 * that is chosen stands below. */
#define GRID_WIDE       14
#define GRID_HIGH       9
#define GRID_CELLS      (GRID_WIDE * GRID_HIGH)
#define GRID_X          5
#define GRID_Y          5
#define CROSS_MAX       7
#define CROSS_LONGEST   9
#define CROSS_CLUE_Y    52

struct crossed
{
	u8 x, y, down, length, word;            /* word: its number in words.c */
	u8 done, slips;
};

static struct crossed laid[CROSS_MAX];
static u8 laid_n, laid_now, laid_left;          /* how many words; which is chosen; how many are not done */
static u8 cell_x, cell_y;
static u8 grid[GRID_CELLS];                     /* the right letter; 0: nothing */
static u8 grid_ways[GRID_CELLS];                /* 1: in a word across, 2: in one down */
static u8 typed_in[GRID_CELLS];                 /* what stands there; 0: nothing yet */
static u8 grid_state[GRID_CELLS];               /* 1: it stays, 2: wrong */
#define CELL_STAYS      1
#define CELL_WRONG      2

static u8 cell_of(u8 x, u8 y)
{
	return (u8)(y * GRID_WIDE + x);
}

/* ---- laying them out ---- */
static u8 empty_at(int x, int y)
{
	return x < 0 || y < 0 || x >= GRID_WIDE || y >= GRID_HIGH || !grid[cell_of((u8)x, (u8)y)];
}

static u8 fits(const char *w, u8 length, int x, int y, u8 down)         /* how many words it crosses; 0: it does not fit */
{
	u8 i, c, crossings = 0;

	if (x < 0 || y < 0 || x + (down ? 1 : length) > GRID_WIDE || y + (down ? length : 1) > GRID_HIGH)
		return 0;
	if (down ? !empty_at(x, y - 1) || !empty_at(x, y + length) : !empty_at(x - 1, y) || !empty_at(x + length, y))
		return 0;
	for (i = 0; i < length; i++) {
		c = cell_of((u8)x, (u8)y);
		if (grid[c]) {
			if (grid[c] != (u8)w[i] || grid_ways[c] & (down ? 2 : 1))
				return 0;
			crossings++;
		} else if (down ? !empty_at(x - 1, y) || !empty_at(x + 1, y) : !empty_at(x, y - 1) || !empty_at(x, y + 1))
			return 0;
		if (down)
			y++;
		else
			x++;
	}
	return crossings;
}

static void lay(u8 word_i, u8 length, u8 x, u8 y, u8 down)
{
	const char *w = words_word(word_i);
	struct crossed *p = &laid[laid_n++];
	u8 i, c;

	p->x = x;
	p->y = y;
	p->down = down;
	p->length = length;
	p->word = word_i;
	p->done = p->slips = 0;
	c = cell_of(x, y);
	for (i = 0; i < length; i++) {
		grid[c] = (u8)w[i];
		grid_ways[c] |= down ? 2 : 1;
		c += down ? GRID_WIDE : 1;
	}
}

static u8 lay_somewhere(u8 word_i)              /* where it crosses most */
{
	const char *w = words_word(word_i), *other;
	u8  length = text_length(w), p, a, b, n, most = 0, down, best_down = 0;
	int x, y, best_x = 0, best_y = 0;

	for (p = 0; p < laid_n; p++) {
		other = words_word(laid[p].word);
		down = !laid[p].down;
		for (a = 0; a < laid[p].length; a++)
			for (b = 0; b < length; b++) {
				if (other[a] != w[b])
					continue;
				x = laid[p].x + (down ? a : -(int)b);
				y = laid[p].y + (down ? -(int)b : a);
				n = fits(w, length, x, y, down);
				if (n > most) {
					most = n;
					best_x = x;
					best_y = y;
					best_down = down;
				}
			}
	}
	if (!most)
		return 0;
	lay(word_i, length, (u8)best_x, (u8)best_y, best_down);
	return 1;
}

static void lay_words(u8 wanted)                /* from the queue */
{
	u8 i, longest = 0, n, most = 0, again;

	for (i = 0; i < GRID_CELLS; i++)
		grid[i] = grid_ways[i] = typed_in[i] = grid_state[i] = 0;
	laid_n = 0;
	for (i = 0; i < queued; i++) {
		n = text_length(words_word(queue[i]));
		if (n > most) {
			most = n;
			longest = i;
		}
	}
	lay(queue[longest], most, (u8)((GRID_WIDE - most) / 2), GRID_HIGH / 2, 0);
	queue[longest] = 0xff;
	for (again = 0; again < 2; again++)             /* what did not fit may do so later */
		for (i = 0; i < queued && laid_n < wanted; i++)
			if (queue[i] != 0xff && lay_somewhere(queue[i]))
				queue[i] = 0xff;
	laid_left = laid_n;
}

/* ---- on the screen ---- */
static u8 in_laid(u8 which, u8 x, u8 y)
{
	struct crossed *p = &laid[which];

	return p->down ? x == p->x && y >= p->y && y < p->y + p->length : y == p->y && x >= p->x && x < p->x + p->length;
}

static void draw_cell(u8 x, u8 y)
{
	u8 c = cell_of(x, y), paper = C_WHITE, ink = C_INK;

	if (!grid[c])
		return;
	if (state == AT_CROSS && in_laid(laid_now, x, y))
		paper = C_AMBER;
	if (grid_state[c] == CELL_STAYS)
		ink = C_GREEN;
	else if (grid_state[c] == CELL_WRONG)
		ink = C_RED;
	if (state == AT_CROSS && x == cell_x && y == cell_y) {
		paper = C_BLUE;
		ink = C_WHITE;
	}
	large((u8)(GRID_X + x * LETTER_PITCH), (u8)(GRID_Y + y * LETTER_PITCH), typed_in[c] ? typed_in[c] : ' ', INK(ink, paper));
}

static void draw_laid(u8 which)
{
	struct crossed *p = &laid[which];
	u8 i, x = p->x, y = p->y;

	for (i = 0; i < p->length; i++) {
		draw_cell(x, y);
		if (p->down)
			y++;
		else
			x++;
	}
}

static void draw_cross_clue(void)
{
	clear_rows(CROSS_CLUE_Y - 1, CROSS_CLUE_Y + 2);
	plat_fill(3, CROSS_CLUE_Y - 1, ' ', 74, INK(C_INK, C_WHITE));
	plat_fill(3, CROSS_CLUE_Y, ' ', 74, INK(C_INK, C_WHITE));
	plat_fill(3, CROSS_CLUE_Y + 1, ' ', 74, INK(C_INK, C_WHITE));
	if (state == AT_CROSS)
		centre(CROSS_CLUE_Y, clue_of(laid[laid_now].word), INK(C_INK, C_WHITE));
	else
		centre(CROSS_CLUE_Y, words_say(SAY_RIGHT), INK(C_GREEN, C_WHITE));
}

static void draw_cross(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	draw_bar();
	for (i = 0; i < laid_n; i++)
		draw_laid(i);
	draw_cross_clue();
	draw_hints();
}

/* ---- playing ---- */
static void to_cell(u8 x, u8 y)
{
	u8 was_x = cell_x, was_y = cell_y;

	cell_x = x;
	cell_y = y;
	draw_cell(was_x, was_y);
	draw_cell(x, y);
}

static void choose_laid(u8 which)               /* another word; the place in it stays as it is */
{
	u8 was = laid_now;

	laid_now = which;
	draw_laid(was);
	draw_laid(which);
	draw_cross_clue();
}

static void to_laid(u8 which)                   /* its first place that is not right yet */
{
	struct crossed *p = &laid[which];
	u8 i, x = p->x, y = p->y;

	for (i = 1; i < p->length && grid_state[cell_of(x, y)] == CELL_STAYS; i++) {
		if (p->down)
			y++;
		else
			x++;
	}
	to_cell(x, y);
	choose_laid(which);
}

static void next_laid(u8 back)
{
	u8 k = laid_now, n;

	for (n = 0; n < laid_n; n++) {
		if (back)
			k = k ? (u8)(k - 1) : (u8)(laid_n - 1);
		else
			k = k + 1 == laid_n ? 0 : (u8)(k + 1);
		if (!laid[k].done)
			break;
	}
	to_laid(k);
}

static u8 step(u8 back)                       /* along the word; past letters that stay */
{
	struct crossed *p = &laid[laid_now];
	u8 x = cell_x, y = cell_y;

	for (;;) {
		if (p->down) {
			if (back ? y == p->y : y + 1 == p->y + p->length)
				return 0;
			y = back ? (u8)(y - 1) : (u8)(y + 1);
		} else {
			if (back ? x == p->x : x + 1 == p->x + p->length)
				return 0;
			x = back ? (u8)(x - 1) : (u8)(x + 1);
		}
		if (grid_state[cell_of(x, y)] != CELL_STAYS)
			break;
	}
	to_cell(x, y);
	return 1;
}

static void to_open(void)                       /* the first place in the word where nothing stands */
{
	struct crossed *p = &laid[laid_now];
	u8 i, x = p->x, y = p->y;

	for (i = 0; i < p->length; i++) {
		if (!typed_in[cell_of(x, y)]) {
			to_cell(x, y);
			return;
		}
		if (p->down)
			y++;
		else
			x++;
	}
}

static u8 look_at(u8 which)                     /* 0: not full, 1: right, 2: wrong */
{
	struct crossed *p = &laid[which];
	u8 i, c = cell_of(p->x, p->y), wrong = 0;

	for (i = 0; i < p->length; i++) {
		if (!typed_in[c])
			return 0;
		if (typed_in[c] != grid[c])
			wrong = 1;
		c += p->down ? GRID_WIDE : 1;
	}
	return wrong ? 2 : 1;
}

static void mark(u8 which, u8 right)            /* its letters: they stay, or the wrong ones are shown */
{
	struct crossed *p = &laid[which];
	u8 i, c = cell_of(p->x, p->y);

	for (i = 0; i < p->length; i++) {
		if (right)
			grid_state[c] = CELL_STAYS;
		else if (typed_in[c] != grid[c])
			grid_state[c] = CELL_WRONG;
		c += p->down ? GRID_WIDE : 1;
	}
	draw_laid(which);
}

static void after_letter(void)                  /* are there words that are done now? */
{
	u8 i, how, done = 0, wrong = 0;

	for (i = 0; i < laid_n; i++) {
		if (laid[i].done || !in_laid(i, cell_x, cell_y))
			continue;
		how = look_at(i);
		if (how == 1) {
			laid[i].done = done = 1;
			laid_left--;
			mark(i, 1);
			reward(laid[i].word, (u8)(laid[i].slips * 2), 1);
			missed[i] = laid[i].slips > 0;
			say_soon(laid[i].word);
			if (!turn) {
				if (laid[i].slips)
					again_add(words_hash(laid[i].word));
				else {
					again_drop(words_hash(laid[i].word));
					now_known(laid[i].word);
				}
			}
		} else if (how == 2) {
			wrong = 1;
			laid[i].slips++;
			mark(i, 0);
		}
	}
	if (done && rival != RIVAL_NONE)
		turn ^= 1;
	if (!laid_left) {
		state = AT_CROSSED;
		tune(TUNE_DONE);
		draw_cross();
		return;
	}
	if (done) {
		tune(TUNE_DONE);
		draw_bar();
		if (laid[laid_now].done)
			next_laid(0);
		return;
	}
	if (wrong)
		tune(TUNE_WRONG);
	else if (!step(0))
		to_open();
}

static void cross_letter(u8 letter)
{
	u8 c = cell_of(cell_x, cell_y);

	if (grid_state[c] == CELL_STAYS) {
		if (!step(0))
			to_open();
		c = cell_of(cell_x, cell_y);
		if (grid_state[c] == CELL_STAYS)
			return;
	}
	typed_in[c] = letter;
	grid_state[c] = 0;
	draw_cell(cell_x, cell_y);
	after_letter();
}

static void cross_help(void)                    /* the right letter, for some honey */
{
	u8 c = cell_of(cell_x, cell_y), i;

	if (grid_state[c] == CELL_STAYS)
		return;
	for (i = 0; i < laid_n; i++)
		if (!laid[i].done && in_laid(i, cell_x, cell_y))
			laid[i].slips++;
	typed_in[c] = grid[c];
	grid_state[c] = CELL_STAYS;
	draw_cell(cell_x, cell_y);
	after_letter();
}

static void cross_back(void)
{
	u8 c = cell_of(cell_x, cell_y);

	if (!typed_in[c] || grid_state[c] == CELL_STAYS) {
		step(1);
		c = cell_of(cell_x, cell_y);
	}
	if (grid_state[c] == CELL_STAYS)
		return;
	typed_in[c] = grid_state[c] = 0;
	draw_cell(cell_x, cell_y);
}

static void cross_move(u8 key)
{
	int x = cell_x + (key == KEY_RIGHT) - (key == KEY_LEFT), y = cell_y + (key == KEY_DOWN) - (key == KEY_UP);
	u8  down = key == KEY_UP || key == KEY_DOWN, i;

	if (empty_at(x, y)) {                           /* there is nothing there: to another word */
		next_laid(key == KEY_LEFT || key == KEY_UP);
		return;
	}
	to_cell((u8)x, (u8)y);
	if (in_laid(laid_now, cell_x, cell_y))
		return;
	for (i = 0; i < laid_n; i++)
		if (laid[i].down == down && in_laid(i, cell_x, cell_y)) {
			choose_laid(i);
			return;
		}
}

static void cross_key(u8 key)
{
	u8 i;

	if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN)
		cross_move(key);
	else if (key == KEY_ENTER || key == KEY_TAB)
		next_laid(0);
	else if (key == ' ')
		cross_help();
	else if (key == KEY_BACKSPACE || key == KEY_DELETE)
		cross_back();
	else {
		i = words_key(key);
		if (i != 0xff)
			cross_letter((u8)words_letters()[i]);
	}
}

static void start_cross(void)
{
	u8 i, wanted = (u8)(4 + (kept[language].level + 1) / 2);

	for (i = 0; ; i++) {
		lay_words(wanted);
		if (laid_n + 1 >= wanted || i == 5)
			break;
		choose_words(QUEUE_MAX, CROSS_LONGEST);         /* these do not go together well: others */
	}
	for (i = 0; i < ROUND; i++)
		missed[i] = 1;
	round_size = laid_n;
	state = AT_CROSS;
	laid_now = 0;
	cell_x = laid[0].x;
	cell_y = laid[0].y;
	draw_cross();
}
