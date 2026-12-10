/* D924 (us 0x8001D124-0x8002BCB8): the game's pools of objects and what
   moves them.  Each pool is an array of objects with two doubly linked
   lists through them, the objects in use and the free ones; the objects
   embed 46130's list nodes and the kinds of things 46130 keeps lists of. */
#ifndef OBJ_D924_H
#define OBJ_D924_H

#include "common.h"
#include "psyq/libgte.h"

/* --- 46130's (us 0x80055930-0x80058224, not C yet): what D924 uses --- */

/* a node of a doubly linked list: func_80055930 clears it,
   func_800559D0(a, b) links b before a, func_80055AF8 unlinks it */
typedef struct UnkStruct_80055930 {
    /* 0x0 */ struct UnkStruct_80055930 *next;
    /* 0x4 */ struct UnkStruct_80055930 *prev;
} UnkStruct_80055930;
SIZE_CHECK(UnkStruct_80055930, 0x8);

/* func_80057B58 clears it (its node, unk20..unk2A) */
typedef struct UnkStruct_80057B58 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
} UnkStruct_80057B58;
SIZE_CHECK(UnkStruct_80057B58, 0x2C);

/* on 46130's list D_801F88D8 (func_80057C00 adds, func_80057C3C removes) */
typedef struct UnkStruct_80057C00 {
    /* 0x00 */ UnkStruct_80057B58 unk0;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
} UnkStruct_80057C00;
SIZE_CHECK(UnkStruct_80057C00, 0x38);

/* on 46130's list D_801F88DC (func_80057DE8 adds, func_80057E24 removes) */
typedef struct UnkStruct_80057DE8 {
    /* 0x00 */ UnkStruct_80057C00 unk0;
    /* 0x38 */ s32 unk38;
} UnkStruct_80057DE8;
SIZE_CHECK(UnkStruct_80057DE8, 0x3C);

/* on 46130's list D_801F88E0 (func_80057E58 adds it and unk8 to
   D_801F88D8's, func_80057E9C removes both) */
typedef struct UnkStruct_80057E58 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ UnkStruct_80057C00 unk8;
    /* 0x40 */ u8 unk40[0x18];
} UnkStruct_80057E58;
SIZE_CHECK(UnkStruct_80057E58, 0x58);

/* on 46130's list D_801F88CC (func_800577DC adds it when unk8 isn't 0,
   func_8005782C removes it); func_8005779C clears it, unk10 the frame
   count D_801F8538 */
typedef struct UnkStruct_800577DC {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ u32 unk10;
} UnkStruct_800577DC;
SIZE_CHECK(UnkStruct_800577DC, 0x14);

/* func_80057A14(p, value) sets it up, pointing unk18 at a value of the
   object it is part of; on 46130's list D_801F88C4 (func_80057AE8 adds,
   func_80057B24 removes) or D_801F88C8 (func_80057A78, func_80057AB4) */
typedef struct UnkStruct_80057A54 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 *unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
} UnkStruct_80057A54;
SIZE_CHECK(UnkStruct_80057A54, 0x2C);

/* on 46130's list D_801F88E4 (func_80058058 adds it, unk8 and unk34 to
   D_801F88D4's and unk60 to D_801F88DC's; func_800580AC removes them);
   func_80058148 clears it, func_80058194 places it */
typedef struct UnkStruct_80058058 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ UnkStruct_80057B58 unk8;
    /* 0x34 */ UnkStruct_80057B58 unk34;
    /* 0x60 */ UnkStruct_80057DE8 unk60;
    /* 0x9C */ s32 unk9C; /* unkBC.vx << 12 */
    /* 0xA0 */ s32 unkA0; /* unkBC.vz << 12 */
    /* 0xA4 */ s32 unkA4;
    /* 0xA8 */ s32 unkA8;
    /* 0xAC */ s32 unkAC;
    /* 0xB0 */ s32 unkB0;
    /* 0xB4 */ s16 unkB4;
    /* 0xB6 */ s16 unkB6;
    /* 0xB8 */ s16 unkB8;
    /* 0xBA */ s16 unkBA;
    /* 0xBC */ SVECTOR unkBC; /* where it is */
    /* 0xC4 */ s32 unkC4;
    /* 0xC8 */ s32 unkC8;
    /* 0xCC */ s32 unkCC;
} UnkStruct_80058058;
SIZE_CHECK(UnkStruct_80058058, 0xD0);

void func_80055930(UnkStruct_80055930 *node);
void func_800559D0(UnkStruct_80055930 *at, UnkStruct_80055930 *node);
void func_80055AF8(UnkStruct_80055930 *node);
void func_8005779C(UnkStruct_800577DC *p);
void func_800577DC(UnkStruct_800577DC *p);
void func_8005782C(UnkStruct_800577DC *p);
void func_80057A14(UnkStruct_80057A54 *p, s16 *value);
void func_80057A78(UnkStruct_80057A54 *p);
void func_80057AB4(UnkStruct_80057A54 *p);
void func_80057AE8(UnkStruct_80057A54 *p);
void func_80057B24(UnkStruct_80057A54 *p);
void func_80057B58(UnkStruct_80057B58 *p);
void func_80057C00(UnkStruct_80057C00 *p);
void func_80057C3C(UnkStruct_80057C00 *p);
void func_80057DE8(UnkStruct_80057DE8 *p);
void func_80057E24(UnkStruct_80057DE8 *p);
void func_80057E58(UnkStruct_80057E58 *p);
void func_80057E9C(UnkStruct_80057E58 *p);
void func_80058058(UnkStruct_80058058 *p);
void func_800580AC(UnkStruct_80058058 *p);
void func_80058104(UnkStruct_80058058 *p, SVECTOR pos);
void func_80058148(UnkStruct_80058058 *p);
void func_80058194(UnkStruct_80058058 *p, SVECTOR pos, SVECTOR unk, s32 a, s32 b, s32 c, s32 d);

/* Sets up an object 46130 keeps on its list D_801F88D8 (inline in the
   pools' objects' set-ups, func_8001E154 and others). */
static inline void func_8001E154_initC(UnkStruct_80057C00 *p) {
    func_80057B58(&p->unk0);
    p->unk2C = 0;
    p->unk34 = 0;
    p->unk30 = 0;
}

/* Sets up an object 46130 keeps on its list D_801F88E0. */
static inline void func_8001E154_initE(UnkStruct_80057E58 *p) {
    func_80055930(&p->unk0);
    func_8001E154_initC(&p->unk8);
}

/* the frame count (3370's .sdata) */
extern u32 D_801F8538;
extern u16 D_801F8540;
extern s32 D_801F8550;

/* --- D924's own --- */

/* a message: queued in D_80090E78 to be handled this frame, or held in
   D_800910BC until the frame count reaches unk10 (also 1F950's and
   259C4's) */
typedef struct UnkStruct_8002BB90 {
    /* 0x00 */ struct UnkStruct_8002BB90 *next;
    /* 0x04 */ u8 unk4;
    /* 0x05 */ u8 unk5;
    /* 0x06 */ u16 unk6;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u32 unk10; /* when, in D_801F8538's frames */
    /* 0x14 */ SVECTOR unk14;
    /* 0x1C */ SVECTOR unk1C;
} UnkStruct_8002BB90;
SIZE_CHECK(UnkStruct_8002BB90, 0x24);

/* this frame's messages: unk0[0..unk240) */
typedef struct UnkStruct_80090E78 {
    /* 0x000 */ UnkStruct_8002BB90 unk0[16];
    /* 0x240 */ s32 unk240;
} UnkStruct_80090E78;
SIZE_CHECK(UnkStruct_80090E78, 0x244);

/* messages held for later: unk240 those waiting, unk244 the free ones */
typedef struct UnkStruct_800910BC {
    /* 0x000 */ UnkStruct_8002BB90 unk0[16];
    /* 0x240 */ UnkStruct_8002BB90 *unk240;
    /* 0x244 */ UnkStruct_8002BB90 *unk244;
} UnkStruct_800910BC;
SIZE_CHECK(UnkStruct_800910BC, 0x248);

extern UnkStruct_80090E78 D_80090E78;
extern UnkStruct_800910BC D_800910BC;

/* The next free message of this frame's queue, NULL when it is full
   (inline in func_8002BB90, 1F950 and 259C4). */
static inline UnkStruct_8002BB90 *func_8002BB90_new(void) {
    UnkStruct_80090E78 *queue = &D_80090E78;

    if (queue->unk240 < 16) {
        return &queue->unk0[queue->unk240++];
    }
    return NULL;
}

/* a gauge that empties by unk8 a step and fills by unk6 a frame up to
   unk4 (func_8001D124, func_8001D184) */
typedef struct UnkStruct_8001D124 {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;  /* set when it ran empty */
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10;
} UnkStruct_8001D124;
SIZE_CHECK(UnkStruct_8001D124, 0x12);

/* func_8001F670 sets it up */
typedef struct UnkStruct_8001F670 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ u32 unk18; /* frame counts (D_801F8538) */
    /* 0x1C */ u32 unk1C;
} UnkStruct_8001F670;
SIZE_CHECK(UnkStruct_8001F670, 0x20);

/* the objects of D_800934AC's pool (func_800219C4 sets one up) */
typedef struct UnkStruct_800219C4 {
    /* 0x000 */ struct UnkStruct_800219C4 *next;
    /* 0x004 */ struct UnkStruct_800219C4 *prev;
    /* 0x008 */ u8 unk8[0x64];
    /* 0x06C */ UnkStruct_80058058 unk6C;
    /* 0x13C */ UnkStruct_80058058 unk13C;
    /* 0x20C */ UnkStruct_80057DE8 unk20C;
    /* 0x248 */ UnkStruct_80057DE8 unk248;
    /* 0x284 */ u8 unk284[0x2C];
    /* 0x2B0 */ s16 unk2B0;
    /* 0x2B2 */ u8 unk2B2[0x4];
    /* 0x2B6 */ s16 unk2B6;
    /* 0x2B8 */ UnkStruct_80057E58 unk2B8;
    /* 0x310 */ UnkStruct_80057DE8 unk310[3];
    /* 0x3C4 */ UnkStruct_80057A54 unk3C4;
    /* 0x3F0 */ UnkStruct_80057A54 unk3F0[3];
    /* 0x474 */ u8 unk474[0xCC];
    /* 0x540 */ s32 unk540;
    /* 0x544 */ u8 unk544[0x10];
    /* 0x554 */ s32 unk554;
    /* 0x558 */ s32 unk558;
    /* 0x55C */ s32 unk55C;
    /* 0x560 */ s32 unk560;
    /* 0x564 */ struct UnkStruct_8001D7C4 *unk564; /* where it came from */
    /* 0x568 */ s32 unk568;
    /* 0x56C */ u8 unk56C[0x14];
    /* 0x580 */ s32 unk580;
    /* 0x584 */ u8 unk584[0x2C];
    /* 0x5B0 */ s32 unk5B0;
    /* 0x5B4 */ u8 unk5B4[0x130];
    /* 0x6E4 */ s16 unk6E4[4];
    /* 0x6EC */ UnkStruct_80057A54 unk6EC[4];
    /* 0x79C */ u8 unk79C[0x4];
    /* 0x7A0 */ s32 unk7A0; /* indices into unk7A8 */
    /* 0x7A4 */ s32 unk7A4;
    /* 0x7A8 */ UnkStruct_8001D124 unk7A8[18];
    /* 0x8EC */ UnkStruct_8001F670 unk8EC;
} UnkStruct_800219C4;
SIZE_CHECK(UnkStruct_800219C4, 0x90C);

/* what D_80101498 points at, D_8010148C of them: where the objects of
   D_800934AC's pool come from (also 3370's, 1F950's, 8E34's, 4B16C's) */
typedef struct UnkStruct_8001D7C4 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ SVECTOR unk4; /* where */
    /* 0x0C */ u8 unkC[0x14];
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 unk24[0x8];
    /* 0x2C */ u32 unk2C; /* a frame count (D_801F8538) */
    /* 0x30 */ u8 unk30[0x2];
    /* 0x32 */ s16 unk32;
    /* 0x34 */ u8 unk34[0x8];
    /* 0x3C */ u32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ u8 unk48[0x8];
    /* 0x50 */ s32 unk50; /* unk54 is where, not unk4 */
    /* 0x54 */ SVECTOR *unk54;
    /* 0x58 */ s32 unk58; /* how many of its objects are out */
} UnkStruct_8001D7C4;
SIZE_CHECK(UnkStruct_8001D7C4, 0x5C);

extern UnkStruct_8001D7C4 *D_80101498;
extern s32 D_8010148C;

/* the objects of D_800B77B4's pool */
typedef struct UnkStruct_8002A88C {
    /* 0x00 */ struct UnkStruct_8002A88C *next;
    /* 0x04 */ struct UnkStruct_8002A88C *prev;
    /* 0x08 */ u8 unk8[0x3C];
} UnkStruct_8002A88C;
SIZE_CHECK(UnkStruct_8002A88C, 0x44);

/* the objects of D_800B803C's pool (func_8001FADC sets one up) */
typedef struct UnkStruct_8001FADC {
    /* 0x00 */ struct UnkStruct_8001FADC *next;
    /* 0x04 */ struct UnkStruct_8001FADC *prev;
    /* 0x08 */ u8 unk8[0x8];
    /* 0x10 */ UnkStruct_80057E58 unk10;
    /* 0x68 */ UnkStruct_80057DE8 unk68;
    /* 0xA4 */ s16 unkA4;
    /* 0xA6 */ s16 unkA6;
    /* 0xA8 */ u8 unkA8[0x18];
} UnkStruct_8001FADC;
SIZE_CHECK(UnkStruct_8001FADC, 0xC0);

/* the objects of D_800B8C44's pool (func_8001E154 sets one up) */
typedef struct UnkStruct_8001E154 {
    /* 0x00 */ struct UnkStruct_8001E154 *next;
    /* 0x04 */ struct UnkStruct_8001E154 *prev;
    /* 0x08 */ UnkStruct_80057E58 unk8;
    /* 0x60 */ UnkStruct_80057E58 unk60;
    /* 0xB8 */ s32 unkB8;
    /* 0xBC */ s32 unkBC; /* 7 and 15 have unkCC */
    /* 0xC0 */ u8 unkC0[0xC];
    /* 0xCC */ UnkStruct_800577DC unkCC;
} UnkStruct_8001E154;
SIZE_CHECK(UnkStruct_8001E154, 0xE0);

/* the objects of D_800BA84C's pool (func_8001E62C sets one up) */
typedef struct UnkStruct_8001E62C {
    /* 0x00 */ struct UnkStruct_8001E62C *next;
    /* 0x04 */ struct UnkStruct_8001E62C *prev;
    /* 0x08 */ UnkStruct_80057E58 unk8;
    /* 0x60 */ UnkStruct_800577DC unk60;
    /* 0x74 */ u8 unk74[0x4];
    /* 0x78 */ s16 unk78;
    /* 0x7A */ s16 unk7A;
    /* 0x7C */ u8 unk7C[0x4];
    /* 0x80 */ s32 unk80;
    /* 0x84 */ u8 unk84[0x4];
} UnkStruct_8001E62C;
SIZE_CHECK(UnkStruct_8001E62C, 0x88);

/* the objects of D_800BCA54's pool (func_8001EC14 sets one up) */
typedef struct UnkStruct_8001EC14 {
    /* 0x000 */ struct UnkStruct_8001EC14 *next;
    /* 0x004 */ struct UnkStruct_8001EC14 *prev;
    /* 0x008 */ UnkStruct_80057E58 unk8;
    /* 0x060 */ UnkStruct_800577DC unk60;
    /* 0x074 */ UnkStruct_80057C00 unk74[5];
    /* 0x18C */ u8 unk18C[0x4];
    /* 0x190 */ UnkStruct_80057DE8 unk190;
} UnkStruct_8001EC14;
SIZE_CHECK(UnkStruct_8001EC14, 0x1CC);

/* the objects of D_800C3D5C's pool (func_8001EFC4 sets one up) */
typedef struct UnkStruct_8001EFC4 {
    /* 0x00 */ struct UnkStruct_8001EFC4 *next;
    /* 0x04 */ struct UnkStruct_8001EFC4 *prev;
    /* 0x08 */ UnkStruct_80057E58 unk8;
    /* 0x60 */ s32 unk60;
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s32 unk68;
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ UnkStruct_80057DE8 unk70;
    /* 0xAC */ UnkStruct_80057DE8 unkAC;
    /* 0xE8 */ s32 unkE8;
    /* 0xEC */ s32 unkEC;
    /* 0xF0 */ s32 unkF0;
    /* 0xF4 */ u8 unkF4[0x4];
} UnkStruct_8001EFC4;
SIZE_CHECK(UnkStruct_8001EFC4, 0xF8);

/* the objects of D_800C7B64's pool (func_8001F240 sets one up) */
typedef struct UnkStruct_8001F240 {
    /* 0x000 */ struct UnkStruct_8001F240 *next;
    /* 0x004 */ struct UnkStruct_8001F240 *prev;
    /* 0x008 */ UnkStruct_80057E58 unk8;
    /* 0x060 */ UnkStruct_800577DC unk60;
    /* 0x074 */ UnkStruct_80057C00 unk74[3];
    /* 0x11C */ u8 unk11C[0x4];
} UnkStruct_8001F240;
SIZE_CHECK(UnkStruct_8001F240, 0x120);

/* the objects of D_800D0B6C's pool (func_8001F550 sets one up) */
typedef struct UnkStruct_8001F550 {
    /* 0x00 */ struct UnkStruct_8001F550 *next;
    /* 0x04 */ struct UnkStruct_8001F550 *prev;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ UnkStruct_800577DC unkC;
    /* 0x20 */ u8 unk20[0x8];
} UnkStruct_8001F550;
SIZE_CHECK(UnkStruct_8001F550, 0x28);

/* the objects of D_800D1074's pool (func_8001F84C sets one up) */
typedef struct UnkStruct_8001F84C {
    /* 0x00 */ struct UnkStruct_8001F84C *next;
    /* 0x04 */ struct UnkStruct_8001F84C *prev;
    /* 0x08 */ UnkStruct_80057E58 unk8;
    /* 0x60 */ s32 unk60;
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s16 unk68;
    /* 0x6A */ s16 unk6A;
    /* 0x6C */ u32 unk6C; /* frame counts (D_801F8538) */
    /* 0x70 */ u32 unk70;
} UnkStruct_8001F84C;
SIZE_CHECK(UnkStruct_8001F84C, 0x74);

typedef struct UnkStruct_800934AC {
    /* 0x00000 */ UnkStruct_800219C4 unk0[64];
    /* 0x24300 */ UnkStruct_800219C4 *unk24300; /* in use */
    /* 0x24304 */ UnkStruct_800219C4 *unk24304; /* free */
} UnkStruct_800934AC;
SIZE_CHECK(UnkStruct_800934AC, 0x24308);
extern UnkStruct_800934AC D_800934AC;

typedef struct UnkStruct_800B77B4 {
    /* 0x000 */ UnkStruct_8002A88C unk0[32];
    /* 0x880 */ UnkStruct_8002A88C *unk880; /* in use */
    /* 0x884 */ UnkStruct_8002A88C *unk884; /* free */
} UnkStruct_800B77B4;
SIZE_CHECK(UnkStruct_800B77B4, 0x888);
extern UnkStruct_800B77B4 D_800B77B4;

typedef struct UnkStruct_800B803C {
    /* 0x000 */ UnkStruct_8001FADC unk0[16];
    /* 0xC00 */ UnkStruct_8001FADC *unkC00; /* in use */
    /* 0xC04 */ UnkStruct_8001FADC *unkC04; /* free */
} UnkStruct_800B803C;
SIZE_CHECK(UnkStruct_800B803C, 0xC08);
extern UnkStruct_800B803C D_800B803C;

typedef struct UnkStruct_800B8C44 {
    /* 0x0000 */ UnkStruct_8001E154 unk0[32];
    /* 0x1C00 */ UnkStruct_8001E154 *unk1C00; /* in use */
    /* 0x1C04 */ UnkStruct_8001E154 *unk1C04; /* free */
} UnkStruct_800B8C44;
SIZE_CHECK(UnkStruct_800B8C44, 0x1C08);
extern UnkStruct_800B8C44 D_800B8C44;

typedef struct UnkStruct_800BA84C {
    /* 0x0000 */ UnkStruct_8001E62C unk0[64];
    /* 0x2200 */ UnkStruct_8001E62C *unk2200; /* in use */
    /* 0x2204 */ UnkStruct_8001E62C *unk2204; /* free */
} UnkStruct_800BA84C;
SIZE_CHECK(UnkStruct_800BA84C, 0x2208);
extern UnkStruct_800BA84C D_800BA84C;

typedef struct UnkStruct_800BCA54 {
    /* 0x0000 */ UnkStruct_8001EC14 unk0[64];
    /* 0x7300 */ UnkStruct_8001EC14 *unk7300; /* in use */
    /* 0x7304 */ UnkStruct_8001EC14 *unk7304; /* free */
} UnkStruct_800BCA54;
SIZE_CHECK(UnkStruct_800BCA54, 0x7308);
extern UnkStruct_800BCA54 D_800BCA54;

typedef struct UnkStruct_800C3D5C {
    /* 0x0000 */ UnkStruct_8001EFC4 unk0[64];
    /* 0x3E00 */ UnkStruct_8001EFC4 *unk3E00; /* in use */
    /* 0x3E04 */ UnkStruct_8001EFC4 *unk3E04; /* free */
} UnkStruct_800C3D5C;
SIZE_CHECK(UnkStruct_800C3D5C, 0x3E08);
extern UnkStruct_800C3D5C D_800C3D5C;

typedef struct UnkStruct_800C7B64 {
    /* 0x0000 */ UnkStruct_8001F240 unk0[128];
    /* 0x9000 */ UnkStruct_8001F240 *unk9000; /* in use */
    /* 0x9004 */ UnkStruct_8001F240 *unk9004; /* free */
} UnkStruct_800C7B64;
SIZE_CHECK(UnkStruct_800C7B64, 0x9008);
extern UnkStruct_800C7B64 D_800C7B64;

typedef struct UnkStruct_800D0B6C {
    /* 0x000 */ UnkStruct_8001F550 unk0[32];
    /* 0x500 */ UnkStruct_8001F550 *unk500; /* in use */
    /* 0x504 */ UnkStruct_8001F550 *unk504; /* free */
} UnkStruct_800D0B6C;
SIZE_CHECK(UnkStruct_800D0B6C, 0x508);
extern UnkStruct_800D0B6C D_800D0B6C;

typedef struct UnkStruct_800D1074 {
    /* 0x000 */ UnkStruct_8001F84C unk0[32];
    /* 0xE80 */ UnkStruct_8001F84C *unkE80; /* in use */
    /* 0xE84 */ UnkStruct_8001F84C *unkE84; /* free */
} UnkStruct_800D1074;
SIZE_CHECK(UnkStruct_800D1074, 0xE88);
extern UnkStruct_800D1074 D_800D1074;

/* D924's functions, in address order */
void func_8001D124(UnkStruct_8001D124 *p);
void func_8001D184(UnkStruct_8001D124 *p);
s32 func_8001D210(UnkStruct_8001D124 *p);
s32 func_8001D234(UnkStruct_8001D124 *p);
s32 func_8001D27C(s32 id);
void func_8001D310(void);
void func_8001D70C(UnkStruct_8001D7C4 *p);
void func_8001D728(UnkStruct_8001D7C4 *p, SVECTOR *pos);
UnkStruct_800219C4 *func_8001D790(UnkStruct_8001D7C4 *p, s32 arg1);
UnkStruct_800219C4 *func_8001D7C4(UnkStruct_8001D7C4 *p);
UnkStruct_800219C4 *func_8001D8D4(UnkStruct_8001D7C4 *p, s32 arg1, SVECTOR *pos);
void func_8001E154(UnkStruct_8001E154 *p);
void func_8001E62C(UnkStruct_8001E62C *p);
void func_8001EC14(UnkStruct_8001EC14 *p);
void func_8001EFC4(UnkStruct_8001EFC4 *p);
void func_8001F240(UnkStruct_8001F240 *p);
void func_8001F550(UnkStruct_8001F550 *p);
void func_8001F84C(UnkStruct_8001F84C *p);
void func_8001FADC(UnkStruct_8001FADC *p);
void func_8001FB48(UnkStruct_8001FADC *p, s32 kind);
void func_800219C4(UnkStruct_800219C4 *p);
void func_80023044(UnkStruct_800219C4 *p);
void func_800230E4(UnkStruct_800219C4 *p);

#endif /* OBJ_D924_H */
