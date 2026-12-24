/* Pictures of the desktop for the documents, as the K2 would show them. */
#include "sample_card.h"
#include "../src/desk.h"

static void take(const char *name, const char *keys)
{
	host_card = sample_card;
	host_clear();
	desk_start();
	desk_clock(15, 45);
	for (; *keys; keys++)
		desk_key((u8)*keys);
	host_picture(name);
}

int main(void)
{
	take("build/desktop.ppm", "");
	take("build/menus.ppm", "\003\006\006");
	take("build/folder.ppm", "\011\015p\015\015\016\016");
	take("build/about.ppm", "\003\015");
	return 0;
}
