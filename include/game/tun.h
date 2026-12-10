/* Tables of the level's .TUN file that more than one object knows the
   layout of: 1C4B8's func_8002BEA0 reads each whole (the size read in the
   comment) into .data (the 3370 piece; its owner isn't C yet), D924 uses
   them.  The rest of what it reads is declared in include/1C4B8.h. */
#ifndef GAME_TUN_H
#define GAME_TUN_H

#include "common.h"

/* D924's func_8001F2C8 sets one of its pool's objects up from one; each
   value with a random part, unk14 plus up to unk18 and so on */
typedef struct UnkStruct_800D4BD4 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s32 unk48;
} UnkStruct_800D4BD4;
SIZE_CHECK(UnkStruct_800D4BD4, 0x4C);

extern u8 D_800D2F60[18][4];                /* 0x48: rows D924's units step through (their unk478) */
extern s32 D_800D45C8[5];                   /* 0x14: the last word has a label of its own, D_800D45D4 */
extern UnkStruct_800D4BD4 D_800D4BD4[17];   /* 0x50C */

#endif /* GAME_TUN_H */
