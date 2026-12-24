/* The colours: red, green, blue.  Text colour numbers are in ui.h; graphics colours are what
 * assets/icons.txt counts in, and number 1 there is what the icon stands on. */
#ifndef PALETTE_H
#define PALETTE_H

#define TEXT_COLOURS    8
#define ICON_COLOURS    8

static const unsigned char ground_colour[3] = { 0x9c, 0xc3, 0xb2 };

static const unsigned char text_colour[TEXT_COLOURS][3] = {
	{ 0x75, 0x92, 0x86 },   /* as letters: shadow.  As paper it is see-through */
	{ 0x10, 0x18, 0x20 },   /* ink */
	{ 0xff, 0xff, 0xff },   /* white */
	{ 0x1b, 0x3f, 0xa0 },   /* blue */
	{ 0x66, 0x70, 0x6d },   /* dim */
	{ 0xff, 0xc2, 0x47 },   /* amber */
	{ 0xb3, 0x26, 0x1e },   /* red */
	{ 0xdc, 0xeb, 0xe4 }    /* pale */
};

static const unsigned char icon_colour[ICON_COLOURS][3] = {
	{ 0, 0, 0 },            /* see-through */
	{ 0xff, 0xff, 0xff },   /* what it stands on: white, or the ground */
	{ 0x10, 0x18, 0x20 },
	{ 0xff, 0xff, 0xff },
	{ 0x1b, 0x3f, 0xa0 },
	{ 0xff, 0xc2, 0x47 },
	{ 0xc9, 0x8a, 0x12 },
	{ 0xc4, 0xcf, 0xca }
};

#endif
