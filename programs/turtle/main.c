/* Turtle on the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.  One translation unit.
 * The orders, cut into pieces, are at $A000 (logo.c); the page to draw on is at $020000 (page_k2.c). */
#define ICONS_APART             /* (Makefile) */
#include "../kit/machine.h"
#define PROG_FOLDER "Applications/Programming/Turtle"
#define PROG_IDLE               /* the turtle runs between keys */
#include "turtle.h"
#include "gen_assets.h"         /* this program's own: it keeps src/gen_assets.h out */
#include "../kit/kit_k2.c"
#include "../kit/kit.c"
#include "logo.c"
#include "turtle.c"
#include "../../src/ui.c"
#include "../../src/names.c"
#include "../../src/plat_k2.c"
#include "../kit/page_k2.c"
