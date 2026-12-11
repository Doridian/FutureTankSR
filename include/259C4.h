/* 259C4 (us 0x800351C4-0x80038528). */
#ifndef OBJ_259C4_H
#define OBJ_259C4_H

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "2E710.h"

/* What func_800352C0 hands 53BF0's func_80063420, a handwritten twin of func_800351E4 (which nothing calls): two levels from a distance */
typedef struct UnkStruct_800351E4 {
    /* 0x00 */ u8 unk0[0xE];
    /* 0x0E */ u8 unkE; /* 0-15, from the distance */
    /* 0x0F */ u8 unkF; /* 0-127, from the distance */
    /* 0x10 */ s32 unk10;
} UnkStruct_800351E4;
SIZE_CHECK(UnkStruct_800351E4, 0x14);

/* A run of rows, each with the lowest and highest value seen in it
   (func_800363B4 starts it, func_800362AC widens a row). */
typedef struct UnkStruct_800363B4_6 {
    /* 0x0 */ s16 unk0; /* the row */
    /* 0x2 */ s16 unk2; /* the lowest */
    /* 0x4 */ s16 unk4; /* the highest */
} UnkStruct_800363B4_6;
SIZE_CHECK(UnkStruct_800363B4_6, 0x6);

typedef struct UnkStruct_800363B4 {
    /* 0x0 */ s16 unk0; /* rows (up to 64) */
    /* 0x2 */ s16 unk2; /* the first row */
    /* 0x4 */ s16 unk4; /* the last row */
    /* 0x6 */ UnkStruct_800363B4_6 unk6[64];
} UnkStruct_800363B4;
SIZE_CHECK(UnkStruct_800363B4, 0x186);

/* func_80036344's byte copy of one */
typedef struct UnkStruct_80036344 {
    /* 0x0 */ u8 unk0; /* rows */
    /* 0x1 */ u8 unk1; /* the first row */
    /* 0x2 */ u8 unk2; /* the last row */
    /* 0x3 */ u8 unk3;
    /* 0x4 */ u8 unk4[64][2]; /* each row's lowest and highest */
} UnkStruct_80036344;
SIZE_CHECK(UnkStruct_80036344, 0x84);

/* in address order */
s32 func_800351C4(s32 a, s32 b, s32 c);
void func_800351CC(UnkStruct_800D8DE8 *map, DRAWENV *env);
void func_800351E4(s32 unused, s16 dist, UnkStruct_800351E4 *e, s16 near, s16 far);
void func_80035F34(UnkStruct_800363B4 *rows, DVECTOR a, DVECTOR b);
void func_800362AC(UnkStruct_800363B4 *rows, DVECTOR *p);
struct UnkStruct_800219C4;
struct UnkStruct_80043310;
void func_800367C0(UnkStruct_800D8DE8 *level, struct UnkStruct_800219C4 *unit, struct UnkStruct_80043310 *camera);
void func_80036344(UnkStruct_80036344 *dst, UnkStruct_800363B4 *rows);
void func_800363B4(UnkStruct_800363B4 *rows);

#endif /* OBJ_259C4_H */
