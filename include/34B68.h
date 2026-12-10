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

/* The primitive buffer the frame is drawn from: an ordering table and one
   cursor per kind of primitive, each with its limit 0x24 bytes on.
   Defined in .data (the 3370 piece, not C yet); the C reaches it as one
   object: func_80044368 addresses the ordering table and a cursor's limit
   from the cursor's address.  Shared with 3370, 8E34, 4B16C, 53F38, 259C4
   and 5DD08 (D_8008E5B8 before it, used by 4B16C, may be its start). */
typedef struct UnkStruct_8008E5C0 {
    /* 0x00 */ u32 *unk0;        /* the ordering table */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u8 unk8[0x78];
    /* 0x80 */ s32 unk80[8];     /* shown by func_800541AC; set by 8E34 */
    /* 0xA0 */ s32 unkA0;
    /* 0xA4 */ u32 unkA4;        /* a cursor, its kind not known yet */
    /* 0xA8 */ POLY_GT4 *unkA8;  /* steps 0x34 */
    /* 0xAC */ u32 unkAC;        /* a cursor, its kind not known yet */
    /* 0xB0 */ POLY_FT4 *unkB0;
    /* 0xB4 */ POLY_G3 *unkB4;   /* steps 0x1C */
    /* 0xB8 */ POLY_G4 *unkB8;
    /* 0xBC */ u32 unkBC;        /* a cursor, its kind not known yet */
    /* 0xC0 */ POLY_F4 *unkC0;
    /* 0xC4 */ u32 unkC4;        /* a cursor stepping 0x14 bytes */
    /* 0xC8 */ u32 unkC8;        /* unkA4's limit */
    /* 0xCC */ POLY_GT4 *unkCC;
    /* 0xD0 */ u32 unkD0;
    /* 0xD4 */ POLY_FT4 *unkD4;
    /* 0xD8 */ POLY_G3 *unkD8;
    /* 0xDC */ POLY_G4 *unkDC;
    /* 0xE0 */ u32 unkE0;
    /* 0xE4 */ POLY_F4 *unkE4;
    /* 0xE8 */ u32 unkE8;
} UnkStruct_8008E5C0;
SIZE_CHECK(UnkStruct_8008E5C0, 0xEC);

extern UnkStruct_8008E5C0 D_8008E5C0;

/* The camera 3370 passes to 259C4's func_80037164 (third argument) and
   that passes on to func_80050B00 and others here: RotMatrix() turns
   unk0 into its matrix. */
typedef struct UnkStruct_80037164 {
    /* 0x00 */ SVECTOR unk0;     /* rotation */
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ u8 unk14[0x28];
    /* 0x3C */ s32 unk3C;        /* the projection's scale across */
    /* 0x40 */ s32 unk40;        /* the projection's scale down */
} UnkStruct_80037164;
SIZE_CHECK(UnkStruct_80037164, 0x44); /* as far as known */

/* func_80050B00's work area: 0x15 words taken off the word stack
   D_8008EBC4 (D_8008EBC8 words in use, counted down). */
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

extern s32 *D_8008EBC4;
extern s32 D_8008EBC8;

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

/* func_800507AC's list: a sprite on one of UnkStruct_80101484's */
typedef struct UnkStruct_800D106C {
    /* 0x00 */ struct UnkStruct_800D106C *unk0; /* the next */
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ struct UnkStruct_80101484 *unk8;
    /* 0x0C */ u8 unkC[8];
    /* 0x14 */ UnkStruct_800BCA4C_68 *unk14;
    /* 0x18 */ s16 unk18;        /* the frame */
    /* 0x1A */ u8 unk1A[6];
    /* 0x20 */ s16 unk20;        /* width */
    /* 0x22 */ s16 unk22;        /* height */
} UnkStruct_800D106C;
SIZE_CHECK(UnkStruct_800D106C, 0x24); /* as far as known */

extern UnkStruct_800D106C *D_800D106C;

/* An image the HUD draws, D_801F85A4's array (its owner isn't known). */
typedef struct UnkStruct_801F85A4 {
    /* 0x00 */ u16 unk0;        /* a CLUT */
    /* 0x02 */ u8 unk2[0x1E];
    /* 0x20 */ u16 unk20;       /* a texture page */
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ u8 unk24[8];     /* the corners' u, v */
    /* 0x2C */ s16 unk2C;       /* width */
    /* 0x2E */ u8 unk2E[4];
    /* 0x32 */ s16 unk32;       /* height */
} UnkStruct_801F85A4;
SIZE_CHECK(UnkStruct_801F85A4, 0x34);

extern UnkStruct_801F85A4 *D_801F85A4;

/* &D_800D8DE8 is what 3370 passes as func_800547B8's and func_80055514's
   first argument (its owner isn't C yet; 3370, 8E34, D924, 28D28, 4B16C
   and 5DD08 use it too). */
typedef struct UnkStruct_800D8DE8 {
    /* 0x000 */ u8 unk0[0xC0];
    /* 0x0C0 */ s16 unkC0;
    /* 0x0C2 */ u8 unkC2[4];
    /* 0x0C6 */ s16 unkC6;       /* an image of D_801F85A4, centred on the screen */
    /* 0x0C8 */ s16 unkC8;       /* an image of D_801F85A4, on unk558's spot */
    /* 0x0CA */ u8 unkCA[0x10];
    /* 0x0DA */ s16 unkDA[2][3]; /* an image of D_801F85A4 per side, first */
    /* 0x0E6 */ u8 unkE6[0x60];
    /* 0x146 */ s16 unk146[8];   /* the radar's arrow, an image per eighth of a turn */
} UnkStruct_800D8DE8;
SIZE_CHECK(UnkStruct_800D8DE8, 0x156); /* as far as known */

extern UnkStruct_800D8DE8 D_800D8DE8;

/* One of the 0x12-byte entries of UnkStruct_80101484's unk7A8 */
typedef struct UnkStruct_80101484_7A8 {
    /* 0x0 */ u8 unk0;
    /* 0x1 */ u8 unk1;
    /* 0x2 */ s16 unk2;
    /* 0x4 */ u8 unk4[6];
    /* 0xA */ s16 unkA;
    /* 0xC */ s16 unkC;
    /* 0xE */ u8 unkE[4];
} UnkStruct_80101484_7A8;
SIZE_CHECK(UnkStruct_80101484_7A8, 0x12);

/* *D_80101484 is what 3370 passes as func_800547B8's and func_80055514's
   second argument. */
typedef struct UnkStruct_80101484 {
    /* 0x000 */ u8 unk0[0xC];
    /* 0x00C */ s32 unkC;
    /* 0x010 */ u8 unk10[0x110];
    /* 0x120 */ SVECTOR unk120;   /* vy: the heading */
    /* 0x128 */ SVECTOR unk128;   /* the position */
    /* 0x130 */ u8 unk130[0x408];
    /* 0x538 */ s16 unk538;       /* on the screen: x */
    /* 0x53A */ s16 unk53A;       /* on the screen: y */
    /* 0x53C */ u8 unk53C[4];
    /* 0x540 */ s32 unk540;       /* flags */
    /* 0x544 */ u8 unk544[0x10];
    /* 0x554 */ s32 unk554;
    /* 0x558 */ struct UnkStruct_80101484 *unk558; /* another of these, the nearest */
    /* 0x55C */ struct UnkStruct_80101484 *unk55C;
    /* 0x560 */ u8 unk560[4];
    /* 0x564 */ s32 *unk564;      /* a kind: 500..505 */
    /* 0x568 */ s32 unk568;
    /* 0x56C */ u8 unk56C[0x14];
    /* 0x580 */ s32 unk580;
    /* 0x584 */ u8 unk584[0x21C];
    /* 0x7A0 */ s32 unk7A0;      /* an index into unk7A8, drawn on the right */
    /* 0x7A4 */ s32 unk7A4;      /* an index into unk7A8, drawn on the left */
    /* 0x7A8 */ UnkStruct_80101484_7A8 unk7A8[1];
} UnkStruct_80101484;
SIZE_CHECK(UnkStruct_80101484, 0x7BC); /* as far as known */

extern UnkStruct_80101484 *D_80101484;

/* D924's */
s32 func_80021330(UnkStruct_80101484 *arg0);

/* 49BA0's: D_8008EBD0 is what its func_8005A644, func_8005A688,
   func_8005A6C8, func_8005A740 and func_8005A8AC take first */
typedef struct UnkStruct_8008EBD0 UnkStruct_8008EBD0;
extern UnkStruct_8008EBD0 D_8008EBD0;
void func_8005A644(UnkStruct_8008EBD0 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8005A688(UnkStruct_8008EBD0 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_8005A6C8(UnkStruct_8008EBD0 *arg0, s32 arg1);
extern s32 D_801F857C;

/* the screen's height and width (other objects') */
extern s32 D_801F85D8;
extern s32 D_801F85DC;
extern u32 D_801F8538;

/* The HUD's layout and colours, in .data (the 3370 piece, zero in the
   executable: set at run time). */
extern s32 D_8008EE4C;
extern s32 D_8008EE50;
extern s32 D_8008EE54;
extern s32 D_8008EE58;
extern s32 D_8008EE5C;
extern s32 D_8008EE60;
extern s32 D_8008EE64;
extern CVECTOR D_8008EE68;
extern CVECTOR D_8008EE6C;
extern CVECTOR D_8008EE70;
extern CVECTOR D_8008EE74;
extern CVECTOR D_8008EE78;
extern CVECTOR D_8008EEB4;
extern CVECTOR D_8008EEB8;
extern CVECTOR D_8008EEC0;

/* D_8008EED0: a sine table, 0x800 entries for half a turn (4096 = 1.0);
   the other half is the first negated.  Shared with many objects (D924,
   1CCE8, 1F950, 259C4, 33060, 46130, 4B16C). */
extern s16 D_8008EED0[];

/* in address order */
void func_8004FB54(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80037164 *cam);
void func_800500D4(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80037164 *cam);
void func_80050424(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80037164 *cam);
void func_800507AC(UnkStruct_800D8DE8 *arg0, UnkStruct_80050B00 *w, UnkStruct_80037164 *cam);
void func_80050B00(UnkStruct_800D8DE8 *arg0, UnkStruct_80037164 *cam);
void func_800516DC(s16 angle, POLY_FT4 *p, UnkStruct_801F85A4 *img, s32 x, s32 y);
void func_80051A10(s32 right, UnkStruct_80101484_7A8 *arg1);
void func_80051CD8(s32 right, UnkStruct_80101484_7A8 *arg1);
void func_80052024(s32 right, s16 image, s32 arg2);
void func_800522A8(UnkStruct_80101484 *arg0, SVECTOR pos, CVECTOR color);
void func_800524CC(UnkStruct_80101484 *arg0, SVECTOR pos, CVECTOR color);
void func_8005292C(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1);
void func_80053B2C(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1);
void func_80053DE0(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1);
void func_80053FF4(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1);
void func_800541AC(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1);
void func_800547B8(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1);
void func_80054820(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1);
void func_80055514(UnkStruct_800D8DE8 *arg0, UnkStruct_80101484 *arg1, s32 arg2);
void func_80055928(void);

#endif /* OBJ_34B68_H */
