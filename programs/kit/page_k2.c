/* The page on the K2: a bitmap at $020000, seen through the 8 KB at $A000 while a dot is put on it.  Nothing here
 * may use the tables that are at $A000 otherwise. */
#include "page.h"

#define PAGE_AT         0x020000ul
#define PAGE_BLOCK      16              /* the same, as a block of 8 KB */

static u8 page_ready;

void page_show(u8 on)
{
	u8 i;

	if (!page_ready) {
		page_ready = 1;
		POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_1);
		for (i = 0; i < PAGE_COLOURS; i++)
			set_colour(VKY_GR_CLUT_2 + i * 4, page_colour[i]);
		POKE_MEMMAP(MMU_IO_CTRL, MMU_IO_PAGE_0);
		POKEA(VKY_BM0_ADDR_L, PAGE_AT);
		POKE(VKY_BM1_CTRL, 0);
		POKE(VKY_BM2_CTRL, 0);
		POKE(VKY_LAYER_CTRL_0, 0x10);
		POKE(VKY_LAYER_CTRL_1, 0x02);
	}
	POKE(VKY_BM0_CTRL, on ? 1 | 2 << 1 : 0);        /* with the colours of table 2 */
	POKE(VKY_MSTR_CTRL_0, on ? VIDEO_MODE | VKY_BITMAP : VIDEO_MODE);
}

/* 256 dots at a time: 15 times that is the rows above the page, and 260 times ends it. */
void page_clear(u8 colour)
{
	u16 part;
	u8  n, now, was = PEEK(MMU_MEM_BANK_5);
	volatile byte *to;

	for (part = 0; part < 300; part++) {
		POKE(MMU_MEM_BANK_5, (byte)(PAGE_BLOCK + (part >> 5)));
		to = (volatile byte *)(0xa000u + ((part & 31) << 8));
		now = part >= PAGE_TOP * 5 / 4 && part < PAGE_END * 5 / 4 ? colour : 0;
		n = 0;
		do
			to[n] = now;
		while (++n);
	}
	POKE(MMU_MEM_BANK_5, was);
}

void page_dot(u16 x, u8 y, u8 colour)
{
	u16 low = ((u16)y << 6) + x;                    /* 320 y + x = 256 (y + low / 256) + the rest of low */
	u16 high = (u16)y + (low >> 8);
	u8  was = PEEK(MMU_MEM_BANK_5);

	POKE(MMU_MEM_BANK_5, (byte)(PAGE_BLOCK + (high >> 5)));
	*(volatile byte *)(0xa000u + ((high & 31) << 8) + (low & 255)) = colour;
	POKE(MMU_MEM_BANK_5, was);
}

void page_box(u16 x, u8 y, u8 width, u8 height, u8 colour)
{
	u16 low, high, at;
	u8  block, n, was = PEEK(MMU_MEM_BANK_5);

	for (; height; height--) {
		low = ((u16)y << 6) + x;                /* as in page_dot() */
		high = (u16)y + (low >> 8);
		block = (u8)(PAGE_BLOCK + (high >> 5));
		at = 0xa000u + ((high & 31) << 8) + (low & 255);
		POKE(MMU_MEM_BANK_5, block);
		for (n = width; n; n--) {
			*(volatile byte *)at = colour;
			at++;
			if (at == 0xc000u) {
				at = 0xa000u;
				block++;
				POKE(MMU_MEM_BANK_5, block);
			}
		}
		y++;
	}
	POKE(MMU_MEM_BANK_5, was);
}

void page_sprite(u8 slot, u8 kind, int x, int y)
{
	uint16_t sprite = VKY_SP0_CTRL + slot * 8;

	POKE(sprite, 0);
	POKEA(sprite + 1, ICONS_AT + ((uint32_t)kind << 10));
	POKEW(sprite + 4, (uint16_t)(x + 32 - ICON_EDGE));
	POKEW(sprite + 6, (uint16_t)(y + 32 - ICON_EDGE));
	POKE(sprite, 1);
}
