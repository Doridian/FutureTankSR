/* The sine table: D_8008EED0, in .data (the 3370 piece; its owner isn't C
   yet), 0x800 entries for half a turn (4096 = 1.0, 4096 angles a turn);
   the other half is the first negated, so the code reads
   -D_8008EED0[a - 0x800] there (the asm's D_8008DED0, a label splat makes
   for D_8008EED0 - 0x1000).  Used by D924, 1CCE8, 1F950, 259C4, 33060,
   34B68, 46130 and 4B16C. */
#ifndef GAME_TRIG_H
#define GAME_TRIG_H

#include "common.h"

extern s16 D_8008EED0[0x800];

/* The sine of a (4096 a turn; 4096 = 1), as the game inlines it (34B68:
   written with an if, or the cosine as trig_sin(a + 0x400), GCC makes other
   code of func_8004FB54 and func_800516DC). */
static inline s32 trig_sin(s32 a) {
    a &= 0xFFF;
    return a >= 0x800 ? -D_8008EED0[a - 0x800] : D_8008EED0[a];
}

/* The cosine: the sine a quarter turn on. */
static inline s32 trig_cos(s32 a) {
    a = (a + 0x400) & 0xFFF;
    return a >= 0x800 ? -D_8008EED0[a - 0x800] : D_8008EED0[a];
}

#endif /* GAME_TRIG_H */
