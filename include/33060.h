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
#include "D924.h"
#include "2E710.h"

/* three angles, passed by value to func_80042D7C */
typedef struct UnkStruct_80042D7C {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s16 unk4;
} UnkStruct_80042D7C;
SIZE_CHECK(UnkStruct_80042D7C, 0x6);

/* a kind of vehicle (D_80091304, .data, its owner isn't C yet) */
typedef struct UnkStruct_80091304 {
    /* 0x00 */ s16 unk0; /* its own index once loaded, 0x7A before (28D28's func_8003D178) */
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ struct UnkStruct_801F85A4 *unk4; /* the images its model's faces use (28D28) */
    /* 0x08 */ struct UnkStruct_8003D178 *unk8; /* its model's first part, NULL when not loaded (28D28) */
    /* two boxes: each its half sizes and its centre's offset from the
       vehicle's position (5DD08's func_8006E708 and func_800700F0); 28D28's
       func_8003D178 reads them last to first */
    /* 0x0C */ SVECTOR unkC;  /* the first box's half sizes; x and z: a corner checked against the ground (2E710's func_8003F17C) */
    /* 0x14 */ SVECTOR unk14; /* the first box's offset */
    /* 0x1C */ SVECTOR unk1C; /* the second box's half sizes */
    /* 0x24 */ SVECTOR unk24; /* the second box's offset */
} UnkStruct_80091304;
SIZE_CHECK(UnkStruct_80091304, 0x2C);

extern UnkStruct_80091304 D_80091304[];

/* the two grids func_80043C68 fills (.data, their owner isn't C yet): an
   8 by 8 grid of cells over 9 by 9 vertices and a 4 by 4 one over 5 by 5,
   numbered row by row.  The cells on the diagonals are two triangles each,
   the others a quad; each list ends with a copy of its last entry. */
typedef struct UnkStruct_80101B34 {
    /* 0x0 */ u16 unk0; /* the cell */
    /* 0x2 */ s16 unk2; /* its four vertices */
    /* 0x4 */ s16 unk4;
    /* 0x6 */ s16 unk6;
    /* 0x8 */ s16 unk8;
} UnkStruct_80101B34;
SIZE_CHECK(UnkStruct_80101B34, 0xA);

/* a triangle's corner: a texture coordinate (0 or 0xFF) and a vertex.  In
   the 2 by 2 patches' table (D_80101AA8, 53F38) the coordinate is instead
   two shifts of the image's edges (0: all of it, 1: half, 16: none) and the
   vertex 0-3 a corner of the cell, 4 its centre */
typedef struct UnkStruct_80101D20_4 {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s32 unk4;
} UnkStruct_80101D20_4;
SIZE_CHECK(UnkStruct_80101D20_4, 0x8);

typedef struct UnkStruct_80101D20 {
    /* 0x0 */ u16 unk0; /* the cell (its image, of the cell's record's images) */
    /* 0x2 */ s16 unk2;
    /* 0x4 */ UnkStruct_80101D20_4 unk4[3];
} UnkStruct_80101D20;
SIZE_CHECK(UnkStruct_80101D20, 0x1C);

extern UnkStruct_80101B34 D_80101B34[49];
extern UnkStruct_80101D20 D_80101D20[33];
extern UnkStruct_80101D20 D_80101AA8[5]; /* 53F38's 2 by 2 patches; the last a copy of the fourth */
extern UnkStruct_80101B34 D_801020BC[9];
extern UnkStruct_80101D20 D_80102118[17];

/* added to a wheel's height by its unk2E (.rodata) */
extern const s16 D_800114CC[8];


void func_80042860(UnkStruct_800D8DE8 *ground, UnkStruct_800219C4 *vehicle);
void func_80042CF4(u16 *angle, s32 target);
void func_80042D7C(u16 *angles, UnkStruct_80042D7C target);
void func_80042DC8(UnkStruct_800D8DE8 *ground, UnkStruct_80043310 *camera, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80043310(UnkStruct_800D8DE8 *ground, UnkStruct_800219C4 *vehicle, UnkStruct_80043310 *camera);
void func_80043C68(void);

#endif /* OBJ_33060_H */
