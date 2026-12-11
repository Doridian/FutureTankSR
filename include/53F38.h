/* 53F38: the ground's patches drawn at three levels of detail (the grids
   of include/33060.h), and the pools their primitives come from.  A pool
   block is taken from its free list or, when that is empty, from the
   bottom of the heap (game/heap.h), and goes back onto a free list. */
#ifndef OBJ_53F38_H
#define OBJ_53F38_H

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"

/* level.h includes this header: its types are struct tags here */
struct UnkStruct_800D8DE8;
struct UnkStruct_800D8DE8_5F8;
struct UnkStruct_80036344; /* 259C4.h */

/* a primitive's or an image's u and v as one halfword: the game copies them
   that way */
#define UV(u) (*(u16 *) &(u))

/* a 2 by 2 grid's primitives: the 4 triangles of its diagonals */
typedef struct UnkStruct_80063738 {
    /* 0x00 */ struct UnkStruct_80063738 *unk0; /* the next free one */
    /* 0x04 */ POLY_GT3 unk4[4];
} UnkStruct_80063738;
SIZE_CHECK(UnkStruct_80063738, 0xA4);

/* a 4 by 4 grid's: 16 triangles and 8 quads */
typedef struct UnkStruct_80063790 {
    /* 0x000 */ struct UnkStruct_80063790 *unk0;
    /* 0x004 */ POLY_GT3 unk4[16];
    /* 0x284 */ POLY_GT4 unk284[8];
} UnkStruct_80063790;
SIZE_CHECK(UnkStruct_80063790, 0x424);

/* an 8 by 8 grid's: 32 triangles and 48 quads */
typedef struct UnkStruct_80063808 {
    /* 0x000 */ struct UnkStruct_80063808 *unk0;
    /* 0x004 */ POLY_GT3 unk4[32];
    /* 0x504 */ POLY_GT4 unk504[48];
} UnkStruct_80063808;
SIZE_CHECK(UnkStruct_80063808, 0xEC4);

typedef struct UnkStruct_80063880 {
    /* 0x000 */ struct UnkStruct_80063880 *unk0;
    /* 0x004 */ s32 unk4; /* 1 */
    /* 0x008 */ POLY_GT4 unk8[32];
} UnkStruct_80063880;
SIZE_CHECK(UnkStruct_80063880, 0x688);

typedef struct UnkStruct_800638DC {
    /* 0x0000 */ struct UnkStruct_800638DC *unk0;
    /* 0x0004 */ s32 unk4; /* 2 */
    /* 0x0008 */ POLY_GT4 unk8[128];
} UnkStruct_800638DC;
SIZE_CHECK(UnkStruct_800638DC, 0x1A08);

/* how an UnkStruct_80063880 and an UnkStruct_800638DC begin */
typedef struct UnkStruct_80065804 {
    /* 0x0 */ struct UnkStruct_80065804 *unk0;
    /* 0x4 */ s32 unk4; /* 1: an UnkStruct_80063880, 2: an UnkStruct_800638DC */
} UnkStruct_80065804;
SIZE_CHECK(UnkStruct_80065804, 0x8);

typedef struct UnkStruct_80063938 {
    /* 0x000 */ struct UnkStruct_80063938 *unk0;
    /* 0x004 */ u8 unk4;  /* the cell's quarter (1, 2, 4, 8) */
    /* 0x005 */ u8 unk5;  /* the cell's layers */
    /* 0x006 */ u8 unk6;
    /* 0x007 */ u8 unk7;
    /* 0x008 */ s16 unk8; /* x */
    /* 0x00A */ s16 unkA; /* the cell's centre height */
    /* 0x00C */ s16 unkC; /* z */
    /* 0x00E */ s16 unkE;
    /* 0x010 */ struct UnkStruct_800D8DE8_5F8 *unk10; /* the cell */
    /* 0x014 */ POLY_GT4 unk14[10];
    /* 0x21C */ UnkStruct_80065804 *unk21C[2][5];
    /* 0x244 */
} UnkStruct_80063938;
SIZE_CHECK(UnkStruct_80063938, 0x244);

typedef struct UnkStruct_800639DC {
    /* 0x00 */ struct UnkStruct_800639DC *unk0;
    /* 0x04 */ SVECTOR unk4[4]; /* the corners */
    /* 0x24 */ struct UnkStruct_800D8DE8_5F8 *unk24; /* the cell */
    /* 0x28 */ POLY_G4 unk28[2];
} UnkStruct_800639DC;
SIZE_CHECK(UnkStruct_800639DC, 0x70);

/* cleared by func_80063A18 (259C4 and 28D28 call it) */
typedef struct UnkStruct_80063A18 {
    /* 0x00 */ s32 unk0[17];
} UnkStruct_80063A18;
SIZE_CHECK(UnkStruct_80063A18, 0x44);

/* a patch at each level of detail, with two sets of its primitives */
typedef struct UnkStruct_80063D24 {
    /* 0x00 */ struct UnkStruct_80063D24 *unk0;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ u8 unk8[0x28];
    /* 0x30 */ struct UnkStruct_800D8DE8_5F8 *unk30; /* the cell */
    /* 0x34 */ UnkStruct_80063738 *unk34;
    /* 0x38 */ UnkStruct_80063738 *unk38;
} UnkStruct_80063D24;
SIZE_CHECK(UnkStruct_80063D24, 0x3C);

typedef struct UnkStruct_80063E60 {
    /* 0x00 */ struct UnkStruct_80063E60 *unk0;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ u8 unk6[0xCA];
    /* 0xD0 */ struct UnkStruct_800D8DE8_5F8 *unkD0; /* the cell */
    /* 0xD4 */ UnkStruct_80063790 *unkD4;
    /* 0xD8 */ UnkStruct_80063790 *unkD8;
} UnkStruct_80063E60;
SIZE_CHECK(UnkStruct_80063E60, 0xDC);

typedef struct UnkStruct_80063F9C {
    /* 0x000 */ struct UnkStruct_80063F9C *unk0;
    /* 0x004 */ s16 unk4;
    /* 0x006 */ u8 unk6[0x28A];
    /* 0x290 */ struct UnkStruct_800D8DE8_5F8 *unk290; /* the cell */
    /* 0x294 */ UnkStruct_80063808 *unk294;
    /* 0x298 */ UnkStruct_80063808 *unk298;
} UnkStruct_80063F9C;
SIZE_CHECK(UnkStruct_80063F9C, 0x29C);

/* the pools' free lists, and from 0x28 on the blocks given back, which
   func_8006433C moves onto the free lists (at 0x285F8 in what 259C4 and
   53F38's drawing functions are given) */
typedef struct UnkStruct_80063C64 {
    /* 0x00 */ UnkStruct_80063738 *unk0;
    /* 0x04 */ UnkStruct_80063790 *unk4;
    /* 0x08 */ UnkStruct_80063808 *unk8;
    /* 0x0C */ UnkStruct_80063F9C *unkC;
    /* 0x10 */ UnkStruct_80063E60 *unk10;
    /* 0x14 */ UnkStruct_80063D24 *unk14;
    /* 0x18 */ UnkStruct_80063880 *unk18;
    /* 0x1C */ UnkStruct_800638DC *unk1C;
    /* 0x20 */ UnkStruct_80063938 *unk20;
    /* 0x24 */ UnkStruct_800639DC *unk24;
    /* 0x28 */ UnkStruct_800639DC *unk28;
    /* 0x2C */ UnkStruct_80063738 *unk2C; /* one of a patch's two sets goes back here */
    /* 0x30 */ UnkStruct_80063790 *unk30;
    /* 0x34 */ UnkStruct_80063808 *unk34;
    /* 0x38 */ UnkStruct_80063880 *unk38;
    /* 0x3C */ UnkStruct_800638DC *unk3C;
    /* 0x40 */ UnkStruct_80063938 *unk40;
} UnkStruct_80063C64;
SIZE_CHECK(UnkStruct_80063C64, 0x44);

/* what func_80064D30 asks to be done to a cell's layers, on D_8008EBC4's
   stack */
typedef struct UnkStruct_80064D30_4 {
    /* 0x0 */ s16 unk0; /* 0x20: free the layers (unk8.unk20); 1, 2: free a grid
                           (unk8.unk1, kind 1 or 2); 4-6, 8-10: make one of kind 1, 2
                           (func_80065A10, func_80065D54) */
    /* 0x2 */ u8 unk2;  /* the quarter (1, 2, 4, 8) */
    /* 0x3 */ u8 unk3;  /* the layer */
    /* 0x4 */ struct UnkStruct_800D8DE8_5F8 *unk4; /* the cell */
    /* 0x8 */ union {
        UnkStruct_80063938 *unk20;
        UnkStruct_80065804 **unk1; /* where the grid is (UnkStruct_80063938's unk21C) */
    } unk8;
} UnkStruct_80064D30_4;
SIZE_CHECK(UnkStruct_80064D30_4, 0xC);

typedef struct UnkStruct_80064D30 {
    /* 0x0 */ s16 unk0; /* how many */
    /* 0x2 */ s16 unk2; /* set when full */
    /* 0x4 */ UnkStruct_80064D30_4 unk4[40];
} UnkStruct_80064D30;
SIZE_CHECK(UnkStruct_80064D30, 0x1E4);

/* .sdata, defined elsewhere (3370's piece) */
extern s32 D_801F8654;

/* 53F38's .sdata, not C yet: each quarter's offset in a cell (x, z) and its unkE */
extern u8 D_801F8A38[4];
extern u8 D_801F8A3C[4];
extern s16 D_801F8A40[4];

void func_80063738(UnkStruct_80063738 *p);
void func_80063790(UnkStruct_80063790 *p);
void func_80063808(UnkStruct_80063808 *p);
void func_80063880(UnkStruct_80063880 *p);
void func_800638DC(UnkStruct_800638DC *p);
void func_80063938(UnkStruct_80063938 *p);
void func_800639DC(UnkStruct_800639DC *p);
void func_80063A18(UnkStruct_80063A18 *p);
UnkStruct_80063738 *func_80063A60(UnkStruct_80063C64 *pools);
UnkStruct_80063790 *func_80063B0C(UnkStruct_80063C64 *pools);
UnkStruct_80063808 *func_80063BB8(UnkStruct_80063C64 *pools);
void func_80063C64(UnkStruct_80063C64 *pools, UnkStruct_80063738 *p);
void func_80063C84(UnkStruct_80063C64 *pools, UnkStruct_80063790 *p);
void func_80063CA4(UnkStruct_80063C64 *pools, UnkStruct_80063808 *p);
void func_80063CC4(UnkStruct_80063C64 *pools, UnkStruct_80063738 *p);
void func_80063CE4(UnkStruct_80063C64 *pools, UnkStruct_80063790 *p);
void func_80063D04(UnkStruct_80063C64 *pools, UnkStruct_80063808 *p);
UnkStruct_80063D24 *func_80063D24(UnkStruct_80063C64 *pools);
UnkStruct_80063E60 *func_80063E60(UnkStruct_80063C64 *pools);
UnkStruct_80063F9C *func_80063F9C(UnkStruct_80063C64 *pools);
void func_800640D8(UnkStruct_80063C64 *pools, UnkStruct_80063D24 *p);
void func_80064160(UnkStruct_80063C64 *pools, UnkStruct_80063E60 *p);
void func_800641E8(UnkStruct_80063C64 *pools, UnkStruct_80063F9C *p);
UnkStruct_800639DC *func_80064270(UnkStruct_80063C64 *pools);
void func_8006431C(UnkStruct_80063C64 *pools, UnkStruct_800639DC *p);
void func_8006433C(UnkStruct_80063C64 *pools);
void func_80064558(struct UnkStruct_800D8DE8 *map, struct UnkStruct_80036344 *rows);
void func_800648EC(struct UnkStruct_800D8DE8 *map);
void func_80064924(struct UnkStruct_800D8DE8 *map);
void func_800649EC(struct UnkStruct_800D8DE8 *map);
void func_80064BF4(struct UnkStruct_800D8DE8 *map);
void func_80064D30(struct UnkStruct_800D8DE8 *map);
s32 func_80064E7C(struct UnkStruct_800D8DE8 *map, s32 row, UnkStruct_80064D30 *cmds);
UnkStruct_80063938 *func_80065328(UnkStruct_80063C64 *pools);
UnkStruct_80063938 **func_800653D4(struct UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds, UnkStruct_80063938 **link);
void func_800656BC(struct UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds);
void func_80065740(struct UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds);
void func_800657E4(UnkStruct_80063C64 *pools, UnkStruct_80063880 *p);
void func_80065804(UnkStruct_80063C64 *pools, UnkStruct_80063938 *p);
void func_800658DC(struct UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds);
void func_80065980(UnkStruct_80063C64 *pools, UnkStruct_800638DC *p);
void func_800659A0(struct UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds);
void func_80065A10(struct UnkStruct_800D8DE8 *map, UnkStruct_80064D30_4 *cmd);
UnkStruct_80063880 *func_80065C38(UnkStruct_80063C64 *pools);
void func_80065CE4(struct UnkStruct_800D8DE8 *map, UnkStruct_80064D30 *cmds);
void func_80065D54(struct UnkStruct_800D8DE8 *map, UnkStruct_80064D30_4 *cmd);
UnkStruct_800638DC *func_80065EF4(UnkStruct_80063C64 *pools);
void func_80065FA0(struct UnkStruct_800D8DE8 *map, s16 y);
void func_80066134(struct UnkStruct_800D8DE8 *map, s16 y);
void func_800662BC(struct UnkStruct_800D8DE8 *map, s16 y);
void func_80066444(struct UnkStruct_800D8DE8 *map, s16 y);
void func_800665E8(struct UnkStruct_800D8DE8 *map, s16 y);
void func_8006678C(struct UnkStruct_800D8DE8 *map, s16 y);
void func_8006A128(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s32 high);
void func_8006A688(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z);
void func_8006B0C0(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z);
void func_8006BF58(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y);
void func_8006C7B0(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y);
void func_8006CFF8(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y);

#endif /* OBJ_53F38_H */
