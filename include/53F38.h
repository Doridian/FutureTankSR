/* 53F38: the ground's patches drawn at three levels of detail (the grids
   of include/33060.h), and the pools their primitives come from.  A pool
   block is taken from its free list or, when that is empty, from the
   bottom of the heap (game/heap.h), and goes back onto a free list. */
#ifndef OBJ_53F38_H
#define OBJ_53F38_H

#include "common.h"
#include "psyq/libgpu.h"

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
    /* 0x004 */ u8 unk4;
    /* 0x005 */ u8 unk5;
    /* 0x006 */ u8 unk6;
    /* 0x007 */ u8 unk7[9];
    /* 0x010 */ s32 unk10;
    /* 0x014 */ POLY_GT4 unk14[10];
    /* 0x21C */ UnkStruct_80065804 *unk21C[2][5];
    /* 0x244 */
} UnkStruct_80063938;
SIZE_CHECK(UnkStruct_80063938, 0x244);

typedef struct UnkStruct_800639DC {
    /* 0x00 */ struct UnkStruct_800639DC *unk0;
    /* 0x04 */ u8 unk4[0x20];
    /* 0x24 */ s32 unk24;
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
    /* 0x04 */ u8 unk4[0x2C];
    /* 0x30 */ s32 unk30;
    /* 0x34 */ UnkStruct_80063738 *unk34;
    /* 0x38 */ UnkStruct_80063738 *unk38;
} UnkStruct_80063D24;
SIZE_CHECK(UnkStruct_80063D24, 0x3C);

typedef struct UnkStruct_80063E60 {
    /* 0x00 */ struct UnkStruct_80063E60 *unk0;
    /* 0x04 */ u8 unk4[0xCC];
    /* 0xD0 */ s32 unkD0;
    /* 0xD4 */ UnkStruct_80063790 *unkD4;
    /* 0xD8 */ UnkStruct_80063790 *unkD8;
} UnkStruct_80063E60;
SIZE_CHECK(UnkStruct_80063E60, 0xDC);

typedef struct UnkStruct_80063F9C {
    /* 0x000 */ struct UnkStruct_80063F9C *unk0;
    /* 0x004 */ u8 unk4[0x28C];
    /* 0x290 */ s32 unk290;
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

/* .sdata, defined elsewhere (3370's piece) */
extern s32 D_801F8654;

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
void func_800657E4(UnkStruct_80063C64 *pools, UnkStruct_80063880 *p);
void func_80065804(UnkStruct_80063C64 *pools, UnkStruct_80063938 *p);
void func_80065980(UnkStruct_80063C64 *pools, UnkStruct_800638DC *p);

#endif /* OBJ_53F38_H */
