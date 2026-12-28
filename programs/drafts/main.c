/* Drafts on the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.  One translation unit.
 * The lists of moves and the positions to go back to are kept at $A000. */
#include "../kit/machine.h"
#define PROG_FOLDER "Games/Board Games/Drafts"
#define PROG_IDLE               /* the K2 thinks between keys */
#include "drafts.h"
#include "gen_assets.h"         /* this program's own: it keeps src/gen_assets.h out */
#include "../kit/kit_k2.c"
#include "../kit/kit.c"
#include "rules.c"
#include "drafts.c"
#include "../../src/ui.c"
#include "../../src/names.c"
#include "../../src/plat_k2.c"
