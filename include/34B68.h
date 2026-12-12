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
#include "game/model.h"
#include "2E710.h"
#include "1F950.h"
#include "4B16C.h"
#include "5DD08.h"

/* the models' trees (.data, the 3370 piece): 34B68 draws [0] */
extern UnkStruct_8003D178 *D_800926FC[0x40];

/* a face of D_80102978's: four of its points */
typedef struct UnkStruct_80102978_8 {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2[4]; /* its corners: indices into the points */
} UnkStruct_80102978_8;
SIZE_CHECK(UnkStruct_80102978_8, 0xA);

/* how the layers on a cell of kind 0x2000 are drawn, the nearest first:
   rows of faces over points (.data, the 3370 piece) */
typedef struct UnkStruct_80102978 {
    /* 0x00 */ s16 unk0;                  /* the farthest it is used (func_80044630) */
    /* 0x02 */ s16 unk2;                  /* faces a row: 8, 4 or 1 (D_801F85D4's unk0, unk80, unkA0) */
    /* 0x04 */ s16 unk4;                  /* rows */
    /* 0x06 */ s16 unk6;                  /* added to the height a row */
    /* 0x08 */ UnkStruct_80102978_8 *unk8; /* the faces */
    /* 0x0C */ s16 unkC;                  /* how many points */
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ SVECTOR *unk10[6];         /* the points: [0..3] one per side of the cell */
} UnkStruct_80102978;
SIZE_CHECK(UnkStruct_80102978, 0x28);

extern UnkStruct_80102978 D_80102978[3];

/* the bits of a cell's unk0 for its four sides (.sdata, the 3370 piece) */
extern u16 D_801F889C[4];

/* func_80044630's work area: 0x25 words taken off the word stack
   (game/stack.h), and 0x24 more for its points (unk74) */
typedef struct UnkStruct_80044630 {
    /* 0x00 */ s32 unk0;                     /* the row of the level's unk28698 */
    /* 0x04 */ s32 unk4;                     /* the cell's x */
    /* 0x08 */ s32 unk8;                     /* its z */
    /* 0x0C */ s32 unkC;                     /* D_80102978's index */
    /* 0x10 */ s32 unk10;                    /* the side (D_801F889C's) */
    /* 0x14 */ s32 unk14;                    /* the cell's unkE: the CLUT */
    /* 0x18 */ s32 unk18;                    /* the camera's y */
    /* 0x1C */ s32 unk1C;                    /* its z (cells) */
    /* 0x20 */ s32 unk20;                    /* its x */
    /* 0x24 */ s32 unk24;                    /* the layer's image: D_801F85D4's index */
    /* 0x28 */ s32 unk28;                    /* the face's normal clip */
    /* 0x2C */ u8 unk2C[8];
    /* 0x34 */ s32 unk34;                    /* its depth */
    /* 0x38 */ u32 *unk38;                   /* the ordering table */
    /* 0x3C */ POLY_GT4 *unk3C;              /* the next primitive */
    /* 0x40 */ u16 *unk40;                   /* the faces' images (D_801F85A4's) */
    /* 0x44 */ UnkStruct_800D8DE8_5F8 *unk44; /* the cell */
    /* 0x48 */ SVECTOR *unk48;               /* unk54's points for the side */
    /* 0x4C */ UnkStruct_80102978_8 *unk4C;  /* unk54's faces */
    /* 0x50 */ UnkStruct_80064E7C_4 *unk50;  /* the cell's layers */
    /* 0x54 */ UnkStruct_80102978 *unk54;
    /* 0x58 */ UnkStruct_80102978 *unk58[5]; /* one a layer, from its height */
    /* 0x6C */ UnkStruct_801F85A4 *unk6C;    /* the face's image */
    /* 0x70 */ UnkStruct_801F85D4 *unk70;
    /* 0x74 */ SVECTOR *unk74;               /* the points, at the cell */
    /* 0x78 */ u16 unk78;                    /* the brightness */
    /* 0x7A */ s16 unk7A;                    /* how many layers */
    /* 0x7C */ s16 unk7C;                    /* how many rows */
    /* 0x7E */ s16 unk7E;                    /* the row's last z */
    /* 0x80 */ u16 unk80;                    /* how far above the camera a layer is */
    /* 0x82 */ u16 unk82;                    /* the cell's unk0, without the sides facing away */
    /* 0x84 */ s16 unk84;                    /* the row's height */
    /* 0x86 */ s16 unk86;                    /* the layer's distance */
    /* 0x88 */ s16 unk88;                    /* the row */
    /* 0x8A */ s16 unk8A;                    /* the layer */
    /* 0x8C */ s16 unk8C;                    /* the cell's x, z and height */
    /* 0x8E */ s16 unk8E;
    /* 0x90 */ s16 unk90;
    /* 0x92 */ u8 unk92[2];
} UnkStruct_80044630;
SIZE_CHECK(UnkStruct_80044630, 0x94);

/* the two cells beside a thing on a cell of kind 0x3000, by its unk2 (in
   cells: x, z, then x, z) (.data, the 3370 piece) */
typedef struct UnkStruct_80102A10 {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ s32 unk8;
    /* 0xC */ s32 unkC;
} UnkStruct_80102A10;
SIZE_CHECK(UnkStruct_80102A10, 0x10);

extern UnkStruct_80102A10 D_80102A10[6];

/* func_80044F7C's work area: 0x27 words taken off the word stack
   (game/stack.h), and 0x24 more for its points (unk78) */
typedef struct UnkStruct_80044F7C {
    /* 0x00 */ s32 unk0;                     /* the row of the level's unk28698 */
    /* 0x04 */ s32 unk4;                     /* the cell's x */
    /* 0x08 */ s32 unk8;                     /* its z */
    /* 0x0C */ s32 unkC;                     /* D_80102978's index */
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ s32 unk14;                    /* the cell's unkE: the CLUT */
    /* 0x18 */ s32 unk18;                    /* the camera's y */
    /* 0x1C */ s32 unk1C;                    /* its z (cells) */
    /* 0x20 */ s32 unk20;                    /* its x */
    /* 0x24 */ u32 unk24;                    /* the thing's side (0-5): D_80102978's unk10, the level's unk64 */
    /* 0x28 */ s32 unk28;                    /* its image: D_801F85D4's index */
    /* 0x2C */ s32 unk2C;                    /* 1: its rows are halved, else quartered */
    /* 0x30 */ u8 unk30[0xC];
    /* 0x3C */ s32 unk3C;                    /* the face's depth */
    /* 0x40 */ u32 *unk40;                   /* the ordering table */
    /* 0x44 */ POLY_GT4 *unk44;              /* the next primitive */
    /* 0x48 */ u16 *unk48;                   /* the faces' images (D_801F85A4's) */
    /* 0x4C */ UnkStruct_800D8DE8_5F8 *unk4C; /* the cell */
    /* 0x50 */ SVECTOR *unk50;               /* unk58's points for the side */
    /* 0x54 */ UnkStruct_80102978_8 *unk54;  /* unk58's faces */
    /* 0x58 */ UnkStruct_80102978 *unk58;
    /* 0x5C */ u8 unk5C[0x14];
    /* 0x70 */ UnkStruct_801F85A4 *unk70;    /* the face's image */
    /* 0x74 */ UnkStruct_801F85D4 *unk74;
    /* 0x78 */ SVECTOR *unk78;               /* the points, at the cell */
    /* 0x7C */ UnkStruct_8003E0FC *unk7C;    /* the thing, kind 0x1000 */
    /* 0x80 */ u16 unk80;                    /* the brightness */
    /* 0x82 */ s16 unk82;                    /* how many rows */
    /* 0x84 */ s16 unk84;                    /* the row's last z */
    /* 0x86 */ u8 unk86[2];
    /* 0x88 */ s16 unk88;                    /* the row's height */
    /* 0x8A */ s16 unk8A;                    /* the cell's distance */
    /* 0x8C */ s16 unk8C;                    /* the row */
    /* 0x8E */ s16 unk8E;                    /* how many rows */
    /* 0x90 */ u8 unk90[2];
    /* 0x92 */ s16 unk92;                    /* the cell's x, height and z */
    /* 0x94 */ s16 unk94;
    /* 0x96 */ s16 unk96;
    /* 0x98 */ s16 unk98;                    /* added to the height at the side's two ends */
    /* 0x9A */ s16 unk9A;
} UnkStruct_80044F7C;
SIZE_CHECK(UnkStruct_80044F7C, 0x9C);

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

/* func_800470DC's work area: 0xAA words taken off the word stack
   (game/stack.h), or off D_80085C50's when that one has none */
typedef struct UnkStruct_800470DC {
    /* 0x000 */ UnkStruct_8003D178 *unk0[16]; /* the walk's nodes, one a depth */
    /* 0x040 */ MATRIX unk40[16];             /* the frame at each depth */
    /* 0x240 */ MATRIX unk240;                /* the view */
    /* 0x260 */ MATRIX unk260;                /* the frame being drawn */
    /* 0x280 */ u8 unk280[0x20];
    /* 0x2A0 */ SVECTOR unk2A0;               /* a node's offset */
} UnkStruct_800470DC;
SIZE_CHECK(UnkStruct_800470DC, 0x2A8);

/* 53BF0's (handwritten, no header): the square root of n */
s32 func_800634E4(s32 n);






/* in address order */
void func_80044368(UnkStruct_800D8DE8 *map, s32 y);
void func_80044630(UnkStruct_800D8DE8 *map, s32 x, s32 z, s32 y);
void func_80044F7C(UnkStruct_800D8DE8 *map, s32 x, s32 z, s32 y);
void func_80045D74(UnkStruct_800D8DE8 *map, s16 arg1, UnkStruct_80043310 *cam);
void func_800470DC(UnkStruct_800D8DE8 *map, MATRIX *view, UnkStruct_80043310 *cam);
void func_80047FA0(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, MATRIX *view);
void func_800467B8(UnkStruct_800D8DE8 *map, s16 arg1, UnkStruct_80043310 *cam);
void func_80046B68(UnkStruct_8003D178 *model, s32 clut, u16 bright, UnkStruct_801F85A4 *imgs);
void func_80049128(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004B018(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit);
void func_8004B3CC(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, MATRIX *view);
void func_8004CD4C(UnkStruct_800D8DE8 *map, struct UnkStruct_800B8C3C *p, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004D5AC(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004E47C(UnkStruct_800D8DE8 *map);
void func_8004EAAC(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view);
void func_8004F540(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, MATRIX *view);
void func_80050BA8(UnkStruct_8003D178 *model, s32 colour, s32 one);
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
