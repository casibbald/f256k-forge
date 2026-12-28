/* What is kept for each child: /System/1-spelling.txt has the choices, the honey, the level in each language and the words
 * to practise again; /System/1-spelling-English.txt which words of each topic are known. */
#define LANGUAGES_MAX   4
#define LANGUAGE_NAME   12
#define AGAIN_MAX       6
#define KNOWN_LETTERS   (TOPIC_WORDS / 6)       /* six words in a letter, '0' and on */

struct progress
{
	char folder[LANGUAGE_NAME];
	u8   level, count;
	u16  again[AGAIN_MAX];                  /* words that went wrong */
};

static struct progress kept[LANGUAGES_MAX];
static u8   languages, language;                /* how many there are; which is being played */
static u8   play;                               /* PLAY_ANY, or a way */
static char topic_kept[2];                      /* the first letters of the topic's file; 0: a surprise */
static u16  honey;
static u8   known[TOPICS_MAX][KNOWN_LETTERS];   /* in the language being played */
static u8   known_changed;

static const char hex_digits[] = "0123456789abcdef";
static void write_hash(u16 h)
{
	u8 i;

	note_letter(' ');
	for (i = 0; i < 4; i++) {
		note_letter(hex_digits[h >> 12]);
		h = (u16)(h << 4);
	}
}

static void save_progress(void)
{
	u8 i, k;

	note_begin();
	note("Spelling B 2\nlast ");
	note(kept[language].folder);
	note("\nplay ");
	note_letter((char)('0' + play));
	if (topic_kept[0]) {
		note("\ntopic ");
		note_letter(topic_kept[0]);
		note_letter(topic_kept[1]);
	}
	note("\nhoney ");
	note(digits(honey));
	note(quiet ? "\nquiet" : "");
	for (i = 0; i < languages; i++) {
		note("\n= ");
		note(kept[i].folder);
		note_letter(' ');
		note(digits(kept[i].level));
		for (k = 0; k < kept[i].count; k++)
			write_hash(kept[i].again[k]);
	}
	note("\n");
	note_save("spelling");
}

static u8 hex(char c)
{
	return c >= '0' && c <= '9' ? (u8)(c - '0') : c >= 'a' && c <= 'f' ? (u8)(c - 'a' + 10) : 0xff;
}

static const char *past(const char *text, const char *start)    /* what follows it in the line, or NULL */
{
	while (*start)
		if (*text++ != *start++)
			return NULL;
	return text;
}

/* "English 2 1a2b 3c4d": a language, its level and the words */
static void read_language(const char *text)
{
	char folder[LANGUAGE_NAME];
	u8   i, n = 0, d, k;
	u16  h;

	while (*text > ' ' && n < LANGUAGE_NAME - 1)
		folder[n++] = *text++;
	folder[n] = 0;
	for (i = 0; i < languages && !same(kept[i].folder, folder); i++)
		;
	if (i == languages)
		return;
	if (!*text) {
		language = i;
		return;
	}
	text++;
	if (*text < '1' || *text > '0' + LEVELS)
		return;
	kept[i].level = (u8)(*text++ - '0');
	while (*text == ' ' && kept[i].count < AGAIN_MAX) {
		h = 0;
		for (k = 0; k < 4; k++) {
			text++;
			d = hex(*text);
			if (d == 0xff)
				return;
			h = (u16)(h << 4 | d);
		}
		text++;
		kept[i].again[kept[i].count++] = h;
	}
}

static void read_kept(const char *text)
{
	const char *rest;

	if (same(text, "quiet"))
		quiet = 1;
	rest = past(text, "last ");
	if (rest) {
		read_language(rest);
		return;
	}
	rest = past(text, "= ");
	if (rest) {
		read_language(rest);
		return;
	}
	rest = past(text, "play ");
	if (rest && *rest >= '0' && *rest <= '0' + PLAY_ANY) {
		play = (u8)(*rest - '0');
		return;
	}
	rest = past(text, "topic ");
	if (rest && rest[0] && rest[1]) {
		topic_kept[0] = rest[0];
		topic_kept[1] = rest[1];
		return;
	}
	rest = past(text, "honey ");
	if (rest)
		for (honey = 0; *rest >= '0' && *rest <= '9' && honey < 6000; rest++)
			honey = (u16)(honey * 10 + (u8)(*rest - '0'));
}

static void load_progress(void)
{
	const char *line;

	if (!note_load("spelling"))
		return;
	for (;;) {
		line = note_line();
		if (line == NULL)
			return;
		read_kept(line);
	}
}

/* ---- the words that are known ---- */
static char known_name[10 + LANGUAGE_NAME];     /* "spelling-English" */

static void name_known(void)
{
	static const char start[] = "spelling-";
	u8 i;

	for (i = 0; start[i]; i++)
		known_name[i] = start[i];
	for (i = 0; i < LANGUAGE_NAME; i++)
		known_name[9 + i] = kept[language].folder[i];
}

static void save_known(void)
{
	u8 t, i, any;

	if (!known_changed)
		return;
	known_changed = 0;
	note_begin();
	for (t = 0; t < topics_count(); t++) {
		any = 0;
		for (i = 0; i < KNOWN_LETTERS; i++)
			any |= known[t][i];
		if (!any)
			continue;
		note_letter(topic_file(t)[0]);
		note_letter(topic_file(t)[1]);
		for (i = 0; i < KNOWN_LETTERS; i++)
			note_letter((char)('0' + known[t][i]));
		note_letter('\n');
	}
	name_known();
	note_save(known_name);
}

static void load_known(void)
{
	const char *line;
	u8 t, i;

	known_changed = 0;
	for (t = 0; t < TOPICS_MAX; t++)
		for (i = 0; i < KNOWN_LETTERS; i++)
			known[t][i] = 0;
	name_known();
	if (!note_load(known_name))
		return;
	for (;;) {
		line = note_line();
		if (line == NULL)
			return;
		for (t = 0; t < topics_count(); t++)
			if (line[0] == topic_file(t)[0] && line[0] && line[1] == topic_file(t)[1]) {
				for (i = 0; i < KNOWN_LETTERS && (u8)line[2 + i] >= '0' && (u8)line[2 + i] < '0' + 64; i++)
					known[t][i] = (u8)(line[2 + i] - '0');
				break;
			}
	}
}

static u8 bit_of(u8 place)
{
	return (u8)(1 << place % 6);
}

static u8 is_known(u8 i)
{
	return (known[words_topic(i)][words_place(i) / 6] & bit_of(words_place(i))) != 0;
}

static void now_known(u8 i)
{
	if (is_known(i))
		return;
	known[words_topic(i)][words_place(i) / 6] |= bit_of(words_place(i));
	known_changed = 1;
}

static u8 known_in(u8 topic)                    /* how many */
{
	u8 i, b, n = 0;

	for (i = 0; i < KNOWN_LETTERS; i++)
		for (b = known[topic][i]; b; b >>= 1)
			n += b & 1;
	return n;
}

static u16 known_all(void)
{
	u16 n = 0;
	u8  t;

	for (t = 0; t < topics_count(); t++)
		n += known_in(t);
	return n;
}

/* ---- the words to practise ---- */
static void again_add(u16 h)
{
	struct progress *p = &kept[language];
	u8 i;

	for (i = 0; i < p->count; i++)
		if (p->again[i] == h)
			return;
	if (p->count == AGAIN_MAX) {                    /* the oldest makes room */
		for (i = 1; i < AGAIN_MAX; i++)
			p->again[i - 1] = p->again[i];
		p->count--;
	}
	p->again[p->count++] = h;
}

static void again_drop(u16 h)
{
	struct progress *p = &kept[language];
	u8 i, to = 0;

	for (i = 0; i < p->count; i++)
		if (p->again[i] != h)
			p->again[to++] = p->again[i];
	p->count = to;
}

/* ---- honey, and what the bee is called for it ---- */
static const u16 rank_from[RANKS] = { 0, 100, 300, 700, 1300, 2200, 3500, 5500, 8000 };

static u8 rank_now(void)
{
	u8 i;

	for (i = RANKS - 1; i; i--)
		if (honey >= rank_from[i])
			break;
	return i;
}
