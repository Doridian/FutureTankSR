/* What 3370 (us 0x80012B70-0x80016ED0, not C yet) defines that other
   objects use, by address (docs/DECOMPILING.md, "Headers"). */
#ifndef OBJ_3370_H
#define OBJ_3370_H

#include "common.h"

/* polled while a CD read is waiting (48A24): non-zero gives up on it */
s32 func_800144E8(void);

#endif /* OBJ_3370_H */
