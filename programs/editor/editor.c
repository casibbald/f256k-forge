#include "editor.h"
#include "gen_assets.h"
#include "gen_says.h"

/* ---- what can be done: the menus, and the keys that do the same ---- */
#define C_NEW           1
#define C_OPEN          2
#define C_SAVE          3
#define C_SAVE_AS       4
#define C_LEAVE         5
#define C_UNDO          6
#define C_CUT           7
#define C_COPY          8
#define C_PASTE         9
#define C_ALL           10
#define C_FIND          11
#define C_FIND_NEXT     12
#define C_TO_LINE       13
#define C_BOLD          14
#define C_ITALIC        15
#define C_UNDERLINE     16
#define C_SIZE          17
#define C_TYPING        18
#define C_LANGUAGE      19
#define C_RUN           20
#define C_MAKE          21
#define C_TUTOR         22
#define COMMANDS        23

static const u8 command_say[COMMANDS] = {
	0, SAY_NEW, SAY_OPEN, SAY_SAVE, SAY_SAVE_AS, SAY_LEAVE, SAY_UNDO, SAY_CUT, SAY_COPY, SAY_PASTE, SAY_ALL, SAY_FIND, SAY_FIND_NEXT,
	SAY_TO_LINE, SAY_BOLD, SAY_ITALIC, SAY_UNDERLINE, SAY_SIZE, SAY_TYPING, SAY_LANGUAGE, SAY_RUN, SAY_MAKE, SAY_TUTOR
};
static const char command_key[COMMANDS] = {     /* with CTRL */
	0, 'N', 'O', 'S', 0, 0, 'Z', 'X', 'C', 'V', 'A', 'F', 'G', 'L', 'B', 'I', 'U', 'K', 'T', 0, 'R', 0, 'H'
};
#define MENUS           4
static const u8 menu_from[MENUS + 1] = { C_NEW, C_UNDO, C_BOLD, C_RUN, COMMANDS };
static const u8 menu_say[MENUS] = { SAY_FILE, SAY_EDIT, SAY_LETTERS, SAY_PROGRAM };

/* ---- the program ---- */
#define AT_HOME         0
#define AT_TEXT         1
#define AT_MENU         2
#define AT_CHOOSE       3               /* a question with some answers */
#define AT_TYPE         4               /* a question with an answer to type */
#define AT_LIST         5               /* the files in a folder */
#define AT_RAN          6               /* what a program wrote is still to be seen */
#define AT_TUTOR        7               /* the keys go to the tutor's panel */

#define ROW_GO_ON       0
#define ROW_PAGE        1
#define ROW_TEXT        2
#define ROW_BASIC       3
#define ROW_PASCAL      4
#define ROW_OPEN        5
#define ROW_LANGUAGE    6
#define ROWS_HOME       7

#define ABC             0               /* which letters the keys give */
#define PHONETIC        1
#define BDS             2

#define TELL_ROW        57              /* where the caret is, or something to be told; the keys are below */

static u8   state, row, language, board, kind, small_kept;
static u8   ran;                        /* what became of the program when it was run last: RUN_... */
static u8   strange;                    /* what is on the card has more than there is here */
static u8   menu, menu_at, menu_wide;
static u8   look_now, typing;           /* how the next letter looks; typing: the last key was a letter */
static u8   blink, still, notice;       /* still: ticks without a key; notice: ticks that a message is still to be seen */
#define LASTING         255             /* a notice that stays until a key comes */
static u16  unsaved, line_now, words_now;
static u8   counted;

/* questions */
#define ASK_KIND        0
#define ASK_KEEP        1
#define ASK_OVER        2
#define ASK_NAME        3
#define ASK_FIND        4
#define ASK_LINE        5
#define ANSWER_MOST     30
static u8   ask, answer_at, answer_long, afterwards;    /* afterwards: what to do when it has been saved */
static u8   answers[4], answers_many;

/* the files in a folder */
#define LIST_MOST       100
#define LIST_NAME       40
#define LIST_ROWS       16
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static char path[PATH_MAX_LEN];         /* of what is being written; empty: it has no name yet */
static char answer_text[ANSWER_MOST + 1], look_for[ANSWER_MOST + 1];
static char last_path[PATH_MAX_LEN], made_path[68], folder[PATH_MAX_LEN];
static char list_name[LIST_MOST][LIST_NAME + 1];
static u8   list_folder[LIST_MOST];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u8   list_many, list_at, list_top;

static const char *say(u8 what)
{
	return say_words[language][what];
}

static void copy_words(char *to, const char *from)
{
	while (*from)
		*to++ = *from++;
	*to = 0;
}

static u8 ends_at(const char *whole)            /* where the name in a path begins */
{
	u8 i, at = 0;

	for (i = 0; whole[i]; i++)
		if (whole[i] == '/')
			at = i + 1;
	return at;
}

/* ---- the child's file ---- */
static void save_settings(void)
{
	note_begin();
	note("Editor 2\nset ");
	note_letter((char)('0' + language));
	note_letter((char)('0' + board));
	note_letter((char)('0' + small_kept));
	note("\nfile ");
	note(last_path);
	note("\n");
	note_save("editor");
}

static u8 begins(const char *line, const char *with)
{
	while (*with) {
		if (*line != *with)
			return 0;
		line++;
		with++;
	}
	return 1;
}

static u8 setting(char c, u8 most)
{
	return c >= '0' && c <= '0' + most ? (u8)(c - '0') : 0;
}

static void load_settings(void)
{
	const char *line;
	u8 newer = 0;

	if (!note_load("editor"))
		return;
	for (;;) {
		line = note_line();
		if (line == NULL)
			return;
		if (begins(line, "Editor 2"))
			newer = 1;                      /* an older file says "large", but that was only how it began */
		if (begins(line, "set ") && text_length(line) == 7) {
			language = setting(line[4], LANGUAGES - 1);
			board = setting(line[5], BDS);
			if (newer)
				small_kept = setting(line[6], 1);
		} else if (begins(line, "file /") && text_length(line) < PATH_MAX_LEN)
			copy_words(last_path, line + 5);
	}
}

/* ---- the bar, the line below, and boxes over the paper ---- */
static u8 menu_x(u8 which)
{
	u8 i, x = SAFE_X;

	for (i = 0; i < which; i++)
		x = (u8)(x + text_length(say(menu_say[i])) + 3);
	return x;
}

static void draw_bar(void)
{
	const char *name = path[0] ? path + ends_at(path) : say(SAY_NEW);
	u8 i, x, n = text_length(name), on;

	plat_fill(0, 0, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, 1, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, BAR_LINE, G_LINE_TOP, COLS, INK(C_INK, view_small ? C_WHITE : C_CLEAR));
	for (i = 0; i < MENUS; i++) {
		x = menu_x(i);
		on = state == AT_MENU && menu == i;
		if (on)
			plat_fill((u8)(x - 1), BAR_ROW, ' ', (u8)(text_length(say(menu_say[i])) + 2), INK(C_WHITE, C_BLUE));
		ui_text(x, BAR_ROW, say(menu_say[i]), on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
	}
	if (n > 28)
		n = 28;
	plat_put((u8)(COLS - SAFE_X - n), BAR_ROW, name, n, INK(C_BLUE, C_WHITE));
	if (doc_changed)
		plat_fill((u8)(COLS - SAFE_X - 2 - n), BAR_ROW, G_DOT, 1, INK(C_RED, C_WHITE));
}

static void draw_hints(void)
{
	u8 x = 2;

	clear_rows(HINT_ROW, HINT_ROW + 1);
	switch (state) {
	case AT_TEXT:
		x = hint(x, "RUN STOP", say(SAY_MENU));
		x = hint(x, "CTRL S", say(SAY_SAVE));
		if (kind != KIND_PASCAL)
			x = hint(x, "CTRL Z", say(SAY_UNDO));
		if (kind == KIND_PAGE)
			hint(x, "CTRL B", say(SAY_BOLD));
		else if (kind >= KIND_BASIC)
			x = hint(x, "CTRL R", say(SAY_RUN));
		if (kind == KIND_PASCAL)
			hint(x, "CTRL H", say(SAY_HELP));
		return;
	case AT_TUTOR:
		x = hint(x, "RETURN", say(SAY_ASK));
		x = hint(x, "RUN STOP", say(SAY_PROGRAM_BACK));
		hint(x, "CTRL H", say(SAY_CLOSE));
		return;
	case AT_TYPE:
		x = hint(x, "RETURN", say(SAY_READY));
		break;
	default:
		x = hint(x, say(SAY_ARROWS), say(SAY_MOVE));
		x = hint(x, "RETURN", say(SAY_CHOOSE));
	}
	hint(x, "RUN STOP", say(state == AT_HOME ? SAY_LEAVE : SAY_BACK));
}

static void draw_counts(void)                   /* where the caret is, and how much there is */
{
	u8 x;

	clear_rows(TELL_ROW, TELL_ROW + 1);
	ui_text(SAFE_X, TELL_ROW, say(SAY_LINE), INK(C_INK, C_CLEAR));
	x = number((u8)(SAFE_X + 1 + text_length(say(SAY_LINE))), TELL_ROW, line_now, INK(C_INK, C_CLEAR));
	ui_text((u8)(x + 1), TELL_ROW, say(SAY_OF), INK(C_INK, C_CLEAR));
	number((u8)(x + 2 + text_length(say(SAY_OF))), TELL_ROW, doc_lines + 1, INK(C_INK, C_CLEAR));
	if (kind < KIND_BASIC) {
		x = number(30, TELL_ROW, words_now, INK(C_INK, C_CLEAR));
		ui_text((u8)(x + 1), TELL_ROW, say(SAY_WORDS), INK(C_INK, C_CLEAR));
	}
	if (look_now & LOOK_BOLD)
		ui_text(48, TELL_ROW, say(SAY_BOLD), INK(C_BLUE, C_CLEAR));
	if (look_now & LOOK_ITALIC)
		ui_text(58, TELL_ROW, say(SAY_ITALIC), INK(C_BLUE, C_CLEAR));
	if (look_now & LOOK_LINE)
		ui_text(68, TELL_ROW, say(SAY_UNDERLINE), INK(C_BLUE, C_CLEAR));
}

static void count(void)
{
	line_now = doc_line_number(caret);
	if (kind < KIND_BASIC)
		words_now = doc_words();
	counted = 1;
	draw_counts();
}

static void tell(u8 what, u8 colour)            /* for some seconds, in place of the counts */
{
	clear_rows(TELL_ROW, TELL_ROW + 1);
	ui_text(SAFE_X, TELL_ROW, say(what), INK(colour, C_CLEAR));
	notice = 4 * TICKS_A_SECOND;
}

static void uncover(void)                       /* the paper again, where a box was */
{
	u8 y;

	if (view_small)
		for (y = SHEET_Y_SMALL; y < SHEET_Y_SMALL + SHEET_HIGH_SMALL; y++)
			plat_fill(0, y, ' ', COLS, INK(C_INK, C_WHITE));
	else
		clear_rows(3, TELL_ROW);
	if (view_beside)
		tutor(TUTOR_DRAW, state == AT_TUTOR, language);
}

static __noinline void show_all(u8 now)
{
	state = now;
	uncover();
	draw_bar();
	draw_hints();
	view_draw();
	count();
}

static void to_text(void)
{
	show_all(AT_TEXT);
}

/* ---- menus ---- */
static u8 can(u8 command)
{
	switch (command) {
	case C_BOLD:
	case C_ITALIC:
	case C_UNDERLINE:
		return kind == KIND_PAGE;
	case C_SIZE:
		return kind != KIND_PAGE && !view_beside;
	case C_TUTOR:
		return kind == KIND_PASCAL;
	case C_TYPING:
		return kind != KIND_BASIC;              /* SuperBASIC has no such letters */
	case C_MAKE:
		return kind == KIND_PASCAL && path[0];
	case C_RUN:
		return kind >= KIND_BASIC;
	case C_CUT:
	case C_COPY:
		return anchor != NOWHERE;
	case C_PASTE:
		return clip_length != 0;
	}
	return 1;
}

static void draw_menu_row(u8 i)
{
	u8 command = (u8)(menu_from[menu] + i), x = (u8)(menu_x(menu) - 1), y = MENU_ROW(BAR_LINE, i), on = menu_at == i, ink = C_INK, key;

	if (!can(command))
		ink = C_SHADOW;
	else if (on)
		ink = C_WHITE;
	ui_choice(x, BAR_LINE, menu_wide, i, (u8)(menu_from[menu + 1] - menu_from[menu]), on);
	ui_text((u8)(x + 2), y, say(command_say[command]), INK(ink, on ? C_BLUE : C_WHITE));
	key = (u8)command_key[command];
	if (key) {
		ui_text((u8)(x + menu_wide - 8), y, "CTRL", INK(ink, on ? C_BLUE : C_WHITE));
		plat_fill((u8)(x + menu_wide - 3), y, key, 1, INK(ink, on ? C_BLUE : C_WHITE));
	}
}

static void draw_menu(void)
{
	u8 many = (u8)(menu_from[menu + 1] - menu_from[menu]), x = (u8)(menu_x(menu) - 1), i, n;

	menu_wide = 0;
	for (i = menu_from[menu]; i < menu_from[menu + 1]; i++) {
		n = (u8)(text_length(say(command_say[i])) + (command_key[i] ? 12 : 4));
		if (n > menu_wide)
			menu_wide = n;
	}

	uncover();
	if (view_small)
		view_draw();
	draw_bar();
	ui_box(x, BAR_LINE, menu_wide, MENU_HEIGHT(many), C_WHITE);
	ui_shadow(x, BAR_LINE, menu_wide, MENU_HEIGHT(many));
	for (i = 0; i < many; i++)
		draw_menu_row(i);
	draw_menu_row(menu_at);                         /* last: its bar reaches over its neighbours */
}

static __noinline void menu_step(u8 up)         /* to the next that can be chosen, if there is one */
{
	u8 many = (u8)(menu_from[menu + 1] - menu_from[menu]), tries = many;

	while (tries) {
		tries--;
		if (up)
			menu_at = menu_at ? (u8)(menu_at - 1) : (u8)(many - 1);
		else {
			menu_at++;
			if (menu_at >= many)
				menu_at = 0;
		}
		if (can((u8)(menu_from[menu] + menu_at)))
			return;
	}
}

static void menu_first(void)
{
	menu_at = 0;
	if (!can(menu_from[menu]))
		menu_step(0);
}

static void open_menu(void)
{
	state = AT_MENU;
	menu_first();
	draw_menu();
	draw_hints();
}

/* ---- questions ---- */
static void draw_answer(u8 i)
{
	u8 y = (u8)(22 + i * 3), on = answer_at == i;

	plat_fill(12, y, ' ', 56, on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
	ui_text(14, y, say(answers[i]), on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
}

static void question(u8 what, u8 rows_)
{
	uncover();
	ui_box(10, 16, 60, rows_, C_WHITE);
	ui_shadow(10, 16, 60, rows_);
	ui_text(14, 18, say(what), INK(C_BLUE, C_WHITE));
}

static void choose(u8 which, u8 what, u8 a, u8 b, u8 c, u8 d)
{
	u8 i;

	state = AT_CHOOSE;
	ask = which;
	answers[0] = a;
	answers[1] = b;
	answers[2] = c;
	answers[3] = d;
	answers_many = d ? 4 : 2;
	answer_at = 0;
	question(what, (u8)(answers_many * 3 + 6));
	for (i = 0; i < answers_many; i++)
		draw_answer(i);
	draw_hints();
}

static void draw_typed(void)
{
	plat_fill(14, 22, ' ', ANSWER_MOST + 6, INK(C_INK, C_PALE));
	ui_text(15, 22, answer_text, INK(C_INK, C_PALE));
	plat_fill((u8)(15 + answer_long), 22, G_FULL, 1, INK(C_BLUE, C_PALE));
}

static void ask_words(u8 which, u8 what, const char *first)
{
	state = AT_TYPE;
	ask = which;
	copy_words(answer_text, first);
	answer_long = text_length(answer_text);
	question(what, 9);
	draw_typed();
	draw_hints();
}

/* ---- a text begins ---- */
static void begin(u8 what)
{
	kind = what;
	caret = 0;
	anchor = NOWHERE;
	look_now = typing = notice = still = 0;
	unsaved = 0;
	view_small = kind == KIND_PAGE ? 0 : small_kept;
	view_beside = ran = 0;
	tutor(TUTOR_BEGIN, language, 0);
	icons_off();
	clear_rows(0, ROWS);
	view_open(kind);
	to_text();
}

static void begin_new(u8 what)
{
	path[0] = 0;
	strange = 0;
	doc_empty(what == KIND_PAGE);
	begin(what);
}

static void go_home(void);

static void open_path(const char *from)
{
	u8 what = kind_of(from), found;

	if (what == KINDS)
		what = KIND_TEXT;
	clear_rows(TELL_ROW, TELL_ROW + 1);
	ui_text(SAFE_X, TELL_ROW, say(SAY_READING), INK(C_INK, C_CLEAR));
	found = file_read(from, what);
	clear_rows(TELL_ROW, TELL_ROW + 1);
	if (found) {
		if (state == AT_HOME)
			go_home();
		else
			begin_new(what);
		ui_text(SAFE_X, TELL_ROW, say(found == FILE_NONE ? SAY_E_NONE : found == FILE_LONG ? SAY_E_LONG : SAY_E_READ), INK(C_RED, C_CLEAR));
		notice = 4 * TICKS_A_SECOND;
		return;
	}
	copy_words(path, from);
	strange = file_strange;
	if (what == KIND_BASIC && !strange) {           /* letters that SuperBASIC does not have */
		u16 at = 0;
		u8  n, i;

		while ((n = doc_read(at, 240)) != 0) {
			for (i = 0; i < n; i++)
				if (run[i] >= 192)
					strange = 1;
			at += n;
		}
	}
	copy_words(last_path, from);
	save_settings();
	begin(what);
	if (strange)
		tell(SAY_E_STRANGE, C_RED);
}

/* ---- saving, and what comes after ---- */
static void do_afterwards(void);

static u8 save(void)                            /* it has a name */
{
	if (!file_write(path, kind)) {
		tell(SAY_E_SAVE, C_RED);
		tune(TUNE_WRONG);
		return 0;
	}
	unsaved = 0;
	strange = 0;
	copy_words(last_path, path);
	return 1;
}

static void save_now(void)
{
	if (!path[0] || strange) {
		ask_words(ASK_NAME, SAY_ASK_NAME, "");
		return;
	}
	if (save()) {
		save_settings();
		draw_bar();
		tell(SAY_SAVED, C_GREEN);
	}
}

static void named(void)                         /* the name has been typed */
{
	static const char *const ends[KINDS] = { ".rtf", ".txt", ".bas", ".pas" };
	const char *in = kind >= KIND_BASIC ? "/Projects" : "/Documents";
	u8 n;

	if (!answer_long)
		return;
	plat_make_folder(in);                           /* it may be there */
	copy_words(path, in);
	n = text_length(path);
	path[n++] = '/';
	copy_words(path + n, answer_text);
	if (kind_of(path) != kind)
		copy_words(path + text_length(path), ends[kind]);
	if (plat_open(path)) {
		plat_shut();
		choose(ASK_OVER, SAY_ASK_OVER, SAY_OTHER_NAME, SAY_OVER, 0, 0);
		return;
	}
	to_text();
	if (!save()) {
		path[0] = 0;
		draw_bar();
		return;
	}
	save_settings();
	draw_bar();
	tell(SAY_SAVED, C_GREEN);
	do_afterwards();
}

static void first_save(u8 then)                 /* before something that would lose the text */
{
	afterwards = then;
	if (doc_changed && path[0] && !strange) {
		if (!save())
			return;
	} else if (doc_changed && doc_length) {
		choose(ASK_KEEP, SAY_ASK_KEEP, SAY_KEEP, SAY_THROW, 0, 0);
		return;
	}
	do_afterwards();
}

static void read_folder(void);

static void do_afterwards(void)
{
	u8 what = afterwards;

	afterwards = 0;
	switch (what) {
	case C_NEW:
		choose(ASK_KIND, SAY_ASK_KIND, SAY_NEW_PAGE, SAY_NEW_TEXT, SAY_NEW_BASIC, SAY_NEW_PASCAL);
		break;
	case C_OPEN:
		read_folder();
		break;
	case C_LEAVE:
		save_settings();
		go_home();
		break;
	}
}

/* ---- the files in a folder ---- */
static void add_to_list(const char *name, u8 is_folder)
{
	u8 at, i;

	if (list_many == LIST_MOST || name[0] == '.' || text_length(name) > LIST_NAME)
		return;
	if (!is_folder && kind_of(name) == KINDS)
		return;
	for (at = 0; at < list_many; at++) {            /* folders first, then by the alphabet */
		if (list_folder[at] != is_folder) {
			if (is_folder)
				break;
			continue;
		}
		for (i = 0; name[i] && small((u8)name[i]) == small((u8)list_name[at][i]); i++)
			;
		if (small((u8)name[i]) < small((u8)list_name[at][i]))
			break;
	}
	for (i = list_many; i > at; i--) {
		copy_words(list_name[i], list_name[i - 1]);
		list_folder[i] = list_folder[i - 1];
	}
	copy_words(list_name[at], name);
	list_folder[at] = is_folder;
	list_many++;
}

static void draw_list_row(u8 i)                 /* by its place on the screen */
{
	u8 at = (u8)(list_top + i), y = (u8)(12 + i * 2), on = at == list_at && list_many, colour;

	colour = on ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE);
	plat_fill(12, y, ' ', 56, colour);
	if (at >= list_many)
		return;
	if (list_folder[at])
		plat_fill(14, y, G_MORE, 1, on ? colour : INK(C_BROWN, C_WHITE));
	ui_text(16, y, list_name[at], colour);
}

static void draw_list(void)
{
	u8 i;

	ui_box(10, 7, 60, 38, C_WHITE);
	ui_shadow(10, 7, 60, 38);
	plat_put(14, 9, folder, text_length(folder) > 50 ? 50 : text_length(folder), INK(C_BLUE, C_WHITE));
	for (i = 0; i < LIST_ROWS; i++)
		draw_list_row(i);
	if (!list_many)
		ui_text(16, 14, say(SAY_NOTHING), INK(C_INK, C_WHITE));
}

static void read_folder(void)                   /* the one in "folder" */
{
	char name[NAME_MAX_LEN + 1];
	u32  sectors;
	u8   is_folder;

	list_many = list_at = list_top = 0;
	if (!plat_dir_open(folder)) {
		folder[1] = 0;                          /* from the top, then */
		if (!plat_dir_open(folder))
			goto shown;
	}
	while (plat_dir_next(name, &is_folder, &sectors))
		add_to_list(name, is_folder && kind_of(name) == KINDS);
	plat_dir_close();
shown:
	if (state != AT_LIST) {
		if (state == AT_HOME)
			clear_rows(3, HINT_ROW);
		else
			uncover();
		icons_off();
	}
	state = AT_LIST;
	draw_list();
	draw_hints();
}

static u8 list_from_home;                       /* where to go back to */

static void list_open(void)
{
	char whole[PATH_MAX_LEN];
	u8 n = text_length(folder);

	if (!list_many || n + text_length(list_name[list_at]) + 2 > PATH_MAX_LEN - 2)
		return;
	copy_words(whole, folder);
	if (n > 1)
		whole[n++] = '/';
	copy_words(whole + n, list_name[list_at]);
	if (list_folder[list_at]) {
		copy_words(folder, whole);
		read_folder();
		return;
	}
	if (list_from_home)
		state = AT_HOME;
	open_path(whole);
}

static void list_back(void)                     /* to the folder this one is in, and then out */
{
	u8 n = ends_at(folder);

	if (!folder[1]) {
		if (list_from_home)
			go_home();
		else
			to_text();
		return;
	}
	folder[n > 1 ? n - 1 : 1] = 0;
	read_folder();
}

static void list_key(u8 key)
{
	u8 was = list_at, was_top = list_top;

	if (key == KEY_UP && list_at)
		list_at--;
	else if (key == KEY_DOWN && list_at + 1 < list_many)
		list_at++;
	else if (key == KEY_ENTER) {
		list_open();
		return;
	} else if (key == KEY_BACKSPACE || key == KEY_LEFT) {
		if (folder[1])
			list_back();
		return;
	} else if (key > ' ' && key < 127) {            /* the next one that begins so */
		do
			list_at = list_at + 1 < list_many ? (u8)(list_at + 1) : 0;
		while (list_at != was && small((u8)list_name[list_at][0]) != small(key));
	}
	if (list_at < list_top)
		list_top = list_at;
	if (list_at >= list_top + LIST_ROWS)
		list_top = (u8)(list_at - LIST_ROWS + 1);
	if (list_top != was_top)
		draw_list();
	else if (list_at != was) {
		draw_list_row((u8)(was - list_top));
		draw_list_row((u8)(list_at - list_top));
	}
}

/* ---- the caret ---- */
static void look_here(void)                     /* the next letter looks like the one before it */
{
	look_now = 0;
	if (kind == KIND_PAGE && caret && doc_letter(caret - 1) != NEW_LINE) {
		doc_read(caret - 1, 1);
		look_now = run_look[0] & 7;
	}
}

static void moved(void)                         /* the caret is somewhere else */
{
	typing = 0;
	look_here();
	counted = 0;
}

static void go_to(u16 at)
{
	caret = at;
	view_goal_off();
	moved();
}

static u8 part_of_word(u8 c)
{
	return (small(c) >= 'a' && small(c) <= 'z') || (c >= '0' && c <= '9') || c >= 192;
}

static u16 word_before(u16 at)
{
	while (at && !part_of_word(doc_letter(at - 1)))
		at--;
	while (at && part_of_word(doc_letter(at - 1)))
		at--;
	return at;
}

static u16 word_after(u16 at)
{
	while (at < doc_length && part_of_word(doc_letter(at)))
		at++;
	while (at < doc_length && !part_of_word(doc_letter(at)))
		at++;
	return at;
}

static u8 caret_key(u8 key)                     /* is it one that moves the caret? */
{
	switch (key) {
	case KEY_LEFT:
		if (caret)
			go_to(caret - 1);
		return 1;
	case KEY_RIGHT:
		if (caret < doc_length)
			go_to(caret + 1);
		return 1;
	case KEY_UP:
	case KEY_DOWN:
		view_up(1, key == KEY_UP);
		moved();
		return 1;
	case KEY_HOME:
		view_home();
		go_to(caret);
		return 1;
	case KEY_END:
		view_end();
		go_to(caret);
		return 1;
	case KEY_WITH_CTRL + KEY_LEFT:
		go_to(word_before(caret));
		return 1;
	case KEY_WITH_CTRL + KEY_RIGHT:
		go_to(word_after(caret));
		return 1;
	case KEY_WITH_CTRL + KEY_UP:
	case KEY_WITH_CTRL + KEY_DOWN:
		view_up((u8)(view_rows() - 2), key == KEY_WITH_CTRL + KEY_UP);
		moved();
		return 1;
	case KEY_WITH_CTRL + KEY_HOME:
		go_to(caret ? 0 : doc_length);
		return 1;
	}
	return 0;
}

/* ---- writing ---- */
static void changed(void)
{
	still = 0;
	counted = 0;
	if (!unsaved) {
		unsaved = 1;
		draw_bar();                             /* the red dot */
	}
}

static u8 remove_chosen(void)                   /* 0: nothing was */
{
	u16 from = chosen_from(), to = chosen_to();

	if (anchor == NOWHERE)
		return 0;
	anchor = NOWHERE;
	if (from == to)
		return 0;
	doc_delete(from, to - from);
	caret = from;
	return 1;
}

static u8 typed_letter(u8 key)
{
	if (kind == KIND_BASIC || !board)
		return key;
	return board == BDS ? letter_bds(key) : letter_typed(key, 1);
}

static void put_letters(const u8 *letters, u8 n)
{
	if (!doc_insert(caret, letters, NULL, look_now, n)) {
		tell(SAY_E_FULL, C_RED);
		tune(TUNE_WRONG);
		return;
	}
	caret += n;
}

static void type_letter(u8 letter)
{
	u8 all = 0, one = letter;

	if (!typing || anchor != NOWHERE || (letter != ' ' && caret && doc_letter(caret - 1) == ' '))
		doc_step();
	if (remove_chosen())
		all = 1;
	put_letters(&one, 1);
	typing = 1;
	view_goal_off();
	changed();
	if (all)
		view_draw();
	else
		view_typed();
}

static void new_line(void)
{
	u8 spaces = 0, from[41];

	doc_step();
	remove_chosen();
	from[0] = NEW_LINE;
	if (kind >= KIND_BASIC) {                       /* as far in as this line */
		u16 start = doc_line_start(caret);

		while (spaces < 40 && start + spaces < caret && doc_letter(start + spaces) == ' ') {
			from[spaces + 1] = ' ';
			spaces++;
		}
	}
	put_letters(from, (u8)(spaces + 1));
	typing = 0;
	view_goal_off();
	changed();
	view_draw();
}

static void rub_out(u8 after)                   /* the letter before the caret, or after it */
{
	u8 n = 1;

	if (anchor != NOWHERE && anchor != caret) {
		doc_step();
		remove_chosen();
	} else {
		anchor = NOWHERE;
		if (after ? caret == doc_length : !caret)
			return;
		if (typing != 2)
			doc_step();
		if (!after) {
			if (kind >= KIND_BASIC && caret > 1 && doc_letter(caret - 1) == ' ' && doc_letter(caret - 2) == ' '
			    && ((caret - doc_line_start(caret)) & 1) == 0)
				n = 2;                  /* a step in is two spaces */
			caret -= n;
		}
		doc_delete(caret, n);
		typing = 2;
	}
	look_here();
	view_goal_off();
	changed();
	view_draw();
}

static void tab(void)
{
	doc_step();
	remove_chosen();
	put_letters((const u8 *)"    ", kind >= KIND_BASIC ? 2 : 4);
	typing = 0;
	changed();
	view_draw();
}

static void style(u8 look)
{
	u16 from = chosen_from(), n = chosen_to() - from;

	if (anchor == NOWHERE || !n) {
		look_now ^= look;
		draw_counts();
		return;
	}
	doc_step();
	doc_style(from, n, look, !doc_has_style(from, n, look));
	changed();
	view_draw();
}

static void find_next(void)
{
	u16 at;

	if (!look_for[0]) {
		ask_words(ASK_FIND, SAY_ASK_FIND, "");
		return;
	}
	at = doc_find(caret, look_for);
	if (at == NOWHERE) {
		tell(SAY_NOT_FOUND, C_RED);
		return;
	}
	anchor = at;                                    /* it is chosen: a letter would take its place */
	go_to(at + text_length(look_for));
	view_draw();
}

static void to_line(void)
{
	u16 line = 0, at = 0;
	u8  i;

	for (i = 0; i < answer_long; i++)
		if (answer_text[i] >= '0' && answer_text[i] <= '9' && line < 6000)
			line = line * 10 + (u16)(answer_text[i] - '0');
	if (kind == KIND_BASIC && line > doc_lines + 1)
		line /= 10;                             /* SuperBASIC's "line 120" is the twelfth */
	for (; line > 1 && at < doc_length; line--)
		at = doc_line_end(at) + 1;
	anchor = NOWHERE;
	go_to(at > doc_length ? doc_length : at);
}

/* ---- doing what a menu or a key says ---- */
static void show_line(u16 line, u8 column)
{
	u16 at = 0;

	for (; line > 1 && at < doc_length; line--)
		at = doc_line_end(at) + 1;
	anchor = NOWHERE;
	go_to(at + column > doc_length ? doc_length : at + column);
}

/* ---- a program runs ---- */
static void to_trouble(void)                    /* where it is, and what it is */
{
	show_line(run_line, run_column);
	to_text();
	clear_rows(TELL_ROW, TELL_ROW + 1);
	run_tell(SAFE_X, TELL_ROW, INK(C_RED, C_CLEAR));
	notice = LASTING;
}

static void make_it(void)               /* /Applications/My programs/Stars/Stars.pgz of stars.pas */
{
	static const char folder[] = "/Applications/My programs/";
	char *to = made_path;
	const char *name = path + ends_at(path);
	u8 i, n = text_length(name) - 4, twice;

	if (n > 16)
		n = 16;
	copy_words(to, folder);
	to += sizeof(folder) - 1;
	for (twice = 0; twice < 2; twice++) {
		for (i = 0; i < n; i++)
			*to++ = i || name[i] < 'a' || name[i] > 'z' ? name[i] : name[i] - 32;
		*to++ = twice ? '.' : '/';
	}
	copy_words(to, "pgz");
	tell(SAY_READING, C_BLUE);
	if (run_make(made_path) == RUN_WELL) {
		tell(SAY_MADE, C_BLUE);
		return;
	}
	clear_rows(TELL_ROW, TELL_ROW + 1);
	run_tell(SAFE_X, TELL_ROW, INK(C_RED, C_CLEAR));
	notice = LASTING;
}

static void run_it(u8 make)
{
	u8 x;

	if (kind != KIND_PASCAL) {
		tell(SAY_SOON, C_BLUE);
		return;
	}
	if (path[0] && doc_changed && !strange) {       /* before anything can go wrong */
		if (!save())
			return;
		draw_bar();
	}
	if (run_kept != language + 1)
		tell(SAY_READING, C_BLUE);
	ran = path[0] ? run_compile((u8)(language + 1), path, ends_at(path)) : run_compile((u8)(language + 1), "/Projects/", 10);
	if (ran == RUN_NO_PASCAL) {
		tell(SAY_NO_PASCAL, C_RED);
		return;
	}
	if (ran == RUN_MISTAKE) {
		tune(TUNE_WRONG);
		if (run_over)
			run_back();
		to_trouble();
		return;
	}
	if (make) {
		if (run_over) {
			run_back();
			to_text();
		}
		make_it();
		return;
	}
	view_caret(0);
	ran = run_compiled();
	state = AT_RAN;
	plat_fill(0, 28, ' ', COLS, RAN_PAPER);
	if (ran == RUN_BROKE) {
		ui_text(SAFE_X, 28, say(SAY_LINE), RAN_TELL);
		x = number((u8)(SAFE_X + 1 + text_length(say(SAY_LINE))), 28, run_line, RAN_TELL);
		plat_fill(x, 28, ':', 1, RAN_TELL);
		run_tell((u8)(x + 2), 28, RAN_TELL);
		return;
	}
	x = ran == RUN_WELL ? SAY_ENDED : SAY_STOPPED;
	ui_text(SAFE_X, 28, say(x), RAN_TELL);
	ui_text((u8)(SAFE_X + 2 + text_length(say(x))), 28, say(SAY_ANY_KEY), RAN_PAPER);
}

static void after_run(void)
{
	run_back();
	if (ran == RUN_BROKE)
		to_trouble();
	else
		to_text();
}

static void tutor_panel(void)                   /* it comes, gets the keys, or goes */
{
	if (view_beside && state == AT_TUTOR) {
		view_beside = 0;
		view_small = small_kept;
		view_open(kind);
		to_text();
		return;
	}
	if (!view_beside) {
		view_beside = view_small = 1;
		view_open(kind);
	}
	show_all(AT_TUTOR);
	view_caret(0);
}

static void tutor_key(u8 key)
{
	if (key == KEY_CTRL + 'H' - 64) {
		tutor_panel();
		return;
	}
	if (key >= ' ' && key < 127) {
		key = typed_letter(key);
		if (key)
			tutor(TUTOR_LETTER, key, 0);
		return;
	}
	if (ran != RUN_MISTAKE && ran != RUN_BROKE)
		run_line = 0;
	tutor(TUTOR_MISTAKE, (u8)run_line, (u8)(run_line >> 8));
	tutor(TUTOR_KEY, key, 0);
}

static void act(u8 command)
{
	u16 at;

	if (!can(command))
		return;
	switch (command) {
	case C_NEW:
	case C_LEAVE:
		first_save(command);
		break;
	case C_OPEN:
		list_from_home = 0;
		first_save(command);
		break;
	case C_SAVE:
		afterwards = 0;
		save_now();
		break;
	case C_SAVE_AS:
		afterwards = 0;
		ask_words(ASK_NAME, SAY_ASK_NAME, "");
		break;
	case C_UNDO:
		at = doc_undo();
		anchor = NOWHERE;
		if (at != NOWHERE) {
			go_to(at);
			changed();
		}
		view_draw();
		break;
	case C_CUT:
	case C_COPY:
		clip_copy(chosen_from(), chosen_to() - chosen_from());
		if (command == C_CUT) {
			doc_step();
			remove_chosen();
			moved();
			changed();
		}
		view_draw();
		break;
	case C_PASTE:
		doc_step();
		remove_chosen();
		at = doc_length;
		if (!clip_paste(caret))
			tell(SAY_E_FULL, C_RED);
		go_to(caret + (doc_length - at));
		changed();
		view_draw();
		break;
	case C_ALL:
		anchor = 0;
		go_to(doc_length);
		view_draw();
		break;
	case C_FIND:
		ask_words(ASK_FIND, SAY_ASK_FIND, look_for);
		break;
	case C_FIND_NEXT:
		find_next();
		break;
	case C_TO_LINE:
		ask_words(ASK_LINE, SAY_ASK_LINE, "");
		break;
	case C_BOLD:
		style(LOOK_BOLD);
		break;
	case C_ITALIC:
		style(LOOK_ITALIC);
		break;
	case C_UNDERLINE:
		style(LOOK_LINE);
		break;
	case C_SIZE:
		small_kept ^= 1;
		view_small = small_kept;
		view_open(kind);
		to_text();
		break;
	case C_TYPING:
		board = board == BDS ? ABC : (u8)(board + 1);
		tell((u8)(SAY_IN_ABC + board), C_BLUE);
		break;
	case C_LANGUAGE:
		language = language + 1 == LANGUAGES ? 0 : (u8)(language + 1);
		to_text();
		break;
	case C_RUN:
	case C_MAKE:
		run_it(command == C_MAKE);
		break;
	case C_TUTOR:
		tutor_panel();
		break;
	}
}

static u8 command_of(u8 key)                    /* CTRL and a letter */
{
	u8 i;

	if (key == KEY_F1 + 2)                          /* F3 and F5, as in the design */
		return C_SAVE;
	if (key == KEY_F1 + 4)
		return C_RUN;
	if (key <= KEY_CTRL || key > KEY_CTRL + 26)
		return 0;
	for (i = 1; i < COMMANDS; i++)
		if (command_key[i] == (char)(key - KEY_CTRL + 64))
			return i;
	return 0;
}

static void text_key(u8 key)
{
	u8 command = command_of(key), letter;

	blink = 0;
	if (command) {
		act(command);
		return;
	}
	if (key >= KEY_SHIFTED && key < KEY_SHIFTED + 32) {     /* SHIFT and an arrow: from here on it is chosen */
		if (anchor == NOWHERE)
			anchor = caret;
		if (caret_key((u8)(key - KEY_SHIFTED)))
			view_draw();
		return;
	}
	if (caret_key(key)) {
		if (anchor != NOWHERE) {
			anchor = NOWHERE;
			view_draw();
			return;
		}
		view_moved();
		return;
	}
	if (key == KEY_ENTER)
		new_line();
	else if (key == KEY_BACKSPACE)
		rub_out(0);
	else if (key == KEY_DELETE)
		rub_out(1);
	else if (key == KEY_TAB)
		tab();
	else if (key >= ' ' && key < 127) {
		letter = typed_letter(key);
		if (letter)
			type_letter(letter);
	}
}

/* ---- the first screen ---- */
static void draw_home_row(u8 i)
{
	static const u8 label[ROWS_HOME] = {
		SAY_GO_ON, SAY_NEW_PAGE, SAY_NEW_TEXT, SAY_NEW_BASIC, SAY_NEW_PASCAL, SAY_OPEN_ONE, SAY_LANGUAGE
	};
	const char *words = NULL;

	if (i == ROW_GO_ON)
		words = last_path[0] ? last_path + ends_at(last_path) : "-";
	else if (i == ROW_LANGUAGE)
		words = say(SAY_NAME);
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
	sheet_close();
	doc_empty(0);
	path[0] = 0;
	state = AT_HOME;
	row = last_path[0] ? ROW_GO_ON : ROW_PAGE;
	clear_rows(3, ROWS);
	icons_off();
	title_bar(say(SAY_TITLE));
	plat_icon(1, ICON_PAGE, 29, 7, ON_GROUND);
	plat_icon(2, ICON_BASIC, 37, 7, ON_GROUND);
	plat_icon(3, ICON_TERMINAL, 45, 7, ON_GROUND);
	menu_box(ROWS_HOME);
	draw_home_rows();
	draw_hints();
}

static void home_key(u8 key)
{
	u8 was = row;

	if (row == ROW_LANGUAGE && (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_ENTER)) {
		language = language + 1 == LANGUAGES ? 0 : (u8)(language + 1);
		title_bar(say(SAY_TITLE));
		draw_home_rows();
		draw_hints();
	} else if (key == KEY_ENTER)
		switch (row) {
		case ROW_GO_ON:
			if (last_path[0]) {
				copy_words(path, last_path);
				open_path(path);
			}
			break;
		case ROW_OPEN:
			list_from_home = 1;
			read_folder();
			break;
		default:
			begin_new((u8)(row - ROW_PAGE));
		}
	else {
		row = menu_move(row, ROWS_HOME, key);
		if (row != was) {
			draw_home_row(was);
			draw_home_row(row);
		}
	}
}

/* ---- the other keys ---- */
static void menu_key(u8 key)
{
	u8 was = menu_at;

	switch (key) {
	case KEY_LEFT:
	case KEY_RIGHT:
		menu = key == KEY_LEFT ? (menu ? (u8)(menu - 1) : MENUS - 1) : (menu + 1 == MENUS ? 0 : (u8)(menu + 1));
		menu_first();
		draw_menu();
		return;
	case KEY_UP:
		menu_step(1);
		break;
	case KEY_DOWN:
		menu_step(0);
		break;
	case KEY_ENTER:
		if (!can((u8)(menu_from[menu] + menu_at)))
			return;
		to_text();
		act((u8)(menu_from[menu] + menu_at));
		return;
	}
	draw_menu_row(was);
	draw_menu_row(menu_at);
}

static void answered(void)                      /* one of the answers was chosen */
{
	u8 then = afterwards;

	switch (ask) {
	case ASK_KIND:
		begin_new(answer_at);
		break;
	case ASK_KEEP:
		if (answer_at) {
			doc_changed = 0;
			do_afterwards();
		} else {
			ask_words(ASK_NAME, SAY_ASK_NAME, "");
			afterwards = then;
		}
		break;
	case ASK_OVER:
		if (!answer_at) {
			ask_words(ASK_NAME, SAY_ASK_NAME, answer_text);
			break;
		}
		to_text();
		if (save()) {
			save_settings();
			draw_bar();
			tell(SAY_SAVED, C_GREEN);
			do_afterwards();
		}
		break;
	}
}

static void type_key(u8 key)
{
	if (key == KEY_BACKSPACE) {
		if (answer_long)
			answer_text[--answer_long] = 0;
		draw_typed();
	} else if (key == KEY_ENTER) {
		if (ask == ASK_NAME) {
			named();
			return;
		}
		to_text();
		if (ask == ASK_LINE) {
			to_line();
			view_draw();
			count();
			return;
		}
		copy_words(look_for, answer_text);
		if (look_for[0])
			find_next();
	} else if (key >= ' ' && key < 127 && answer_long < ANSWER_MOST) {
		if (ask == ASK_NAME && (key == '/' || key == '\\' || key == ':' || key == '*' || key == '?' || key == '"' || key == '<' || key == '>'
		    || key == '|' || key == '~' || (key == ' ' && !answer_long) || (key == '.' && !answer_long)))
			return;                         /* a card does not take them in a name */
		answer_text[answer_long++] = ask == ASK_FIND ? (char)typed_letter(key) : (char)key;
		answer_text[answer_long] = 0;
		draw_typed();
	}
}

static void choose_key(u8 key)
{
	u8 was = answer_at;

	if (key == KEY_ENTER) {
		answered();
		return;
	}
	answer_at = menu_move(answer_at, answers_many, key);
	draw_answer(was);
	draw_answer(answer_at);
}

/* ---- what the machine calls ---- */
u8 prog_key(u8 key)
{
	still = 0;
	if (state == AT_RAN) {
		after_run();
		return KIT_STAY;
	}
	if (notice == LASTING)
		notice = 8 * TICKS_A_SECOND;            /* while it is put right */
	if (leaves(key)) {
		switch (state) {
		case AT_HOME:
			return KIT_LEAVE;
		case AT_TEXT:
			menu = 0;
			open_menu();
			break;
		case AT_LIST:
			list_back();
			break;
		default:
			afterwards = 0;
			to_text();
		}
		return KIT_STAY;
	}
	switch (state) {
	case AT_HOME:
		home_key(key);
		break;
	case AT_TEXT:
		text_key(key);
		break;
	case AT_MENU:
		menu_key(key);
		break;
	case AT_CHOOSE:
		choose_key(key);
		break;
	case AT_TYPE:
		type_key(key);
		break;
	case AT_LIST:
		list_key(key);
		break;
	case AT_TUTOR:
		tutor_key(key);
		break;
	}
	return KIT_STAY;
}

void prog_tick(void)
{
	if (view_beside && (state == AT_TEXT || state == AT_TUTOR))
		tutor(TUTOR_TICK, 0, 0);
	if (state != AT_TEXT)
		return;
	if (still < 250)
		still++;
	if (unsaved && unsaved < 60000u)
		unsaved++;
	blink++;
	if ((blink & 7) == 0)
		view_caret((u8)!(blink & 8));
	if (notice) {
		if (notice != LASTING)
			notice--;
		if (!notice)
			counted = 0;
		return;
	}
	if (!counted && still >= 5)
		count();
	if (unsaved > 45 * TICKS_A_SECOND && still > 3 * TICKS_A_SECOND && doc_changed && path[0] && !strange) {
		if (save()) {                           /* it saves by itself */
			draw_bar();
			tell(SAY_SAVED, C_GREEN);
		} else
			unsaved = 1;
	}
}

void prog_start(const char *home, u16 seed)
{
	(void)home;
	chance_from(seed);
	small_kept = 1;
	language = board = answer_long = afterwards = 0;
	path[0] = last_path[0] = look_for[0] = 0;
	clip_length = 0;
	copy_words(folder, "/");
	load_settings();
	doc_empty(0);
	go_home();
	if (kit_told[0]) {                              /* Forge was asked to open a file */
		copy_words(path, kit_told);
		open_path(path);
	}
}
