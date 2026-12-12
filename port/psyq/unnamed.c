/* FutureTankSR: the functions the game's C calls that are still asm and
   keep their address names, library code no single name fits
   (docs/LIBRARIES.md) or code no signature explains.  (624C8's
   func_80071CC8 and 633B4's func_80072BB4, libsnd's, are port/spu's;
   6A07C's func_8007987C, after LIBCARD's FORMAT.OBJ, is libcard.c's.) */
#include "common.h"
#include "port.h"
