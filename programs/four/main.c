/* Four in a Row on the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.  One translation unit.
 * Which lines a cell is in is kept at $A000. */
#include "../kit/machine.h"
#define PROG_FOLDER "Games/Board Games/Four in a Row"
#define PROG_IDLE               /* the K2 thinks between keys */
#include "four.h"
#include "gen_assets.h"         /* this program's own: it keeps src/gen_assets.h out */
#include "../kit/kit_k2.c"
#include "../kit/kit.c"
#include "rules.c"
#include "four.c"
#include "../../src/ui.c"
#include "../../src/names.c"
#include "../../src/plat_k2.c"
