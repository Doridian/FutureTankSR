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


/* what D_800BCA4C's list's unk68 points to */
typedef struct UnkStruct_800BCA4C_68 {
    /* 0x0 */ u8 unk0[0xC];
    /* 0xC */ s16 *unkC;         /* an image of D_801F85A4 per frame */
} UnkStruct_800BCA4C_68;
SIZE_CHECK(UnkStruct_800BCA4C_68, 0x10); /* as far as known */

/* a list of things func_800500D4 draws as sprites (its owner isn't known) */
typedef struct UnkStruct_800BCA4C {
    /* 0x00 */ struct UnkStruct_800BCA4C *unk0; /* the next */
    /* 0x04 */ u8 unk4[0x4C];
    /* 0x50 */ SVECTOR unk50;    /* the position */
    /* 0x58 */ u8 unk58[0x10];
    /* 0x68 */ UnkStruct_800BCA4C_68 *unk68;
    /* 0x6C */ s16 unk6C;        /* the frame */
    /* 0x6E */ u8 unk6E[0xA];
    /* 0x78 */ s16 unk78;        /* width */
    /* 0x7A */ s16 unk7A;        /* height */
    /* 0x7C */ CVECTOR unk7C;
    /* 0x80 */ u8 unk80[0x20];
    /* 0xA0 */ s32 unkA0;        /* width, 8192 = 1 */
    /* 0xA4 */ u8 unkA4[0x34];
    /* 0xD8 */ s32 unkD8;        /* height, 8192 = 1 */
    /* 0xDC */ u8 unkDC[0x34];
    /* 0x110 */ s32 unk110;      /* brightness or red, 4096 = 1 */
    /* 0x114 */ u8 unk114[0x34];
    /* 0x148 */ s32 unk148;      /* green, 4096 = 1 */
    /* 0x14C */ u8 unk14C[0x34];
    /* 0x180 */ s32 unk180;      /* blue, 4096 = 1 */
    /* 0x184 */ u8 unk184[0x38];
    /* 0x1BC */ s32 unk1BC;      /* the turn on the screen, 4096 * 4096 = a full turn */
} UnkStruct_800BCA4C;
SIZE_CHECK(UnkStruct_800BCA4C, 0x1C0); /* as far as known */

/* func_800500D4's list and func_80050424's (the same layout) */
extern UnkStruct_800BCA4C *D_800BCA4C;
extern UnkStruct_800BCA4C *D_800D0B64;
extern UnkStruct_800BCA4C *D_800C3D54; /* func_8004FB54's */

/* func_800507AC's list: a sprite on one of UnkStruct_800219C4's */
typedef struct UnkStruct_800D106C {
    /* 0x00 */ struct UnkStruct_800D106C *unk0; /* the next */
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ struct UnkStruct_800219C4 *unk8;
    /* 0x0C */ u8 unkC[8];
    /* 0x14 */ UnkStruct_800BCA4C_68 *unk14;
    /* 0x18 */ s16 unk18;        /* the frame */
    /* 0x1A */ u8 unk1A[6];
    /* 0x20 */ s16 unk20;        /* width */
    /* 0x22 */ s16 unk22;        /* height */
} UnkStruct_800D106C;
SIZE_CHECK(UnkStruct_800D106C, 0x24); /* as far as known */

extern UnkStruct_800D106C *D_800D106C;

/* a column of the sky, around the camera (D_800D8DE8.unk28680's) */
typedef struct UnkStruct_800467B8 {
    /* 0x00 */ SVECTOR unk0;  /* its top */
    /* 0x08 */ SVECTOR unk8;  /* the plain colour's bottom, the image's top */
    /* 0x10 */ SVECTOR unk10; /* the image's bottom */
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;     /* its image (D_801F85A4's) */
} UnkStruct_800467B8;
SIZE_CHECK(UnkStruct_800467B8, 0x1C);


/* a cell's corners, (0, 0) to (256, 256) (in .data, the 3370 piece; the
   asm's D_801029F4 is its first vz) */
extern SVECTOR D_801029F0[4];






/* in address order */
void func_80044368(UnkStruct_800D8DE8 *map, s32 y);
void func_80044F7C(UnkStruct_800D8DE8 *map, s32 x, s32 z, s32 y);
void func_80045D74(UnkStruct_800D8DE8 *map, s16 arg1, UnkStruct_80043310 *cam);
void func_800470DC(UnkStruct_800D8DE8 *map, MATRIX *view, UnkStruct_80043310 *cam);
void func_80047FA0(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, MATRIX *view);
void func_800467B8(UnkStruct_800D8DE8 *map, s16 arg1, UnkStruct_80043310 *cam);
void func_80046B68(UnkStruct_80050BA8 *model, s32 clut, s16 bright, UnkStruct_801F85A4 *imgs);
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
