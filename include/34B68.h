/* 34B68: the largest object (us 0x80044368-0x80055930).  The first part
   draws with the GTE (inline coprocessor instructions); from
   func_800516DC on it draws the HUD's 2D parts (gauges, sprites, the
   debug meters), with the statics of its .sbss (D_801F8A70..) and the
   only .rdata ("MEMORY OVERFLOW"). */
#ifndef OBJ_34B68_H
#define OBJ_34B68_H

#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "game/level.h"
#include "game/hud.h"
#include "game/globals.h"
#include "game/camera.h"
#include "game/unit.h"
#include "game/trig.h"
#include "D924.h"
#include "game/stack.h"
#include "game/display.h"
#include "49BA0.h"
#include "259C4.h"
#include "33060.h"
#include "1C4B8.h"
#include "1CCE8.h"
#include "B9E8.h"
#include "53738.h"
#include "game/heap.h"
#include "game/text.h"

/* a quad of a model (UnkStruct_80050BA8) */
typedef struct UnkStruct_80050BA8_1C {
    /* 0x00 */ s16 unk0;    /* its image (D_801F85A4's) */
    /* 0x02 */ s16 unk2[4]; /* its corners: the model's unk18 */
    /* 0x0A */ u8 unkA[4];  /* added to the image's u, per corner */
    /* 0x0E */ u8 unkE[4];  /* added to the image's v */
    /* 0x12 */ u8 unk12[2];
} UnkStruct_80050BA8_1C;
SIZE_CHECK(UnkStruct_80050BA8_1C, 0x14);

/* a triangle of a model (UnkStruct_80050BA8) */
typedef struct UnkStruct_80050BA8_20 {
    /* 0x00 */ s16 unk0;    /* its image (D_801F85A4's) */
    /* 0x02 */ s16 unk2[3]; /* its corners: the model's unk18 */
    /* 0x08 */ u8 unk8[3];  /* added to the image's u, per corner */
    /* 0x0B */ u8 unkB[3];  /* added to the image's v */
    /* 0x0E */ u8 unkE[2];
} UnkStruct_80050BA8_20;
SIZE_CHECK(UnkStruct_80050BA8_20, 0x10);

/* a part of a model, in a tree (D_800926FC's) */
typedef struct UnkStruct_80050BA8 {
    /* 0x00 */ struct UnkStruct_80050BA8 *unk0; /* the next part */
    /* 0x04 */ struct UnkStruct_80050BA8 *unk4; /* its first part */
    /* 0x08 */ u8 unk8[0xA];
    /* 0x12 */ s16 unk12;                     /* how many unk1C */
    /* 0x14 */ s16 unk14;                     /* how many unk20 */
    /* 0x16 */ s16 unk16;                     /* 9: it and what follows drawn with the one image */
    /* 0x18 */ SVECTOR *unk18;                /* its points */
    /* 0x1C */ UnkStruct_80050BA8_1C *unk1C;  /* its quads */
    /* 0x20 */ UnkStruct_80050BA8_20 *unk20;  /* its triangles */
} UnkStruct_80050BA8;
SIZE_CHECK(UnkStruct_80050BA8, 0x24); /* as far as known */

/* the models' trees (.data, the 3370 piece): 34B68 draws [0] */
extern UnkStruct_80050BA8 *D_800926FC[0x40];

/* func_80050B00's work area: 0x15 words taken off the word stack
   (game/stack.h). */
typedef struct UnkStruct_80050B00 {
    /* 0x00 */ s32 unk0;         /* the ordering table entry: unk14 / 4 */
    /* 0x04 */ SVECTOR unk4;     /* a position */
    /* 0x0C */ s16 unkC;         /* half the width, then on the screen */
    /* 0x0E */ s16 unkE;         /* half the height, then on the screen */
    /* 0x10 */ DVECTOR unk10;    /* unk4 on the screen */
    /* 0x14 */ s32 unk14;        /* unk4's depth */
    /* 0x18 */ MATRIX unk18;
    /* 0x38 */ SVECTOR unk38;
    /* 0x40 */ VECTOR unk40;
    /* 0x50 */ s16 unk50;
    /* 0x52 */ u8 unk52[2];
} UnkStruct_80050B00;
SIZE_CHECK(UnkStruct_80050B00, 0x54);


/* a column of the sky, around the camera (D_800D8DE8.unk28680's) */
typedef struct UnkStruct_800467B8 {
    /* 0x00 */ SVECTOR unk0;  /* its top */
    /* 0x08 */ SVECTOR unk8;  /* the plain colour's bottom, the image's top */
    /* 0x10 */ SVECTOR unk10; /* the image's bottom */
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;     /* its image (D_801F85A4's) */
} UnkStruct_800467B8;
SIZE_CHECK(UnkStruct_800467B8, 0x1C);


/* a face of the sky's dome (the level's unk28690 and unk28694; a triangle
   uses three of each) */
typedef struct UnkStruct_80045D74 {
    /* 0x00 */ s16 unk0[4];    /* its corners: the level's unk2868C */
    /* 0x08 */ u8 unk8[4][3];  /* their colours */
} UnkStruct_80045D74;
SIZE_CHECK(UnkStruct_80045D74, 0x14);

/* the CLUT of the level's sky image (in .data, the 3370 piece) */
extern u32 D_80102A70[];

/* a cell's corners, (0, 0) to (256, 256) (in .data, the 3370 piece; the
   asm's D_801029F4 is its first vz) */
extern SVECTOR D_801029F0[4];

/* a beam's two quads' corners, crossed along z from 0 to 4096 (in .data,
   the 3370 piece) */
extern SVECTOR D_80102BF0[8];

/* func_8004E47C's work area: 0x39 words taken off the word stack
   (game/stack.h). */
typedef struct UnkStruct_8004E47C {
    /* 0x00 */ s32 unk0;          /* the ordering table entry */
    /* 0x04 */ u8 unk4[0x20];
    /* 0x24 */ SVECTOR unk24;     /* the beam's axes: across, */
    /* 0x2C */ SVECTOR unk2C;     /* up, */
    /* 0x34 */ SVECTOR unk34;     /* along it (its length) */
    /* 0x3C */ s32 unk3C[8];      /* D_80102BF0 on the screen (the GTE's SXY words) */
    /* 0x5C */ SVECTOR unk5C[8];  /* D_80102BF0 along the beam */
    /* 0x9C */ u8 unk9C[8];
    /* 0xA4 */ MATRIX unkA4;      /* the beam's axes and its start */
    /* 0xC4 */ MATRIX unkC4;      /* the view's translation, kept */
} UnkStruct_8004E47C;
SIZE_CHECK(UnkStruct_8004E47C, 0xE4);

/* 53BF0's (handwritten, no header): the square root of n */
s32 func_800634E4(s32 n);






/* in address order */
void func_80044368(UnkStruct_800D8DE8 *map, s32 y);
void func_80044F7C(UnkStruct_800D8DE8 *map, s32 x, s32 z, s32 y);
void func_80045D74(UnkStruct_800D8DE8 *map, s16 arg1, UnkStruct_80043310 *cam);
void func_800470DC(UnkStruct_800D8DE8 *map, MATRIX *view, UnkStruct_80043310 *cam);
void func_80047FA0(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, MATRIX *view);
void func_800467B8(UnkStruct_800D8DE8 *map, s16 arg1, UnkStruct_80043310 *cam);
void func_80046B68(UnkStruct_80050BA8 *model, s32 clut, u16 bright, UnkStruct_801F85A4 *imgs);
void func_80049128(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004B018(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit);
void func_8004B3CC(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, MATRIX *view);
void func_8004CD4C(UnkStruct_800D8DE8 *map, struct UnkStruct_800B8C3C *p, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004D5AC(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004E47C(UnkStruct_800D8DE8 *map);
void func_8004EAAC(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004F540(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view);
void func_80050BA8(UnkStruct_80050BA8 *model, s32 colour, s32 one);
void func_8005120C(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004FB54(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80043310 *cam);
void func_800500D4(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80043310 *cam);
void func_80050424(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80043310 *cam);
void func_800507AC(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80043310 *cam);
void func_80050B00(UnkStruct_800D8DE8 *arg0, UnkStruct_80043310 *cam);
void func_800516DC(s16 angle, POLY_FT4 *p, UnkStruct_801F85A4 *img, s32 x, s32 y);
void func_80051A10(s32 right, UnkStruct_8001D124 *arg1);
void func_80051CD8(s32 right, UnkStruct_8001D124 *arg1);
void func_80052024(s32 right, s16 image, s32 arg2);
void func_800522A8(UnkStruct_800219C4 *arg0, SVECTOR pos, CVECTOR color);
void func_800524CC(UnkStruct_800219C4 *arg0, SVECTOR pos, CVECTOR color);
void func_8005292C(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1);
void func_80053B2C(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1);
void func_80053DE0(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1);
void func_80053FF4(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1);
void func_800541AC(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1);
void func_800547B8(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1);
void func_80054820(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1);
void func_80055514(UnkStruct_800D8DE8 *arg0, UnkStruct_800219C4 *arg1, s32 arg2);
void func_80055928(void);

#endif /* OBJ_34B68_H */
