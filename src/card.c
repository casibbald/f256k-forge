#include "card.h"

static u8 lower(char c)
{
	return (u8)(c >= 'A' && c <= 'Z' ? c + 32 : c);
}

static u8 length_of(const char *s)
{
	u8 n = 0;

	while (s[n])
		n++;
	return n;
}

static int8_t compare(const char *a, const char *b)
{
	u8 x, y;

	for (;;) {
		x = lower(*a++);
		y = lower(*b++);
		if (x != y)
			return x < y ? -1 : 1;
		if (!x)
			return 0;
	}
}

u8 same_name(const char *a, const char *b)
{
	return compare(a, b) == 0;
}

u8 ends_with(const char *name, const char *ending)
{
	u8 n = length_of(name), e = length_of(ending);

	return n > e && same_name(name + (n - e), ending);
}

u8 path_add(char *path, const char *name)
{
	u8 at = length_of(path), n = length_of(name), i;

	if (at > 1)
		at++;                   /* room for the "/" */
	if ((u16)at + n >= PATH_MAX_LEN)
		return 0;
	path[at - 1] = '/';
	for (i = 0; i <= n; i++)
		path[at + i] = name[i];
	return 1;
}

void path_up(char *path)
{
	u8 at = length_of(path);

	while (at > 1 && path[at - 1] != '/')
		at--;
	path[at > 1 ? at - 1 : 1] = 0;
}

void shorten(char *out, const char *name, u8 width)
{
	u8 i;

	for (i = 0; i < width && name[i]; i++)
		out[i] = name[i];
	if (name[i])
		out[i - 1] = '~';
	out[i] = 0;
}

/* A number in letters at out; how many. */
static u8 digits(char *out, u16 n)
{
	char back[5];
	u8   count = 0, i;

	do {
		back[count++] = (char)('0' + n % 10);
		n /= 10;
	} while (n);
	for (i = 0; i < count; i++)
		out[i] = back[count - 1 - i];
	return count;
}

static u8 copy(char *out, const char *text)
{
	u8 n = 0;

	while (text[n]) {
		out[n] = text[n];
		n++;
	}
	out[n] = 0;
	return n;
}

u8 size_words(char *out, u16 sectors)
{
	u8 n;

	if (sectors == 0xffff)
		return copy(out, "over 32 MB");
	if (sectors >= 20480) {                         /* from 10 MB */
		n = digits(out, sectors / 2048);
		return (u8)(n + copy(out + n, " MB"));
	}
	n = digits(out, (u16)(sectors / 2 + (sectors & 1)));
	return (u8)(n + copy(out + n, " KB"));
}

u8 free_words(char *out, u32 kb)
{
	u16 tenths = (u16)(kb / 104858ul);          /* tenths of a GB */
	u8  n;

	if (!tenths) {
		n = digits(out, (u16)(kb / 1024));
		return (u8)(n + copy(out + n, " MB free"));
	}
	n = digits(out, tenths / 10);
	out[n++] = '.';
	out[n++] = (char)('0' + tenths % 10);
	return (u8)(n + copy(out + n, " GB free"));
}

/* The kernel says only how many sectors something has, and both a folder and an empty file have none.
 * A name that ends in a dot and three letters is a file's. */
static u8 file_name(const char *name)
{
	u8 n = length_of(name), i;

	if (n < 5 || name[n - 4] != '.')
		return 0;
	for (i = (u8)(n - 3); i < n; i++)
		if ((name[i] | 32) < 'a' || (name[i] | 32) > 'z')
			return 0;
	return 1;
}

static u8 kind_of(const char *name, u8 is_folder)
{
	if (is_folder && !file_name(name))
		return KIND_FOLDER;
	if (ends_with(name, ".pgz"))
		return KIND_PROGRAM;
	if (ends_with(name, ".txt") || ends_with(name, ".bas") || ends_with(name, ".pas") || ends_with(name, ".rtf"))
		return KIND_TEXT;
	return KIND_OTHER;
}

/* What other computers leave on a card is not shown. */
static u8 hidden(const char *name)
{
	return name[0] == '.' || same_name(name, "System Volume Information");
}

const char *list_name(const struct listing *l, u8 i)
{
	return l->names + l->name[i];
}

/* Folders first, then by name. */
static u8 comes_before(u8 kind_a, const char *a, u8 kind_b, const char *b)
{
	if ((kind_a == KIND_FOLDER) != (kind_b == KIND_FOLDER))
		return kind_a == KIND_FOLDER;
	return compare(a, b) < 0;
}

u8 card_list(const char *path, struct listing *into)
{
	char name[NAME_MAX_LEN + 1];
	u32  sectors;
	u16  used = 0;
	u8   is_folder, kind, n, i;

	into->count = 0;
	into->more = 0;
	if (!plat_dir_open(path))
		return 0;
	while (plat_dir_next(name, &is_folder, &sectors)) {
		if (hidden(name))
			continue;
		n = (u8)(length_of(name) + 1);
		if (into->count == LIST_MAX || used + n > LIST_NAMES) {
			into->more = 1;
			continue;                       /* read on: the free space comes last */
		}
		copy(into->names + used, name);
		kind = kind_of(name, is_folder);
		for (i = into->count; i && comes_before(kind, name, into->kind[i - 1], list_name(into, i - 1)); i--) {
			into->kind[i] = into->kind[i - 1];      /* into its place */
			into->sectors[i] = into->sectors[i - 1];
			into->name[i] = into->name[i - 1];
		}
		into->kind[i] = kind;
		into->sectors[i] = sectors > 0xffff ? 0xffff : (u16)sectors;
		into->name[i] = used;
		into->count++;
		used += n;
	}
	plat_dir_close();
	return 1;
}

/* The first program in a folder (its name goes on the end of path) and whether there are folders in it. */
static u8 find_program(char *path, u8 *folders)
{
	char name[NAME_MAX_LEN + 1], found[NAME_MAX_LEN + 1];
	u32  sectors;
	u8   is_folder;

	*folders = 0;
	found[0] = 0;
	if (!plat_dir_open(path))
		return 0;
	while (plat_dir_next(name, &is_folder, &sectors)) {
		if (hidden(name))
			continue;
		if (is_folder && !file_name(name))
			*folders = 1;
		else if (ends_with(name, ".pgz") && (!found[0] || compare(name, found) < 0))
			copy(found, name);
	}
	plat_dir_close();
	return found[0] && path_add(path, found);
}

const char *app_path(const struct apps *a, u8 i)
{
	return a->paths + a->app[i].path;
}

/* The programs in the folders of path; in says where they belong.  Folders with only folders in them
 * become groups, when groups are wanted. */
static void add_apps(struct apps *a, struct listing *scratch, const char *path, u8 in, u8 want_groups)
{
	char where[PATH_MAX_LEN];
	const char *name;
	u8 i, n, folders;

	if (!card_list(path, scratch))
		return;
	for (i = 0; i < scratch->count && scratch->kind[i] == KIND_FOLDER; i++) {
		if (a->count == APPS_MAX)
			return;
		name = list_name(scratch, i);
		copy(where, path);
		if (!path_add(where, name) || same_name(where, APPS_FOLDER) || same_name(where, GAMES_FOLDER))
			continue;
		if (find_program(where, &folders)) {
			n = (u8)(length_of(where) + 1);
			if (a->used + n > PATHS_ROOM)
				return;
			copy(a->paths + a->used, where);
			shorten(a->app[a->count].name, name, APP_NAME - 1);
			a->app[a->count].group = in;
			a->app[a->count].path = a->used;
			a->used += n;
			a->count++;
		} else if (want_groups && folders && a->groups < GROUPS_MAX && length_of(name) < APP_NAME) {
			copy(a->group[a->groups], name);
			a->group_in[a->groups] = in;
			a->groups++;
		}
	}
}

void card_apps(struct apps *a, struct listing *scratch)
{
	char path[PATH_MAX_LEN];
	u8   i;

	a->count = 0;
	a->groups = 0;
	a->used = 0;
	add_apps(a, scratch, GAMES_FOLDER, IN_GAMES, 1);
	add_apps(a, scratch, APPS_FOLDER, IN_APPS, 1);
	for (i = 0; i < a->groups; i++) {
		copy(path, a->group_in[i] == IN_GAMES ? GAMES_FOLDER : APPS_FOLDER);
		if (path_add(path, a->group[i]))
			add_apps(a, scratch, path, i, 0);
	}
	add_apps(a, scratch, "/", IN_APPS, 0);          /* cards from before there was an Applications folder */
}
