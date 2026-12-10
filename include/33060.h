/* 33060: a vehicle's height and tilt over the ground from its four wheels,
   the cameras that follow it, and the index tables of two square grids.
   Angles are 4096 to the turn. */
#ifndef OBJ_33060_H
#define OBJ_33060_H

#include "common.h"
#include "psyq/libgte.h"
#include "game/globals.h"
#include "game/level.h"
#include "game/unit.h"
#include "game/camera.h"
#include "game/trig.h"

/* three angles, passed by value to func_80042D7C */
typedef struct UnkStruct_80042D7C {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s16 unk4;
} UnkStruct_80042D7C;
SIZE_CHECK(UnkStruct_80042D7C, 0x6);

/* a kind of vehicle (D_80091304, .data, its owner isn't C yet) */
typedef struct UnkStruct_80091304 {
    /* 0x00 */ u8 unk0[0xE];
    /* 0x0E */ u16 unkE;
    /* 0x10 */ u16 unk10;
    /* 0x12 */ u8 unk12[4];
    /* 0x16 */ u16 unk16;
    /* 0x18 */ u8 unk18[0x14];
} UnkStruct_80091304;
SIZE_CHECK(UnkStruct_80091304, 0x2C);

extern UnkStruct_80091304 D_80091304[];

/* the two grids func_80043C68 fills (.data, their owner isn't C yet): an
   8 by 8 grid of cells over 9 by 9 vertices and a 4 by 4 one over 5 by 5,
   numbered row by row.  The cells on the diagonals are two triangles each,
   the others a quad; each list ends with a copy of its last entry. */
typedef struct UnkStruct_80101B34 {
    /* 0x0 */ s16 unk0; /* the cell */
    /* 0x2 */ s16 unk2; /* its four vertices */
    /* 0x4 */ s16 unk4;
    /* 0x6 */ s16 unk6;
    /* 0x8 */ s16 unk8;
} UnkStruct_80101B34;
SIZE_CHECK(UnkStruct_80101B34, 0xA);

/* a triangle's corner: a texture coordinate (0 or 0xFF) and a vertex */
typedef struct UnkStruct_80101D20_4 {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s32 unk4;
} UnkStruct_80101D20_4;
SIZE_CHECK(UnkStruct_80101D20_4, 0x8);

typedef struct UnkStruct_80101D20 {
    /* 0x0 */ s16 unk0; /* the cell */
    /* 0x2 */ s16 unk2;
    /* 0x4 */ UnkStruct_80101D20_4 unk4[3];
} UnkStruct_80101D20;
SIZE_CHECK(UnkStruct_80101D20, 0x1C);

extern UnkStruct_80101B34 D_80101B34[49];
extern UnkStruct_80101D20 D_80101D20[33];
extern UnkStruct_80101B34 D_801020BC[9];
extern UnkStruct_80101D20 D_80102118[17];

/* added to a wheel's height by its unk2E (.rodata) */
extern s16 D_800114CC[8];

/* from D924 (until its header has it) */
s32 func_80021330(UnkStruct_800219C4 *vehicle);

/* from 2E710 (until its header has them) */
s16 func_8003E214(UnkStruct_800D8DE8 *ground, s16 x, s16 z, s16 y, UnkStruct_800219C4 *vehicle);
s16 func_8003E404(UnkStruct_800D8DE8 *ground, s16 x, s16 z, s16 y);
s16 func_8003E80C(UnkStruct_800D8DE8 *ground, s16 x, s16 z, s16 y, u16 *out);
void func_800406AC(UnkStruct_800D8DE8 *ground, UnkStruct_800219C4 *vehicle, UnkStruct_800219C4_5C0 *wheel);
void func_80041A74(UnkStruct_800219C4 *vehicle);

void func_80042860(UnkStruct_800D8DE8 *ground, UnkStruct_800219C4 *vehicle);
void func_80042CF4(u16 *angle, s32 target);
void func_80042D7C(u16 *angles, UnkStruct_80042D7C target);
void func_80042DC8(UnkStruct_800D8DE8 *ground, UnkStruct_80043310 *camera, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80043310(UnkStruct_800D8DE8 *ground, UnkStruct_800219C4 *vehicle, UnkStruct_80043310 *camera);
void func_80043C68(void);

#endif /* OBJ_33060_H */
