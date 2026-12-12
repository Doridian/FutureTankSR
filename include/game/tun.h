/* Tables of the level's .TUN file that more than one object knows the
   layout of: 1C4B8's func_8002BEA0 reads each whole (the size read in the
   comment) into its .data (src/1C4B8.c), D924 uses them.  The rest of what it reads is declared in include/1C4B8.h. */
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

/* The camera's parameters the scripts set (func_80031204 on), passed to
   D924's func_8001ECC4 and func_8001F04C; D_800D4288 has 8 presets, from the
   .TUN file. */
typedef struct UnkStruct_800D6368 {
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
    /* 0x40 */ s16 unk40;
    /* 0x42 */ s16 unk42;
    /* 0x44 */ s16 unk44;
    /* 0x46 */ s16 unk46;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ s16 unk60;
    /* 0x62 */ u16 unk62;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
} UnkStruct_800D6368;
SIZE_CHECK(UnkStruct_800D6368, 0x68);

/* A row of D_800D2F60: indices into a unit's unk490, stepped through by
   its unk478.  A struct, not a u8[4]: D924's func_800212DC and
   func_80021380 only match indexing the rows as structs (an array of
   arrays computes the row's address before the index, a struct's field
   after it). */
typedef struct UnkStruct_800D2F60 {
    /* 0x0 */ u8 unk0[4];
} UnkStruct_800D2F60;
SIZE_CHECK(UnkStruct_800D2F60, 0x4);

extern UnkStruct_800D2F60 D_800D2F60[18];   /* 0x48: rows D924's units step through (their unk478) */
extern s32 D_800D45C8[5];                   /* 0x14: the last word has a label of its own, D_800D45D4 */
extern UnkStruct_800D6368 D_800D4288[8];    /* 0x340 */
extern UnkStruct_800D4BD4 D_800D4BD4[17];   /* 0x50C */

#endif /* GAME_TUN_H */
