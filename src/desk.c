#include "desk.h"
#include "gen_assets.h"
#include "names.h"
#include "ui.h"

#include <stddef.h>

/* ---- where things are, in character cells ---- */
#define BAR_ROW         2       /* a television can hide two rows at the top and at the bottom, and three letters at the sides */
#define BAR_ROWS        3
#define CLOCK_X         71
#define NAME_END        69      /* who is here: the name, up to this column */

#define WIN_HOME_X      4       /* where the window is at first; it can be moved */
#define WIN_HOME_Y      20
#define WIN_WIDTH       58
#define WIN_HEIGHT      26
#define WIN_ACROSS      4
#define WIN_SHOWN       8       /* two rows of four */
#define WIN_ICON_X      (win_x + 5)
#define WIN_ICON_Y      (win_y + 4)
#define WIN_PITCH_X     14
#define WIN_PITCH_Y     10
#define WIN_FOOT_Y      (win_y + WIN_HEIGHT - 2)
#define WIN_X_MAX       (COLS - WIN_WIDTH - 1)
#define WIN_Y_MAX       (HINT_ROW - WIN_HEIGHT - 1)

#define DRIVE_X         67
#define DRIVE_Y         6
#define SHOWN_Y         18      /* the picture of the program that is chosen in a menu */
#define HINT_ROW        57
#define ICON_CELLS      6


#define WHO_X           10      /* the box that asks */
#define WHO_Y           12
#define WHO_WIDTH       60
#define WHO_HEIGHT      32
#define WHO_ICON_X(i)   ((u8)(WHO_X + 6 + (i) % 4 * 14))
#define WHO_ICON_Y(i)   ((u8)(WHO_Y + 6 + (i) / 4 * 11))

#define SLOT_WHO        0       /* which icon slots each of them has: the first are in front */
#define SLOT_WIN        8
#define SLOT_DRIVE      16
#define SLOT_SHOWN      17

/* ---- what the keys go to ---- */
#define ZONE_WINDOW     0
#define ZONE_DRIVE      1

/* ---- menus ---- */
#define MENU_NONE       0xff
#define MENU_K2         0       /* these are in the bar, from left to right */
#define MENU_GAMES      1
#define MENU_APPS       2
#define MENU_FILE       3
#define MENU_VIEW       4
#define BAR_MENUS       5
#define MENU_SYSTEM     5
#define MENU_GROUP      6       /* and up: a folder of programs */

#define CMD_RULE        0       /* a line, not a choice */
#define CMD_LATER       1       /* shown, but not there yet */
#define CMD_ABOUT       2
#define CMD_RESTART     3
#define CMD_BASIC       4
#define CMD_CARD        5
#define CMD_OPEN        6
#define CMD_UP          7
#define CMD_CLOSE       8
#define CMD_AGAIN       9
#define CMD_MOVE        10
#define CMD_DRIVE       11
#define CMD_WHO         12
#define CMD_MENU        0x40    /* + the menu it opens */
#define CMD_APP         0x80    /* + which program */

#define ITEMS_MAX       ((ROWS - 6) / 2)        /* what fits on the screen */
#define DEEPEST         3

struct item
{
	const char *words, *keys;
	u8          command;
};

struct menu
{
	u8          which, x, y, width, count, chosen;
	struct item item[ITEMS_MAX];
};

/* The large tables have memory of their own on the K2, and do not start as zero there. */
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static struct listing files;
static struct apps    programs;
static struct menu    open_menu[DEEPEST];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u8   depth;                      /* menus open; 0 = none */
static char folder[PATH_MAX_LEN];       /* what the window shows */
static char run_path[PATH_MAX_LEN], told_path[PATH_MAX_LEN];   /* the program, and a file for it to open */
static u8   window_open, card_in;
static u8   win_x = WIN_HOME_X, win_y = WIN_HOME_Y;
static u8   moving;                     /* the arrow keys move the window */
static u8   held, held_x, held_y;       /* the mouse has the title bar, this far from its corner */
static u8   zone, chosen[2], first;     /* first: the first entry in the window */
static u8   clock_hours = 0xff, clock_minutes;
static const char *box_title, *box_line[3];
static char box_words[36];
static u8   after_box;                  /* what the machine must do when the box is closed */

#define WHO_OFF         0
#define WHO_PICK        1               /* choose yourself, or New */
#define WHO_TYPE        2               /* a new name */
#define WHO_FACE        3               /* and its picture */
#define WHO_SURE        4               /* off the list? */
static struct kids known;
static u8   kids_state, who, who_at, who_length;
static char who_name[KID_LETTERS + 1];

static const char *const bar_words[BAR_MENUS] = { "K2", "Games", "Applications", "File", "View" };
static const u8 bar_x[BAR_MENUS] = { 2, 15, 23, 38, 45 };   /* the running program's name is after K2 */

/* ---- drawing ---- */
static void draw_clock(void)
{
	char words[6];

	if (clock_hours > 23)
		return;
	words[0] = (char)('0' + clock_hours / 10);
	words[1] = (char)('0' + clock_hours % 10);
	words[2] = ':';
	words[3] = (char)('0' + clock_minutes / 10);
	words[4] = (char)('0' + clock_minutes % 10);
	words[5] = 0;
	ui_text(CLOCK_X, BAR_ROW, words, INK(C_INK, C_WHITE));
}

static const char *here(void)
{
	return known.now == KID_NONE ? "Who is here?" : known.kid[known.now].name;
}

static u8 name_x(void)
{
	return (u8)(NAME_END - text_length(here()));
}

static void draw_bar(void)
{
	u8 i, x, width, open;

	plat_fill(0, 0, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, 1, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, 2, ' ', COLS, INK(C_INK, C_WHITE));
	plat_fill(0, BAR_ROWS, G_LINE_TOP, COLS, INK(C_INK, C_CLEAR));
	for (i = 0; i < BAR_MENUS; i++) {
		open = depth && open_menu[0].which == i;
		x = bar_x[i];
		width = (u8)(text_length(bar_words[i]) + 2);
		if (open) {
			plat_fill(x, 0, ' ', width, INK(C_WHITE, C_BLUE));
			plat_fill(x, 1, ' ', width, INK(C_WHITE, C_BLUE));
			plat_fill(x, 2, ' ', width, INK(C_WHITE, C_BLUE));
		}
		ui_text((u8)(x + 1), BAR_ROW, bar_words[i], open ? INK(C_WHITE, C_BLUE) : INK(C_INK, C_WHITE));
	}
	ui_text(7, BAR_ROW, "Desktop", INK(C_BLUE, C_WHITE));
	ui_text(name_x(), BAR_ROW, here(), INK(C_BLUE, C_WHITE));
	draw_clock();
}

static void icon_label(u8 x, u8 y, const char *name, u8 is_chosen, u8 paper)
{
	char words[14];

	shorten(words, name, 13);
	if (is_chosen)
		ui_label((u8)(x + 3), y, words, C_BLUE, C_WHITE, paper);
	else
		ui_label((u8)(x + 3), y, words, C_WHITE, C_INK, paper);
}

static u8 app_icon(const char *name)
{
	static const char *const names[] = {
		"Piano Coach", "Coach", "Spelling B", "Xenon 2", "Chess", "Drafts", "Turtle", "Four in a Row", "Memory", "Paint", "Sums", "Typing", "Editor",
		"Gods", "Prince of Persia", "Pascal", "Wi-Fi Test", "Update Forge"
	};
	static const u8 icons[] = {
		ICON_PIANO, ICON_PIANO, ICON_FACE_BEE, ICON_FACE_ROCKET, ICON_BLACK_KNIGHT, ICON_RED_MAN, ICON_TURTLE_4, ICON_APP_FOUR, ICON_APP_CARDS,
		ICON_APP_PALETTE, ICON_APP_SUMS, ICON_APP_KEYS, ICON_PAGE,
		ICON_APP_TEMPLE, ICON_APP_HOURGLASS, ICON_APP_CODE, ICON_TERMINAL, ICON_FLOPPY
	};
	u8 i;

	for (i = 0; i < sizeof(icons); i++)
		if (same_name(name, names[i]))
			return icons[i];
	return ICON_APP;
}

static void draw_entry(u8 i)            /* one of the window's, by its place in the listing */
{
	u8 at = (u8)(i - first), x, y, icon;

	x = (u8)(WIN_ICON_X + at % WIN_ACROSS * WIN_PITCH_X);
	y = (u8)(WIN_ICON_Y + at / WIN_ACROSS * WIN_PITCH_Y);
	switch (files.kind[i]) {
	case KIND_FOLDER:       icon = ICON_FOLDER; break;
	case KIND_PROGRAM:      icon = ICON_APP; break;
	case KIND_TEXT:         icon = ICON_PAGE; break;
	default:                icon = ICON_FILE; break;
	}
	plat_icon((u8)(SLOT_WIN + at), icon, x, y, ON_WHITE);
	icon_label(x, (u8)(y + ICON_CELLS + 1), list_name(&files, i), zone == ZONE_WINDOW && chosen[ZONE_WINDOW] == i, C_WHITE);
}

/* An icon shows where the paper is clear.  To its right is white drawn as letters: where clear paper
 * meets opaque, the K2 shows a dot of the ground, but letters cover it. */
static void clear_for_icon(u8 x, u8 y)
{
	u8 i;

	for (i = 0; i < ICON_CELLS; i++) {
		plat_fill(x, (u8)(y + i), ' ', ICON_CELLS, INK(C_INK, C_CLEAR));
		plat_fill((u8)(x + ICON_CELLS), (u8)(y + i), G_FULL, 1, INK(C_WHITE, C_CLEAR));
	}
}

static void draw_foot(void)             /* the whole name of what is chosen, and its size */
{
	char words[16];
	u8   i = chosen[ZONE_WINDOW], n, foot = (u8)WIN_FOOT_Y;

	plat_fill((u8)(win_x + 1), foot, ' ', WIN_WIDTH - 2, INK(C_INK, C_WHITE));
	if (!files.count) {
		ui_text((u8)(win_x + 2), foot, card_in ? "Nothing here yet" : "There is no card", INK(C_DIM, C_WHITE));
		return;
	}
	if (zone == ZONE_WINDOW) {
		ui_text((u8)(win_x + 2), foot, list_name(&files, i), INK(C_INK, C_WHITE));
		if (files.kind[i] != KIND_FOLDER) {
			n = size_words(words, files.sectors[i]);
			ui_text((u8)(win_x + WIN_WIDTH - 5 - n), foot, words, INK(C_DIM, C_WHITE));
		}
	}
	if (first)
		plat_fill((u8)(win_x + WIN_WIDTH - 4), foot, G_UP, 1, INK(C_BLUE, C_WHITE));
	if (first + WIN_SHOWN < files.count)
		plat_fill((u8)(win_x + WIN_WIDTH - 3), foot, G_DOWN, 1, INK(C_BLUE, C_WHITE));
}

static void draw_inside(void)
{
	u8 i, at, x, y;

	for (i = (u8)(win_y + 3); i < win_y + WIN_HEIGHT - 3; i++)
		plat_fill((u8)(win_x + 1), i, ' ', WIN_WIDTH - 2, INK(C_INK, C_WHITE));
	for (at = 0; at < WIN_SHOWN; at++) {
		i = (u8)(first + at);
		if (i >= files.count) {
			plat_icon_off((u8)(SLOT_WIN + at));
			continue;
		}
		x = (u8)(WIN_ICON_X + at % WIN_ACROSS * WIN_PITCH_X);
		y = (u8)(WIN_ICON_Y + at / WIN_ACROSS * WIN_PITCH_Y);
		clear_for_icon(x, y);
		draw_entry(i);
	}
	draw_foot();
}

static void draw_window(void)
{
	char words[34];
	u8   i, n;

	if (!window_open) {
		for (i = 0; i < WIN_SHOWN; i++)
			plat_icon_off((u8)(SLOT_WIN + i));
		return;
	}
	ui_box(win_x, win_y, WIN_WIDTH, WIN_HEIGHT, C_WHITE);
	ui_shadow(win_x, win_y, WIN_WIDTH, WIN_HEIGHT);
	plat_fill((u8)(win_x + 1), win_y, G_LINE_TOP, WIN_WIDTH - 2, INK(C_INK, C_PALE));
	plat_fill(win_x, win_y, G_TOP_LEFT, 1, INK(C_INK, C_PALE));
	plat_fill((u8)(win_x + WIN_WIDTH - 1), win_y, G_TOP_RIGHT, 1, INK(C_INK, C_PALE));
	plat_fill(win_x, (u8)(win_y + 1), G_LINE_LEFT, 1, INK(C_INK, C_PALE));
	plat_fill((u8)(win_x + 1), (u8)(win_y + 1), ' ', WIN_WIDTH - 2, INK(C_INK, C_PALE));
	plat_fill((u8)(win_x + WIN_WIDTH - 1), (u8)(win_y + 1), G_LINE_RIGHT, 1, INK(C_INK, C_PALE));
	plat_fill(win_x, (u8)(win_y + 2), G_BOTTOM_LEFT, 1, INK(C_INK, C_PALE));
	plat_fill((u8)(win_x + 1), (u8)(win_y + 2), G_LINE_BOTTOM, WIN_WIDTH - 2, INK(C_INK, C_PALE));
	plat_fill((u8)(win_x + WIN_WIDTH - 1), (u8)(win_y + 2), G_BOTTOM_RIGHT, 1, INK(C_INK, C_PALE));

	plat_fill((u8)(win_x + 2), (u8)(win_y + 1), G_CLOSE, 1, INK(C_INK, C_PALE));
	words[0] = 'C';
	words[1] = ':';
	n = text_length(folder);
	if (n <= 30)
		shorten(words + 2, folder, 31);
	else {                                          /* the end of a long path says more than its start */
		words[2] = '~';
		shorten(words + 3, folder + (n - 29), 30);
	}
	ui_text((u8)(win_x + 5), (u8)(win_y + 1), words, INK(C_INK, C_PALE));
	if (plat_free_kb()) {
		n = free_words(words, plat_free_kb());
		ui_text((u8)(win_x + WIN_WIDTH - 2 - n), (u8)(win_y + 1), words, INK(C_INK, C_PALE));
	}
	ui_rule(win_x, (u8)(WIN_FOOT_Y - 1), WIN_WIDTH, C_WHITE);
	draw_inside();
}

/* The picture and the name of the program that is chosen in a menu, on the desktop.  Not beside a window: it may lie there. */
static void draw_shown(void)
{
	const struct menu *m = &open_menu[depth ? depth - 1 : 0];
	const char *name;
	u8 i, what = depth && !window_open && !who && !box_title && m->chosen != MENU_NONE ? m->item[m->chosen].command : CMD_LATER;

	if (!window_open)
		for (i = SHOWN_Y + ICON_CELLS; i < SHOWN_Y + ICON_CELLS + 3; i++)
			plat_fill(DRIVE_X - 5, i, ' ', COLS - DRIVE_X + 5, INK(C_INK, C_CLEAR));
	if (!(what & CMD_APP) && what != CMD_BASIC) {
		plat_icon_off(SLOT_SHOWN);
		return;
	}
	name = what == CMD_BASIC ? "SuperBASIC" : programs.app[what - CMD_APP].name;
	plat_icon(SLOT_SHOWN, what == CMD_BASIC ? ICON_BASIC : app_icon(name), DRIVE_X, SHOWN_Y, ON_GROUND);
	icon_label(DRIVE_X, SHOWN_Y + ICON_CELLS + 1, name, 0, C_CLEAR);
}

static void draw_drives(void)
{
	plat_icon(SLOT_DRIVE, ICON_CARD, DRIVE_X, DRIVE_Y, ON_GROUND);
	icon_label(DRIVE_X, DRIVE_Y + ICON_CELLS + 1, card_in ? "C: SD card" : "No card", zone == ZONE_DRIVE && !depth, C_CLEAR);
}

static void draw_typed(void)
{
	plat_fill(WHO_X + 22, WHO_Y + 14, ' ', KID_LETTERS + 1, INK(C_INK, C_WHITE));
	ui_text(WHO_X + 22, WHO_Y + 14, who_name, INK(C_INK, C_WHITE));
	plat_fill((u8)(WHO_X + 22 + who_length), WHO_Y + 14, G_FULL, 1, INK(C_BLUE, C_WHITE));
}

/* The box that asks who is here, in one of its four forms. */
static void draw_who(void)
{
	static const char *const title[5] = { "", "Who is here?", "What is your name?", "Choose a picture", "Off the list?" };
	u8 i, x, y, shown = 0;

	if (who == WHO_PICK)
		shown = known.count < KIDS_MAX ? (u8)(known.count + 1) : KIDS_MAX;
	else if (who == WHO_FACE)
		shown = FACES;
	for (i = shown; i < KIDS_MAX; i++)
		plat_icon_off((u8)(SLOT_WHO + i));
	if (!who)
		return;
	ui_box(WHO_X, WHO_Y, WHO_WIDTH, WHO_HEIGHT, C_WHITE);
	ui_shadow(WHO_X, WHO_Y, WHO_WIDTH, WHO_HEIGHT);
	ui_bar(WHO_X + 1, WHO_Y + 2, WHO_WIDTH - 2, C_BLUE, C_WHITE);
	ui_text(WHO_X + 3, WHO_Y + 2, title[who], INK(C_WHITE, C_BLUE));
	for (i = 0; i < shown; i++) {
		x = WHO_ICON_X(i);
		y = WHO_ICON_Y(i);
		clear_for_icon(x, y);
		if (who == WHO_FACE) {
			plat_icon((u8)(SLOT_WHO + i), (u8)(ICON_FACE_CAT + i), x, y, ON_WHITE);
			if (i == who_at)
				ui_bar((u8)(x - 1), (u8)(y + ICON_CELLS + 1), ICON_CELLS + 2, C_BLUE, C_WHITE);
		} else if (i < known.count) {
			plat_icon((u8)(SLOT_WHO + i), (u8)(ICON_FACE_CAT + known.kid[i].face), x, y, ON_WHITE);
			icon_label(x, (u8)(y + ICON_CELLS + 1), known.kid[i].name, i == who_at, C_WHITE);
		} else {
			plat_icon((u8)(SLOT_WHO + i), ICON_FACE_GUEST, x, y, ON_WHITE);
			icon_label(x, (u8)(y + ICON_CELLS + 1), "New", i == who_at, C_WHITE);
		}
	}
	if (who == WHO_TYPE) {
		ui_box(WHO_X + 20, WHO_Y + 12, KID_LETTERS + 5, 5, C_WHITE);
		draw_typed();
		ui_text(WHO_X + 3, WHO_Y + WHO_HEIGHT - 3, "Up to 10 letters, then RETURN", INK(C_DIM, C_WHITE));
	} else if (who == WHO_SURE) {
		ui_text(WHO_X + 3, WHO_Y + 7, known.kid[who_at].name, INK(C_BLUE, C_WHITE));
		ui_text(WHO_X + 3, WHO_Y + 10, "will be taken off the list, and everything", INK(C_INK, C_WHITE));
		ui_text(WHO_X + 3, WHO_Y + 12, "kept for that name thrown away.", INK(C_INK, C_WHITE));
		ui_text(WHO_X + 3, WHO_Y + 16, "Y", INK(C_RED, C_WHITE));
		ui_text(WHO_X + 5, WHO_Y + 16, "Yes, take it off", INK(C_INK, C_WHITE));
		ui_text(WHO_X + 3, WHO_Y + 18, "Any other key: no", INK(C_INK, C_WHITE));
	} else if (who == WHO_PICK && who_at < known.count)
		ui_text(WHO_X + 3, WHO_Y + WHO_HEIGHT - 3, "RETURN: that is me     D: take off the list", INK(C_DIM, C_WHITE));
}

static void draw_item(const struct menu *m, u8 i)
{
	const struct item *it = &m->item[i];
	u8 y = (u8)(m->y + 2 + i * 2), on = i == m->chosen, paper = on ? C_BLUE : C_WHITE, letters = on ? C_WHITE : C_INK;

	if (it->command == CMD_RULE)
		return;
	if (it->command == CMD_LATER)
		letters = C_DIM;
	if (on)
		ui_bar((u8)(m->x + 1), y, (u8)(m->width - 2), C_BLUE, C_WHITE);
	ui_text((u8)(m->x + 2), y, it->words, INK(letters, paper));
	if (it->keys)
		ui_text((u8)(m->x + m->width - 2 - text_length(it->keys)), y, it->keys, INK(letters, paper));
	if ((it->command & 0xc0) == CMD_MENU)
		plat_fill((u8)(m->x + m->width - 3), y, G_MORE, 1, INK(letters, paper));
}

static void draw_menu(const struct menu *m)
{
	u8 i, height = (u8)(m->count * 2 + 3);

	ui_box(m->x, m->y, m->width, height, C_WHITE);
	ui_shadow(m->x, m->y, m->width, height);
	for (i = 0; i < m->count; i++)
		if (m->item[i].command == CMD_RULE)
			ui_rule(m->x, (u8)(m->y + 2 + i * 2), m->width, C_WHITE);
	for (i = 0; i < m->count; i++)
		if (i != m->chosen)
			draw_item(m, i);
	if (m->chosen != MENU_NONE)
		draw_item(m, m->chosen);        /* last: its bar reaches into the rows around it */
}

static void draw_box(void)
{
	u8 i, x = 14, y = 22;

	ui_box(x, y, 52, 15, C_WHITE);
	ui_shadow(x, y, 52, 15);
	ui_bar((u8)(x + 1), (u8)(y + 2), 50, C_BLUE, C_WHITE);
	ui_text((u8)(x + 3), (u8)(y + 2), box_title, INK(C_WHITE, C_BLUE));
	for (i = 0; i < 3; i++)
		if (box_line[i])
			ui_text((u8)(x + 3), (u8)(y + 5 + i * 2), box_line[i], INK(C_INK, C_WHITE));
	ui_text((u8)(x + 3), (u8)(y + 12), "Press a key to go on", INK(C_DIM, C_WHITE));
}

/* The keys, by the names on the K2's own keyboard. */
static u8 hint(u8 x, const char *key, const char *words)
{
	u8 length = text_length(key);

	plat_fill(x, HINT_ROW, G_FULL, (u8)(length + 2), INK(C_WHITE, C_WHITE));
	ui_text((u8)(x + 1), HINT_ROW, key, INK(C_INK, C_WHITE));
	x = (u8)(x + length + 3);
	ui_text(x, HINT_ROW, words, INK(C_INK, C_CLEAR));
	return (u8)(x + text_length(words) + 3);
}

static void draw_hints(void)
{
	u8 x = 2;

	if (moving) {
		x = hint(x, "Arrows", "Move the window");
		hint(x, "RETURN", "Done");
	} else if (who) {
		if (who != WHO_TYPE && who != WHO_SURE)
			x = hint(x, "Arrows", "Move");
		if (who != WHO_SURE)
			x = hint(x, "RETURN", "Choose");
		hint(x, "RUN STOP", "Leave it");
	} else if (depth) {
		x = hint(x, "Arrows", "Move");
		x = hint(x, "RETURN", "Choose");
		x = hint(x, "TAB", "Next menu");
		hint(x, "RUN STOP", "Close");
	} else {
		x = hint(x, "RUN STOP", "Menu");
		x = hint(x, "Arrows", "Move");
		x = hint(x, "RETURN", "Open");
		if (window_open)
			x = hint(x, "BS", folder[1] ? "Back" : "Close");
		if (window_open)
			hint(x, "TAB", "Next");
	}
}

static void draw_all(void)
{
	u8 i;

	for (i = BAR_ROWS; i < ROWS; i++)
		plat_fill(0, i, ' ', COLS, INK(C_INK, C_CLEAR));
	draw_bar();
	draw_drives();
	draw_shown();
	draw_window();                                  /* it may be over the others */
	draw_hints();
	for (i = 0; i < depth; i++)
		draw_menu(&open_menu[i]);
	draw_who();
	if (box_title)
		draw_box();
}

/* What stands on the desktop, again: the window last, for it may be over the rest. */
static void draw_icons(void)
{
	draw_drives();
	draw_window();
}

/* ---- the card ---- */
static void read_folder(void)
{
	card_in = card_list(folder, &files);
	if (!card_in && folder[1]) {                    /* the folder is gone, but the card may be there */
		folder[1] = 0;
		card_in = card_list(folder, &files);
	}
	chosen[ZONE_WINDOW] = 0;
	first = 0;
}

static void read_card(void)
{
	card_apps(&programs, &files);
	read_folder();
	kids_state = names_load(&known);
}

/* ---- menus ---- */
static u8 editor(void);

#define PROGRAMMING     "Programming"           /* the group that SuperBASIC belongs to, though it is not on the card */

static void add_item(struct menu *m, const char *words, const char *keys, u8 command)
{
	struct item *it = &m->item[m->count];
	u8 need = (u8)(text_length(words) + 5);

	if (m->count == ITEMS_MAX)
		return;
	it->words = words;
	it->keys = keys;
	it->command = command;
	m->count++;
	if (keys)
		need += (u8)(text_length(keys) + 2);
	if ((command & 0xc0) == CMD_MENU)
		need += 2;                              /* its arrow */
	if (need > m->width)
		m->width = need;
}

static u8 can_choose(const struct menu *m, u8 i)
{
	return m->item[i].command > CMD_LATER;
}

static void choose_first(struct menu *m)
{
	for (m->chosen = 0; m->chosen < m->count && !can_choose(m, m->chosen); m->chosen++)
		;
	if (m->chosen == m->count)
		m->chosen = MENU_NONE;
}

/* The folders of programs in Games or in Applications, then the programs that are in no such folder. */
static void add_programs(struct menu *m, u8 in)
{
	u8 i;

	for (i = 0; i < programs.groups && in >= IN_APPS; i++)
		if (programs.group_in[i] == in)
			add_item(m, programs.group[i], 0, (u8)(CMD_MENU + MENU_GROUP + i));
	for (i = 0; i < programs.count; i++)
		if (programs.app[i].group == in)
			add_item(m, programs.app[i].name, 0, (u8)(CMD_APP + i));
}

static u8 is_programming(u8 group)
{
	return programs.group_in[group] == IN_APPS && same_name(programs.group[group], PROGRAMMING);
}

static void push_menu(u8 which, u8 x, u8 y)
{
	struct menu *m = &open_menu[depth];
	u8 i, basic = 0;

	m->which = which;
	m->count = 0;
	m->width = 14;
	switch (which) {
	case MENU_K2:
		add_item(m, "About this K2", 0, CMD_ABOUT);
		add_item(m, "", 0, CMD_RULE);
		add_item(m, "Who is here", 0, CMD_WHO);
		add_item(m, "System", 0, CMD_MENU + MENU_SYSTEM);
		add_item(m, "", 0, CMD_RULE);
		add_item(m, "Restart", 0, CMD_RESTART);
		break;
	case MENU_FILE:
		add_item(m, "Open the SD card", 0, CMD_DRIVE);
		add_item(m, "Open what is chosen", "RETURN", CMD_OPEN);
		add_item(m, "", 0, CMD_RULE);
		add_item(m, "Go up a folder", "BS", window_open && folder[1] ? CMD_UP : CMD_LATER);
		add_item(m, "Close the window", window_open && !folder[1] ? "BS" : NULL, window_open ? CMD_CLOSE : CMD_LATER);
		break;
	case MENU_VIEW:
		add_item(m, "Read the card again", 0, CMD_AGAIN);
		add_item(m, "Move the window", 0, window_open ? CMD_MOVE : CMD_LATER);
		break;
	case MENU_GAMES:
		add_programs(m, IN_GAMES);
		if (!m->count)
			add_item(m, card_in ? "No games yet" : "There is no card", 0, CMD_LATER);
		break;
	case MENU_APPS:
		add_programs(m, IN_APPS);
		if (!m->count)
			add_item(m, card_in ? "No programs yet" : "There is no card", 0, CMD_LATER);
		add_item(m, "", 0, CMD_RULE);
		for (i = 0; i < programs.groups; i++)
			basic |= is_programming(i);
		if (!basic)
			add_item(m, "SuperBASIC", 0, CMD_BASIC);
		add_item(m, "Files", 0, CMD_DRIVE);
		if (editor() == APPS_MAX)
			add_item(m, "Editor", 0, CMD_LATER);
		add_item(m, "Terminal", 0, CMD_LATER);
		break;
	case MENU_SYSTEM:
		add_item(m, "Card information", 0, CMD_CARD);
		break;
	default:
		add_programs(m, (u8)(which - MENU_GROUP));
		if (is_programming((u8)(which - MENU_GROUP)))
			add_item(m, "SuperBASIC", 0, CMD_BASIC);
		if (!m->count)
			add_item(m, "Empty", 0, CMD_LATER);
		break;
	}
	if (y + m->count * 2 + 4 > ROWS)
		y = (u8)(ROWS - 4 - m->count * 2);
	m->x = x;
	m->y = y;
	choose_first(m);
	depth++;
}

static void open_bar_menu(u8 which)
{
	depth = 0;
	push_menu(which, bar_x[which], BAR_ROWS);
}

static void open_chosen(void)           /* the menu beside the chosen item */
{
	const struct menu *m = &open_menu[depth - 1];

	if (depth < DEEPEST)
		push_menu((u8)(m->item[m->chosen].command - CMD_MENU), (u8)(m->x + m->width - 1), (u8)(m->y + m->chosen * 2));
}

static void step_menu(int8_t by)
{
	struct menu *m = &open_menu[depth - 1];
	u8 at = m->chosen, tries;

	if (at == MENU_NONE)
		return;
	for (tries = 0; tries < m->count; tries++) {
		if (by > 0)
			at = at + 1 == m->count ? 0 : (u8)(at + 1);
		else
			at = at ? (u8)(at - 1) : (u8)(m->count - 1);
		if (can_choose(m, at))
			break;
	}
	m->chosen = at;
	draw_menu(m);
	draw_shown();
}

/* In a menu a letter goes to the next choice that starts with it. */
static void menu_letter(u8 letter)
{
	struct menu *m = &open_menu[depth - 1];
	u8 i, at;

	for (i = 1; i <= m->count; i++) {
		at = (u8)((m->chosen + i) % m->count);
		if (m->chosen != MENU_NONE && can_choose(m, at) && ((u8)m->item[at].words[0] | 32) == (letter | 32)) {
			m->chosen = at;
			draw_menu(m);
			draw_shown();
			return;
		}
	}
}

/* ---- doing things ---- */
static u8 length_ok(const char *name)
{
	u8 i;

	for (i = 0; run_path[i]; i++)
		;
	return (u16)i + text_length(name) + 1 < PATH_MAX_LEN;
}

static void say(const char *title, const char *a, const char *b, const char *c)
{
	box_title = title;
	box_line[0] = a;
	box_line[1] = b;
	box_line[2] = c;
}

static u8 run(const char *path)
{
	u8 i = 0;

	told_path[0] = 0;
	do
		run_path[i] = path[i];
	while (path[i++]);
	return DO_RUN;
}

static u8 editor(void)                  /* which program it is; APPS_MAX: there is none */
{
	u8 i;

	for (i = 0; i < programs.count; i++)
		if (same_name(programs.app[i].name, "Editor"))
			return i;
	return APPS_MAX;
}

static u8 edit(void)                    /* the file in run_path, with the Editor */
{
	const char *from;
	u8 at = editor(), i;

	if (at == APPS_MAX) {
		say("There is no Editor on this card", "Its folder belongs in Applications.", 0, 0);
		return DO_NOTHING;
	}
	if (text_length(app_path(&programs, at)) + text_length(run_path) > PATH_MAX_LEN - 12) {
		say("Too deep", "That file is too many folders down.", 0, 0);
		return DO_NOTHING;
	}
	for (i = 0; run_path[i]; i++)
		told_path[i] = run_path[i];
	told_path[i] = 0;
	from = app_path(&programs, at);
	for (i = 0; from[i]; i++)
		run_path[i] = from[i];
	run_path[i] = 0;
	return DO_RUN;
}

static u8 open_entry(void)
{
	const char *name;
	u8 i = chosen[ZONE_WINDOW];

	if (!window_open || !files.count)
		return DO_NOTHING;
	name = list_name(&files, i);
	run(folder);
	if (!length_ok(name)) {
		say("Too deep", "That folder is too many folders down.", 0, 0);
		return DO_NOTHING;
	}
	path_add(run_path, name);
	switch (files.kind[i]) {
	case KIND_PROGRAM:
		return DO_RUN;
	case KIND_FOLDER:
		run(run_path);
		for (i = 0; run_path[i]; i++)
			folder[i] = run_path[i];
		folder[i] = 0;
		read_folder();
		break;
	case KIND_TEXT:
		return edit();
	default:
		say("Nothing opens this file", "Forge does not know what it is.", 0, 0);
		break;
	}
	return DO_NOTHING;
}

static void go_up(void)
{
	char was[NAME_MAX_LEN + 1];
	u8   i, at = 0;

	if (!folder[1] || !window_open)
		return;
	for (i = 0; folder[i]; i++)
		if (folder[i] == '/')
			at = (u8)(i + 1);
	shorten(was, folder + at, NAME_MAX_LEN);
	path_up(folder);
	read_folder();
	for (i = 0; i < files.count; i++)               /* choose the folder we came out of */
		if (same_name(list_name(&files, i), was)) {
			chosen[ZONE_WINDOW] = i;
			first = (u8)(i / WIN_ACROSS * WIN_ACROSS);
			if (first && first + WIN_SHOWN > files.count + WIN_ACROSS - 1)
				first -= WIN_ACROSS;
		}
}

static void open_window(void)
{
	window_open = 1;
	zone = ZONE_WINDOW;
	folder[0] = '/';
	folder[1] = 0;
	read_card();
}

static void close_window(void)
{
	window_open = 0;
	if (zone == ZONE_WINDOW)
		zone = ZONE_DRIVE;                      /* RETURN opens it again */
}

/* ---- who is here ---- */
static void open_who(void)
{
	if (!card_in)
		say("Who is here?", "There is no card, so nothing can be kept.", 0, 0);
	else if (kids_state == NAMES_TROUBLE)
		say("The names cannot be read", "The file names.txt in the folder System", "is damaged. A grown-up can mend it on", "another computer, or throw it away.");
	else {
		who = WHO_PICK;
		who_at = known.now == KID_NONE ? 0 : known.now;
	}
}

static void keep_names(void)
{
	if (names_save(&known))
		kids_state = NAMES_FINE;
	else
		say("That could not be kept", "The card would not take it.", "It may be full, or locked.", 0);
}

/* Everything in /System that belongs to a number.  One listing can be open at a time, and nothing may be
 * deleted during it, so each file is looked for afresh. */
static void throw_away(u8 number)
{
	char path[PATH_MAX_LEN], name[NAME_MAX_LEN + 1];
	u32  sectors;
	u8   is_folder, found, tries;

	for (tries = 0; tries < 50; tries++) {
		found = 0;
		if (!plat_dir_open(NAMES_FOLDER))
			return;
		while (plat_dir_next(name, &is_folder, &sectors))
			if (!found && names_is_file(name, number)) {
				shorten(path, NAMES_FOLDER, NAME_MAX_LEN);
				found = path_add(path, name);
			}
		plat_dir_close();
		if (!found || !plat_delete(path))
			return;
	}
}

static void who_step(u8 key, u8 count)
{
	if (key == KEY_LEFT && who_at)
		who_at--;
	else if (key == KEY_RIGHT && who_at + 1 < count)
		who_at++;
	else if (key == KEY_UP && who_at >= 4)
		who_at -= 4;
	else if (key == KEY_DOWN && who_at + 4 < count)
		who_at += 4;
}

static void who_key(u8 key)
{
	u8 number, was = who;

	if (key == KEY_BREAK || key == KEY_ESC) {
		who = who == WHO_PICK ? WHO_OFF : WHO_PICK;
		who_at = 0;
	} else switch (who) {
	case WHO_PICK:
		who_step(key, known.count < KIDS_MAX ? (u8)(known.count + 1) : KIDS_MAX);
		if (key == KEY_BACKSPACE)
			who = WHO_OFF;
		else if ((key | 32) == 'd' && who_at < known.count)
			who = WHO_SURE;
		else if (key == KEY_ENTER && who_at < known.count) {
			known.now = who_at;
			who = WHO_OFF;
			keep_names();
		} else if (key == KEY_ENTER) {
			who = WHO_TYPE;
			who_length = 0;
			who_name[0] = 0;
		}
		break;
	case WHO_TYPE:
		if (key == KEY_BACKSPACE) {
			if (who_length)
				who_name[--who_length] = 0;
		} else if (key == KEY_ENTER) {
			while (who_length && who_name[who_length - 1] == ' ')
				who_name[--who_length] = 0;
			if (who_length) {
				who = WHO_FACE;
				who_at = 0;
			}
		} else if (key >= ' ' && key < 127 && who_length < KID_LETTERS && (who_length || key != ' ')) {
			if (!who_length && key >= 'a' && key <= 'z')
				key -= 32;                      /* a name starts with a capital */
			who_name[who_length++] = (char)key;
			who_name[who_length] = 0;
		}
		break;
	case WHO_FACE:
		who_step(key, FACES);
		if (key == KEY_BACKSPACE)
			who = WHO_TYPE;
		else if (key == KEY_ENTER) {
			who = WHO_OFF;
			if (names_add(&known, who_name, who_at))
				keep_names();
		}
		break;
	case WHO_SURE:
		who = WHO_PICK;
		if ((key | 32) == 'y') {
			number = known.kid[who_at].number;
			names_remove(&known, who_at);
			keep_names();
			throw_away(number);
			who_at = 0;
		}
		break;
	}
	if (box_title || !who || who != was)
		draw_all();
	else if (who == WHO_TYPE)               /* one letter: no need for the whole screen */
		draw_typed();
	else
		draw_who();
}

/* SuperBASIC does not say how to leave it. */
static void open_basic(void)
{
	say("SuperBASIC", "To come back to Forge, type", "/forge", "and press RETURN.");
	after_box = DO_BASIC;
}

static u8 open_zone(void)               /* Enter, or a click on what is chosen */
{
	u8 action = DO_NOTHING;

	if (zone == ZONE_WINDOW)
		action = open_entry();
	else if (zone == ZONE_DRIVE)
		open_window();
	draw_all();
	return action;
}

static u8 command(u8 what)
{
	u8 action = DO_NOTHING;

	depth = 0;
	if (what & CMD_APP)
		action = run(app_path(&programs, (u8)(what - CMD_APP)));
	else switch (what) {
	case CMD_ABOUT:
		say("About this K2", "Forge, first desktop", "Runs on the Foenix F256K2", 0);
		break;
	case CMD_CARD:
		if (card_in) {
			free_words(box_words, plat_free_kb());
			say("Card information", "C: SD card", box_words, 0);
		} else
			say("Card information", "There is no card.", "It must be FAT32.", 0);
		break;
	case CMD_RESTART:
		action = DO_RESTART;
		break;
	case CMD_WHO:
		open_who();
		break;
	case CMD_BASIC:
		open_basic();
		break;
	case CMD_OPEN:
		return open_zone();
	case CMD_UP:
		go_up();
		break;
	case CMD_CLOSE:
		close_window();
		break;
	case CMD_DRIVE:
		open_window();
		break;
	case CMD_AGAIN:
		read_card();
		break;
	case CMD_MOVE:
		moving = 1;
		break;
	}
	draw_all();
	return action;
}

static u8 menu_enter(void)
{
	const struct menu *m = &open_menu[depth - 1];
	u8 what;

	if (m->chosen == MENU_NONE)
		return DO_NOTHING;
	what = m->item[m->chosen].command;
	if ((what & 0xc0) == CMD_MENU) {
		open_chosen();
		draw_menu(&open_menu[depth - 1]);
		draw_shown();
		return DO_NOTHING;
	}
	return command(what);
}

static u8 menu_key(u8 key)
{
	const struct menu *m = &open_menu[depth - 1];
	u8 which = open_menu[0].which;

	switch (key) {
	case KEY_UP:
		step_menu(-1);
		break;
	case KEY_DOWN:
		step_menu(1);
		break;
	case KEY_RIGHT:
		if (m->chosen != MENU_NONE && (m->item[m->chosen].command & 0xc0) == CMD_MENU)
			return menu_enter();
		open_bar_menu(which + 1 == BAR_MENUS ? 0 : (u8)(which + 1));
		draw_all();
		break;
	case KEY_LEFT:
		if (depth > 1)
			depth--;
		else
			open_bar_menu(which ? (u8)(which - 1) : BAR_MENUS - 1);
		draw_all();
		break;
	case KEY_TAB:                                   /* the next menu in the bar, however deep this one is */
		open_bar_menu(which + 1 == BAR_MENUS ? 0 : (u8)(which + 1));
		draw_all();
		break;
	case KEY_ENTER:
		return menu_enter();
	case KEY_ESC:
	case KEY_BREAK:
	case KEY_BACKSPACE:
		depth = 0;
		draw_all();
		break;
	default:
		if (key > ' ' && key < 127)
			menu_letter(key);
		break;
	}
	return DO_NOTHING;
}

/* The window's choice moves; the window scrolls by a row of icons when it must. */
static void choose_entry(u8 to)
{
	u8 was = chosen[ZONE_WINDOW], old_first = first;

	chosen[ZONE_WINDOW] = to;
	while (to < first)
		first -= WIN_ACROSS;
	while (to >= first + WIN_SHOWN)
		first += WIN_ACROSS;
	if (first != old_first)
		draw_inside();
	else {
		plat_fill((u8)(WIN_ICON_X - 4 + (was - first) % WIN_ACROSS * WIN_PITCH_X), (u8)(WIN_ICON_Y + 7 + (was - first) / WIN_ACROSS * WIN_PITCH_Y), ' ', 14, INK(C_INK, C_WHITE));
		draw_entry(was);
		draw_entry(to);
		draw_foot();
	}
}

static void move(u8 key)
{
	u8 at = chosen[zone], last;

	if (zone == ZONE_DRIVE)
		return;
	if (!files.count)
		return;
	last = (u8)(files.count - 1);
	if (key == KEY_LEFT && at)
		at--;
	else if (key == KEY_RIGHT && at < last)
		at++;
	else if (key == KEY_UP && at >= WIN_ACROSS)
		at -= WIN_ACROSS;
	else if (key == KEY_DOWN && at / WIN_ACROSS < last / WIN_ACROSS)
		at = at + WIN_ACROSS > last ? last : (u8)(at + WIN_ACROSS);
	else if (key == KEY_HOME)
		at = 0;
	else if (key == KEY_END)
		at = last;
	if (at != chosen[zone])
		choose_entry(at);
}

/* The window goes to a place, or as near to it as it can be. */
static void window_to(int16_t x, int16_t y)
{
	u8 was_x = win_x, was_y = win_y;

	win_x = x < 0 ? 0 : x > WIN_X_MAX ? WIN_X_MAX : (u8)x;
	win_y = y < BAR_ROWS + 1 ? BAR_ROWS + 1 : y > WIN_Y_MAX ? WIN_Y_MAX : (u8)y;
	if (win_x != was_x || win_y != was_y)
		draw_all();
}

static void move_window(u8 key)
{
	switch (key) {
	case KEY_LEFT:
		window_to(win_x - 2, win_y);
		break;
	case KEY_RIGHT:
		window_to(win_x + 2, win_y);
		break;
	case KEY_UP:
		window_to(win_x, win_y - 2);
		break;
	case KEY_DOWN:
		window_to(win_x, win_y + 2);
		break;
	case KEY_HOME:
		window_to(WIN_HOME_X, WIN_HOME_Y);
		break;
	default:                                        /* any other key: that is where it stays */
		moving = 0;
		draw_all();
		break;
	}
}

/* A letter goes to the next name that starts with it. */
static void find_letter(u8 letter)
{
	char a[2];
	u8   i, at;

	if (zone != ZONE_WINDOW || !files.count)
		return;
	a[1] = 0;
	for (i = 1; i <= files.count; i++) {
		at = (u8)((chosen[ZONE_WINDOW] + i) % files.count);
		a[0] = list_name(&files, at)[0];
		if (letter >= 'a' && letter <= 'z')
			a[0] |= 32;
		if ((u8)a[0] == letter) {
			if (i < files.count)
				choose_entry(at);
			return;
		}
	}
}

/* ---- what the machine calls ---- */
void desk_start(void)
{
	depth = moving = held = who = after_box = 0;
	box_title = NULL;
	window_open = 0;                                /* the desktop is clear until something is opened */
	zone = ZONE_DRIVE;
	folder[0] = '/';
	folder[1] = 0;
	read_card();
	open_bar_menu(MENU_GAMES);                      /* what most come for */
	draw_all();
}

const char *desk_run_path(void)
{
	return run_path;
}

const char *desk_told_path(void)
{
	return told_path;
}

void desk_trouble(const char *title, const char *line)
{
	depth = who = after_box = 0;
	say(title, line, 0, 0);
	draw_all();
}

void desk_clock(u8 hours, u8 minutes)
{
	if (hours == clock_hours && minutes == clock_minutes)
		return;
	clock_hours = hours;
	clock_minutes = minutes;
	draw_clock();
}

u8 desk_key(u8 key)
{
	u8 action;

	if (box_title) {
		box_title = NULL;
		draw_all();
		action = after_box;
		after_box = DO_NOTHING;
		return key == KEY_BREAK || key == KEY_ESC ? DO_NOTHING : action;
	}
	if (who) {
		who_key(key);
		return DO_NOTHING;
	}
	if (depth)
		return menu_key(key);
	if (moving) {
		move_window(key);
		return DO_NOTHING;
	}
	switch (key) {
	case KEY_ESC:
	case KEY_BREAK:
		open_bar_menu(MENU_GAMES);
		draw_all();
		break;
	case KEY_TAB:
		zone = zone == ZONE_DRIVE && window_open ? ZONE_WINDOW : ZONE_DRIVE;
		draw_icons();
		break;
	case KEY_ENTER:
		return open_zone();
	case KEY_BACKSPACE:                             /* up a folder; from the top one, the window closes */
		if (!window_open)
			break;
		if (folder[1])
			go_up();
		else
			close_window();
		draw_all();
		break;
	case KEY_LEFT:
	case KEY_RIGHT:
	case KEY_UP:
	case KEY_DOWN:
	case KEY_HOME:
	case KEY_END:
		move(key);
		break;
	default:
		if (key > ' ' && key < 127)
			find_letter(key >= 'A' && key <= 'Z' ? (u8)(key + 32) : key);
		break;
	}
	return DO_NOTHING;
}

/* ---- the mouse ---- */
static u8 within(u8 x, u8 y, u8 left, u8 top, u8 width, u8 height)
{
	return x >= left && x < left + width && y >= top && y < top + height;
}

/* A click chooses; a click on what is already chosen opens it. */
static u8 click_icon(u8 in_zone, u8 which)
{
	if (zone == in_zone && chosen[in_zone] == which)
		return open_zone();
	zone = in_zone;
	chosen[in_zone] = which;
	draw_all();
	return DO_NOTHING;
}

static u8 click_menu(u8 x, u8 y)
{
	struct menu *m;
	u8 level, i;

	for (level = depth; level; level--) {
		m = &open_menu[level - 1];
		if (!within(x, y, m->x, m->y, m->width, (u8)(m->count * 2 + 3)))
			continue;
		if (y < m->y + 2)
			return DO_NOTHING;
		i = (u8)((y - m->y - 2) / 2);
		if (i >= m->count || !can_choose(m, i))
			return DO_NOTHING;
		depth = level;
		m->chosen = i;
		draw_all();
		return menu_enter();
	}
	depth = 0;
	draw_all();
	return DO_NOTHING;
}

/* In the box that asks who is here: a click chooses, a second one takes it. */
static void click_who(u8 x, u8 y)
{
	u8 i, count = who == WHO_FACE ? FACES : known.count < KIDS_MAX ? (u8)(known.count + 1) : KIDS_MAX;

	if (!within(x, y, WHO_X, WHO_Y, WHO_WIDTH, WHO_HEIGHT))
		who_key(KEY_BREAK);
	else if (who == WHO_PICK || who == WHO_FACE)
		for (i = 0; i < count; i++)
			if (within(x, y, (u8)(WHO_ICON_X(i) - 3), WHO_ICON_Y(i), 12, 9)) {
				if (i == who_at)
					who_key(KEY_ENTER);
				else {
					who_at = i;
					draw_all();
				}
				return;
			}
}

u8 desk_click(u8 x, u8 y)
{
	u8 i;

	if (box_title)
		return desk_key(KEY_ENTER);
	if (who) {
		click_who(x, y);
		return DO_NOTHING;
	}
	moving = 0;
	if (y < BAR_ROWS) {
		for (i = 0; i < BAR_MENUS; i++)
			if (within(x, 0, bar_x[i], 0, (u8)(text_length(bar_words[i]) + 2), 1)) {
				if (depth && open_menu[0].which == i)
					depth = 0;
				else
					open_bar_menu(i);
				draw_all();
				return DO_NOTHING;
			}
		if (within(x, 0, name_x(), 0, text_length(here()), 1)) {
			depth = 0;
			open_who();
			draw_all();
			return DO_NOTHING;
		}
	}
	if (depth)
		return click_menu(x, y);
	if (window_open && within(x, y, win_x, win_y, WIN_WIDTH, WIN_HEIGHT)) {
		if (within(x, y, win_x, win_y, 5, 3))
			return command(CMD_CLOSE);
		if (y < win_y + 3) {
			held = 1;
			held_x = (u8)(x - win_x);
			held_y = (u8)(y - win_y);
			return DO_NOTHING;
		}
		if (y == WIN_FOOT_Y && x == win_x + WIN_WIDTH - 4 && first)
			choose_entry((u8)(first - 1));
		else if (y == WIN_FOOT_Y && x == win_x + WIN_WIDTH - 3 && first + WIN_SHOWN < files.count)
			choose_entry((u8)(first + WIN_SHOWN));
		else
			for (i = 0; i < WIN_SHOWN && first + i < files.count; i++)
				if (within(x, y, (u8)(WIN_ICON_X - 4 + i % WIN_ACROSS * WIN_PITCH_X), (u8)(WIN_ICON_Y + i / WIN_ACROSS * WIN_PITCH_Y), WIN_PITCH_X, WIN_PITCH_Y - 1))
					return click_icon(ZONE_WINDOW, (u8)(first + i));
		return DO_NOTHING;
	}
	if (within(x, y, DRIVE_X - 3, DRIVE_Y, 12, 9))
		return click_icon(ZONE_DRIVE, 0);
	return DO_NOTHING;
}

/* The mouse has moved with its button down, or the button is up again. */
void desk_drag(u8 x, u8 y)
{
	if (held)
		window_to((int16_t)x - held_x, (int16_t)y - held_y);
}

void desk_drop(void)
{
	held = 0;
}
