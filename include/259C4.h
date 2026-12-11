/* 259C4 (us 0x800351C4-0x80038528). */
#ifndef OBJ_259C4_H
#define OBJ_259C4_H

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "2E710.h"
#include "game/camera.h"

/* Others' (not C yet), declared here until their owners are. */
/* 53BF0's (handwritten): func_800351E4's work with the division done
   beforehand, scale = 0x10000 / (far - near) */
void func_80063420(s16 dist, UnkStruct_800D8DE8_5F8 *cell, s32 near, s32 scale);
/* 53F38's, what func_80037164 calls them with */
void func_800645F0(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y);
void func_8006691C(UnkStruct_800D8DE8 *map);
void func_80066D30(UnkStruct_800D8DE8 *map, s16 y);
void func_80067708(UnkStruct_800D8DE8 *map, s16 y);
void func_80067C84(UnkStruct_800D8DE8 *map, s16 y);
void func_80067F48(UnkStruct_800D8DE8 *map);
void func_800688C8(UnkStruct_800D8DE8 *map);
void func_80069248(UnkStruct_800D8DE8 *map);
void func_80069730(UnkStruct_800D8DE8 *map);
/* 5DD08's */
void func_80071150(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam);

/* What D_800B8C3C lists (34B68's func_8004CD4C draws each), as far as
   259C4 knows */
typedef struct UnkStruct_800B8C3C {
    /* 0x0 */ struct UnkStruct_800B8C3C *unk0; /* the next */
} UnkStruct_800B8C3C;
SIZE_CHECK(UnkStruct_800B8C3C, 0x4); /* as far as known */

/* .data (3370's piece) */
extern UnkStruct_800B8C3C *D_800B8C3C;
/* 46130's D_80102C30's unk64 and unk68, reached through labels of their own */
extern s32 D_80102C94;
extern s32 D_80102C98;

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

/* a stack for func_800633F0 to run a function on */
typedef struct UnkStruct_80036720_1C {
    /* 0x00 */ s32 unk0[0x32];
} UnkStruct_80036720_1C;
SIZE_CHECK(UnkStruct_80036720_1C, 0xC8);

/* What func_80036720 and func_80038248 set up on D_8008EBC4's stack for
   func_80035BA8 and func_80038014, which run on the stack's unk1C: where
   the rows of cells in view are worked out (unkC) and copied to (unk10) */
typedef struct UnkStruct_80036720 {
    /* 0x00 */ UnkStruct_80043310 *unk0; /* the camera (func_80035BA8) */
    /* 0x04 */ UnkStruct_800D8DE8 *unk4; /* the level */
    /* 0x08 */ s16 unk8;                 /* how far (func_80035BA8: the view's reach) */
    /* 0x0C */ UnkStruct_800363B4 *unkC; /* the rows, worked out (on the stack too) */
    /* 0x10 */ UnkStruct_80036344 *unk10; /* the rows, copied (the level's unk28698) */
    /* 0x14 */ SVECTOR unk14; /* func_80038014's centre */
    /* 0x1C */ UnkStruct_80036720_1C unk1C; /* the stack func_800633F0 runs the function on */
} UnkStruct_80036720;
SIZE_CHECK(UnkStruct_80036720, 0xE4);

/* .sdata */
extern s32 D_801F8880; /* non-zero: each frame's ordering table is walked (func_800370A4) and
                          cleared if that fails (func_80037164) */

/* in address order */
s32 func_800351C4(s32 a, s32 b, s32 c);
void func_800351CC(UnkStruct_800D8DE8 *map, DRAWENV *env);
void func_800351E4(s32 unused, s16 dist, UnkStruct_800D8DE8_5F8 *cell, s16 near, s16 far);
void func_800352C0(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, s16 far);
void func_80035BA8(UnkStruct_80036720 *f);
void func_80035F34(UnkStruct_800363B4 *rows, DVECTOR a, DVECTOR b);
void func_800362AC(UnkStruct_800363B4 *rows, DVECTOR *p);
void func_80036344(UnkStruct_80036344 *dst, UnkStruct_800363B4 *rows);
void func_800363B4(UnkStruct_800363B4 *rows);
void func_8003643C(UnkStruct_800363B4 *rows, u16 maxx, u16 maxz);
void func_80036720(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, s16 r);
void func_800367C0(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, UnkStruct_80043310 *cam);
void func_80036E20(UnkStruct_800D8DE8 *map);
s32 func_800370A4(void);
void func_80037164(UnkStruct_800D8DE8 *map, s32 player, UnkStruct_80043310 *cam);
void func_80037D5C(UnkStruct_800D8DE8 *map);
void func_80037F38(UnkStruct_800D8DE8 *map);
void func_80038014(UnkStruct_80036720 *f);
void func_80038248(UnkStruct_800D8DE8 *map, UnkStruct_80036344 *dst, SVECTOR centre, s32 r);
void func_80038300(UnkStruct_800D8DE8 *map);

#endif /* OBJ_259C4_H */
