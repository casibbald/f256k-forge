/* Which of Forge's screen settings does a television not take?  Nine pictures; each says its number and beeps it too, for
 * when it is not to be seen.  Any key: the next.  RUN STOP: back to Forge.  "make screen-test" starts it over the cable. */
#include "../../../programs/kit/machine.h"
#define PROG_FOLDER "Applications"
#include "../../../programs/kit/kit.h"
#include "gen_assets.h"
#include "../../../src/palette.h"
#include "../../../programs/kit/kit_k2.c"
#include "../../../programs/kit/kit.c"
#include "../../../src/ui.c"
#include "../../../src/names.c"

#define SOLID_BLOCK     16              /* $020000: one tile of 16 x 16 dots in the ground's colour, then the map */

static u8 shown_now, beeps, beep_wait;

/* paper of the whole screen, VKY_MSTR_CTRL_1, border, and whether the ground is tiles */
static const u8 way_ground[9] = { 0, 1, 0, 1, 0, 0, 0, 1, 1 };
static const u8 way_ctrl[9] =   { 0, 0, 0x30, 0x30, 0x10, 0x20, 0x30, 0x30, 0x31 };
static const u8 way_border[9] = { 0, 0, 0, 0, 0, 0, 0, 1, 0 };
static const u8 way_tiles[9] =  { 0, 0, 0, 0, 0, 0, 1, 0, 0 };
static const char *const way_name[9] = {
	"As the games: black, plain letters", "Coloured ground, plain letters", "Black, Forge's letters", "As Forge does it",
	"Black, letters over all", "Black, second set of letters", "Black, ground of tiles", "As Forge, with a black border", "As Forge, 70 pictures a second"
};

static __noinline void tiles(u8 on)
{
	volatile byte *at = (volatile byte *)0xa000u;
	u8 was = PEEK(MMU_MEM_BANK_5);
	u16 i;

	POKE(VKY_TM0_CTRL, 0);
	if (!on)
		return;
	POKE(MMU_MEM_BANK_5, SOLID_BLOCK);
	for (i = 0; i < 256; i++)
		at[i] = 1;
	for (i = 256; i < 256 + 24 * 18 * 2; i++)
		at[i] = 0;
	POKE(MMU_MEM_BANK_5, was);
	POKEA(VKY_TS0_ADDR_L, 0x020000ul);
	POKE(VKY_TS0_SQUARE, 0);
	POKEA(VKY_TM0_ADDR_L, 0x020100ul);
	POKEW(VKY_TM0_SIZE_X, 24);
	POKEW(VKY_TM0_SIZE_Y, 18);
	POKEW(VKY_TM0_POS_X_L, 0);
	POKEW(VKY_TM0_POS_Y_L, 0);
	POKE(VKY_LAYER_CTRL_0, 0x44);
	POKE(VKY_LAYER_CTRL_1, 4);
	POKE(VKY_TM0_CTRL, 1);
}

static __noinline void show(void)
{
	u8 w = shown_now, g = way_ground[w];

	clear_rows(0, ROWS);
	ui_box(10, 14, 60, 22, C_WHITE);
	large(38, 18, (u8)('1' + w), INK(C_BLUE, C_WHITE));
	ui_text(14, 28, way_name[w], INK(C_INK, C_WHITE));
	ui_text(14, 32, "Any key: the next.   RUN STOP: back to Forge", INK(C_INK, C_WHITE));
	plat_icon(0, 0, 14, 17, ON_WHITE);
	plat_icon(1, 0, 38, 44, ON_GROUND);
	POKE(VKY_BKG_COL_B, g ? ground_colour[2] : 0);
	POKE(VKY_BKG_COL_G, g ? ground_colour[1] : 0);
	POKE(VKY_BKG_COL_R, g ? ground_colour[0] : 0);
	tiles(way_tiles[w]);
	POKE(VKY_BRDR_COL_B, 0);
	POKE(VKY_BRDR_COL_G, 0);
	POKE(VKY_BRDR_COL_R, 0);
	POKE(VKY_BRDR_VERT, 8);
	POKE(VKY_BRDR_HORI, 8);
	POKE(VKY_BRDR_CTRL, way_border[w]);
	POKE(VKY_MSTR_CTRL_1, way_ctrl[w]);
	POKE(VKY_MSTR_CTRL_0, way_tiles[w] ? VKY_TEXT | VKY_OVRLY | VKY_GRAPH | VKY_SPRITE | VKY_TILE : VKY_TEXT | VKY_OVRLY | VKY_GRAPH | VKY_SPRITE);
	beeps = (u8)(w + 1);
	beep_wait = 10;
}

void prog_start(const char *home, u16 seed)
{
	u16 i;

	(void)home;
	(void)seed;
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_1);
	for (i = 0; i < 2048; i++)                      /* the same letters in both sets; the kernel puts its own back */
		POKE(0xc000 + i, gen_font[i]);
	POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
	shown_now = 0;
	show();
}

void prog_tick(void)
{
	if (beep_wait) {
		beep_wait--;
		return;
	}
	if (beeps) {
		beeps--;
		beep_wait = beeps % 5 ? 6 : 12;
		tune(TUNE_RIGHT);
	} else {                                        /* again after a while */
		beeps = (u8)(shown_now + 1);
		beep_wait = 60;
	}
}

u8 prog_key(u8 key)
{
	if (leaves(key))
		return KIT_LEAVE;
	shown_now = shown_now == 8 ? 0 : (u8)(shown_now + 1);
	show();
	return KIT_STAY;
}

#include "../../../src/plat_k2.c"
