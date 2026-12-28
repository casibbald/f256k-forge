#include "words.h"
#include "kit.h"
#ifndef __OSCAR64C__
#undef __noinline
#define __noinline
#endif

#define POOL            6000            /* the words: word, 0, clue, 0 */
#define SAID            2200            /* what is said */
#define LINE            112
#define PAIRS           48

static const char *const say_name[SAY_RANK] = {
	"name", "language", "topic", "any", "play", "mixture", "guess", "spell", "mixed", "mistake", "listen", "cross",
	"level", "players", "one", "friend", "sound", "on", "off", "start", "word", "look", "fix", "right",
	"was", "score", "up", "again", "honey", "until", "turn", "wins", "draw", "known", "ours", "move",
	"choose", "next", "other", "help", "hear", "leave", "arrows", "back", "elsewhere"
};

#ifdef __OSCAR64C__
#pragma bss(tables)
#endif
static char pool[POOL];
static u16  word_at[WORDS_MAX];
static u8   word_level[WORDS_MAX], word_place[WORDS_MAX], word_spoken[WORDS_MAX];
#ifdef __OSCAR64C__
#pragma bss(bss)
#endif
static char said[SAID];
static u16  pool_used, said_used, say_at[SAYS];         /* say_at: 0 = the file does not have it */
static u8   word_count, first_words;                    /* so many are of the first topic */
static u8   topics, topic_a, topic_b, topic_there[TOPICS_MAX];
static u8   topic_spoken[TOPICS_MAX], spoken[TOPIC_WORDS + 1];     /* which topics have recordings; which of its words */
static char topic_files[TOPICS_MAX][TOPIC_FILE];
static u16  topic_said[TOPICS_MAX];
static char alphabet[LETTERS_MAX + 1], alphabet_keys[LETTERS_MAX + 1], pairs[PAIRS + 1];
static char line[LINE];

static u8 next_line(void)               /* 0 = the end */
{
	u8 c, n = 0, any = 0;

	for (;;) {
		c = text_letter();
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
static u8 keep(u8 from, u8 to, u8 capitals)     /* that part of the line, among the words; 0: no room */
{
	if (pool_used + (u16)(to - from) + 1 > POOL)
		return 0;
	for (; from < to; from++)
		pool[pool_used++] = capitals ? (char)capital((u8)line[from]) : line[from];
	pool[pool_used++] = 0;
	return 1;
}

static u16 keep_said(u8 from)                   /* the rest of the line; where it is, or 0: no room */
{
	u16 at = said_used;

	do {
		if (said_used == SAID) {
			said_used = at;
			return 0;
		}
		said[said_used++] = line[from];
	} while (line[from++]);
	return at;
}

static void keep_alphabet(char *into, u8 at, u8 room)
{
	u8 n = 0;

	for (; line[at] && n < room; at++)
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

static void keep_topic(u8 at)                   /* "animals;Animals" */
{
	u8 n = 0;

	if (topics == TOPICS_MAX)
		return;
	for (; line[at] && line[at] != ';' && n < TOPIC_FILE - 1; at++)
		topic_files[topics][n++] = line[at];
	topic_files[topics][n] = 0;
	if (!n || line[at] != ';')
		return;
	topic_said[topics] = keep_said((u8)(at + 1));
	if (topic_said[topics])
		topics++;
}

__noinline u8 path_add(char *path, u8 at, const char *words)
{
	u8 k;

	for (k = 0; words[k]; k++) {
		path[at] = words[k];
		at++;
	}
	path[at] = 0;
	return at;
}

static void put_path(char *path, const char *folder, const char *file)
{
	u8 at = path_add(path, 0, folder);     /* (not with path[i++] = '/' after a loop: oscar64 puts it one too far) */

	at = path_add(path, at, "/");
	at = path_add(path, at, file);
	path_add(path, at, ".txt");
}

/* "voice" in the language's folder has a folder for each topic that is spoken, and in it 01.mp3 is its first word. */
static void look_for_voices(const char *folder)
{
	char path[PATH_MAX_LEN], name[NAME_MAX_LEN + 1];
	u32  sectors;
	u8   is_folder, i, k;

	path_add(path, path_add(path, 0, folder), "/voice");
	if (!plat_dir_open(path))
		return;
	while (plat_dir_next(name, &is_folder, &sectors)) {
		if (!is_folder)
			continue;
		for (i = 0; i < topics; i++) {
			for (k = 0; topic_files[i][k] && small_letter((u8)name[k]) == (u8)topic_files[i][k]; k++)
				;
			if (!topic_files[i][k] && !name[k])
				topic_spoken[i] = 1;
		}
	}
	plat_dir_close();
}

static void look_for_words(const char *folder, u8 topic)        /* those that are spoken */
{
	char path[PATH_MAX_LEN], name[NAME_MAX_LEN + 1];
	u32  sectors;
	u8   is_folder, i, n;

	for (i = 0; i <= TOPIC_WORDS; i++)
		spoken[i] = 0;
	if (!topic_spoken[topic])
		return;
	i = path_add(path, 0, folder);
	i = path_add(path, i, "/voice/");
	path_add(path, i, topic_files[topic]);
	if (!plat_dir_open(path))
		return;
	while (plat_dir_next(name, &is_folder, &sectors)) {
		if (name[0] < '0' || name[0] > '9' || name[1] < '0' || name[1] > '9' || name[2] != '.')
			continue;
		n = (u8)((name[0] - '0') * 10 + (name[1] - '0'));
		if (n <= TOPIC_WORDS)
			spoken[n] = 1;
	}
	plat_dir_close();
}

/* Which of the topics' files are there: asking the kernel for one that is not is to be avoided. */
static void look_for_topics(const char *folder)
{
	char name[NAME_MAX_LEN + 1];
	u32  sectors;
	u8   is_folder, i, k, to, voice = 0;

	for (i = 0; i < topics; i++)
		topic_there[i] = topic_spoken[i] = 0;
	if (!plat_dir_open(folder))
		return;
	while (plat_dir_next(name, &is_folder, &sectors)) {
		if (is_folder) {
			if (small_letter((u8)name[0]) == 'v' && text_length(name) == 5)
				voice = 1;
			continue;
		}
		for (i = 0; i < topics; i++) {
			for (k = 0; topic_files[i][k] && (name[k] == topic_files[i][k] || name[k] + 32 == topic_files[i][k]); k++)
				;
			if (!topic_files[i][k] && name[k] == '.')
				topic_there[i] = 1;
		}
	}
	plat_dir_close();
	for (i = to = 0; i < topics; i++) {
		if (!topic_there[i])
			continue;
		for (k = 0; k < TOPIC_FILE; k++)
			topic_files[to][k] = topic_files[i][k];
		topic_said[to] = topic_said[i];
		to++;
	}
	topics = to;
	if (voice)
		look_for_voices(folder);
}

static u8 said_line(void)                       /* "right=Well done!" */
{
	u8 i, at;

	for (i = 0; i < SAY_RANK; i++) {
		at = after(say_name[i]);
		if (at) {
			say_at[i] = keep_said(at);
			return 1;
		}
	}
	if (line[0] == 'r' && line[1] == 'a' && line[2] == 'n' && line[3] == 'k' && line[4] > '0' && line[4] <= '0' + RANKS && line[5] == '=') {
		say_at[SAY_RANK + line[4] - '1'] = keep_said(6);
		return 1;
	}
	return 0;
}

u8 words_language(const char *folder)
{
	char path[PATH_MAX_LEN];
	u8   i, at;

	word_count = topics = 0;
	said_used = 1;
	alphabet[0] = alphabet_keys[0] = pairs[0] = said[0] = 0;
	for (i = 0; i < SAYS; i++)
		say_at[i] = 0;
	put_path(path, folder, "words");
	if (!text_open(path))
		return 0;
	while (next_line()) {
		if (line[0] == '#' || said_line())
			continue;
		at = after("letters");
		if (at) {
			keep_alphabet(alphabet, at, LETTERS_MAX);
			continue;
		}
		at = after("keys");
		if (at) {
			keep_alphabet(alphabet_keys, at, LETTERS_MAX);
			continue;
		}
		at = after("pairs");
		if (at) {
			keep_alphabet(pairs, at, PAIRS);
			continue;
		}
		at = after("file");
		if (at)
			keep_topic(at);
	}
	plat_shut();
	look_for_topics(folder);
	return alphabet[0] && topics > 0;
}

/* ---- the words of a topic: "cat;The ___ says miaow.", or only "cat" ---- */
static u8 is_there(u16 at)                      /* the word that is there, has it been before? */
{
	const char *a, *b;
	u8 i;

	for (i = 0; i < word_count; i++) {
		a = pool + word_at[i];
		b = pool + at;
		while (*a && *a == *b) {
			a++;
			b++;
		}
		if (*a == *b)
			return 1;
	}
	return 0;
}

static u8 has_gap(u8 at)
{
	for (; line[at]; at++)
		if (line[at] == '_' && line[at + 1] == '_' && line[at + 2] == '_')
			return 1;
	return 0;
}

static u8 keep_word(u8 level, u8 place)         /* 0: it is no word; its place in the file counts even when there is no room */
{
	u8  end, last;
	u16 was = pool_used;

	for (end = 0; line[end] && line[end] != ';' && line[end] != ' '; end++)
		if (!in_alphabet(capital((u8)line[end])))
			return 0;
	if (end < 2 || end > WORD_LONGEST)
		return 0;
	if (word_count == WORDS_MAX || !keep(0, end, 1))
		return 1;
	last = end;
	if (line[end] == ';' && has_gap(end)) {
		end++;
		for (last = end; line[last]; last++)
			;
		if (last - end > 74)                    /* longer than its box */
			last = end;
	}
	if (is_there(was) || !keep(end, last, 0)) {
		pool_used = was;
		return 1;
	}
	word_spoken[word_count] = spoken[place + 1];
	word_level[word_count] = level;
	word_place[word_count] = place;
	word_at[word_count++] = was;
	return 1;
}

static void load_topic(const char *folder, u8 topic)
{
	char path[PATH_MAX_LEN];
	u8   level = 0, place = 0, at;

	look_for_words(folder, topic);
	put_path(path, folder, topic_files[topic]);
	if (!text_open(path))
		return;
	while (next_line()) {
		if (line[0] == '#')
			continue;
		at = after("level");
		if (at)
			level = (u8)(line[at] - '0');
		else if (place < TOPIC_WORDS)
			place += keep_word(level, place);
	}
	plat_shut();
}

u8 words_load(const char *folder, u8 topic, u8 other)
{
	word_count = 0;
	pool_used = 0;
	topic_a = topic;
	topic_b = other;
	load_topic(folder, topic);
	first_words = word_count;
	if (other != NO_TOPIC)
		load_topic(folder, other);
	return word_count > 0;
}

u8 topics_count(void)
{
	return topics;
}

const char *topic_file(u8 topic)
{
	return topic_files[topic];
}

const char *topic_name(u8 topic)
{
	return said + topic_said[topic];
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

u8 words_level(u8 i)
{
	return word_level[i];
}

u8 words_topic(u8 i)
{
	return i < first_words ? topic_a : topic_b;
}

u8 words_place(u8 i)
{
	return word_place[i];
}

u8 words_spoken(u8 i)
{
	return word_spoken[i];
}

u8 words_voice(char *path, u8 at, u8 i)
{
	char number[3];
	u8   n = (u8)(words_place(i) + 1);

	number[0] = (char)('0' + n / 10);
	number[1] = (char)('0' + n % 10);
	number[2] = 0;
	at = path_add(path, at, "/voice/");
	at = path_add(path, at, topic_files[words_topic(i)]);
	at = path_add(path, at, "/");
	at = path_add(path, at, number);
	return path_add(path, at, ".mp3");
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

const char *words_pairs(void)
{
	return pairs;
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
	return say_at[what] ? said + say_at[what] : what < SAY_RANK ? say_name[what] : "?";
}
