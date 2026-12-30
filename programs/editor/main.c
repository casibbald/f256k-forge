/* The Editor on the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.  One translation unit.
 * The list of files is kept at $A000. */
#define FONT_APART
#define ICONS_APART             /* (Makefile) */
#include "../kit/machine.h"
/* (It has no files beside it, and no room for a longer name.) */
#define PROG_FOLDER "Applications/Editor"
#define PROG_KEYS               /* CTRL and SHIFT, and keys that go on while they are held */
#include "editor.h"
#include "gen_assets.h"         /* this program's own: it keeps src/gen_assets.h out */
#include "../kit/kit_k2.c"
#include "../kit/kit.c"
#include "doc.c"
#include "lang.c"
#include "files.c"
#include "view.c"
#include "editor.c"
#include "../../src/ui.c"
#include "../../src/names.c"
#include "../../src/plat_k2.c"
#include "../kit/sheet_k2.c"
#include "run_k2.c"
