/* Paint on the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.  One translation unit.
 * The page to draw on is at $020000, and what can be undone from $034000 on (page_k2.c). */
#include "../kit/machine.h"
#define PROG_FOLDER "Applications/Creativity/Paint"
#define PROG_IDLE               /* filling goes on between keys */
#define PROG_FRAME              /* arrows and SPACE are held; there may be a mouse */
#define PAGE_UNDO
#include "paint.h"
#include "gen_assets.h"         /* this program's own: it keeps src/gen_assets.h out */
#include "../kit/kit_k2.c"
#include "../kit/kit.c"
#include "../kit/page_undo.c"
#include "draw.c"
#include "paint.c"
#include "../../src/ui.c"
#include "../../src/names.c"
#include "../../src/plat_k2.c"
#include "../kit/page_k2.c"
