#include "paint.h"
#include "gen_assets.h"
#include "gen_says.h"

/* ---- where things are ---- */
#define STRIP_TOP       52                      /* rows below the page: the colours, which are on the page's own bitmap */
#define COLOURS         32
#define COLOUR_X        1                       /* in characters; each is two wide */
#define MARK_Y          54
#define NAME_Y          55
#define TOOLS_Y         34
#define TOOL_X          8
#define TOOL_PITCH      11
#define TOOL_ROWS       8

/* ---- the tools, in the order of their names in says.txt and of their icons ---- */
#define BRUSH           0
#define SPRAY           1
#define RUBBER          2
#define FILL            3
#define LINE            4
#define STAMP           5
#define BOX             6
#define BLOCK           7
#define RING            8
#define DISC            9
#define LETTERS         10
#define PICK            11
#define TOOLS           12

static const u8 stamps[] = {
	ICON_HEART, ICON_SUN, ICON_TREE, ICON_HOUSE, ICON_BOAT, ICON_CAR, ICON_BUTTERFLY,
	ICON_FACE_CAT, ICON_FACE_FISH, ICON_FACE_ROCKET, ICON_FACE_ROBOT, ICON_FACE_BEE, ICON_FACE_FROG
};
#define STAMPS          ((u8)sizeof(stamps))

/* The colours as they lie next to each other, by their numbers in src/palette.h */
static const u8 order[COLOURS] = {
	2, 29, 12, 28, 1, 13, 3, 14, 22, 8, 23, 25, 24, 6, 10, 27, 26, 21, 20, 5, 19, 17, 18, 9, 16, 4, 15, 31, 11, 30, 7, 32
};

/* ---- what is kept for each child ---- */
static u8 language, tool, colour, size, stamp, which;  /* colour: its place in "order"; which: the picture, 1 to 99 */
static u8 have[13];                             /* which pictures there are, a bit for each */

/* ---- the program ---- */
#define AT_HOME         0
#define AT_PAGE         1
#define AT_BOX          2                       /* the paint box is open */
#define AT_FILL         3
#define AT_MIX          4

#define ROW_LANGUAGE    0
#define ROW_SOUND       1
#define ROW_PICTURE     2
#define ROW_NEW         3
#define ROW_START       4
#define ROWS_HOME       5

static u8  state, row, focus, part;             /* focus in the box: tools, colours, size; part: of a colour, mixing */
static u8  loaded, changed;                     /* the picture that is on the page; it is not on the card yet */
static u8  mixed[COLOURS + 1][3];
static int at_x, at_y, from_x, from_y;
static u8  drawing, anchored, moved, held_for, button;
static u8  dragged;                             /* SPACE has been held since a shape was begun, and moved */
static int letter_x;

static const char *say(u8 what)
{
	return say_words[language][what];
}

/* ---- the pictures on the card: /Pictures/2-Boris-7.pic, and the one it was before in 7.old ----
 * "PIC1", the width and height (low byte first), how many colours, red green blue for each, then the rows from the
 * top: how many dots, their colour, again and again.  Colour 1 is the first. */
#define FOLDER          "/Pictures"

static char *join(char *to, const char *from)
{
	while (*from)
		*to++ = *from++;
	*to = 0;
	return to;
}

static char *file_start(char *to)               /* "2-Boris-" */
{
	if (family.now == KID_NONE)
		return join(to, "guest-");
	to = join(to, digits(family.kid[family.now].number));
	to = join(to, "-");
	to = join(to, family.kid[family.now].name);
	return join(to, "-");
}

static void picture_path(char *path, const char *end)
{
	path = join(path, FOLDER "/");
	path = file_start(path);
	path = join(path, digits(which));
	join(path, end);
}

static u8 there_is(u8 n)
{
	return have[n >> 3] >> (n & 7) & 1;
}

static void find_pictures(void)
{
	char name[NAME_MAX_LEN + 1], start[KID_LETTERS + 8];
	u32  sectors;
	u8   is_folder, i, n;

	for (i = 0; i < 13; i++)
		have[i] = 0;
	file_start(start);
	if (!plat_dir_open(FOLDER))
		return;
	while (plat_dir_next(name, &is_folder, &sectors)) {
		for (i = 0; start[i]; i++)
			if (name[i] != start[i])
				break;
		if (start[i])
			continue;
		n = 0;
		for (; name[i] >= '0' && name[i] <= '9' && n < 10; i++)
			n = (u8)(n * 10 + (name[i] - '0'));
		if (n && n < 100 && same(name + i, ".pic"))
			have[n >> 3] |= (u8)(1 << (n & 7));
	}
	plat_dir_close();
}

static char buffer[READ_ROOM];
static u8   buffer_n, buffer_at, buffer_well;

static void put_byte(u8 b)
{
	if (buffer_n == READ_ROOM) {
		if (buffer_well)
			buffer_well = plat_write(buffer, buffer_n);
		buffer_n = 0;
	}
	buffer[buffer_n++] = (char)b;
}

static u8 get_byte(void)                        /* 0 at the end, and buffer_well is 0 */
{
	if (buffer_at == buffer_n) {
		if (!buffer_well)
			return 0;
		buffer_n = plat_read(buffer, READ_ROOM);
		buffer_at = 0;
		if (!buffer_n || buffer_n == READ_TROUBLE) {
			buffer_n = buffer_well = 0;
			return 0;
		}
	}
	return (u8)buffer[buffer_at++];
}

static u8 save_picture(void)
{
	char path[PATH_MAX_LEN], old[PATH_MAX_LEN];
	u8  y, i, c;
	u16 x, n;

	plat_make_folder(FOLDER);                       /* it may be there already */
	picture_path(path, ".pic");
	if (there_is(which)) {
		picture_path(old, ".old");
		plat_delete(old);
		plat_rename(path, old);
	}
	if (!plat_create(path))
		return 0;
	buffer_n = 0;
	buffer_well = 1;
	put_byte('P');
	put_byte('I');
	put_byte('C');
	put_byte('1');
	put_byte(WIDE & 255);
	put_byte(WIDE >> 8);
	put_byte(PAGE_END - PAGE_TOP);
	put_byte(0);
	put_byte(COLOURS);
	for (i = 1; i <= COLOURS; i++)
		for (c = 0; c < 3; c++)
			put_byte(mixed[i][c]);
	for (y = PAGE_TOP; y < PAGE_END; y++)
		for (x = 0; x < WIDE;) {
			c = page_at(x, y);
			n = page_run(x, y);
			x += n;
			while (n > 255) {
				put_byte(255);
				put_byte(c);
				n -= 255;
			}
			put_byte((u8)n);
			put_byte(c);
		}
	if (buffer_well)
		buffer_well = plat_write(buffer, buffer_n);
	plat_shut();
	have[which >> 3] |= (u8)(1 << (which & 7));
	return buffer_well;
}

static void first_colours(void)
{
	u8 i, c;

	for (i = 1; i <= COLOURS; i++) {
		for (c = 0; c < 3; c++)
			mixed[i][c] = page_colour[i][c];
		page_mix(i, mixed[i]);
	}
}

static u8 load_picture(void)
{
	static const u8 start[9] = { 'P', 'I', 'C', '1', WIDE & 255, WIDE >> 8, PAGE_END - PAGE_TOP, 0, COLOURS };
	char path[PATH_MAX_LEN];
	u8  y, i, c, n, well = 1;
	u16 x;

	picture_path(path, ".pic");
	if (!plat_open(path))
		return 0;
	buffer_n = buffer_at = 0;
	buffer_well = 1;
	for (i = 0; i < 9; i++)
		if (get_byte() != start[i])
			well = 0;
	if (well)
		for (i = 1; i <= COLOURS; i++) {
			for (c = 0; c < 3; c++)
				mixed[i][c] = get_byte();
			page_mix(i, mixed[i]);
		}
	for (y = PAGE_TOP; y < PAGE_END && well; y++)
		for (x = 0; x < WIDE;) {
			n = get_byte();
			c = get_byte();
			if (!n || x + n > WIDE || !c || c > COLOURS) {
				well = 0;
				break;
			}
			page_box(x, y, n, 1, c);
			x += n;
		}
	plat_shut();
	return well;
}

static void save_settings(void)
{
	note_begin();
	note("Paint 1\nwords ");
	note(digits(language));
	note(quiet ? "\nquiet" : "");
	note("\npicture ");
	note(digits(which));
	note("\n");
	note_save("paint");
}

static void load_settings(void)
{
	const char *l;
	u8 n;

	if (!note_load("paint"))
		return;
	for (;;) {
		l = note_line();
		if (l == NULL)
			return;
		if (same(l, "words 1"))
			language = 1;
		else if (same(l, "quiet"))
			quiet = 1;
		else if (l[0] == 'p' && l[7] == ' ') {
			l += 8;
			for (n = 0; *l >= '0' && *l <= '9' && n < 10; l++)
				n = (u8)(n * 10 + (*l - '0'));
			if (n && n < 100)
				which = n;
		}
	}
}

/* ---- drawing the strip below the page ---- */
static void draw_mark(void)                     /* under the colour */
{
	plat_fill(0, MARK_Y, ' ', 66, INK(C_INK, C_WHITE));
	plat_fill((u8)(COLOUR_X + colour * 2), MARK_Y, G_UPPER, 2, INK(C_BLUE, C_WHITE));
	if (state == AT_BOX && focus == 1) {
		if (colour)
			plat_fill((u8)(COLOUR_X + colour * 2 - 1), MARK_Y, G_UPPER, 1, INK(C_BLUE, C_WHITE));
		plat_fill((u8)(COLOUR_X + colour * 2 + 2), MARK_Y, G_UPPER, 1, INK(C_BLUE, C_WHITE));
	}
}

static void message(const char *words, u8 letters)
{
	plat_fill(0, 57, ' ', COLS, INK(C_INK, C_WHITE));
	ui_text(1, 57, words, INK(letters, C_WHITE));
}

static void draw_names(void)                    /* the tool, the size, the picture */
{
	u8 x, on = state == AT_BOX && focus == 2;

	plat_fill(0, NAME_Y, ' ', COLS, INK(C_INK, C_WHITE));
	ui_text(1, NAME_Y, say((u8)(SAY_BRUSH + tool)), INK(C_BLUE, C_WHITE));
	x = 24;
	plat_fill((u8)(x - 1), NAME_Y, ' ', (u8)(text_length(say(SAY_SIZE)) + 5), on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
	ui_text(x, NAME_Y, say(SAY_SIZE), on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
	x = (u8)(x + text_length(say(SAY_SIZE)) + 1);
	plat_fill(x, NAME_Y, (u8)('0' + size), 1, on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
	ui_text(60, NAME_Y, say(SAY_PICTURE), INK(C_DIM, C_WHITE));
	ui_text((u8)(61 + text_length(say(SAY_PICTURE))), NAME_Y, digits(which), INK(C_DIM, C_WHITE));
}

static void draw_strip(void)
{
	u8 y, i;

	for (y = STRIP_TOP; y < HINT_ROW; y++)
		plat_fill(0, y, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(COLOUR_X, STRIP_TOP, ' ', COLOURS * 2, INK(C_INK, C_CLEAR));
	plat_fill(COLOUR_X, STRIP_TOP + 1, ' ', COLOURS * 2, INK(C_INK, C_CLEAR));
	for (i = 0; i < COLOURS; i++)
		page_box((u16)(COLOUR_X * 4 + i * 8), PAGE_END, 8, 8, order[i]);
	draw_mark();
	draw_names();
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
	case AT_PAGE:
		if (tool != LETTERS) {
			x = hint(x, "SPACE", say(SAY_DRAW));
			x = hint(x, "U", say(SAY_UNDO));
			x = hint(x, ", .", say(tool == STAMP ? SAY_OTHER : SAY_COLOUR));
		}
		x = hint(x, "TAB", say(SAY_PAINT_BOX));
		break;
	case AT_BOX:
		x = hint(x, say(SAY_ARROWS), say(SAY_MOVE));
		x = hint(x, "M", say(SAY_MIX));
		hint(x, "RETURN", say(SAY_READY));
		return;
	case AT_MIX:
		x = hint(x, say(SAY_ARROWS), say(SAY_CHANGE));
		hint(x, "RETURN", say(SAY_READY));
		return;
	case AT_FILL:
		hint(x, "RUN STOP", say(SAY_STOP));
		return;
	}
	hint(x, "RUN STOP", say(SAY_LEAVE));
}

static u8 stamp_scale(void)
{
	return size < 4 ? 1 : size < 7 ? 2 : 3;
}

static void draw_cursor(void)
{
	page_sprite(0, tool == STAMP && stamp_scale() == 1 ? stamps[stamp] : ICON_CROSS, at_x - 12, at_y - 12);
}

static void draw_page(void)                     /* all but the page itself */
{
	icons_off();
	title_bar(say(SAY_TITLE));
	clear_rows(3, STRIP_TOP);
	draw_strip();
	draw_hints();
	page_show(1);
	draw_cursor();
}

/* ---- the paint box ---- */
static u8 tool_x(u8 i)
{
	return (u8)(TOOL_X + i % 6 * TOOL_PITCH);
}

static u8 tool_y(u8 i)
{
	return i < 6 ? TOOLS_Y : TOOLS_Y + TOOL_ROWS;
}

static void frame_tool(u8 i, u8 paper)          /* the characters round the icon */
{
	u8 x = (u8)(tool_x(i) - 1), y = (u8)(tool_y(i) - 1), k;

	for (k = 0; k < 8; k++)
		if (k == 0 || k == 7)
			plat_fill(x, (u8)(y + k), ' ', 8, INK(C_INK, paper));
		else {
			plat_fill(x, (u8)(y + k), ' ', 1, INK(C_INK, paper));
			plat_fill((u8)(x + 7), (u8)(y + k), ' ', 1, INK(C_INK, paper));
		}
}

static void open_box(void)
{
	u8 i, k;

	state = AT_BOX;
	focus = 0;
	plat_icon_off(0);
	ui_box(3, TOOLS_Y - 3, 74, 2 * TOOL_ROWS + 4, C_WHITE);
	for (i = 0; i < TOOLS; i++) {
		for (k = 0; k < 6; k++)                 /* icons show through see-through paper only */
			plat_fill(tool_x(i), (u8)(tool_y(i) + k), ' ', 6, INK(C_INK, C_CLEAR));
		plat_icon((u8)(i + 1), (u8)(ICON_TOOL_BRUSH + i), tool_x(i), tool_y(i), ON_WHITE);
		frame_tool(i, i == tool ? C_BLUE : C_WHITE);
	}
	draw_mark();
	draw_names();
	draw_hints();
	message("", C_INK);
}

static void close_box(void)
{
	state = AT_PAGE;
	draw_page();
	if (tool == LETTERS)
		message(say(SAY_TYPE_IT), C_DIM);
}

static void choose_tool(u8 to)
{
	frame_tool(tool, C_WHITE);
	tool = to;
	frame_tool(tool, C_BLUE);
	draw_names();
}

static void choose_colour(u8 to)
{
	colour = to;
	ink = order[colour];
	draw_mark();
}

static void choose_size(u8 to)
{
	size = to;
	draw_size(size);
	draw_names();
}

/* ---- mixing a colour ---- */
static void draw_part(u8 i)
{
	u8 n = mixed[ink][i] >> 4, on = i == part, y = (u8)(NAME_Y + i);

	plat_fill(0, y, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, y, ' ', 12, on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
	ui_text(1, y, say((u8)(SAY_RED_PART + i)), on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
	plat_fill(14, y, G_UPPER, 32, INK(C_PALE, C_WHITE));
	plat_fill(14, y, G_UPPER, (u8)(n * 2 + 2), INK(i == 0 ? C_RED : i == 1 ? C_GREEN : C_BLUE, C_WHITE));
}

static void start_mix(void)
{
	u8 i;

	if (state == AT_BOX)
		draw_page();
	state = AT_MIX;
	part = 0;
	for (i = 0; i < 3; i++)
		draw_part(i);
	draw_mark();
	draw_hints();
}

static void mix_key(u8 key)
{
	u8 n;

	switch (key) {
	case KEY_UP:
	case KEY_DOWN:
		n = part;
		part = menu_move(part, 3, key);
		draw_part(n);
		draw_part(part);
		return;
	case KEY_LEFT:
	case KEY_RIGHT:
		n = mixed[ink][part] >> 4;
		if (key == KEY_LEFT ? n == 0 : n == 15)
			return;
		n = (u8)(key == KEY_LEFT ? n - 1 : n + 1);
		mixed[ink][part] = (u8)(n * 17);
		page_mix(ink, mixed[ink]);
		changed = 1;
		draw_part(part);
		return;
	case KEY_ENTER:
		state = AT_PAGE;
		draw_page();
		return;
	}
}

/* ---- the first screen ---- */
static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = { SAY_LANGUAGE, SAY_SOUND, SAY_PICTURE, SAY_NEW, SAY_START };
	const char *value = NULL;

	if (i == ROW_LANGUAGE)
		value = say(SAY_NAME);
	else if (i == ROW_SOUND)
		value = say(quiet ? SAY_OFF : SAY_ON);
	else if (i == ROW_PICTURE)
		value = digits(which);
	menu_row(i, i == row, say(label[i]), value);
}

static void draw_home(void)
{
	u8 i;

	clear_rows(3, ROWS);
	icons_off();
	page_show(0);
	title_bar(say(SAY_TITLE));
	for (i = 0; i < 5; i++)
		plat_icon(i, stamps[i], (u8)(21 + i * 8), 7, ON_GROUND);
	menu_box(ROWS_HOME);
	for (i = 0; i < ROWS_HOME; i++)
		if (i != row)
			draw_home_row(i);
	draw_home_row(row);                             /* last: its bar reaches over its neighbours */
	draw_hints();
}

static void go_home(void)
{
	state = AT_HOME;
	row = ROW_START;
	draw_home();
}

static void other_picture(u8 up)                /* the next one that there is */
{
	u8 n = which, i;

	for (i = 0; i < 99; i++) {
		if (up)
			n = n == 99 ? 1 : (u8)(n + 1);
		else
			n = n == 1 ? 99 : (u8)(n - 1);
		if (there_is(n)) {
			which = n;
			return;
		}
	}
}

static void go_page(void)
{
	u8 well = 1;

	save_settings();
	state = AT_PAGE;
	drawing = anchored = changed = 0;
	if (loaded != which) {
		loaded = which;
		undo_clear();
		first_colours();
		page_clear(PAGE_WHITE);
		if (there_is(which))
			well = load_picture();
		at_x = WIDE / 2;
		at_y = (PAGE_TOP + PAGE_END) / 2;
	}
	draw_page();
	if (!well) {
		message(say(SAY_E_LOAD), C_RED);
		tune(TUNE_WRONG);
	}
}

static void new_picture(void)
{
	u8 n = 99;

	while (n && !there_is(n))
		n--;
	if (loaded > n)
		n = there_is(loaded) ? loaded : (u8)(loaded - 1);       /* an empty one is used first */
	which = n >= 99 ? 99 : (u8)(n + 1);
	if (which == loaded) {
		undo_clear();
		first_colours();
		page_clear(PAGE_WHITE);
	}
	go_page();
}

static void home_key(u8 key)
{
	u8 was = row;

	if (key == KEY_ENTER && row == ROW_NEW)
		new_picture();
	else if (key == KEY_ENTER && (row == ROW_START || row == ROW_PICTURE))
		go_page();
	else if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_ENTER) {
		if (row == ROW_LANGUAGE) {
			language = language + 1 == LANGUAGES ? 0 : (u8)(language + 1);
			draw_home();
			return;
		}
		if (row == ROW_SOUND) {
			quiet ^= 1;
			tune(TUNE_RIGHT);
		} else if (row == ROW_PICTURE)
			other_picture(key == KEY_RIGHT);
		else
			return;
		draw_home_row(row);
	} else {
		row = menu_move(row, ROWS_HOME, key);
		if (row != was) {
			draw_home_row(was);
			draw_home_row(row);
		}
	}
}

/* ---- drawing ---- */
static void shape(u8 thin)                      /* from where it was begun to where the cross is */
{
	if (thin)
		draw_size(1);
	switch (tool) {
	case LINE:
		draw_line(from_x, from_y, at_x, at_y);
		break;
	case BOX:
	case BLOCK:
		draw_box(from_x, from_y, at_x, at_y, tool == BLOCK && !thin);
		break;
	case RING:
	case DISC:
		draw_circle(from_x, from_y, at_x, at_y, tool == DISC && !thin);
		break;
	}
	if (thin)
		draw_size(size);
}

static void end_shape(void)
{
	undo_back(1);
	shape(0);
	anchored = 0;
	message("", C_INK);
	tune(TUNE_RIGHT);
}

static void drop_shape(void)                    /* it is not wanted */
{
	if (!anchored)
		return;
	undo_back(0);
	anchored = 0;
	message("", C_INK);
}

static void press(void)                         /* SPACE, or the button */
{
	changed = 1;
	switch (tool) {
	case BRUSH:
	case RUBBER:
	case SPRAY:
		undo_start();
		drawing = 1;
		if (tool == SPRAY)
			draw_spray(at_x, at_y);
		else {
			if (tool == RUBBER)
				ink = PAGE_WHITE;
			draw_at(at_x, at_y);
			ink = order[colour];
		}
		break;
	case FILL:
		undo_start();
		fill_start(at_x, at_y);
		state = AT_FILL;
		draw_hints();
		break;
	case STAMP:
		undo_start();
		draw_stamp(at_x, at_y, stamps[stamp], stamp_scale());
		tune(TUNE_RIGHT);
		break;
	case PICK:
		ink = page_at((u16)at_x, (u8)at_y);
		for (colour = 0; order[colour] != ink; colour++)
			;
		tool = BRUSH;
		draw_mark();
		draw_names();
		draw_hints();
		break;
	case LETTERS:
		break;
	default:
		if (anchored) {
			end_shape();
			return;
		}
		undo_start();
		from_x = at_x;
		from_y = at_y;
		anchored = 1;
		moved = dragged = 0;
		message(say(SAY_TWO_ENDS), C_DIM);
		shape(1);
	}
}

static void go_to(int x, int y)                 /* the cross, and what it draws on its way */
{
	int was_x = at_x, was_y = at_y;

	if (x < 0)
		x = 0;
	if (x >= WIDE)
		x = WIDE - 1;
	if (y < PAGE_TOP)
		y = PAGE_TOP;
	if (y >= PAGE_END)
		y = PAGE_END - 1;
	if (x == was_x && y == was_y)
		return;
	at_x = x;
	at_y = y;
	if (drawing && tool != SPRAY) {
		if (tool == RUBBER)
			ink = PAGE_WHITE;
		draw_line(was_x, was_y, x, y);
		ink = order[colour];
	} else if (anchored) {
		moved = 1;
		undo_back(1);
		shape(1);
	}
	letter_x = x;
	draw_cursor();
}

static void go_by(u8 held, u8 step)
{
	int x = at_x, y = at_y;

	if (held & HELD_LEFT)
		x -= step;
	if (held & HELD_RIGHT)
		x += step;
	if (held & HELD_UP)
		y -= step;
	if (held & HELD_DOWN)
		y += step;
	go_to(x, y);
}

static u8 letter_scale(void)
{
	return size < 3 ? 1 : size < 5 ? 2 : size < 7 ? 3 : 4;
}

static void letters_key(u8 key)
{
	u8 scale = letter_scale();
	int start = letter_x;

	if (key == KEY_ENTER) {
		go_to(letter_x, at_y + 9 * scale);
		return;
	}
	if (key == KEY_BACKSPACE) {
		if (undo_back(0))
			go_to(at_x - 8 * scale, at_y);
		letter_x = start;
		return;
	}
	key = letter_typed(key, language);
	if (!key)
		return;
	undo_start();
	draw_letter(at_x, at_y, key, scale);
	if (key == ' ')                                 /* so that BS has something to take back */
		draw_letter(at_x, at_y, 0, scale);
	changed = 1;
	go_to(at_x + 8 * scale, at_y);
	letter_x = start;
}

static void page_key(u8 key)
{
	switch (key) {
	case KEY_LEFT:
		go_by(HELD_LEFT, 1);
		held_for = 0;
		return;
	case KEY_RIGHT:
		go_by(HELD_RIGHT, 1);
		held_for = 0;
		return;
	case KEY_UP:
		go_by(HELD_UP, 1);
		held_for = 0;
		return;
	case KEY_DOWN:
		go_by(HELD_DOWN, 1);
		held_for = 0;
		return;
	case KEY_TAB:
		drop_shape();
		drawing = 0;
		open_box();
		return;
	}
	if (tool == LETTERS) {
		letters_key(key);
		return;
	}
	if (key >= '1' && key <= '9') {
		choose_size((u8)(key - '0'));
		draw_cursor();
		return;
	}
	key = small_letter(key);
	switch (key) {
	case ' ':
		press();
		break;
	case KEY_BACKSPACE:
		if (anchored) {
			drop_shape();
			break;
		}
		/* fall through */
	case 'u':
		if (anchored)
			drop_shape();
		else {
			drawing = 0;
			if (undo_back(0))
				changed = 1;
			else
				tune(TUNE_WRONG);
		}
		break;
	case ',':
	case '.':
		if (tool == STAMP) {
			if (key == '.')
				stamp = stamp + 1 == STAMPS ? 0 : (u8)(stamp + 1);
			else
				stamp = stamp ? (u8)(stamp - 1) : (u8)(STAMPS - 1);
			draw_cursor();
		} else if (key == '.')
			choose_colour(colour + 1 == COLOURS ? 0 : (u8)(colour + 1));
		else
			choose_colour(colour ? (u8)(colour - 1) : COLOURS - 1);
		break;
	case 'm':
		drop_shape();
		start_mix();
		break;
	}
}

static void box_key(u8 key)
{
	switch (key) {
	case KEY_TAB:
	case KEY_ENTER:
	case ' ':
		close_box();
		return;
	case KEY_LEFT:
		if (focus == 0)
			choose_tool(tool % 6 ? (u8)(tool - 1) : (u8)(tool + 5));
		else if (focus == 1)
			choose_colour(colour ? (u8)(colour - 1) : COLOURS - 1);
		else if (size > 1)
			choose_size((u8)(size - 1));
		return;
	case KEY_RIGHT:
		if (focus == 0)
			choose_tool(tool % 6 == 5 ? (u8)(tool - 5) : (u8)(tool + 1));
		else if (focus == 1)
			choose_colour(colour + 1 == COLOURS ? 0 : (u8)(colour + 1));
		else if (size < 9)
			choose_size((u8)(size + 1));
		return;
	case KEY_UP:
		if (focus)
			focus--;
		else if (tool >= 6)
			choose_tool((u8)(tool - 6));
		break;
	case KEY_DOWN:
		if (focus == 0 && tool < 6)
			choose_tool((u8)(tool + 6));
		else if (focus < 2)
			focus++;
		break;
	case 'm':
	case 'M':
		start_mix();
		return;
	default:
		if (key >= '1' && key <= '9')
			choose_size((u8)(key - '0'));
		return;
	}
	draw_mark();
	draw_names();
}

/* ---- what the machine calls ---- */
u8 prog_key(u8 key)
{
	if (leaves(key))
		switch (state) {
		case AT_HOME:
			return KIT_LEAVE;
		case AT_FILL:
			state = AT_PAGE;
			draw_hints();
			return KIT_STAY;
		case AT_BOX:
			close_box();
			return KIT_STAY;
		case AT_MIX:
			state = AT_PAGE;
			draw_page();
			return KIT_STAY;
		default:
			drop_shape();
			drawing = 0;
			if (changed) {
				message(say(SAY_SAVING), C_DIM);
				if (!save_picture()) {
					message(say(SAY_E_SAVE), C_RED);
					tune(TUNE_WRONG);
					changed = 0;            /* RUN STOP again leaves */
					return KIT_STAY;
				}
			}
			go_home();
			return KIT_STAY;
		}
	switch (state) {
	case AT_HOME:
		home_key(key);
		break;
	case AT_PAGE:
		page_key(key);
		break;
	case AT_BOX:
		box_key(key);
		break;
	case AT_MIX:
		mix_key(key);
		break;
	}
	return KIT_STAY;
}

void prog_frame(u8 held)                        /* 60 times a second, or as often as there is time */
{
	if (state != AT_PAGE)
		return;
	if (!(held & HELD_SPACE) && !button) {
		drawing = 0;
		if (anchored && moved && dragged)
			end_shape();
	}
	if (anchored && moved && (held & HELD_SPACE || button))
		dragged = 1;
	if (held & HELD_ARROWS) {
		if (held_for < 60)
			held_for++;
		if (held_for > 8)
			go_by(held, held_for < 24 ? 1 : held_for < 50 ? 2 : 3);
	} else
		held_for = 0;
	if (drawing && tool == SPRAY)
		draw_spray(at_x, at_y);
}

void prog_mouse(u16 x, u16 y, u8 buttons)       /* in dots of the screen: 640 x 480 */
{
	u8 pressed = buttons & 1 && !button, i, cx = (u8)(x >> 3), cy = (u8)(y >> 3);

	button = buttons & 1;
	if (state != AT_PAGE && state != AT_BOX)
		return;
	if (pressed && cy >= STRIP_TOP && cy < STRIP_TOP + 2 && cx >= COLOUR_X && cx < COLOUR_X + COLOURS * 2) {
		choose_colour((u8)((cx - COLOUR_X) >> 1));
		return;
	}
	if (state == AT_BOX) {
		page_sprite(0, ICON_CROSS, (int)(x >> 1) - 12, (int)(y >> 1) - 12);
		if (!pressed)
			return;
		for (i = 0; i < TOOLS; i++)
			if (cx >= tool_x(i) && cx < tool_x(i) + 6 && cy >= tool_y(i) && cy < tool_y(i) + 6) {
				choose_tool(i);
				close_box();
				return;
			}
		return;
	}
	if (cy >= STRIP_TOP) {
		if (pressed)
			open_box();
		return;
	}
	go_to((int)(x >> 1), (int)(y >> 1));
	if (pressed)
		press();
}

void prog_tick(void)
{
}

u8 prog_idle(void)                              /* fills a little; 0: there is nothing to fill */
{
	if (state != AT_FILL)
		return 0;
	if (fill_some())
		return 1;
	state = AT_PAGE;
	draw_hints();
	draw_cursor();
	return 1;
}

void prog_start(const char *home, u16 seed)
{
	(void)home;
	chance_from(seed);
	language = quiet = tool = stamp = loaded = changed = drawing = anchored = button = 0;
	colour = 0;
	size = 3;
	which = 1;
	load_settings();
	find_pictures();
	ink = order[colour];
	draw_size(size);
	go_home();
}
