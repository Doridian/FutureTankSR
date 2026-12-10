/* 2E710 (us 0x8003DF10-0x80042860): the ground.  The map is a grid of
   cells, 256 units square, each with a height at its corner and one at
   its centre; func_8003DF10 interpolates them over the four triangles a
   cell makes.  Something can stand on a cell (its flags' 0x7000), which
   the other height functions take into account. */
#ifndef OBJ_2E710_H
#define OBJ_2E710_H

#include "common.h"
#include "psyq/libgte.h"

/* What stands on a cell of kind 0x1000 */
typedef struct UnkStruct_8003E0FC {
    /* 0x0 */ s16 unk0; /* its top */
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s16 unk4;
    /* 0x6 */ s16 unk6;
    /* 0x8 */ s16 unk8; /* passed to func_8003EC44 */
} UnkStruct_8003E0FC;
SIZE_CHECK(UnkStruct_8003E0FC, 0xA);

/* What stands on a cell of kind 0x2000 */
typedef struct UnkStruct_8003E0FC_2000 {
    /* 0x0 */ u8 unk0; /* how far below the ground's height (in 256ths) */
} UnkStruct_8003E0FC_2000;
SIZE_CHECK(UnkStruct_8003E0FC_2000, 0x1);

/* What stands on a cell of kind 0x3000 */
typedef struct UnkStruct_8003E4F8 {
    /* 0x0 */ s16 unk0; /* index into D_801F85D4 */
    /* 0x2 */ u8 unk2;  /* passed to func_8003EC44 */
    /* 0x3 */ u8 unk3;  /* flags: 2, 4 */
} UnkStruct_8003E4F8;
SIZE_CHECK(UnkStruct_8003E4F8, 0x4);

/* A cell of the map */
typedef struct UnkStruct_800D8DE8_5F8 {
    /* 0x00 */ u16 unk0; /* & 0x7000: what stands on it (unk10) */
    /* 0x02 */ u16 unk2; /* a nibble per quarter (x half << 3 | z half << 2) */
    /* 0x04 */ s16 unk4; /* index into D_801F85D4 */
    /* 0x06 */ s16 unk6; /* the height at its corner (the lowest x and z) */
    /* 0x08 */ s16 unk8; /* the height at its centre */
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ union {
        UnkStruct_8003E0FC *unk1000;
        UnkStruct_8003E0FC_2000 *unk2000;
        UnkStruct_8003E4F8 *unk3000;
    } unk10;
} UnkStruct_800D8DE8_5F8;
SIZE_CHECK(UnkStruct_800D8DE8_5F8, 0x14);

/* The map (3370's .data, us 0x800D8DE8-0x801013E0; the next datum,
   D_801013E0, comes right after the last cell). */
typedef struct UnkStruct_800D8DE8 {
    /* 0x000 */ u8 unk0[0x1C];
    /* 0x01C */ s16 unk1C; /* the largest x (func_800706B0) */
    /* 0x01E */ s16 unk1E; /* the largest z */
    /* 0x020 */ u8 unk20[0x50 - 0x20];
    /* 0x050 */ s32 unk50; /* non-zero: func_8003EF94 does nothing */
    /* 0x054 */ u8 unk54[0x5F0 - 0x54];
    /* 0x5F0 */ u16 unk5F0; /* cells along x */
    /* 0x5F2 */ u16 unk5F2;
    /* 0x5F4 */ u16 unk5F4; /* cells along z */
    /* 0x5F6 */ u16 unk5F6;
    /* 0x5F8 */ UnkStruct_800D8DE8_5F8 unk5F8[64][128]; /* [x][z] */
} UnkStruct_800D8DE8;
SIZE_CHECK(UnkStruct_800D8DE8, 0x285F8);

extern UnkStruct_800D8DE8 D_800D8DE8;

/* Others' (not C yet), declared here until their owners are. */
/* A record D_801F85D4 points to an array of (.sdata, not 2E710's) */
typedef struct UnkStruct_801F85D4 {
    /* 0x00 */ u8 unk0[0xA2];
    /* 0xA2 */ s16 unkA2; /* another record's index, or negative */
} UnkStruct_801F85D4;
SIZE_CHECK(UnkStruct_801F85D4, 0xA4);
extern UnkStruct_801F85D4 *D_801F85D4;

/* An entry of D_80090E78, sixteen of them handed out in order
   (D_800910B8 of them used): 3370's .data */
typedef struct UnkStruct_80090E78 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u8 unk4; /* what it is */
    /* 0x05 */ u8 unk5;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ SVECTOR unk14; /* where */
    /* 0x1C */ SVECTOR unk1C;
} UnkStruct_80090E78;
SIZE_CHECK(UnkStruct_80090E78, 0x24);
extern UnkStruct_80090E78 D_80090E78[16];
extern s32 D_800910B8;

/* in address order */
s16 func_8003DF10(UnkStruct_800D8DE8 *map, s16 x, s16 z);
s16 func_8003E0FC(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y);
s16 func_8003E404(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y);
s16 func_8003E80C(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y, s16 *on);
s32 func_8003ED90(UnkStruct_800D8DE8 *map, SVECTOR *pos, s32 all);
void func_8003EF94(UnkStruct_800D8DE8 *map, SVECTOR *pos);

#endif /* OBJ_2E710_H */
