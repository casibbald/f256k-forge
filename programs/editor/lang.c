#include "editor.h"

/* The words of each language, in the order of the alphabet.  SuperBASIC's are from its own list (tokens.py, but for the
 * assembler's); Turbo Pascal 3's are its reserved words and its types, and break, continue and word with them. */
static const char basic_words[] =
	"abs alloc asc assemble assert at bitmap bload bsave by call cd chr$ circle clear cls color colour "
	"cos cprint cursor cwd$ data delete dim dir dir$ downto drive else end endfn endif endproc event "
	"exists explode false fn for frac fre from get get$ getdate$ gettime$ gfx go gosub goto here hit if "
	"image inkey inkey$ input int isval itemcount itemget$ joyb joyx joyy keydown left$ len let line "
	"list load local lomem max mdelta memcopy mid$ min mouse name new next not off on option outline "
	"palette peek peekd peekl peekw pi ping playing plot poke poked pokel pokew print proc random read "
	"rect rem repeat restore return right$ rnd run save screen screen$ setdate settime sgn shoot sin "
	"solid sound spc sprite sprites step stop str$ tab tan text then tile tiles timer to true try until "
	"val verify wend while xgo xload zap ";
static const char pascal_words[] =
	"and array begin boolean break byte case char const continue div do downto "
	"else end external false file for forward function goto if implementation "
	"in inline integer interface label mod nil not of or packed procedure "
	"program real record repeat set shl shr string text then to true type unit "
	"until uses var while with word xor ";

static const char *lang_words;
#ifdef FONT_APART
#pragma bss(tables)
#endif
static const char *lang_from[27];               /* where the words with each first letter begin */
#ifdef FONT_APART
#pragma bss(bss)
#endif
static u8 lang_kind;

void lang_start(u8 kind)
{
	const char *at;
	u8 i = 0;

	lang_kind = kind;
	lang_words = kind == KIND_BASIC ? basic_words : pascal_words;
	for (at = lang_words; *at; at++) {
		while (i <= (u8)(*at - 'a')) {
			lang_from[i] = at;
			i++;
		}
		while (*at != ' ')
			at++;
	}
	while (i < 27) {
		lang_from[i] = at;
		i++;
	}
}

static u8 small(u8 letter)
{
	return letter >= 'A' && letter <= 'Z' ? (u8)(letter + 32) : letter;
}

static u8 is_digit(u8 c)
{
	return c >= '0' && c <= '9';
}

static u8 is_name(u8 c)
{
	return (small(c) >= 'a' && small(c) <= 'z') || is_digit(c) || c == '_';
}

static u8 word_is(const u8 *line, const char *word)     /* the word in the list ends with a space */
{
	while (*word != ' ') {
		if (small(*line) != (u8)*word)
			return 0;
		line++;
		word++;
	}
	return 1;
}

static u8 is_word(const u8 *line, u8 n)         /* is it one of the language's? */
{
	const char *at, *end;
	u8 first = small(*line), k;

	if (first < 'a' || first > 'z')
		return 0;
	at = lang_from[first - 'a'];
	end = lang_from[first - 'a' + 1];
	while (at != end) {
		for (k = 0; at[k] != ' '; k++)
			;
		if (k == n && word_is(line, at))
			return 1;
		at += k + 1;
	}
	return 0;
}

static void look_as(u8 *looks, u8 from, u8 to, u8 look)
{
	for (; from < to; from++)
		looks[from] = look;
}

/* The line being looked at, and where in it.  Each of the functions below goes on to the end of one thing: in one
 * function, the compiler never came to an end with it. */
static const u8 *lang_text;
static u8 lang_n, lang_at, name_next;

static __noinline u8 letter_at(u8 at)           /* 0 past the end */
{
	return at < lang_n ? lang_text[at] : 0;
}

static __noinline u8 to_remark_end(u8 inside)   /* what it is inside of then */
{
	u8 c;

	while (lang_at < lang_n) {
		c = letter_at(lang_at);
		lang_at++;
		if (inside == 1) {
			if (c == '}')
				return 0;
		} else if (c == '*' && letter_at(lang_at) == ')') {
			lang_at++;
			return 0;
		}
	}
	return inside;
}

static __noinline void to_quote_end(u8 quote)
{
	lang_at++;
	while (lang_at < lang_n && letter_at(lang_at) != quote)
		lang_at++;
	if (lang_at < lang_n)
		lang_at++;
}

static __noinline void to_number_end(void)
{
	u8 c;

	do {
		lang_at++;
		c = letter_at(lang_at);
		if (c == '.' && is_digit(letter_at((u8)(lang_at + 1))))
			c = '0';
	} while (is_name(c));
}

static __noinline void to_name_end(void)
{
	u8 c;

	do {
		lang_at++;
		c = letter_at(lang_at);
	} while (is_name(c));
	if (lang_kind == KIND_BASIC && (c == '$' || c == '#'))
		lang_at++;
}

static __noinline u8 the_word(u8 from, const char *word, u8 n)
{
	return lang_at - from == n && word_is(lang_text + from, word);
}

static __noinline u8 before_name(u8 from)       /* is what comes after this word a new name? */
{
	if (lang_kind == KIND_BASIC)
		return the_word(from, "proc ", 4) || the_word(from, "fn ", 2);
	return the_word(from, "procedure ", 9) || the_word(from, "function ", 8) || the_word(from, "program ", 7);
}

static __noinline u8 name_look(u8 from)
{
	if (is_word(lang_text + from, (u8)(lang_at - from))) {
		name_next = before_name(from);
		return LOOK_WORD;
	}
	if (name_next) {
		name_next = 0;
		return LOOK_NAME;
	}
	return 0;
}

static __noinline u8 is_remark(u8 c)            /* does one begin here?  1 with {, 2 with (* */
{
	if (lang_kind == KIND_BASIC)
		return 0;
	if (c == '{')
		return 1;
	return c == '(' && letter_at((u8)(lang_at + 1)) == '*' ? 2 : 0;
}

static __noinline u8 rest_is_remark(u8 c)       /* up to the end of the line */
{
	if (lang_kind == KIND_BASIC)
		return c == '\'';
	return c == '/' && letter_at((u8)(lang_at + 1)) == '/';
}

static __noinline u8 mark_look(u8 c)
{
	lang_at++;
	return c == ' ' ? 0 : LOOK_MARK;
}

/* A line of up to 250 letters.  "inside" is 1 in a { remark, 2 in a (* one. */
u8 lang_line(const u8 *line, u8 *looks, u8 n, u8 inside)
{
	u8 from, c, look, basic = lang_kind == KIND_BASIC, quote = basic ? '"' : '\'';

	lang_text = line;
	lang_n = n;
	lang_at = 0;
	name_next = 0;
	while (lang_at < n) {
		from = lang_at;
		c = letter_at(from);
		if (!inside) {
			inside = is_remark(c);
			lang_at += inside;
		}
		if (inside) {
			inside = to_remark_end(inside);
			look = LOOK_REMARK;
		} else if (rest_is_remark(c)) {
			lang_at = n;
			look = LOOK_REMARK;
		} else if (c == quote) {
			to_quote_end(quote);
			look = LOOK_QUOTE;
		} else if (is_digit(c) || (c == '$' && is_name(letter_at((u8)(from + 1))))) {
			to_number_end();
			look = LOOK_NUMBER;
		} else if (is_name(c)) {
			to_name_end();
			look = name_look(from);
			if (basic && the_word(from, "rem ", 3)) {
				look_as(looks, from, lang_at, LOOK_WORD);
				from = lang_at;
				lang_at = n;
				look = LOOK_REMARK;
			}
		} else
			look = mark_look(c);
		look_as(looks, from, lang_at, look);
	}
	return inside;
}
