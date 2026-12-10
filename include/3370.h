/* What 3370 (us 0x80012B70-0x80018634, the game's first object) defines
   that other objects use, and the structs it shows best, by address
   (docs/DECOMPILING.md, "Headers").  3370 starts and stops the machine
   (func_8001420C, func_80014254, func_8001428C), keeps the frame count,
   shows the CD-wait blinker (func_80014398, func_800144E8), reads the
   memory card (func_80017300 on) and the pads (func_80017C34 on). */
#ifndef OBJ_3370_H
#define OBJ_3370_H

#include "common.h"
#include "game/globals.h"
#include "game/pad.h"

void func_800141DC(void);
/* polled while a CD read is waiting (48A24): non-zero gives up on it */
s32 func_800144E8(void);
void func_80017C34(UnkStruct_80018284 *pad);
void func_80017C84(UnkStruct_8008E6AC *pads);
void func_800181AC(UnkStruct_8008E6AC *pads);

#endif /* OBJ_3370_H */
