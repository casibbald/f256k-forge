/* A card to try things on. */
#include "plat_host.h"

static const struct host_file sample_card[] = {
	{ "/.Spotlight-V100", 1, 0 },
	{ "/System Volume Information", 1, 0 },
	{ "/readme.txt", 0, 6 },
	{ "/Documents", 1, 0 },
	{ "/Documents/ideas.txt", 0, 2 },
	{ "/System", 1, 0 },
	{ "/System/settings.txt", 0, 1 },
	{ "/Projects", 1, 0 },
	{ "/Projects/numbers.pas", 0, 2 },
	{ "/Projects/hello.bas", 0, 1 },
	{ "/Projects/Examples", 1, 0 },
	{ "/Projects/Examples/a.txt", 0, 1 }, { "/Projects/Examples/b.txt", 0, 1 }, { "/Projects/Examples/c.txt", 0, 1 },
	{ "/Projects/Examples/d.txt", 0, 1 }, { "/Projects/Examples/e.txt", 0, 1 }, { "/Projects/Examples/f.txt", 0, 1 },
	{ "/Projects/Examples/g.txt", 0, 1 }, { "/Projects/Examples/h.txt", 0, 1 }, { "/Projects/Examples/i.txt", 0, 1 },
	{ "/Projects/Examples/a very long name indeed.txt", 0, 70000 },
	{ "/Applications", 1, 0 },
	{ "/Applications/Piano Coach", 1, 0 },
	{ "/Applications/Piano Coach/clair.pcs", 0, 4 },
	{ "/Applications/Piano Coach/Coach.PGZ", 0, 124 },
	{ "/Applications/Games", 1, 0 },
	{ "/Applications/Games/Snake", 1, 0 },
	{ "/Applications/Games/Snake/snake.pgz", 0, 42 },
	{ "/Applications/Games/Invaders", 1, 0 },
	{ "/Applications/Games/Invaders/invaders.pgz", 0, 96 },
	{ "/Applications/Empty", 1, 0 },
	{ "/old", 1, 0 },
	{ "/old/old.pgz", 0, 10 },
	{ 0, 0, 0 }
};

/* Empty files look like folders to the kernel; one name is not in letters we have. */
static const struct host_file odd_card[] = {
	{ "/elise.dat", 1, 0 },
	{ "/v1.2", 1, 0 },
	{ "/v1.2/game.pgz", 0, 8 },
	{ "/\001", 1, 0 },
	{ 0, 0, 0 }
};

static const struct host_file bare_card[] = { { 0, 0, 0 } };
