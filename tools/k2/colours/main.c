/* First a ruler for the edges: frames of figures, 0 on the very edge, 1 one letter further in ...  The smallest figure that
 * is seen whole on each side is how much a television cuts off.  Then, with any key, a chart: red, green, blue and grey, each in four strengths, then letters.  What does a television make of them?  A
 * photograph of it tells.  "make colour-test" starts it over the cable. */
#include "../../../programs/kit/machine.h"
#define PROG_FOLDER "Applications"
#include "../../../programs/kit/kit.h"
#include "gen_assets.h"
#include "../../../programs/kit/kit_k2.c"
#include "../../../programs/kit/kit.c"
#include "../../../src/ui.c"
#include "../../../src/names.c"

static const u8 strength[4] = { 0x40, 0x80, 0xc0, 0xff };
static const char *const row_name[4] = { "RED", "GREEN", "BLUE", "GREY" };

static __noinline void chart_colours(void)
{
	u8 row, k, v, c;
	u16 at;

	for (row = 0; row < 4; row++)
		for (k = 0; k < 4; k++) {
			v = strength[k];
			c = (u8)(row * 4 + k);
			for (at = VKY_TXT_FGLUT + (u16)c * 4;; at = VKY_TXT_BGLUT + (u16)c * 4) {
				POKE(at, row >= 2 ? v : 0);
				POKE(at + 1, row == 1 || row == 3 ? v : 0);
				POKE(at + 2, row == 0 || row == 3 ? v : 0);
				if (at >= VKY_TXT_BGLUT)
					break;
			}
		}
}

static u8 page_now;

static __noinline void edges(void)
{
	u8 n, i;

	for (n = 0; n < 8; n++) {
		for (i = n; i < COLS - n; i++) {
			plat_fill(i, n, (u8)('0' + n), 1, n & 1 ? 0xf0 : 0x60);
			plat_fill(i, (u8)(ROWS - 1 - n), (u8)('0' + n), 1, n & 1 ? 0xf0 : 0x60);
		}
		for (i = n; i < ROWS - n; i++) {
			plat_fill(n, i, (u8)('0' + n), 1, n & 1 ? 0xf0 : 0x60);
			plat_fill((u8)(COLS - 1 - n), i, (u8)('0' + n), 1, n & 1 ? 0xf0 : 0x60);
		}
	}
	large(20, 26, 'E', 0xf0);
	large(25, 26, 'D', 0xf0);
	large(30, 26, 'G', 0xf0);
	large(35, 26, 'E', 0xf0);
	large(40, 26, 'S', 0xf0);
}

static __noinline void chart(void)
{
	u8 row, k, y;

	clear_rows(0, ROWS);
	for (row = 0; row < 4; row++)
		for (k = 0; k < 4; k++)
			for (y = 0; y < 9; y++)
				plat_fill((u8)(18 + k * 15), (u8)(5 + row * 11 + y), G_FULL, 13, (u8)((row * 4 + k) << 4));
	for (row = 0; row < 4; row++)
		ui_text(8, (u8)(9 + row * 11), row_name[row], 0xf0);
	ui_text(8, 50, "LETTERS   LETTERS", 0xf0);
	large(40, 49, 'A', 0xf0);
	large(46, 49, 'B', 0xf0);
	large(52, 49, 'C', 0xf0);
}

static __noinline void turn(void)
{
	clear_rows(0, ROWS);
	if (page_now)
		chart();
	else
		edges();
	chart_colours();
	POKE(VKY_TM2_CTRL, 0);
	POKE(VKY_MSTR_CTRL_1, 0x20);
}

void prog_start(const char *home, u16 seed)
{
	(void)home;
	(void)seed;
	page_now = 0;
	turn();
}

void prog_tick(void)
{
}

u8 prog_key(u8 key)
{
	if (leaves(key))
		return KIT_LEAVE;
	page_now ^= 1;
	turn();
	return KIT_STAY;
}

#include "../../../src/plat_k2.c"
