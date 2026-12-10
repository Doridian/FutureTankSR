/* D924 (us 0x8001D124-0x8002BCB8): the game's pools of objects and what
   moves them.  Each pool is an array of objects with two doubly linked
   lists through them, the objects in use and the free ones; the objects
   embed 46130's list nodes and the kinds of things 46130 keeps lists of. */
#ifndef OBJ_D924_H
#define OBJ_D924_H

#include "common.h"
#include "psyq/libgte.h"

/* --- 46130's (us 0x80055930-0x80058224, not C yet): what D924 uses --- */

/* A list's link: the first member of what goes in the list (as 46130's
   agent has it in include/46130.h): func_80055930 clears it,
   func_800559D0(a, b) links b before a, func_80055AF8 unlinks it */
typedef struct UnkStruct_80055930 {
    /* 0x0 */ struct UnkStruct_80055930 *unk0; /* the next */
    /* 0x4 */ struct UnkStruct_80055930 *unk4; /* the previous */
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
   D_801F88D8's, func_80057E9C removes both); func_80057EE4 places it */
typedef struct UnkStruct_80057E58 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ UnkStruct_80057C00 unk8;
    /* 0x40 */ s16 unk40;
    /* 0x42 */ s16 unk42;
    /* 0x44 */ s16 unk44;
    /* 0x46 */ s16 unk46;
    /* 0x48 */ SVECTOR unk48; /* where */
    /* 0x50 */ SVECTOR unk50;
} UnkStruct_80057E58;
SIZE_CHECK(UnkStruct_80057E58, 0x58);

/* what D_80102CFC holds (also 2E710's and 4B16C's) */
typedef struct UnkStruct_80102CFC {
    /* 0x00 */ u8 unk0[0x48];
} UnkStruct_80102CFC;
SIZE_CHECK(UnkStruct_80102CFC, 0x48);
extern UnkStruct_80102CFC D_80102CFC[];

/* what D_80102C9C holds (also 28D28's, 5DD08's and 46130's) */
typedef struct UnkStruct_80102C9C {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2; /* unk0 << unk2 frames */
    /* 0x04 */ u8 unk4[0x14];
} UnkStruct_80102C9C;
SIZE_CHECK(UnkStruct_80102C9C, 0x18);
extern UnkStruct_80102C9C D_80102C9C[];

/* on 46130's list D_801F88CC (func_800577DC adds it when unk8 isn't 0,
   func_8005782C removes it); func_8005779C clears it, unk10 the frame
   count D_801F8538 */
typedef struct UnkStruct_800577DC {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ struct UnkStruct_80102C9C *unk8;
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
    /* 0xB4 */ u16 unkB4; /* angles (4096 a turn) */
    /* 0xB6 */ u16 unkB6;
    /* 0xB8 */ u16 unkB8;
    /* 0xBA */ s16 unkBA;
    /* 0xBC */ SVECTOR unkBC; /* where it is */
    /* 0xC4 */ s32 unkC4;
    /* 0xC8 */ s32 unkC8;
    /* 0xCC */ s32 unkCC;
} UnkStruct_80058058;
SIZE_CHECK(UnkStruct_80058058, 0xD0);

void func_80055930(UnkStruct_80055930 *l);
void func_800559D0(UnkStruct_80055930 *a, UnkStruct_80055930 *b);
void func_80055AF8(UnkStruct_80055930 *l);
void func_8005779C(UnkStruct_800577DC *p);
void func_800577DC(UnkStruct_800577DC *p);
void func_8005782C(UnkStruct_800577DC *p);
void func_80057A14(UnkStruct_80057A54 *p, s16 *value);
void func_80057A54(UnkStruct_80057A54 *p, s16 *value);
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
void func_80057EE4(UnkStruct_80057E58 *p, SVECTOR *pos, s16 a, s16 b, s16 c);
void func_80058058(UnkStruct_80058058 *p);
void func_800580AC(UnkStruct_80058058 *p);
void func_80058104(UnkStruct_80058058 *p, SVECTOR pos);
void func_80058148(UnkStruct_80058058 *p);
void func_800568E8(void);
void func_80058194(UnkStruct_80058058 *p, SVECTOR pos, s32 a, s32 b, s32 c, s32 d);

/* Whether a list's link is in a list. */
static inline s32 func_80028C44_linked(UnkStruct_80055930 *l) {
    s32 linked = 0;

    if (l->unk0 != NULL || l->unk4 != NULL) {
        linked = 1;
    }
    return linked;
}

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

/* 46130's list heads (3370's .sdata) */
extern UnkStruct_80057E58 *D_801F88E0;

/* the frame count (3370's .sdata) */
extern u32 D_801F8538;
extern u16 D_801F8540;
extern s32 D_801F8550;
extern s32 D_801F8558;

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
    /* 0x08 */ struct UnkStruct_800219C4 *unk8;
    /* 0x0C */ struct UnkStruct_80102CFC *unkC;
    /* 0x10 */ struct UnkStruct_80102CFC *unk10;
    /* 0x14 */ s16 unk14; /* frames between two */
    /* 0x16 */ s16 unk16;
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
    /* 0x284 */ u8 unk284[0xC];
    /* 0x290 */ u32 unk290; /* a frame count (D_801F8538) */
    /* 0x294 */ s16 unk294[2]; /* toward each player (D_80101484) */
    /* 0x298 */ s16 unk298[2]; /* whether each player sees it */
    /* 0x29C */ s32 unk29C[2]; /* how far from each player */
    /* 0x2A4 */ s32 unk2A4[2];
    /* 0x2AC */ u8 unk2AC[0x4];
    /* 0x2B0 */ s16 unk2B0;
    /* 0x2B2 */ u8 unk2B2[0x4];
    /* 0x2B6 */ s16 unk2B6;
    /* 0x2B8 */ UnkStruct_80057E58 unk2B8;
    /* 0x310 */ UnkStruct_80057DE8 unk310[3];
    /* 0x3C4 */ UnkStruct_80057A54 unk3C4;
    /* 0x3F0 */ UnkStruct_80057A54 unk3F0[3];
    /* 0x474 */ u8 unk474[0x4];
    /* 0x478 */ u8 unk478[0x4]; /* where each of D_800D2F60's rows is */
    /* 0x47C */ u8 unk47C[0x10];
    /* 0x48C */ s32 unk48C; /* which of unk490 there are, a bit each */
    /* 0x490 */ SVECTOR unk490[16];
    /* 0x510 */ s16 unk510[16];
    /* 0x530 */ u8 unk530[0x2];
    /* 0x532 */ s16 unk532; /* the height it is aimed at */
    /* 0x534 */ u8 unk534[0xC];
    /* 0x540 */ s32 unk540;
    /* 0x544 */ u8 unk544[0xE];
    /* 0x552 */ s16 unk552;
    /* 0x554 */ s32 unk554;
    /* 0x558 */ struct UnkStruct_800219C4 *unk558; /* what it aims at */
    /* 0x55C */ s32 unk55C;
    /* 0x560 */ s32 unk560;
    /* 0x564 */ struct UnkStruct_8001D7C4 *unk564; /* where it came from */
    /* 0x568 */ s32 unk568;
    /* 0x56C */ u8 unk56C[0x14];
    /* 0x580 */ s32 unk580;
    /* 0x584 */ u8 unk584[0x2C];
    /* 0x5B0 */ s32 unk5B0;
    /* 0x5B4 */ u8 unk5B4[0x100];
    /* 0x6B4 */ s16 unk6B4[4];
    /* 0x6BC */ s16 unk6BC[4];
    /* 0x6C4 */ s16 unk6C4[4];
    /* 0x6CC */ s16 unk6CC[4];
    /* 0x6D4 */ u8 unk6D4[0x10];
    /* 0x6E4 */ s16 unk6E4[4];
    /* 0x6EC */ UnkStruct_80057A54 unk6EC[4];
    /* 0x79C */ u8 unk79C[0x4];
    /* 0x7A0 */ s32 unk7A0; /* indices into unk7A8 */
    /* 0x7A4 */ s32 unk7A4;
    /* 0x7A8 */ UnkStruct_8001D124 unk7A8[18];
    /* 0x8EC */ UnkStruct_8001F670 unk8EC;
} UnkStruct_800219C4;
SIZE_CHECK(UnkStruct_800219C4, 0x90C);

/* what a spawn point (UnkStruct_8001D7C4) and a UnkStruct_8001DB40
   start with: func_8001D42C says when it goes off */
typedef struct UnkStruct_8001D42C {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ SVECTOR unk4; /* where */
    /* 0x0C */ u32 unkC;
    /* 0x10 */ u8 unk10[0x4];
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16; /* another spawn point's unk0 */
    /* 0x18 */ u8 unk18[0x2];
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ u8 unk1E[0x2];
    /* 0x20 */ s32 unk20; /* how many times it goes off */
    /* 0x24 */ u32 unk24; /* frames between two */
    /* 0x28 */ u32 unk28;
    /* 0x2C */ u32 unk2C; /* a frame count (D_801F8538): the last time */
    /* 0x30 */ s16 unk30;
    /* 0x32 */ s16 unk32; /* how many times it went off */
} UnkStruct_8001D42C;
SIZE_CHECK(UnkStruct_8001D42C, 0x34);

/* what D_80101498 points at, D_8010148C of them: where the objects of
   D_800934AC's pool come from (also 3370's, 1F950's, 8E34's, 4B16C's) */
typedef struct UnkStruct_8001D7C4 {
    /* 0x00 */ UnkStruct_8001D42C unk0;
    /* 0x34 */ u8 unk34[0x8];
    /* 0x3C */ u32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 unk44; /* how many of its objects may be out */
    /* 0x48 */ u8 unk48[0x8];
    /* 0x50 */ s32 unk50; /* unk54 is where, not unk0.unk4 */
    /* 0x54 */ SVECTOR *unk54;
    /* 0x58 */ s32 unk58; /* how many of its objects are out */
} UnkStruct_8001D7C4;
SIZE_CHECK(UnkStruct_8001D7C4, 0x5C);

/* what D_8010149C points at, D_80101490 of them (3370's) */
typedef struct UnkStruct_8001DB40 {
    /* 0x00 */ UnkStruct_8001D42C unk0;
    /* 0x34 */ u8 unk34[0x8];
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ u16 unk40; /* an angle, turning */
    /* 0x42 */ u8 unk42[0x2];
    /* 0x44 */ s32 unk44; /* set once it went off */
    /* 0x48 */ s32 unk48; /* how far from the view */
} UnkStruct_8001DB40;
SIZE_CHECK(UnkStruct_8001DB40, 0x4C);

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
    /* 0xF4 */ s32 unkF4;
} UnkStruct_8001EFC4;
SIZE_CHECK(UnkStruct_8001EFC4, 0xF8);

/* the objects of D_800C7B64's pool (func_8001F240 sets one up) */
typedef struct UnkStruct_8001F240 {
    /* 0x000 */ struct UnkStruct_8001F240 *next;
    /* 0x004 */ struct UnkStruct_8001F240 *prev;
    /* 0x008 */ UnkStruct_80057E58 unk8;
    /* 0x060 */ UnkStruct_800577DC unk60;
    /* 0x074 */ UnkStruct_80057C00 unk74[3];
    /* 0x11C */ u32 unk11C; /* a frame count (D_801F8538) */
} UnkStruct_8001F240;
SIZE_CHECK(UnkStruct_8001F240, 0x120);

/* the objects of D_800D0B6C's pool (func_8001F550 sets one up) */
typedef struct UnkStruct_8001F550 {
    /* 0x00 */ struct UnkStruct_8001F550 *next;
    /* 0x04 */ struct UnkStruct_8001F550 *prev;
    /* 0x08 */ struct UnkStruct_800219C4 *unk8;
    /* 0x0C */ UnkStruct_800577DC unkC;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ s16 unk22;
    /* 0x24 */ u32 unk24; /* a frame count (D_801F8538) */
} UnkStruct_8001F550;

/* D_800D4BD4's (3370's .data): what func_8001F2C8 sets a
   UnkStruct_8001F240 up from; each value with a random part, unk14 plus
   up to unk18 and so on */
typedef struct UnkStruct_800D4BD4 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s32 unk48;
} UnkStruct_800D4BD4;
SIZE_CHECK(UnkStruct_800D4BD4, 0x4C);
extern UnkStruct_800D4BD4 D_800D4BD4[];

/* D_80090E48's: what func_8001F584 sets a UnkStruct_8001F550 up from */
typedef struct UnkStruct_80090E48 {
    /* 0x00 */ s32 unk0; /* index into D_80102C9C */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
} UnkStruct_80090E48;
SIZE_CHECK(UnkStruct_80090E48, 0x18);
extern UnkStruct_80090E48 D_80090E48[2];
SIZE_CHECK(UnkStruct_8001F550, 0x28);

/* the objects of D_800D1074's pool (func_8001F84C sets one up) */
typedef struct UnkStruct_8001F84C {
    /* 0x00 */ struct UnkStruct_8001F84C *next;
    /* 0x04 */ struct UnkStruct_8001F84C *prev;
    /* 0x08 */ UnkStruct_80057E58 unk8;
    /* 0x60 */ struct UnkStruct_80102CFC *unk60;
    /* 0x64 */ struct UnkStruct_80102CFC *unk64;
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

/* --- other objects' (not C yet), as D924 uses them --- */

/* 1F950's: D_800D63D0's pool (func_80032ED0 takes one of its objects) */
struct UnkStruct_800D63D0;
struct UnkStruct_8002F1B8;
extern struct UnkStruct_800D63D0 D_800D63D0;
extern struct UnkStruct_8002F1B8 *D_800D82D4; /* D_800D63D0's first free object */
void func_8002F1B8(struct UnkStruct_8002F1B8 *p, UnkStruct_800219C4 *unit);
void func_8002F218(struct UnkStruct_8002F1B8 *p, UnkStruct_800219C4 *target, s32 arg2);
void func_80032ED0(struct UnkStruct_800D63D0 *pool, struct UnkStruct_8002F1B8 *p);

/* 2E710's: the ground's height at x, z of the map D_800D8DE8 */
struct UnkStruct_800D8DE8;
extern struct UnkStruct_800D8DE8 D_800D8DE8;
s16 func_8003DF10(struct UnkStruct_800D8DE8 *map, s32 x, s32 z);

/* 3370's: D_801F85A4 points at D_800D8EA6's */
typedef struct UnkStruct_801F85A4 {
    /* 0x00 */ u8 unk0[0x2C];
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ u8 unk2E[0x6];
} UnkStruct_801F85A4;
SIZE_CHECK(UnkStruct_801F85A4, 0x34);
extern UnkStruct_801F85A4 *D_801F85A4;
extern s16 D_800D8EA6;
extern s32 D_800D45C8[4]; /* the last word has a label of its own, D_800D45D4 */

/* 3370's: the players' units, D_801F8578 of them */
extern struct UnkStruct_800219C4 *D_80101484[2];
extern s32 D_801F8578;

/* 3370's: a player's view, one each (func_80029CC0) */
typedef struct UnkStruct_80029CC0 {
    /* 0x00 */ u8 unk0[0x8];
    /* 0x08 */ s32 unk8; /* where: x */
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10; /* z */
    /* 0x14 */ u8 unk14[0x30];
} UnkStruct_80029CC0;
SIZE_CHECK(UnkStruct_80029CC0, 0x44);

/* 2E710's: whether a sees b */
s32 func_8003E920(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800219C4 *a, struct UnkStruct_800219C4 *b);

/* 5DD08's */
void func_80071CA0(void);

/* 3370's .data */
typedef struct UnkStruct_800CFFC4 {
    /* 0x0 */ SVECTOR unk0;
    /* 0x8 */ s32 unk8;
    /* 0xC */ s32 unkC;
} UnkStruct_800CFFC4;
SIZE_CHECK(UnkStruct_800CFFC4, 0x10);
extern UnkStruct_800CFFC4 D_800CFFC4[];

typedef struct UnkStruct_800D1EFC {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ s32 unk8;
    /* 0xC */ s32 unkC;
} UnkStruct_800D1EFC;
SIZE_CHECK(UnkStruct_800D1EFC, 0x10);
extern UnkStruct_800D1EFC D_800D1EFC[6]; /* for spawn points 500 to 505 */
extern u32 D_801F8514;

/* a cell of the map's grid, 256 units a side */
typedef struct UnkStruct_800D93E0 {
    /* 0x00 */ u16 unk0;
    /* 0x02 */ u8 unk2[0xE];
    /* 0x10 */ s32 unk10;
} UnkStruct_800D93E0;
SIZE_CHECK(UnkStruct_800D93E0, 0x14);
extern UnkStruct_800D93E0 D_800D93E0[][128];

/* 2E710's */
s32 func_8003F498(s32 arg0);
s32 func_8003F61C(s32 arg0);

/* A free object of D_800D0B6C's pool. */
static inline UnkStruct_8001F550 *func_8002B370_free(UnkStruct_800D0B6C *pool) {
    return pool->unk504;
}

/* 3370's .data */
extern u8 D_800D2F60[][4];
extern s32 D_801F8590[];
/* a table of sines (4096 = 1): D_8008EED0[a] is the sine of a (4096 a
   turn), for a below 0x800 (also 46130's) */
extern s16 D_8008EED0[];

/* The sine and cosine of an angle (4096 a turn; 4096 = 1). */
static inline s32 func_80025370_sin(s32 a) {
    s32 v;

    a &= 0xFFF;
    if (a >= 0x800) {
        v = -D_8008EED0[a - 0x800];
    } else {
        v = D_8008EED0[a];
    }
    return v;
}

static inline s32 func_80025370_cos(s32 a) {
    return func_80025370_sin(a + 0x400);
}

/* D924's .sdata */
extern s32 D_801F885C;
extern UnkStruct_8001F670 *D_801F8860; /* a list of them (func_8001F7DC adds) */

/* D924's functions, in address order */
void func_8001D124(UnkStruct_8001D124 *p);
void func_8001D184(UnkStruct_8001D124 *p);
s32 func_8001D210(UnkStruct_8001D124 *p);
s32 func_8001D234(UnkStruct_8001D124 *p);
s32 func_8001D27C(s32 id);
void func_8001D310(void);
s32 func_8001D388(SVECTOR pos);
s32 func_8001D42C(UnkStruct_8001D42C *p, s32 dist);
void func_8001D70C(UnkStruct_8001D7C4 *p);
void func_8001D728(UnkStruct_8001D7C4 *p, SVECTOR *pos);
UnkStruct_800219C4 *func_8001D790(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *target);
UnkStruct_800219C4 *func_8001D7C4(UnkStruct_8001D7C4 *p);
UnkStruct_800219C4 *func_8001D8D4(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *target, SVECTOR *pos);
void func_8001DA78(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *unit);
void func_8001DB40(UnkStruct_8001DB40 *p, UnkStruct_800219C4 *unit, UnkStruct_80029CC0 *view);
void func_8001E154(UnkStruct_8001E154 *p);
void func_8001E1C0(UnkStruct_800219C4 *unit, s32 arg1, s32 arg2);
void func_8001E1E4(UnkStruct_800219C4 *unit, s32 arg1, s32 arg2, s32 arg3);
void func_8001E62C(UnkStruct_8001E62C *p);
void func_8001E688(UnkStruct_800219C4 *unit, s32 arg1, s32 arg2, s32 arg3);
void func_8001E6A8(UnkStruct_800219C4 *unit, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_8001EC14(UnkStruct_8001EC14 *p);
void func_8001EFC4(UnkStruct_8001EFC4 *p);
void func_8001F1DC(UnkStruct_8001EFC4 *p);
void func_8001F240(UnkStruct_8001F240 *p);
void func_8001F2C8(UnkStruct_8001F240 *p, SVECTOR *pos, s32 kind);
void func_8001F550(UnkStruct_8001F550 *p);
void func_8001F584(UnkStruct_8001F550 *p, UnkStruct_800219C4 *unit, s32 kind);
void func_8001F670(UnkStruct_8001F670 *p);
void func_8001F6BC(UnkStruct_8001F670 *p, UnkStruct_800219C4 *unit, UnkStruct_80102CFC *a, UnkStruct_80102CFC *b);
void func_8001F73C(UnkStruct_8001F670 *p);
void func_8001F7DC(UnkStruct_8001F670 *p);
void func_8001F818(UnkStruct_8001F670 *p);
void func_8001F84C(UnkStruct_8001F84C *p);
void func_8001F8B0(UnkStruct_8001F84C *p, SVECTOR *pos, UnkStruct_80102CFC *a, UnkStruct_80102CFC *b);
void func_8001F978(UnkStruct_8001F84C *p, SVECTOR *pos, UnkStruct_80102CFC *a, UnkStruct_80102CFC *b);
void func_8001FA40(UnkStruct_8001F84C *p);
void func_8001FADC(UnkStruct_8001FADC *p);
void func_8001FB48(UnkStruct_8001FADC *p, s32 kind);
void func_8001FBBC(UnkStruct_8001FADC *p);
void func_8002119C(UnkStruct_800219C4 *unit, s16 *pitch, s16 *yaw, SVECTOR *from, s16 h);
void func_800212DC(UnkStruct_800219C4 *unit, SVECTOR *out, s32 i);
s32 func_80021330(UnkStruct_800219C4 *unit);
void func_80021380(UnkStruct_800219C4 *unit, SVECTOR *out, s16 *arg2, s32 i);
void func_800219C4(UnkStruct_800219C4 *unit);
void func_80021B78(UnkStruct_800219C4 *unit);
void func_80021D9C(UnkStruct_800219C4 *unit, s32 arg1, u32 kind, s32 x, s32 z, struct UnkStruct_8002F1B8 *arg5);
void func_80023044(UnkStruct_800219C4 *unit);
void func_800230E4(UnkStruct_800219C4 *unit);
void func_800231A8(UnkStruct_800219C4 *unit);
void func_800232E0(UnkStruct_800219C4 *unit);
void func_80023348(UnkStruct_800219C4 *unit, s32 k);
void func_80023388(UnkStruct_800219C4 *unit);
void func_8002411C(UnkStruct_800219C4 *unit, s32 weapon, s32 arg2, s32 arg3);
void func_80024F7C(UnkStruct_800219C4 *unit);
void func_80024FA4(UnkStruct_800219C4 *unit);
void func_80024FCC(UnkStruct_800219C4 *unit, s32 arg1);
void func_80025034(UnkStruct_800219C4 *unit, s32 arg1);
void func_800250C4(UnkStruct_800219C4 *unit, s32 arg1);
void func_800250EC(UnkStruct_800219C4 *unit, s32 arg1);
void func_80025114(UnkStruct_800219C4 *unit, s32 *slot, s32 step, s32 skip, s32 which);
void func_800252E0(UnkStruct_800219C4 *unit, s32 step, s32 skip);
void func_80025310(UnkStruct_800219C4 *unit, s32 step, s32 skip);
void func_80025344(UnkStruct_800219C4 *unit);
void func_80025370(UnkStruct_800219C4 *unit, s16 angle);
void func_80025410(UnkStruct_800219C4 *unit);
void func_80025424(UnkStruct_800219C4 *unit);
void func_80028BD0(UnkStruct_800219C4 *unit);
void func_80028C44(UnkStruct_800219C4 *unit);
void func_80028D28(UnkStruct_800219C4 *unit, s32 dy);
void func_80029660(UnkStruct_800219C4 *unit);
void func_800296AC(UnkStruct_800219C4 *unit);
void func_8002A398(void);
void func_8002A4A8(void);
void func_8002A594(UnkStruct_800934AC *pool);
void func_8002A64C(UnkStruct_800934AC *pool, UnkStruct_800219C4 *item);
void func_8002A6E4(UnkStruct_800934AC *pool, UnkStruct_800219C4 *item);
void func_8002A77C(UnkStruct_800934AC *pool);
void func_8002A7FC(UnkStruct_800B77B4 *pool);
void func_8002A88C(UnkStruct_800B77B4 *pool, UnkStruct_8002A88C *item);
void func_8002A900(UnkStruct_800B77B4 *pool, UnkStruct_8002A88C *item);
void func_8002A974(UnkStruct_800B77B4 *pool);
void func_8002A9E4(UnkStruct_800B803C *pool);
void func_8002AA74(UnkStruct_800B803C *pool, UnkStruct_8001FADC *item);
void func_8002AAF8(UnkStruct_800B803C *pool, UnkStruct_8001FADC *item);
void func_8002AB7C(UnkStruct_800B803C *pool);
void func_8002ABEC(UnkStruct_800B8C44 *pool);
void func_8002AC7C(UnkStruct_800B8C44 *pool, UnkStruct_8001E154 *item);
void func_8002AD20(UnkStruct_800B8C44 *pool, UnkStruct_8001E154 *item);
void func_8002ADC4(UnkStruct_800B8C44 *pool);
void func_8002AE34(UnkStruct_800BA84C *pool);
void func_8002AEC4(UnkStruct_800BA84C *pool, UnkStruct_8001E62C *item);
void func_8002AF48(UnkStruct_800BA84C *pool, UnkStruct_8001E62C *item);
void func_8002AFCC(UnkStruct_800BA84C *pool);
void func_8002B03C(UnkStruct_800C7B64 *pool);
void func_8002B0F0(UnkStruct_800C7B64 *pool, UnkStruct_8001F240 *item);
void func_8002B1A8(UnkStruct_800C7B64 *pool, UnkStruct_8001F240 *item);
void func_8002B260(UnkStruct_800C7B64 *pool);
void func_8002B2E0(UnkStruct_800D0B6C *pool);
void func_8002B370(UnkStruct_800D0B6C *pool, UnkStruct_8001F550 *item);
void func_8002B3EC(UnkStruct_800D0B6C *pool, UnkStruct_8001F550 *item);
void func_8002B468(UnkStruct_800D0B6C *pool);
void func_8002B4D8(UnkStruct_800D1074 *pool);
void func_8002B568(UnkStruct_800D1074 *pool, UnkStruct_8001F84C *item);
void func_8002B5E4(UnkStruct_800D1074 *pool, UnkStruct_8001F84C *item);
void func_8002B660(UnkStruct_800D1074 *pool);
void func_8002B6D0(UnkStruct_800BCA54 *pool);
void func_8002B760(UnkStruct_800BCA54 *pool, UnkStruct_8001EC14 *item);
void func_8002B814(UnkStruct_800BCA54 *pool, UnkStruct_8001EC14 *item);
void func_8002B8C8(UnkStruct_800BCA54 *pool);
void func_8002B938(UnkStruct_800C3D5C *pool);
void func_8002B9C8(UnkStruct_800C3D5C *pool, UnkStruct_8001EFC4 *item);
void func_8002BA54(UnkStruct_800C3D5C *pool, UnkStruct_8001EFC4 *item);
void func_8002BAE0(UnkStruct_800C3D5C *pool);
void func_8002BB50(UnkStruct_80090E78 *queue);
void func_8002BB58(UnkStruct_800910BC *pool);
void func_8002BB90(UnkStruct_800910BC *pool);

#endif /* OBJ_D924_H */
