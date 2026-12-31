#include "editor.h"

u8 file_strange;

/* ---- the card, a byte at a time ---- */
#define IN_END          256
#define IN_TROUBLE      257
static char card_bytes[READ_ROOM];              /* for writing too: never both at once */
static u8   card_have, card_at, card_well;
static u16  card_back;                          /* a byte that was given back, or 0xffff */

static u16 in_byte(void)
{
	u16 b;

	if (card_back != 0xffffu) {
		b = card_back;
		card_back = 0xffffu;
		return b;
	}
	if (card_at == card_have) {
		card_at = 0;
		card_have = plat_read(card_bytes, READ_ROOM);
		if (card_have == READ_TROUBLE) {
			card_have = 0;
			card_well = 0;
			return IN_TROUBLE;
		}
		if (!card_have)
			return IN_END;
	}
	return (u8)card_bytes[card_at++];
}

static void out_flush(void)
{
	if (card_at && card_well)
		card_well = plat_write(card_bytes, card_at);
	card_at = 0;
}

static void out_byte(u8 b)
{
	if (card_at == READ_ROOM)
		out_flush();
	card_bytes[card_at++] = (char)b;
}

static void out_words(const char *words)
{
	while (*words)
		out_byte((u8)*words++);
}

/* ---- what is read goes to the text in pieces ---- */
#define GOT_ROOM 100
static u8 got[GOT_ROOM], got_look[GOT_ROOM], got_many, got_full, got_column;

static void got_flush(void)
{
	if (got_many && !doc_append(got, got_look, got_many))
		got_full = 1;
	got_many = 0;
}

static void add(u8 letter, u8 look)
{
	if (got_many == GOT_ROOM)
		got_flush();
	got[got_many] = letter;
	got_look[got_many] = look;
	got_many++;
	got_column = letter == NEW_LINE ? 0 : (u8)(got_column + 1);
}

/* A letter by its Unicode number, in the font's code. */
static void add_code(u16 code, u8 look)
{
	if (code == 9) {                                /* a tab is spaces here */
		do
			add(' ', look);
		while (got_column & 3);
	} else if (code >= ' ' && code < 127)
		add((u8)code, look);
	else if (code >= 0x410 && code <= 0x44f)
		add((u8)(code - 0x410 + 192), look);
	else if (code == 0xa0)
		add(' ', look);
	else if (code == 0x2018 || code == 0x2019)
		add('\'', look);
	else if (code == 0x201c || code == 0x201d || code == 0x201e || code == 0xab || code == 0xbb)
		add('"', look);
	else if (code == 0x2010 || code == 0x2011 || code == 0x2013 || code == 0x2014)
		add('-', look);
	else if (code == 0x2022)
		add('*', look);
	else if (code == 0x2026) {
		add('.', look);
		add('.', look);
		add('.', look);
	} else if (code != 0xfeff) {                    /* (some editors start a file with that one) */
		add('?', look);
		file_strange = 1;
	}
}

static void read_plain(void)                    /* UTF-8 */
{
	u16 b, code;
	u8  more, was = 0;

	for (;;) {
		b = in_byte();
		if (b >= IN_END || !b)
			return;
		if (b == 10 || b == 13) {               /* the ends of lines of any machine */
			if (!(b == 10 && was == 13))
				add(NEW_LINE, 0);
			was = (u8)b;
			continue;
		}
		was = 0;
		if (b < 0x80) {
			add_code(b, 0);
			continue;
		}
		more = b >= 0xf0 ? 3 : b >= 0xe0 ? 2 : b >= 0xc0 ? 1 : 0;
		code = more == 3 ? 0xffff : more == 2 ? b & 15 : more ? b & 31 : 0xffff;
		for (; more; more--) {
			b = in_byte();
			if ((b & 0xffc0u) != 0x80) {    /* not UTF-8 at all */
				card_back = b;
				code = 0xffff;
				break;
			}
			if (code != 0xffff)
				code = (u16)(code << 6 | (b & 63));
		}
		add_code(code, 0);
	}
}

/* ---- RTF: what the word processors of other computers read.  We read our own, and the words and looks of others' ---- */
#define DEEP            24
#ifdef __OSCAR64C__
#pragma bss(tables)                             /* written before they are read, and not given to far_...() */
#endif
static u8 deep_look[DEEP];
static char rtf_word[12];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u8 rtf_depth, rtf_skip, rtf_look, rtf_uc, rtf_pass, rtf_ours;

static void rtf_add(u16 code)
{
	if (rtf_pass) {                                 /* what stands there for programs without Unicode */
		rtf_pass--;
		return;
	}
	if (!rtf_skip)
		add_code(code, rtf_look);
}

static void rtf_line(void)
{
	if (!rtf_skip)
		add(NEW_LINE, rtf_look);
}

static void rtf_style(u8 look, u8 has, int n)
{
	if (has && !n)
		rtf_look &= (u8)~look;
	else
		rtf_look |= look;
}

static u8 hex_of(u16 c)
{
	if (c >= '0' && c <= '9')
		return (u8)(c - '0');
	c |= 32;
	return c >= 'a' && c <= 'f' ? (u8)(c - 'a' + 10) : 0;
}

static void rtf_command(u8 has, int n)
{
	static const char *const skipped[] = {
		"fonttbl", "colortbl", "stylesheet", "info", "pict", "header", "footer", "footnote", "object", "listtable"
	};
	u8 i;

	if (same(rtf_word, "par") || same(rtf_word, "line") || same(rtf_word, "row"))
		rtf_line();
	else if (same(rtf_word, "tab") || same(rtf_word, "cell"))
		rtf_add(9);
	else if (same(rtf_word, "b"))
		rtf_style(LOOK_BOLD, has, n);
	else if (same(rtf_word, "i"))
		rtf_style(LOOK_ITALIC, has, n);
	else if (same(rtf_word, "ul"))
		rtf_style(LOOK_LINE, has, n);
	else if (same(rtf_word, "ulnone"))
		rtf_look &= (u8)~LOOK_LINE;
	else if (same(rtf_word, "plain"))
		rtf_look = 0;
	else if (same(rtf_word, "u")) {
		rtf_pass = 0;
		rtf_add((u16)n);
		rtf_pass = rtf_uc;
	} else if (same(rtf_word, "uc"))
		rtf_uc = (u8)n;
	else if (same(rtf_word, "emdash") || same(rtf_word, "endash"))
		rtf_add('-');
	else if (same(rtf_word, "lquote") || same(rtf_word, "rquote"))
		rtf_add('\'');
	else if (same(rtf_word, "ldblquote") || same(rtf_word, "rdblquote"))
		rtf_add('"');
	else if (same(rtf_word, "bullet"))
		rtf_add('*');
	else if (same(rtf_word, "forge"))
		rtf_ours = 1;
	else
		for (i = 0; i < 10; i++)
			if (same(rtf_word, skipped[i])) {
				if (!rtf_skip)
					rtf_skip = rtf_depth;
				break;
			}
}

static void rtf_control(void)                   /* after a backslash */
{
	u16 c = in_byte();
	u8  n = 0, has = 0, minus = 0;
	int number_ = 0;

	if (c >= IN_END)
		return;
	if ((c | 32) < 'a' || (c | 32) > 'z') {
		if (c == '\'') {
			n = (u8)(hex_of(in_byte()) << 4);
			n |= hex_of(in_byte());
			rtf_add(n < 128 ? n : n >= 192 ? 0x410 + (n - 192) : n == 0x91 || n == 0x92 ? '\'' : n == 0x93 || n == 0x94 ? '"' : n == 0xa0 ? ' ' : '-');
		} else if (c == '\n' || c == '\r')
			rtf_line();
		else if (c == '*') {
			if (!rtf_skip)
				rtf_skip = rtf_depth;
		} else if (c == '~')
			rtf_add(' ');
		else if (c == '\\' || c == '{' || c == '}')
			rtf_add(c);
		else if (c == '_')
			rtf_add('-');
		return;
	}
	while (c < IN_END && (c | 32) >= 'a' && (c | 32) <= 'z') {
		if (n < 11)
			rtf_word[n++] = (char)c;
		c = in_byte();
	}
	rtf_word[n] = 0;
	if (c == '-') {
		minus = 1;
		c = in_byte();
	}
	while (c >= '0' && c <= '9') {
		number_ = number_ * 10 + (int)(c - '0');
		has = 1;
		c = in_byte();
	}
	if (c != ' ')
		card_back = c;
	rtf_command(has, minus ? -number_ : number_);
}

static void read_rtf(void)
{
	u16 c;

	rtf_depth = rtf_skip = rtf_look = rtf_pass = rtf_ours = 0;
	rtf_uc = 1;
	for (;;) {
		c = in_byte();
		if (c >= IN_END || !c)
			break;
		if (c == '{') {
			if (rtf_depth < DEEP)
				deep_look[rtf_depth] = rtf_look;
			rtf_depth++;
		} else if (c == '}') {
			if (rtf_skip == rtf_depth)
				rtf_skip = 0;
			if (rtf_depth)
				rtf_depth--;
			if (rtf_depth < DEEP)
				rtf_look = deep_look[rtf_depth];
			rtf_pass = 0;
			if (!rtf_depth)
				break;
		} else if (c == '\\')
			rtf_control();
		else if (c >= ' ')
			rtf_add(c < 128 ? c : '?');
	}
	if (!rtf_ours)                                  /* its letters' sizes, colours, pictures would be lost */
		file_strange = 1;
}

static void write_rtf(void)
{
	u16 at = 0;
	u8  n, i, look = 0, now, c;

	out_words("{\\rtf1\\ansi\\ansicpg1251\\deff0{\\*\\forge1}{\\fonttbl{\\f0\\fswiss Arial;}}\n\\f0\\fs28 ");
	for (;;) {
		n = doc_read(at, 200);
		if (!n)
			break;
		for (i = 0; i < n; i++) {
			c = run[i];
			now = run_look[i] & 7;
			if (now != look && c != NEW_LINE) {
				if ((now ^ look) & LOOK_BOLD)
					out_words(now & LOOK_BOLD ? "\\b " : "\\b0 ");
				if ((now ^ look) & LOOK_ITALIC)
					out_words(now & LOOK_ITALIC ? "\\i " : "\\i0 ");
				if ((now ^ look) & LOOK_LINE)
					out_words(now & LOOK_LINE ? "\\ul " : "\\ulnone ");
				look = now;
			}
			if (c == NEW_LINE)
				out_words("\\par\n");
			else if (c >= 192) {
				out_words("\\u");
				out_words(digits((u16)(c - 192 + 0x410)));
				out_byte('?');
			} else {
				if (c == '\\' || c == '{' || c == '}')
					out_byte('\\');
				out_byte(c);
			}
		}
		at += n;
	}
	out_words("}\n");
}

/* ---- SuperBASIC wants a number on every line.  Here they are left out, unless the program uses them. ---- */
static u8 uses_numbers(const char *word)        /* "goto 100" */
{
	u16 at = 0, found;
	u8  c;

	for (;;) {
		found = doc_find(at, word);
		if (found == NOWHERE || found < at)     /* it has gone round the end */
			return 0;
		at = found + text_length(word);
		do
			c = doc_letter(at++);
		while (c == ' ');
		if (c >= '0' && c <= '9')
			return 1;
	}
}

static void lose_numbers(void)
{
	u16 at = 0;
	u8  n, i;

	while (at < doc_length) {                       /* has every line one? */
		n = doc_letter(at);
		if (n != NEW_LINE && (n < '0' || n > '9'))
			return;
		at = doc_line_end(at) + 1;
	}
	if (uses_numbers("goto") || uses_numbers("gosub") || uses_numbers("restore"))
		return;
	at = 0;
	while (at < doc_length) {
		n = doc_read(at, 8);
		for (i = 0; i < n && run[i] >= '0' && run[i] <= '9'; i++)
			;
		if (i && i < n && run[i] == ' ')
			i++;
		if (i < n && run[i] == '\'' && (i + 1 == n || run[i + 1] == NEW_LINE))
			i++;                            /* an empty line: see write_basic() */
		if (i) {
			doc_read(at, i);
			take_out(at, i);
		}
		at = doc_line_end(at) + 1;
	}
}

static void write_plain(void)
{
	u16 at = 0;
	u8  n, i, c;

	for (;;) {
		n = doc_read(at, 200);
		if (!n)
			return;
		for (i = 0; i < n; i++) {
			c = run[i];
			if (c >= 192) {                 /* U+0410 and on, in UTF-8 */
				out_byte(c < 240 ? 0xd0 : 0xd1);
				c = c < 240 ? (u8)(c - 192 + 0x90) : (u8)(c - 240 + 0x80);
			}
			out_byte(c);
		}
		at += n;
	}
}

static void write_basic(void)
{
	u16 at = 0, number_ = 0, end;
	u8  step = doc_lines > 6000 ? 1 : 10, n, i, c;

	while (at < doc_length && doc_letter(at) == NEW_LINE)
		at++;
	c = doc_letter(at);
	if (c >= '0' && c <= '9') {                     /* it has its own */
		write_plain();
		return;
	}
	at = 0;
	while (at < doc_length) {
		end = doc_line_end(at);
		number_ += step;
		out_words(digits(number_));
		out_byte(' ');
		if (end == at)
			out_byte('\'');                 /* an empty line: BASIC would forget it */
		while (at < end) {
			n = doc_read(at, end - at > 200 ? 200 : (u8)(end - at));
			for (i = 0; i < n; i++)
				out_byte(run[i] < 127 ? run[i] : '?');
			at += n;
		}
		out_byte(NEW_LINE);
		at = end + 1;
	}
}

/* ---- whole files ---- */
u8 kind_of(const char *path)
{
	static const char *const ends[KINDS] = { ".rtf", ".txt", ".bas", ".pas" };
	u8 n = text_length(path), i, k;

	if (n < 5)
		return KINDS;
	for (i = 0; i < KINDS; i++) {
		for (k = 0; k < 4; k++)
			if (small((u8)path[n - 4 + k]) != (u8)ends[i][k])
				break;
		if (k == 4)
			return i;
	}
	return KINDS;
}

u8 file_read(const char *path, u8 kind)
{
	file_strange = 0;
	doc_empty(kind == KIND_PAGE);
	if (!plat_open(path))
		return FILE_NONE;
	card_at = card_have = 0;
	card_back = 0xffffu;
	card_well = 1;
	got_many = got_full = got_column = 0;
	if (kind == KIND_PAGE)
		read_rtf();
	else
		read_plain();
	got_flush();
	plat_shut();
	if (!card_well)
		return FILE_TROUBLE;
	if (got_full)
		return FILE_LONG;
	if (kind == KIND_BASIC)
		lose_numbers();
	doc_changed = 0;
	return FILE_FINE;
}

u8 file_write(const char *path, u8 kind)        /* beside the old one first, so that that one is there until it is done */
{
#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
	static char beside[PATH_MAX_LEN];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
	u8 n = text_length(path), i;

	if (n > PATH_MAX_LEN - 2)
		return 0;
	for (i = 0; i < n; i++)
		beside[i] = path[i];
	beside[n] = '~';
	beside[n + 1] = 0;
	if (!plat_create(beside))
		return 0;
	card_at = 0;
	card_well = 1;
	if (kind == KIND_PAGE)
		write_rtf();
	else if (kind == KIND_BASIC)
		write_basic();
	else
		write_plain();
	out_flush();
	plat_shut();
	if (!card_well) {
		plat_delete(beside);
		return 0;
	}
	plat_delete(path);
	if (!plat_rename(beside, path))
		return 0;
	file_strange = 0;
	doc_changed = 0;
	return 1;
}
