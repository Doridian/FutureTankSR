/* FutureTankSR: the functions the game's C calls that are still asm and
   keep their address names, library code no single name fits
   (docs/LIBRARIES.md) or code no signature explains: stubs. */
#include "common.h"
#include "port.h"

/* 624C8: LIBSND's SsInit or SsInitHot (the same code), 49BA0's func_80059588 */
void func_80071CC8(void) {
    PORT_STUB();
}

/* 633B4: code several library objects have (LIBSND's SSQUIT.OBJ and
   SSNOFF.OBJ among them: objects.us.txt), 49BA0's sound shut-down */
void func_80072BB4(void) {
    PORT_STUB();
}

/* 6A07C, after LIBCARD's FORMAT.OBJ, code no signature explains (3370's
   func_800176E4 takes 1 from it for "bu00:" as the card being there); no
   card: 0 */
s32 func_8007987C(char *device) {
    (void) device;
    PORT_STUB();
    return 0;
}
