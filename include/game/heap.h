/* The game's own allocator's arena (docs/DECOMPILING.md, "Headers"): one
   array of words in .data, handed out from the top down (48A24's
   func_800584B8 takes unk0 words off the top for a file, and gives them
   back by restoring unk0) and, by other objects, from the bottom up
   (unk4).  The debug menu's "Chantemar Heap:", "High Alloc:" and "Low
   Alloc:" probably show it; until the code that prints them says so, the
   names stay the addresses'.  Defined in .data (the 3370 piece); its
   owner isn't C yet. */
#ifndef GAME_HEAP_H
#define GAME_HEAP_H

#include "common.h"

typedef struct UnkStruct_8010304C {
    /* 0x0 */ s32 unk0;        /* index into unk8 of the lowest word handed out from the top */
    /* 0x4 */ s32 unk4;        /* index into unk8 of the first word not handed out from the bottom */
    /* 0x8 */ u32 unk8[0x36DB8]; /* up to D_801DE734 */
} UnkStruct_8010304C;
SIZE_CHECK(UnkStruct_8010304C, 0xDB6E8);

extern UnkStruct_8010304C D_8010304C;
/* set to 1 when the arena has no room for an allocation */
extern s32 D_801DE738;

#endif /* GAME_HEAP_H */
