/* The pad's state (.data, the 3370 piece; its owner isn't C yet): filled
   by 3370's func_80017EEC, tested by 8E34's func_80018F6C.  Used by 48EB4.

   The original's files didn't all declare it alike.  48EB4's code needs GCC
   to see an object of 8 bytes or less (with -G8 it then thinks the address
   is cheap and loads through it again, func_80058ECC); 49BA0's needs an
   object GCC can't size (it keeps the address in a register,
   func_8005A458), so 49BA0.h declares it with an incomplete type instead
   of including this.  1CCE8 uses the word after it, D_8008E6B0, too; the
   whole layout comes with 3370's C. */
#ifndef GAME_PAD_H
#define GAME_PAD_H

#include "common.h"

typedef struct UnkStruct_8008E6AC {
    /* 0x0 */ u32 unk0; /* buttons held: 0x40 skips the movie */
} UnkStruct_8008E6AC;
SIZE_CHECK(UnkStruct_8008E6AC, 0x4);
extern UnkStruct_8008E6AC D_8008E6AC;

void func_80017EEC(UnkStruct_8008E6AC *pad);            /* 3370: reads the pad */
s32 func_80018F6C(UnkStruct_8008E6AC *pad, s32 button); /* 8E34: a button pressed */

#endif /* GAME_PAD_H */
