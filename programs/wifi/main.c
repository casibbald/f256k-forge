/* Wi-Fi Test on the Foenix F256K2: oscar64 (f256k-support branch) + f256lib-oscar64.  One translation unit. */
#include "../kit/machine.h"
#define PROG_FOLDER "Applications/Utilities/Wi-Fi Test"
#include "wifi.h"
#include "gen_assets.h"         /* this program's own: it keeps src/gen_assets.h out */
#include "../kit/kit_k2.c"
#include "../kit/net_k2.c"
#include "../kit/net.c"
#include "../kit/kit.c"
#include "wifi.c"
#include "../../src/ui.c"
#include "../../src/names.c"
#include "../../src/plat_k2.c"
