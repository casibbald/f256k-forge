#include "words.h"

#define POOL            5200
#define LINE            112

static const char words_file[] = "/words.txt";
static const char *const say_name[SAYS] = {
	"name", "language", "play", "guess", "spell", "level", "sound", "on", "off", "start", "word",
	"look", "right", "was", "score", "up", "again", "move", "choose", "next", "leave", "arrows"
};

#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static char pool[POOL];                 /* what is said, then the words: word, 0, clue, 0 */
static u16  word_at[WORDS_MAX];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static u16  pool_used, say_at[SAYS];    /* say_at: 0 = the file does not have it */
static u8   word_count;
static char alphabet[LETTERS_MAX + 1], alphabet_keys[LETTERS_MAX + 1];

/* ---- reading ---- */
static char read_bytes[READ_ROOM], line[LINE];
static u8   read_have, read_at, read_ended;

static u8 next_byte(void)               /* 0 = the end */
{
	if (read_at == read_have) {
		if (read_ended)
			return 0;
		read_have = plat_read(read_bytes, READ_ROOM);
		read_at = 0;
		if (!read_have || read_have == READ_TROUBLE) {
			read_ended = 1;
			read_have = 0;
			return 0;
		}
	}
	return (u8)read_bytes[read_at++];
}

/* A letter from UTF-8, in the font's code; what the font does not have is "?". */
static u8 next_letter(void)
{
	u8  b = next_byte(), more;
	u16 code;

	if (b < 0x80)
		return b;
	if (b >= 0xf0) {
		code = 0;
		more = 3;
	} else if (b >= 0xe0) {
		code = b & 15;
		more = 2;
	} else {
		code = b & 31;
		more = 1;
	}
	for (; more; more--)
		code = (u16)(code << 6 | (next_byte() & 63));
	if (code >= 0x410 && code <= 0x44f)
		return (u8)(code - 0x410 + 192);
	return code == 0xfeff ? ' ' : '?';      /* some editors start a file with that one */
}

static u8 next_line(void)               /* 0 = the end */
{
	u8 c, n = 0, any = 0;

	for (;;) {
		c = next_letter();
		if (c)
			any = 1;
		if (!c || c == '\n')
			break;
		if (c >= ' ' && n < LINE - 1)
			line[n++] = (char)c;
	}
	line[n] = 0;
	return any;
}

static u8 capital(u8 c)
{
	return (u8)((c >= 'a' && c <= 'z') || c >= 224 ? c - 32 : c);
}

/* Where what follows `name` and "=" starts in the line; 0 = it is another line. */
static u8 after(const char *name)
{
	u8 i = 0;

	while (name[i]) {
		if (line[i] != name[i])
			return 0;
		i++;
	}
	return line[i] == '=' ? (u8)(i + 1) : 0;
}

/* ---- keeping ---- */
static u8 keep(u8 from, u8 to, u8 capitals)     /* that part of the line; 0: no room */
{
	if (pool_used + (u16)(to - from) + 1 > POOL)
		return 0;
	for (; from < to; from++)
		pool[pool_used++] = capitals ? (char)capital((u8)line[from]) : line[from];
	pool[pool_used++] = 0;
	return 1;
}

static u8 length_from(u8 at)
{
	while (line[at])
		at++;
	return at;
}

static void keep_alphabet(char *into, u8 at)
{
	u8 n = 0;

	for (; line[at] && n < LETTERS_MAX; at++)
		into[n++] = (char)capital((u8)line[at]);
	into[n] = 0;
}

static u8 in_alphabet(u8 letter)
{
	u8 i;

	for (i = 0; alphabet[i]; i++)
		if ((u8)alphabet[i] == letter)
			return 1;
	return 0;
}

/* "1;cat;The ___ says miaow." */
static void keep_word(void)
{
	u8  end, last;
	u16 was = pool_used;

	for (end = 2; line[end] && line[end] != ';'; end++)
		if (!in_alphabet(capital((u8)line[end])))
			return;
	if (!line[end] || end < 4 || end > WORD_LONGEST + 2 || word_count == WORDS_MAX)
		return;
	last = length_from(end);
	if (!keep(2, end, 1) || !keep((u8)(end + 1), last, 0)) {
		pool_used = was;
		return;
	}
	word_at[word_count++] = was;
}

u8 words_load(const char *folder, u8 level)
{
	char path[PATH_MAX_LEN];
	u8   i, n, at;

	for (i = 0; folder[i]; i++)
		path[i] = folder[i];
	for (n = 0; n < 11; n++)
		path[i + n] = words_file[n];
	word_count = 0;
	pool_used = 1;
	alphabet[0] = alphabet_keys[0] = 0;
	for (i = 0; i < SAYS; i++)
		say_at[i] = 0;
	read_have = read_at = read_ended = 0;
	if (!plat_open(path))
		return 0;
	while (next_line()) {
		if (line[0] == '#')
			continue;
		if (line[0] >= '1' && line[0] <= '9' && line[1] == ';') {
			if (line[0] == '0' + level)
				keep_word();
			continue;
		}
		at = after("letters");
		if (at) {
			keep_alphabet(alphabet, at);
			continue;
		}
		at = after("keys");
		if (at) {
			keep_alphabet(alphabet_keys, at);
			continue;
		}
		for (i = 0; i < SAYS; i++) {
			at = after(say_name[i]);
			if (at) {
				n = length_from(at);
				say_at[i] = pool_used;
				if (!keep(at, n, 0))
					say_at[i] = 0;
				break;
			}
		}
	}
	plat_shut();
	return word_count > 0;
}

u8 words_count(void)
{
	return word_count;
}

const char *words_word(u8 i)
{
	return pool + word_at[i];
}

const char *words_clue(u8 i)
{
	const char *c = pool + word_at[i];

	while (*c++)
		;
	return c;
}

u16 words_hash(u8 i)
{
	const char *c = words_word(i);
	u16 h = 7;

	while (*c)
		h = (u16)(h * 31 + (u8)*c++);
	return h;
}

const char *words_letters(void)
{
	return alphabet;
}

u8 words_key(u8 key)
{
	const char *keys = alphabet_keys[0] ? alphabet_keys : alphabet;
	u8 i;

	key = capital(key);
	for (i = 0; keys[i] && alphabet[i]; i++)
		if ((u8)keys[i] == key)
			return i;
	return 0xff;
}

const char *words_say(u8 what)
{
	return say_at[what] ? pool + say_at[what] : say_name[what];
}
