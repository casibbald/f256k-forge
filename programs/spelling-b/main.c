/* Spelling B on the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.  One translation unit.
 * The words of a level are kept at $A000 (words.c). */
#include "../kit/machine.h"
#define ICONS_PACKED
#define PROG_FOLDER "Games/Educational/Spelling B"
#include "spell.h"
#include "gen_assets.h"         /* this program's own: it keeps src/gen_assets.h out */
#define PROG_VOICE
#include "../kit/voice.h"
#include "../kit/kit_k2.c"
#include "../kit/kit.c"
#include "words.c"
#include "spell.c"
#include "../../src/ui.c"
#include "../../src/names.c"
#include "../../src/plat_k2.c"
#include "../kit/voice_k2.c"
