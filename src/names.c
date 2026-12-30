#include "names.h"

/* The file is text, so that a parent can read it on any computer:
 *      Forge names 1
 *      next 3          the number the next child gets
 *      now 2           who is here (0: a guest)
 *      1 0 Anna        number, picture, name */
#define NAMES_ROOM      240

static const char names_title[] = "Forge names 1";
#ifdef FONT_APART
#pragma bss(tables)
#endif
static char names_text[NAMES_ROOM];
#ifdef FONT_APART
#pragma bss(bss)
#endif

static u8 put_words(u8 at, const char *words)
{
	while (*words && at < NAMES_ROOM - 1)
		names_text[at++] = *words++;
	return at;
}

static u8 put_number(u8 at, u8 n)
{
	if (n > 9)
		names_text[at++] = (char)('0' + n / 10);
	names_text[at++] = (char)('0' + n % 10);
	return at;
}

/* The number at *at, and past the blank after it; 0 = none, or too large. */
static u8 get_number(u8 *at, u8 length)
{
	u8 n = 0, digits = 0;

	while (*at < length && names_text[*at] >= '0' && names_text[*at] <= '9') {
		n = (u8)(n * 10 + (names_text[*at] - '0'));
		digits++;
		(*at)++;
	}
	while (*at < length && names_text[*at] == ' ')
		(*at)++;
	return digits > 2 ? 0 : n;
}

static u8 starts(u8 at, u8 length, const char *words)
{
	while (*words) {
		if (at >= length || names_text[at] != *words)
			return 0;
		at++;
		words++;
	}
	return 1;
}

static void get_kid(struct kids *k, u8 at, u8 length)
{
	struct kid *one;
	u8 i, n;

	if (k->count == KIDS_MAX)
		return;
	one = &k->kid[k->count];
	one->number = get_number(&at, length);
	if (!one->number || at >= length || names_text[at] < '0' || names_text[at] > '9')
		return;
	one->face = (u8)(get_number(&at, length) % FACES);
	for (i = 0; i < k->count; i++)
		if (k->kid[i].number == one->number)
			return;
	for (n = 0; n < KID_LETTERS && at < length && (u8)names_text[at] >= ' '; n++)
		one->name[n] = names_text[at++];
	one->name[n] = 0;
	if (!n)
		return;
	if (one->number >= k->next)
		k->next = (u8)(one->number + 1);
	k->count++;
}

u8 names_load(struct kids *k)
{
	u8 length, at = 0, end, now = 0, i, n;

	k->count = 0;
	k->now = KID_NONE;
	k->next = 1;
	length = plat_load(NAMES_PATH, names_text, NAMES_ROOM);
	if (length == LOAD_NONE)
		return NAMES_NEW;
	if (length == LOAD_TROUBLE || !starts(0, length, names_title))
		return NAMES_TROUBLE;
	while (at < length) {
		for (end = at; end < length && (u8)names_text[end] >= ' '; end++)
			;
		if (starts(at, end, "next ")) {
			at += 5;
			n = get_number(&at, end);
			if (n > k->next)
				k->next = n;
		} else if (starts(at, end, "now ")) {
			at += 4;
			now = get_number(&at, end);
		} else
			get_kid(k, at, end);
		at = (u8)(end + 1);
	}
	for (i = 0; i < k->count; i++)
		if (k->kid[i].number == now)
			k->now = i;
	return NAMES_FINE;
}

u8 names_save(const struct kids *k)
{
	u8 at, i;

	at = put_words(0, names_title);
	at = put_words(at, "\nnext ");
	at = put_number(at, k->next > NUMBER_MAX ? NUMBER_MAX : k->next);
	at = put_words(at, "\nnow ");
	at = put_number(at, k->now == KID_NONE ? 0 : k->kid[k->now].number);
	for (i = 0; i < k->count; i++) {
		at = put_words(at, "\n");
		at = put_number(at, k->kid[i].number);
		at = put_words(at, " ");
		at = put_number(at, k->kid[i].face);
		at = put_words(at, " ");
		at = put_words(at, k->kid[i].name);
	}
	at = put_words(at, "\n");
	plat_make_folder(NAMES_FOLDER);         /* it is no matter if it is there */
	return plat_save(NAMES_PATH, names_text, at);
}

u8 names_add(struct kids *k, const char *name, u8 face)
{
	struct kid *one;
	u8 i;

	if (k->count == KIDS_MAX || k->next > NUMBER_MAX)
		return 0;
	one = &k->kid[k->count];
	one->number = k->next++;
	one->face = face;
	for (i = 0; i < KID_LETTERS && name[i]; i++)
		one->name[i] = name[i];
	one->name[i] = 0;
	k->now = k->count++;
	return 1;
}

void names_remove(struct kids *k, u8 which)
{
	u8 i, j;

	if (which >= k->count)
		return;
	k->count--;
	for (i = which; i < k->count; i++) {
		k->kid[i].number = k->kid[i + 1].number;
		k->kid[i].face = k->kid[i + 1].face;
		for (j = 0; j <= KID_LETTERS; j++)
			k->kid[i].name[j] = k->kid[i + 1].name[j];
	}
	if (k->now == which)
		k->now = KID_NONE;
	else if (k->now != KID_NONE && k->now > which)
		k->now--;
}

void names_file(char *path, u8 number, const char *program)
{
	u8 at;

	at = put_words(0, NAMES_FOLDER);
	at = put_words(at, "/");
	at = put_number(at, number);
	at = put_words(at, "-");
	at = put_words(at, program);
	at = put_words(at, ".txt");
	names_text[at] = 0;
	do {
		path[at] = names_text[at];
	} while (at--);
}

u8 names_is_file(const char *file, u8 number)
{
	u8 n = 0;

	while (*file >= '0' && *file <= '9')
		n = (u8)(n * 10 + (*file++ - '0'));
	return *file == '-' && n == number;
}
