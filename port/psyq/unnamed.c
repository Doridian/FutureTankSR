/* FutureTankSR: the functions the game's C calls that are still asm and
   keep their address names, library code no single name fits
   (docs/LIBRARIES.md) or code no signature explains: stubs.  (624C8's
   func_80071CC8 and 633B4's func_80072BB4, libsnd's, are port/spu's.) */
#include "common.h"
#include "port.h"

/* 6A07C, after LIBCARD's FORMAT.OBJ, code no signature explains (3370's
   func_800176E4 takes 1 from it for "bu00:" as the card being there); no
   card: 0 */
s32 func_8007987C(char *device) {
    (void) device;
    PORT_STUB();
    return 0;
}
