#include "editor.h"

/* The text is in far memory as two pieces with a gap between them, which is where letters go in and out: only when the
 * caret has moved must something be shifted.  Far memory: 0 the letters, 1 their looks, 2 the clipboard (the letters,
 * and 32 KB up their looks), 3 what is needed to undo. */
#define PART_LETTERS    0
#define PART_LOOKS      1
#define PART_CLIP       2
#define PART_UNDO       3
#define CLIP_MOST       16384u          /* letters; from there on Pascal takes the place (run_k2.c) */
#define CLIP_ROOM       24576u          /* and here begins how they look */
#define UNDO_ROOM       16000u          /* two blocks: the next four are Pascal's, the last two of this part are the tutor's (tutor_main.c) */

u16 doc_length, doc_lines;
u8  doc_changed, doc_looks;
u8  run[256], run_look[256];
static u16 gap_at;                      /* so many letters are before the gap; it is DOC_ROOM - doc_length long */

/* Undo: a pile of what was done.  Each ends with six bytes: what, where (2), how many (2), and the step it belongs to;
 * before them are the letters (and looks) that were taken out, or the looks that were changed. */
#define DID_INSERT      1
#define DID_DELETE      2
#define DID_STYLE       3
static u16 undo_top;
static u8  undo_now, last_did[6];

static u16 gap_long(void)
{
	return DOC_ROOM - doc_length;
}

static void gap_to(u16 at)
{
	u16 long_ = gap_long();

	if (at < gap_at) {
		far_move(PART_LETTERS, at, at + long_, gap_at - at);
		if (doc_looks)
			far_move(PART_LOOKS, at, at + long_, gap_at - at);
	} else if (at > gap_at) {
		far_move(PART_LETTERS, gap_at + long_, gap_at, at - gap_at);
		if (doc_looks)
			far_move(PART_LOOKS, gap_at + long_, gap_at, at - gap_at);
	}
	gap_at = at;
}

void doc_empty(u8 looks)
{
	doc_length = doc_lines = gap_at = undo_top = 0;
	doc_looks = looks;
	if (looks)
		run_kept = 0;
	doc_changed = 0;
	undo_now = 1;
}

void doc_whole(void)
{
	u8 end = 0;

	gap_to(doc_length);
	far_write(PART_LETTERS, doc_length, &end, 1);
}

static u8 lines_in(const u8 *letters, u8 n)
{
	u8 many = 0, i;

	for (i = 0; i < n; i++)
		if (letters[i] == NEW_LINE)
			many++;
	return many;
}

/* Putting in and taking out, without a word to undo. */
static void put_in(u16 at, const u8 *letters, const u8 *looks, u8 n)
{
	gap_to(at);
	far_write(PART_LETTERS, at, letters, n);
	if (doc_looks)
		far_write(PART_LOOKS, at, looks, n);
	gap_at += n;
	doc_length += n;
	doc_lines += lines_in(letters, n);
}

static void take_out(u16 at, u8 n)              /* run[] has them */
{
	gap_to(at);
	doc_length -= n;
	doc_lines -= lines_in(run, n);
}

u8 doc_append(const u8 *letters, const u8 *looks, u8 n)
{
	if (gap_long() < n)
		return 0;
	put_in(doc_length, letters, looks, n);
	return 1;
}

u8 doc_read(u16 at, u8 n)
{
	u8  first = 0;
	u16 from;

	if (at >= doc_length)
		return 0;
	if (doc_length - at < n)
		n = (u8)(doc_length - at);
	if (at < gap_at) {
		first = gap_at - at < n ? (u8)(gap_at - at) : n;
		far_read(PART_LETTERS, at, run, first);
		if (doc_looks)
			far_read(PART_LOOKS, at, run_look, first);
	}
	if (first < n) {
		from = at + first + gap_long();
		far_read(PART_LETTERS, from, run + first, (u8)(n - first));
		if (doc_looks)
			far_read(PART_LOOKS, from, run_look + first, (u8)(n - first));
	}
	return n;
}

u8 doc_letter(u16 at)
{
	u8 letter;

	if (at >= doc_length)
		return 0;
	if (at >= gap_at)
		at += gap_long();
	far_read(PART_LETTERS, at, &letter, 1);
	return letter;
}

/* ---- undo ---- */
void doc_step(void)
{
	undo_now++;
}

static u16 get16(const u8 *from)
{
	return (u16)(from[1] << 8 | from[0]);
}

static void put16(u8 *to, u16 n)
{
	to[0] = (u8)n;
	to[1] = (u8)(n >> 8);
}

static void read_did(void)
{
	far_read(PART_UNDO, undo_top - 6, last_did, 6);
}

static u8 undo_room(u16 n)                      /* the past is forgotten when there is no more room */
{
	if (UNDO_ROOM - undo_top >= n)
		return 1;
	undo_top = 0;
	return n <= UNDO_ROOM;                  /* asked for again as "- undo_top >= n", the compiler made it a 0 */
}

static void did(u8 what, u16 at, u16 n)
{
	last_did[0] = what;
	put16(last_did + 1, at);
	put16(last_did + 3, n);
	last_did[5] = undo_now;
	far_write(PART_UNDO, undo_top, last_did, 6);
	undo_top += 6;
}

static void did_insert(u16 at, u8 n)
{
	u16 was;

	doc_changed = 1;
	if (undo_top) {                                 /* it may go on from the last */
		read_did();
		was = get16(last_did + 3);
		if (last_did[0] == DID_INSERT && last_did[5] == undo_now && get16(last_did + 1) + was == at) {
			put16(last_did + 3, was + n);
			far_write(PART_UNDO, undo_top - 6, last_did, 6);
			return;
		}
	}
	if (undo_room(6))
		did(DID_INSERT, at, n);
}

u8 doc_insert(u16 at, const u8 *letters, const u8 *looks, u8 look, u8 n)
{
	u8 i;

	if (gap_long() < n)
		return 0;
	if (looks == NULL) {
		for (i = 0; i < n; i++)
			run_look[i] = look;
		looks = run_look;
	}
	put_in(at, letters, looks, n);
	did_insert(at, n);
	return 1;
}

void doc_delete(u16 at, u16 n)
{
	u16 kept = 0, where;
	u8  some, keep;

	if (!n)
		return;
	doc_changed = 1;
	keep = n < 30000 && undo_room((doc_looks ? n * 2 : n) + 6);
	if (!keep)
		undo_top = 0;                           /* what was done before can no longer be undone either */
	where = undo_top;
	while (kept < n) {
		some = n - kept > 240 ? 240 : (u8)(n - kept);
		doc_read(at, some);
		if (keep) {
			far_write(PART_UNDO, where + kept, run, some);
			if (doc_looks)
				far_write(PART_UNDO, where + n + kept, run_look, some);
		}
		take_out(at, some);
		kept += some;
	}
	if (!keep)
		return;
	undo_top += doc_looks ? n * 2 : n;
	did(DID_DELETE, at, n);
}

static void write_looks(u16 at, u8 n)           /* from run_look[] */
{
	gap_to(at);                                     /* then they are all behind the gap */
	far_write(PART_LOOKS, at + gap_long(), run_look, n);
}

void doc_style(u16 at, u16 n, u8 look, u8 on)
{
	u16 kept = 0, where;
	u8  some, i, keep;

	if (!n || !doc_looks)
		return;
	doc_changed = 1;
	keep = undo_room(n + 6);
	if (!keep)
		undo_top = 0;
	where = undo_top;
	while (kept < n) {
		some = n - kept > 240 ? 240 : (u8)(n - kept);
		doc_read(at + kept, some);
		if (keep)
			far_write(PART_UNDO, where + kept, run_look, some);
		for (i = 0; i < some; i++) {
			if (on)
				run_look[i] |= look;
			else
				run_look[i] &= (u8)~look;
		}
		write_looks(at + kept, some);
		kept += some;
	}
	if (!keep)
		return;
	undo_top += n;
	did(DID_STYLE, at, n);
}

u8 doc_has_style(u16 at, u16 n, u8 look)
{
	u8 some, i;

	while (n) {
		some = n > 240 ? 240 : (u8)n;
		some = doc_read(at, some);
		if (!some)
			return 1;
		for (i = 0; i < some; i++)
			if (!(run_look[i] & look) && run[i] != NEW_LINE)
				return 0;
		at += some;
		n -= some;
	}
	return 1;
}

static __noinline void undo_insert(u16 at, u16 n)
{
	u8 some;

	while (n) {
		some = n > 240 ? 240 : (u8)n;
		doc_read(at, some);
		take_out(at, some);
		n -= some;
	}
}

static __noinline void undo_style(u16 at, u16 n)
{
	u16 kept = 0;
	u8  some;

	undo_top -= n;
	while (kept < n) {
		some = n - kept > 240 ? 240 : (u8)(n - kept);
		far_read(PART_UNDO, undo_top + kept, run_look, some);
		write_looks(at + kept, some);
		kept += some;
	}
}

static __noinline void undo_delete(u16 at, u16 n)
{
	u16 kept = 0;
	u8  some;

	undo_top -= n;
	if (doc_looks)
		undo_top -= n;
	while (kept < n) {
		some = n - kept > 240 ? 240 : (u8)(n - kept);
		far_read(PART_UNDO, undo_top + kept, run, some);
		if (doc_looks)
			far_read(PART_UNDO, undo_top + n + kept, run_look, some);
		put_in(at + kept, run, run_look, some);
		kept += some;
	}
}

/* The last thing done, undone; where the caret goes then.  */
static __noinline u16 undo_one(void)
{
	u16 at = get16(last_did + 1), n = get16(last_did + 3);

	undo_top -= 6;
	if (last_did[0] == DID_INSERT) {
		undo_insert(at, n);
		return at;
	}
	if (last_did[0] == DID_STYLE)
		undo_style(at, n);
	else
		undo_delete(at, n);
	return at + n;
}

u16 doc_undo(void)
{
	u16 to = NOWHERE;
	u8  step;

	if (!undo_top)
		return NOWHERE;
	read_did();
	step = last_did[5];
	while (undo_top && last_did[5] == step) {
		to = undo_one();
		if (undo_top)
			read_did();
	}
	undo_now++;
	doc_changed = 1;
	return to;
}

/* ---- looking for things ---- */
u16 doc_line_start(u16 at)
{
	u8 n, i;

	while (at) {
		n = at > 64 ? 64 : (u8)at;
		doc_read(at - n, n);
		for (i = n; i; i--)
			if (run[i - 1] == NEW_LINE)
				return at - n + i;
		at -= n;
	}
	return 0;
}

u16 doc_line_end(u16 at)
{
	u8 n, i;

	for (;;) {
		n = doc_read(at, 64);
		if (!n)
			return doc_length;
		for (i = 0; i < n; i++)
			if (run[i] == NEW_LINE)
				return at + i;
		at += n;
	}
}

static u8 folded(u8 letter)                     /* a capital as a small one */
{
	if ((letter >= 'A' && letter <= 'Z') || (letter >= 192 && letter < 224))
		return (u8)(letter + 32);
	return letter;
}

static u16 find_between(u16 at, u16 to, const char *words, u8 length)
{
	u8 n, i, k, first = folded((u8)words[0]);

	while (at < to) {
		n = doc_read(at, 200);
		if (n < length)
			return NOWHERE;
		for (i = 0; i + length <= n; i++) {
			if (folded(run[i]) != first)
				continue;
			for (k = 1; k < length; k++)
				if (folded(run[i + k]) != folded((u8)words[k]))
					break;
			if (k == length)
				return at + i;
		}
		at += i;                                /* what is left may be the beginning of it */
	}
	return NOWHERE;
}

u16 doc_find(u16 from, const char *words)
{
	u8  length = text_length(words);
	u16 at;

	if (!length)
		return NOWHERE;
	at = find_between(from, doc_length, words, length);
	return at == NOWHERE ? find_between(0, doc_length, words, length) : at;
}

u16 doc_words(void)
{
	u16 at = 0, many = 0;
	u8  n, i, in = 0;

	for (;;) {
		n = doc_read(at, 240);
		if (!n)
			return many;
		for (i = 0; i < n; i++) {
			if (run[i] == ' ' || run[i] == NEW_LINE)
				in = 0;
			else if (!in && (run[i] >= 192 || folded(run[i]) >= 'a' || (run[i] >= '0' && run[i] <= '9'))) {
				in = 1;
				many++;
			}
		}
		at += n;
	}
}

/* ---- the clipboard ---- */
u16 clip_length;
static u8 clip_looks;

void clip_copy(u16 at, u16 n)
{
	u16 done = 0;
	u8  some;

	if (n > CLIP_MOST)
		n = CLIP_MOST;
	clip_looks = doc_looks;
	while (done < n) {
		some = n - done > 240 ? 240 : (u8)(n - done);
		doc_read(at + done, some);
		far_write(PART_CLIP, done, run, some);
		if (doc_looks)
			far_write(PART_CLIP, CLIP_ROOM + done, run_look, some);
		done += some;
	}
	clip_length = n;
}

u8 clip_paste(u16 at)
{
	u16 done = 0;
	u8  some;

	while (done < clip_length) {
		some = clip_length - done > 240 ? 240 : (u8)(clip_length - done);
		far_read(PART_CLIP, done, run, some);
		if (clip_looks && doc_looks)
			far_read(PART_CLIP, CLIP_ROOM + done, run_look, some);
		if (!doc_insert(at + done, run, clip_looks && doc_looks ? run_look : NULL, 0, some))
			return 0;
		done += some;
	}
	return 1;
}

u16 doc_line_number(u16 at)                     /* from 1 */
{
	if (at <= gap_at)
		return far_count(PART_LETTERS, 0, at, NEW_LINE) + 1;
	return far_count(PART_LETTERS, 0, gap_at, NEW_LINE) + far_count(PART_LETTERS, gap_at + gap_long(), at - gap_at, NEW_LINE) + 1;
}
