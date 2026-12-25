/* A chart: red, green, blue and grey, each in four strengths, then letters.  What does a television make of them?  A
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

void prog_start(const char *home, u16 seed)
{
	u8 row, k, y;

	(void)home;
	(void)seed;
	POKE(VKY_MSTR_CTRL_1, 0x20);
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
	POKE(VKY_BKG_COL_B, 0);
	POKE(VKY_BKG_COL_G, 0);
	POKE(VKY_BKG_COL_R, 0);
	chart_colours();
}

void prog_tick(void)
{
}

u8 prog_key(u8 key)
{
	return leaves(key) ? KIT_LEAVE : KIT_STAY;
}

#include "../../../src/plat_k2.c"
