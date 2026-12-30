#include "ui.h"

u8 text_length(const char *text)
{
	u8 n = 0;

	while (text[n])
		n++;
	return n;
}

void ui_text(u8 x, u8 y, const char *text, u8 colour)
{
	plat_put(x, y, text, text_length(text), colour);
}

/* A box with a thin outline. */
void ui_box(u8 x, u8 y, u8 width, u8 height, u8 paper)
{
	u8 colour = INK(C_INK, paper), right = (u8)(x + width - 1), bottom = (u8)(y + height - 1), row;

	plat_fill(x, y, G_TOP_LEFT, 1, colour);
	plat_fill((u8)(x + 1), y, G_LINE_TOP, (u8)(width - 2), colour);
	plat_fill(right, y, G_TOP_RIGHT, 1, colour);
	for (row = (u8)(y + 1); row < bottom; row++) {
		plat_fill(x, row, G_LINE_LEFT, 1, colour);
		plat_fill((u8)(x + 1), row, ' ', (u8)(width - 2), colour);
		plat_fill(right, row, G_LINE_RIGHT, 1, colour);
	}
	plat_fill(x, bottom, G_BOTTOM_LEFT, 1, colour);
	plat_fill((u8)(x + 1), bottom, G_LINE_BOTTOM, (u8)(width - 2), colour);
	plat_fill(right, bottom, G_BOTTOM_RIGHT, 1, colour);
}

static void shade(u8 x, u8 y, u8 glyph)
{
	if (x < COLS && y < ROWS)
		plat_fill(x, y, glyph, 1, INK(C_SHADOW, plat_colour_at(x, y) & 15));
}

/* Half a cell of shadow to the right of a box and under it, on whatever is there. */
void ui_shadow(u8 x, u8 y, u8 width, u8 height)
{
	u8 i;

	for (i = 1; i < height; i++)
		shade((u8)(x + width), (u8)(y + i), G_LEFT);
	for (i = 1; i < width; i++)
		shade((u8)(x + i), (u8)(y + height), G_UPPER);
	shade((u8)(x + width), (u8)(y + height), G_CORNER);
}

/* A line across a box, from side to side. */
void ui_rule(u8 x, u8 y, u8 width, u8 paper)
{
	u8 colour = INK(C_INK, paper);

	plat_fill(x, y, G_RULE_LEFT, 1, colour);
	plat_fill((u8)(x + 1), y, G_RULE, (u8)(width - 2), colour);
	plat_fill((u8)(x + width - 1), y, G_RULE_RIGHT, 1, colour);
}

/* A bar two rows high with row y in its middle: that row, and half of the rows above and below. */
void ui_bar(u8 x, u8 y, u8 width, u8 paper, u8 outside)
{
	plat_fill(x, (u8)(y - 1), G_LOWER, width, INK(paper, outside));
	plat_fill(x, y, ' ', width, INK(C_INK, paper));
	plat_fill(x, (u8)(y + 1), G_UPPER, width, INK(paper, outside));
	if (outside == C_CLEAR) {               /* the K2 shows a line where clear paper meets opaque: letters do not */
		plat_fill(x, y, G_FULL, 1, INK(paper, outside));
		plat_fill((u8)(x + width - 1), y, G_FULL, 1, INK(paper, paper));
	}
}

/* Beside the edge the bar goes as far as the line of the box, elsewhere over half of the rows above and below. */
void ui_choice(u8 x, u8 y, u8 width, u8 i, u8 n, u8 on)
{
	u8 paper = on ? C_BLUE : C_WHITE, edge = INK(C_INK, paper), half = INK(paper, C_WHITE);

	x++;
	width -= 2;
	y = MENU_ROW(y, i);
	plat_fill(x, (u8)(y - 1), i ? G_LOWER : G_LINE_TOP, width, i ? half : edge);
	plat_fill(x, y, ' ', width, edge);
	i = i + 1 == n;
	plat_fill(x, (u8)(y + 1), i ? G_LINE_BOTTOM : G_UPPER, width, i ? edge : half);
}

/* Words on a small bar of their own. */
void ui_label(u8 centre, u8 y, const char *text, u8 paper, u8 letters, u8 outside)
{
	u8 length = text_length(text), x = (u8)(centre - (length + 2) / 2);

	ui_bar(x, y, (u8)(length + 2), paper, outside);
	plat_put((u8)(x + 1), y, text, length, INK(letters, paper));
}
