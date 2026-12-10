/* 33060: a vehicle's height and tilt over the ground from its four wheels,
   the cameras that follow it, and the index tables of two square grids.
   Angles are 4096 to the turn. */
#ifndef OBJ_33060_H
#define OBJ_33060_H

#include "common.h"
#include "psyq/libgte.h"

/* The ground (D_800D8DE8, .data, its owner isn't C yet): only what 33060
   reads of it so far. */
typedef struct UnkStruct_800D8DE8 {
    /* 0x00 */ u8 unk0[0x1C];
    /* 0x1C */ u16 unk1C; /* the largest x */
    /* 0x1E */ u16 unk1E; /* the largest z */
} UnkStruct_800D8DE8;
SIZE_CHECK(UnkStruct_800D8DE8, 0x20);

extern UnkStruct_800D8DE8 D_800D8DE8;

/* one of a vehicle's four wheels (UnkStruct_80042860's unk5C0) */
typedef struct UnkStruct_80042860_5C0 {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ s16 unk10; /* x */
    /* 0x12 */ s16 unk12; /* y: the ground's height under it */
    /* 0x14 */ s16 unk14; /* z */
    /* 0x16 */ u8 unk16[0x16];
    /* 0x2C */ u16 unk2C; /* taken off unk12, then cleared */
    /* 0x2E */ s16 unk2E; /* index into D_800114CC */
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ u16 unk34; /* unk36's previous value */
    /* 0x36 */ u16 unk36; /* written by func_8003E80C */
} UnkStruct_80042860_5C0;
SIZE_CHECK(UnkStruct_80042860_5C0, 0x38);

/* a vehicle (D_80101484 points at them); only the fields 33060 uses */
typedef struct UnkStruct_80042860 {
    /* 0x000 */ u8 unk0[8];
    /* 0x008 */ s32 unk8;  /* its kind: index into D_80091304 */
    /* 0x00C */ s32 unkC;  /* how a camera follows it (func_80043310) */
    /* 0x010 */ u8 unk10[0x88];
    /* 0x098 */ s32 unk98;
    /* 0x09C */ u8 unk9C[0x54];
    /* 0x0F0 */ s32 unkF0;
    /* 0x0F4 */ u8 unkF4[0x2C];
    /* 0x120 */ s16 unk120; /* tilt about x */
    /* 0x122 */ s16 unk122; /* heading */
    /* 0x124 */ s16 unk124; /* tilt about z */
    /* 0x126 */ u8 unk126[2];
    /* 0x128 */ SVECTOR unk128; /* position */
    /* 0x130 */ u8 unk130[0xAC];
    /* 0x1DC */ s32 unk1DC;
    /* 0x1E0 */ u8 unk1E0[0x58];
    /* 0x238 */ s32 unk238; /* added to unk122 (>> 12) when func_80021330 says so */
    /* 0x23C */ u8 unk23C[0x38];
    /* 0x274 */ s32 unk274;
    /* 0x278 */ u8 unk278[0xC];
    /* 0x284 */ s16 unk284; /* unk120's previous value */
    /* 0x286 */ s16 unk286; /* unk124's previous value */
    /* 0x288 */ u8 unk288[0x2B8];
    /* 0x540 */ s32 unk540; /* flags */
    /* 0x544 */ u8 unk544[0x3C];
    /* 0x580 */ struct UnkStruct_80043310_580 *unk580;
    /* 0x584 */ u8 unk584[0x20];
    /* 0x5A4 */ s16 unk5A4;
    /* 0x5A6 */ s16 unk5A6;
    /* 0x5A8 */ s16 unk5A8;
    /* 0x5AA */ s16 unk5AA;
    /* 0x5AC */ s16 unk5AC;
    /* 0x5AE */ s16 unk5AE;
    /* 0x5B0 */ u8 unk5B0[0x10];
    /* 0x5C0 */ UnkStruct_80042860_5C0 unk5C0[4];
} UnkStruct_80042860;
SIZE_CHECK(UnkStruct_80042860, 0x6A0);

/* what a vehicle's unk580 points at */
typedef struct UnkStruct_80043310_580 {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 unk10[0x44];
    /* 0x54 */ s16 unk54; /* heading */
    /* 0x56 */ u8 unk56[2];
    /* 0x58 */ SVECTOR unk58; /* position */
    /* 0x60 */ SVECTOR unk60;
} UnkStruct_80043310_580;
SIZE_CHECK(UnkStruct_80043310_580, 0x68);

/* a camera: its rotation and position (the 0x44-byte entries func_80042DC8
   and func_80043310 are given) */
typedef struct UnkStruct_80043310 {
    /* 0x00 */ SVECTOR unk0; /* rotation */
    /* 0x08 */ VECTOR unk8;  /* position */
    /* 0x18 */ u8 unk18[0x20];
    /* 0x38 */ s32 unk38;
    /* 0x3C */ u8 unk3C[8];
} UnkStruct_80043310;
SIZE_CHECK(UnkStruct_80043310, 0x44);

/* three angles, passed by value to func_80042D7C */
typedef struct UnkStruct_80042D7C {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s16 unk4;
} UnkStruct_80042D7C;
SIZE_CHECK(UnkStruct_80042D7C, 0x6);

/* the sine table, 4096 = 1.0, for angles below 0x800 (.data, its owner
   isn't C yet); sin(a) is -D_8008EED0[a - 0x800] above */
extern s16 D_8008EED0[0x800];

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

/* .sdata, defined elsewhere (3370's piece) */
extern s32 D_801F8538;
extern u16 D_801F8540;
extern s32 D_801F8578;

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
s32 func_80021330(UnkStruct_80042860 *vehicle);

/* from 2E710 (until its header has them) */
s16 func_8003E214(UnkStruct_800D8DE8 *ground, s16 x, s16 z, s16 y, UnkStruct_80042860 *vehicle);
s16 func_8003E404(UnkStruct_800D8DE8 *ground, s16 x, s16 z, s16 y);
s16 func_8003E80C(UnkStruct_800D8DE8 *ground, s16 x, s16 z, s16 y, u16 *out);
void func_800406AC(UnkStruct_800D8DE8 *ground, UnkStruct_80042860 *vehicle, UnkStruct_80042860_5C0 *wheel);
void func_80041A74(UnkStruct_80042860 *vehicle);

void func_80042860(UnkStruct_800D8DE8 *ground, UnkStruct_80042860 *vehicle);
void func_80042CF4(u16 *angle, s32 target);
void func_80042D7C(u16 *angles, UnkStruct_80042D7C target);
void func_80042DC8(UnkStruct_800D8DE8 *ground, UnkStruct_80043310 *camera, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80043310(UnkStruct_800D8DE8 *ground, UnkStruct_80042860 *vehicle, UnkStruct_80043310 *camera);
void func_80043C68(void);

#endif /* OBJ_33060_H */
