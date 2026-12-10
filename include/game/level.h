/* The level: D_800D8DE8, in .data (the 3370 piece, 0x800D8DE8 on, at least
   0x286BC bytes; its owner isn't C yet).  28D28 loads it from the .LVL
   files; 3370 passes &D_800D8DE8 to 34B68's HUD functions as their first
   argument.  Used by 3370, 8E34, D924, 28D28, 34B68, 4B16C and 5DD08.
   Only the fields some object's C touches are fields; the rest isn't known
   yet. */
#ifndef GAME_LEVEL_H
#define GAME_LEVEL_H

#include "common.h"

typedef struct UnkStruct_800D8DE8 {
    /* 0x00000 */ u8 unk0[0xC];
    /* 0x0000C */ s32 unkC;       /* the heap's bottom when the level started loading (28D28) */
    /* 0x00010 */ u8 unk10[4];
    /* 0x00014 */ char unk14[4];  /* the last chunk's tag (28D28's func_80038CA8) */
    /* 0x00018 */ char unk18;     /* its terminator */
    /* 0x00019 */ u8 unk19[3];
    /* 0x0001C */ u16 unk1C;      /* the largest x (33060) */
    /* 0x0001E */ u16 unk1E;      /* the largest z */
    /* 0x00020 */ u8 unk20[0xC0 - 0x20];
    /* 0x000C0 */ s16 unkC0;
    /* 0x000C2 */ u8 unkC2[4];
    /* 0x000C6 */ s16 unkC6;       /* an image of D_801F85A4, centred on the screen (34B68) */
    /* 0x000C8 */ s16 unkC8;       /* an image of D_801F85A4, on a unit's unk558's spot (34B68) */
    /* 0x000CA */ u8 unkCA[0x10];
    /* 0x000DA */ s16 unkDA[2][3]; /* an image of D_801F85A4 per side, first (34B68) */
    /* 0x000E6 */ u8 unkE6[0x60];
    /* 0x00146 */ s16 unk146[8];   /* the radar's arrow, an image per eighth of a turn (34B68) */
    /* 0x00156 */ u8 unk156[0x286BC - 0x156]; /* at 0x285F8: the ground's primitive pools
                                                (53F38's UnkStruct_80063C64), which 259C4's and
                                                53F38's drawing functions are given */
} UnkStruct_800D8DE8;
SIZE_CHECK(UnkStruct_800D8DE8, 0x286BC);

extern UnkStruct_800D8DE8 D_800D8DE8;

#endif /* GAME_LEVEL_H */
