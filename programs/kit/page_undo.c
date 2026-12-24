#include "page.h"

/* The page is 245 parts of 256 dots.  Before one is drawn on for the first time in a step, it is put aside; to go back
 * a step, its parts are put back.  When there is no more room, the oldest step is forgotten. */
#define STEPS           40

static u8  undo_part[PAGE_STORE];               /* which part is in each place of the store; they go round */
static u16 undo_first, undo_used, undo_length[STEPS];
static u8  undo_steps, undo_seen[(PAGE_PARTS + 7) / 8];

static void nothing_seen(void)
{
	u8 i;

	for (i = 0; i < (PAGE_PARTS + 7) / 8; i++)
		undo_seen[i] = 0;
}

static void forget_oldest(void)
{
	u8 i;

	undo_first += undo_length[0];
	if (undo_first >= PAGE_STORE)
		undo_first -= PAGE_STORE;
	undo_used -= undo_length[0];
	undo_steps--;
	for (i = 0; i < undo_steps; i++)
		undo_length[i] = undo_length[i + 1];
}

void undo_clear(void)
{
	undo_first = undo_used = 0;
	undo_steps = 0;
}

void undo_start(void)
{
	nothing_seen();
	if (undo_steps && !undo_length[undo_steps - 1])
		return;                                 /* the last one did nothing */
	if (undo_steps == STEPS)
		forget_oldest();
	undo_length[undo_steps++] = 0;
}

void undo_touch(u8 part)
{
	static const u8 bit[8] = { 1, 2, 4, 8, 16, 32, 64, 128 };
	u16 at;
	u8  b = bit[part & 7], i = part >> 3;

	if (undo_seen[i] & b)
		return;
	if (!undo_steps)
		return;
	undo_seen[i] |= b;
	if (undo_used == PAGE_STORE)
		forget_oldest();                        /* a step is never as large as the store: there is another */
	at = undo_first + undo_used;
	if (at >= PAGE_STORE)
		at -= PAGE_STORE;
	page_part(part, at, 0);
	undo_part[at] = part;
	undo_used++;
	undo_length[undo_steps - 1]++;
}

u8 undo_back(u8 keep)
{
	u16 at, n;

	if (undo_steps && !undo_length[undo_steps - 1] && !keep)
		undo_steps--;
	if (!undo_steps)
		return 0;
	n = undo_length[undo_steps - 1];
	while (n) {
		undo_used--;
		at = undo_first + undo_used;
		if (at >= PAGE_STORE)
			at -= PAGE_STORE;
		page_part(undo_part[at], at, 1);
		n--;
	}
	undo_length[undo_steps - 1] = 0;
	nothing_seen();
	if (!keep)
		undo_steps--;
	return 1;
}
