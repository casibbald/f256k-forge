/* Pictures of the desktop for the documents, as the K2 would show them. */
#include "sample_card.h"
#include "../src/desk.h"

static void take(const char *name, const char *keys)
{
	host_card = sample_card;
	host_put_file("/System/names.txt", "Forge names 1\nnow 2\n1 0 Anna\n2 6 Boris\n3 3 Mila\n");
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
	take("build/names.ppm", "\003\016\015");
	take("build/faces.ppm", "\003\016\015\006\006\015Viktor\015\006\006");
	return 0;
}
