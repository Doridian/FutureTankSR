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
struct UnkStruct_80064E7C;
struct UnkStruct_801F85D4; /* 2E710.h */

/* a primitive's or an image's u and v as one halfword: the game copies them
   that way */
#define UV(u) (*(u16 *) &(u))
/* a primitive's colour and code as one word */
#define RGBC(r) (*(u32 *) &(r))

/* a patch's vertex: an SVECTOR, word-aligned (the game copies it as two
   words) */
typedef union UnkStruct_80063D24_8 {
    SVECTOR unk0;
    s32 unk0_w[2];
} UnkStruct_80063D24_8;
SIZE_CHECK(UnkStruct_80063D24_8, 0x8);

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
    /* 0x008 */ POLY_GT4 unk8[2][16]; /* a layer's 4 by 4 grid, twice (D_801F8654's) */
} UnkStruct_80063880;
SIZE_CHECK(UnkStruct_80063880, 0x688);

typedef struct UnkStruct_800638DC {
    /* 0x0000 */ struct UnkStruct_800638DC *unk0;
    /* 0x0004 */ s32 unk4; /* 2 */
    /* 0x0008 */ POLY_GT4 unk8[2][64]; /* a layer's 8 by 8 grid, twice */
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
    /* 0x008 */ SVECTOR unk8; /* the quarter's corner: x, the cell's centre height, z;
                                 pad: its run along x (high byte) and z (low byte),
                                 -1, 0 or 1 (D_801F8A40) */
    /* 0x010 */ struct UnkStruct_800D8DE8_5F8 *unk10; /* the cell */
    /* 0x014 */ POLY_GT4 unk14[2][5]; /* a quad per layer, twice (D_801F8654's) */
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
    /* 0x06 */ s16 unk6;     /* non-zero: drawn behind everything (the ordering table's last entry) */
    /* 0x08 */ UnkStruct_80063D24_8 unk8[5]; /* its corners and its centre (D_80101AA8's unk4) */
    /* 0x30 */ struct UnkStruct_800D8DE8_5F8 *unk30; /* the cell */
    /* 0x34 */ UnkStruct_80063738 *unk34[2]; /* its primitives, a set per D_801F8654 */
} UnkStruct_80063D24;
SIZE_CHECK(UnkStruct_80063D24, 0x3C);

/* a 4 by 4 patch's vertices, a 5 by 5 grid (copied whole) */
typedef struct UnkStruct_80063E60_8 {
    /* 0x00 */ SVECTOR unk0[25];
} UnkStruct_80063E60_8;
SIZE_CHECK(UnkStruct_80063E60_8, 0xC8);

/* an 8 by 8 patch's vertices, a 9 by 9 grid (copied whole) */
typedef struct UnkStruct_80063F9C_8 {
    /* 0x000 */ SVECTOR unk0[81];
} UnkStruct_80063F9C_8;
SIZE_CHECK(UnkStruct_80063F9C_8, 0x288);

typedef struct UnkStruct_80063E60 {
    /* 0x00 */ struct UnkStruct_80063E60 *unk0;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ UnkStruct_80063E60_8 unk8;
    /* 0xD0 */ struct UnkStruct_800D8DE8_5F8 *unkD0; /* the cell */
    /* 0xD4 */ UnkStruct_80063790 *unkD4[2];
} UnkStruct_80063E60;
SIZE_CHECK(UnkStruct_80063E60, 0xDC);

typedef struct UnkStruct_80063F9C {
    /* 0x000 */ struct UnkStruct_80063F9C *unk0;
    /* 0x004 */ s16 unk4;
    /* 0x006 */ s16 unk6;
    /* 0x008 */ UnkStruct_80063F9C_8 unk8;
    /* 0x290 */ struct UnkStruct_800D8DE8_5F8 *unk290; /* the cell */
    /* 0x294 */ UnkStruct_80063808 *unk294[2];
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

/* what func_80069730 draws a cell's layers with: a layer is a wall 256 high
   along a quarter's edge, one quad or a grid of them (func_80069A34,
   func_80069C70, func_80069ECC) */
typedef struct UnkStruct_80069730 {
    /* 0x00 */ SVECTOR unk0;      /* the layer's corner (UnkStruct_80063938's unk8) */
    /* 0x08 */ u8 unk8[0x10];
    /* 0x18 */ SVECTOR unk18[4];  /* a quad's corners */
    /* 0x38 */ u8 unk38[8];
    /* 0x40 */ s32 unk40;         /* the CLUT (the cell's unkE) */
    /* 0x44 */ s16 unk44;         /* the wall's run along x: -256, 0 or 256 */
    /* 0x46 */ s16 unk46;         /* along z */
    /* 0x48 */ u32 unk48;         /* the quads' colour and code (0x3C) */
    /* 0x4C */ s32 unk4C;         /* the normal clip's result */
    /* 0x50 */ s32 unk50;         /* the depth */
    /* 0x54 */ u32 *unk54;        /* the ordering table */
    /* 0x58 */ struct UnkStruct_800D8DE8_5F8 *unk58; /* the cell */
    /* 0x5C */ s16 *unk5C;        /* the layer's images */
    /* 0x60 */ struct UnkStruct_80064E7C *unk60; /* the cell's layers */
    /* 0x64 */ s32 unk64;         /* the quarter, 0-3 */
    /* 0x68 */ struct UnkStruct_801F85D4 *unk68; /* the layer's image record */
    /* 0x6C */ u16 unk6C;         /* the brightness */
} UnkStruct_80069730;
SIZE_CHECK(UnkStruct_80069730, 0x70);


/* 53F38's .data, not C yet: a cell's quarters (unk0 & 0xF) with the bits of
   the sides the camera may see them from (func_800645F0) */
extern u8 D_801DFA24[16];

/* func_80069248's scratch, on D_8008EBC4's stack */
typedef struct UnkStruct_80069248 {
    /* 0x00 */ UnkStruct_80063D24_8 unk0[3]; /* a triangle's corners */
    /* 0x18 */ s32 unk18;       /* its depth */
    /* 0x1C */ s32 unk1C;       /* the normal clip's result */
} UnkStruct_80069248;
SIZE_CHECK(UnkStruct_80069248, 0x20);

/* func_80067F48's and func_800688C8's scratch, on D_8008EBC4's stack */
typedef struct UnkStruct_80067F48 {
    /* 0x00 */ UnkStruct_80063D24_8 unk0[4]; /* a triangle's corners, or a quad's */
    /* 0x20 */ s32 unk20;       /* its depth */
    /* 0x24 */ s32 unk24;       /* the normal clip's result */
} UnkStruct_80067F48;
SIZE_CHECK(UnkStruct_80067F48, 0x28);

/* .data, in 3370's piece (not C yet) */
extern SVECTOR D_80101730[81]; /* an 8 by 8 patch's vertices, x and z in a cell */
extern SVECTOR D_801019B8[25]; /* a 4 by 4 patch's */
extern SVECTOR D_80101A80[5]; /* a 2 by 2 patch's corners and centre, x and z in a cell */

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
void func_800645F0(struct UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y);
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
void func_8006691C(struct UnkStruct_800D8DE8 *map);
void func_80066D30(struct UnkStruct_800D8DE8 *map, s16 y);
void func_80067708(struct UnkStruct_800D8DE8 *map, s16 y);
void func_80067C84(struct UnkStruct_800D8DE8 *map, s16 y);
void func_80067F48(struct UnkStruct_800D8DE8 *map);
void func_800688C8(struct UnkStruct_800D8DE8 *map);
void func_80069248(struct UnkStruct_800D8DE8 *map);
void func_80069730(struct UnkStruct_800D8DE8 *map);
void func_80069A34(struct UnkStruct_800D8DE8 *map, UnkStruct_80069730 *ctx, POLY_GT4 *q);
void func_80069C70(struct UnkStruct_800D8DE8 *map, UnkStruct_80063880 *g, UnkStruct_80069730 *ctx);
void func_80069ECC(struct UnkStruct_800D8DE8 *map, UnkStruct_800638DC *g, UnkStruct_80069730 *ctx);
void func_8006A128(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s32 high);
void func_8006A688(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z);
void func_8006B0C0(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z);
void func_8006BF58(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y);
void func_8006C7B0(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y);
void func_8006CFF8(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800D8DE8_5F8 *cell, s16 x, s16 z, s16 y);

#endif /* OBJ_53F38_H */
