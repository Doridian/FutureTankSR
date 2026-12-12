/* D924 (us 0x8001D124-0x8002BCB8): the game's pools of objects and what
   moves them.  Each pool is an array of objects with two doubly linked
   lists through them, the objects in use and the free ones; the objects
   embed 46130's list nodes and the kinds of things 46130 keeps lists of. */
#ifndef OBJ_D924_H
#define OBJ_D924_H

#include "common.h"
#include "psyq/libgte.h"
#include "game/globals.h"
#include "game/level.h"
#include "game/list.h"
#include "game/unit.h"
#include "game/camera.h"
#include "game/trig.h"
#include "game/tun.h"
#include "game/message.h"
#include "2E710.h"
#include "5DD08.h"
#include "46130.h"

struct UnkStruct_8002F184; /* 1F950's script context (include/1F950.h) */
struct UnkStruct_80091304; /* a kind of vehicle (include/33060.h) */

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

/* 3370's .sdata */
extern s32 D_801F8558;
extern s32 D_801F85B4[]; /* by player (unk568), 1 for one player: the last unkC of a unit destroyed */


/* --- D924's own --- */

/* A row of D_800D2F60 (game/tun.h): indices into a unit's unk490, stepped
   through by its unk478.  func_800212DC and func_80021380 only match
   indexing the rows as structs (an array of arrays computes the row's
   address before the index, a struct's field after it), so the original's
   D_800D2F60 was likely an array of these; until tun.h's declaration says
   so, those two reach it through an alias (see them). */
typedef struct UnkStruct_800D2F60 {
    /* 0x0 */ u8 unk0[4];
} UnkStruct_800D2F60;
SIZE_CHECK(UnkStruct_800D2F60, 0x4);

/* what D_8010149C points at, D_80101490 of them (3370's; game/level.h's
   D_80101484.unk18; 1F950's scripts name them by unk0.unk0) */
typedef struct UnkStruct_8001DB40 {
    /* 0x00 */ UnkStruct_8001D42C unk0;
    /* 0x34 */ u8 unk34[0x8];
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ u16 unk40; /* an angle, turning */
    /* 0x42 */ s16 unk42; /* 0x7F when loaded (28D28) and when the level starts (3370's func_80012D50) */
    /* 0x44 */ s32 unk44; /* set once it went off; set and cleared by the scripts */
    /* 0x48 */ s32 unk48; /* how far from the view */
} UnkStruct_8001DB40;
SIZE_CHECK(UnkStruct_8001DB40, 0x4C);

extern UnkStruct_8001D7C4 *D_80101498;
extern s32 D_8010148C;

/* the objects of D_800B77B4's pool */
typedef struct UnkStruct_8002A88C {
    /* 0x00 */ struct UnkStruct_8002A88C *next;
    /* 0x04 */ struct UnkStruct_8002A88C *prev;
    /* 0x08 */ s32 unk8; /* its kind: index into D_80091304 (33060; 5DD08's func_8006E708) */
    /* 0x0C */ UnkStruct_80057860 unkC; /* the unit's unk48 (func_800296F0) */
    /* 0x28 */ SVECTOR unk28; /* where it is (5DD08's func_8006D6AC) */
    /* 0x30 */ s16 unk30; /* the unit's turns about x, y, z (func_800296F0) */
    /* 0x32 */ s16 unk32;
    /* 0x34 */ s16 unk34;
    /* 0x36 */ u8 unk36[0x2];
    /* 0x38 */ s32 unk38; /* the unit's unk540 & 0x400 */
    /* 0x3C */ s32 unk3C; /* non-zero: its kind's first box, else its second (5DD08's func_8006E708) */
    /* 0x40 */ DVECTOR unk40; /* unk28 on the screen (34B68's func_8004D5AC) */
} UnkStruct_8002A88C;
SIZE_CHECK(UnkStruct_8002A88C, 0x44);

/* the objects of D_800B8C44's pool (func_8001E154 sets one up) */
typedef struct UnkStruct_8001E154 {
    /* 0x00 */ struct UnkStruct_8001E154 *next;
    /* 0x04 */ struct UnkStruct_8001E154 *prev;
    /* 0x08 */ UnkStruct_80057E58 unk8;
    /* 0x60 */ UnkStruct_80057E58 unk60;
    /* 0xB8 */ struct UnkStruct_800219C4 *unkB8; /* whose it is (2E710's func_8003FCDC) */
    /* 0xBC */ s32 unkBC; /* 7 and 15 have unkCC */
    /* 0xC0 */ CVECTOR unkC0; /* its line's colours, at unk8 and at unk60 (34B68) */
    /* 0xC4 */ CVECTOR unkC4;
    /* 0xC8 */ u32 unkC8; /* a frame count (D_801F8538): when it goes (func_80029FA0) */
    /* 0xCC */ UnkStruct_8005779C unkCC;
} UnkStruct_8001E154;
SIZE_CHECK(UnkStruct_8001E154, 0xE0);

/* the objects of D_800BA84C's pool (func_8001E62C sets one up) */
typedef struct UnkStruct_8001E62C {
    /* 0x00 */ struct UnkStruct_8001E62C *next;
    /* 0x04 */ struct UnkStruct_8001E62C *prev;
    /* 0x08 */ UnkStruct_80057E58 unk8;
    /* 0x60 */ UnkStruct_8005779C unk60;
    /* 0x74 */ s32 unk74; /* what it is: 2E710's func_8003FCDC's kind */
    /* 0x78 */ s16 unk78; /* width (34B68) */
    /* 0x7A */ s16 unk7A; /* height (34B68) */
    /* 0x7C */ CVECTOR unk7C; /* its colour (34B68) */
    /* 0x80 */ struct UnkStruct_800219C4 *unk80; /* whose it is (2E710's func_8003FCDC) */
    /* 0x84 */ u32 unk84; /* a frame count (D_801F8538): when it goes (func_80029FA0) */
} UnkStruct_8001E62C;
SIZE_CHECK(UnkStruct_8001E62C, 0x88);

/* the objects of D_800BCA54's pool (func_8001EC14 sets one up) */
typedef struct UnkStruct_8001EC14 {
    /* 0x000 */ struct UnkStruct_8001EC14 *next;
    /* 0x004 */ struct UnkStruct_8001EC14 *prev;
    /* 0x008 */ UnkStruct_80057E58 unk8;
    /* 0x060 */ UnkStruct_8005779C unk60;
    /* 0x074 */ UnkStruct_80057C00 unk74[5];
    /* 0x18C */ u32 unk18C; /* a frame count (D_801F8538): when it goes; 0: when unk60 is over (func_80029FA0) */
    /* 0x190 */ UnkStruct_80057DE8 unk190;
} UnkStruct_8001EC14;
SIZE_CHECK(UnkStruct_8001EC14, 0x1CC);

/* the objects of D_800C3D5C's pool (func_8001EFC4 sets one up) */
typedef struct UnkStruct_8001EFC4 {
    /* 0x00 */ struct UnkStruct_8001EFC4 *next;
    /* 0x04 */ struct UnkStruct_8001EFC4 *prev;
    /* 0x08 */ UnkStruct_80057E58 unk8;
    /* 0x60 */ struct UnkStruct_80091304 *unk60; /* a kind of vehicle (33060's D_80091304) */
    /* 0x64 */ s32 unk64; /* unk60's index */
    /* 0x68 */ s32 unk68;
    /* 0x6C */ u32 unk6C; /* a frame count (D_801F8538): when it goes (func_80029FA0) */
    /* 0x70 */ UnkStruct_80057DE8 unk70;
    /* 0xAC */ UnkStruct_80057DE8 unkAC;
    /* 0xE8 */ s32 unkE8;
    /* 0xEC */ struct UnkStruct_80091304 *unkEC; /* another, or NULL */
    /* 0xF0 */ s32 unkF0;
    /* 0xF4 */ s32 unkF4;
} UnkStruct_8001EFC4;
SIZE_CHECK(UnkStruct_8001EFC4, 0xF8);

/* the objects of D_800C7B64's pool (func_8001F240 sets one up) */
typedef struct UnkStruct_8001F240 {
    /* 0x000 */ struct UnkStruct_8001F240 *next;
    /* 0x004 */ struct UnkStruct_8001F240 *prev;
    /* 0x008 */ UnkStruct_80057E58 unk8;
    /* 0x060 */ UnkStruct_8005779C unk60;
    /* 0x074 */ UnkStruct_80057C00 unk74[3];
    /* 0x11C */ u32 unk11C; /* a frame count (D_801F8538) */
} UnkStruct_8001F240;
SIZE_CHECK(UnkStruct_8001F240, 0x120);

/* the objects of D_800D0B6C's pool (func_8001F550 sets one up) */
typedef struct UnkStruct_8001F550 {
    /* 0x00 */ struct UnkStruct_8001F550 *next;
    /* 0x04 */ struct UnkStruct_8001F550 *prev;
    /* 0x08 */ struct UnkStruct_800219C4 *unk8;
    /* 0x0C */ UnkStruct_8005779C unkC;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ s16 unk22;
    /* 0x24 */ u32 unk24; /* a frame count (D_801F8538) */
} UnkStruct_8001F550;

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
extern UnkStruct_8001F84C *D_800D1EF8; /* D_800D1074.unkE84, its free list, by a label of its own */

/* --- other objects' (not C yet), as D924 uses them --- */

/* 3370's: D_801F85A4 points at D_800D8EA6's */
extern s16 D_800D8EA6;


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
    /* 0x8 */ SVECTOR unk8; /* where its unit was when it was taken (4B16C's func_8005B750) */
} UnkStruct_800D1EFC;
SIZE_CHECK(UnkStruct_800D1EFC, 0x10);
extern UnkStruct_800D1EFC D_800D1EFC[6]; /* for spawn points 500 to 505 */


/* A free object of D_800D0B6C's pool. */
static inline UnkStruct_8001F550 *func_8002B370_free(UnkStruct_800D0B6C *pool) {
    return pool->unk504;
}

/* A free object of D_800B803C's pool. */
static inline UnkStruct_8001FADC *func_8002AA74_free(UnkStruct_800B803C *pool) {
    return pool->unkC04;
}

/* A free object of D_800B8C44's pool. */
static inline UnkStruct_8001E154 *func_8002AC7C_free(UnkStruct_800B8C44 *pool) {
    return pool->unk1C04;
}

/* A free object of D_800C7B64's pool. */
static inline UnkStruct_8001F240 *func_8002B0F0_free(UnkStruct_800C7B64 *pool) {
    return pool->unk9004;
}

/* A free object of D_800BA84C's pool. */
static inline UnkStruct_8001E62C *func_8002AEC4_free(UnkStruct_800BA84C *pool) {
    return pool->unk2204;
}

/* 3370's .data */
extern s32 D_801F8590[];
/* D924's .sdata */
extern s32 D_801F885C;
extern UnkStruct_8001F670 *D_801F8860; /* a list of them (func_8001F7DC adds) */

/* D924's functions, in address order */
void func_8001D124(UnkStruct_8001D124 *p);
void func_8001D184(UnkStruct_8001D124 *p);
s32 func_8001D210(UnkStruct_8001D124 *p);
s32 func_8001D234(UnkStruct_8001D124 *p);
s32 func_8001D27C(s32 id);
UnkStruct_800219C4 *func_8001D310(void);
s32 func_8001D388(SVECTOR pos);
s32 func_8001D42C(UnkStruct_8001D42C *p, s32 dist);
void func_8001D70C(UnkStruct_8001D7C4 *p);
void func_8001D728(UnkStruct_8001D7C4 *p, SVECTOR *pos);
UnkStruct_800219C4 *func_8001D790(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *target);
UnkStruct_800219C4 *func_8001D7C4(UnkStruct_8001D7C4 *p);
UnkStruct_800219C4 *func_8001D8D4(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *target, SVECTOR *pos);
void func_8001DA78(UnkStruct_8001D7C4 *p, UnkStruct_800219C4 *unit);
void func_8001DB40(UnkStruct_8001DB40 *p, UnkStruct_800219C4 *unit, UnkStruct_80043310 *view);
void func_8001DC80(UnkStruct_8001DB40 *p, UnkStruct_800219C4 *unit);
void func_8001E154(UnkStruct_8001E154 *p);
void func_8001E1C0(UnkStruct_8001E154 *p, UnkStruct_800219C4 *by, s32 kind);
void func_8001E1E4(UnkStruct_8001E154 *p, UnkStruct_800219C4 *by, UnkStruct_80043310 *view, s32 kind);
void func_8001E62C(UnkStruct_8001E62C *p);
void func_8001E688(UnkStruct_8001E62C *p, UnkStruct_800219C4 *by, s32 kind, UnkStruct_80102C9C *anim);
void func_8001E6A8(UnkStruct_8001E62C *p, UnkStruct_800219C4 *by, s32 kind, UnkStruct_80102C9C *anim, UnkStruct_80043310 *view);
void func_8001EC14(UnkStruct_8001EC14 *p);
void func_8001ECC4(UnkStruct_8001EC14 *p, SVECTOR *pos, UnkStruct_800D6368 *def);
void func_8001EFC4(UnkStruct_8001EFC4 *p);
void func_8001F04C(UnkStruct_8001EFC4 *p, SVECTOR *pos, UnkStruct_800D6368 *def);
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
UnkStruct_800219C4 *func_8002092C(UnkStruct_8001FADC *p); /* the unit it hits, or NULL */
void func_8002119C(UnkStruct_800219C4 *unit, s16 *pitch, s16 *yaw, SVECTOR *from, s16 h);
void func_800212DC(UnkStruct_800219C4 *unit, SVECTOR *out, s32 i);
s32 func_80021330(UnkStruct_800219C4 *unit);
void func_80021380(UnkStruct_800219C4 *unit, SVECTOR *out, s16 *arg2, s32 i, UnkStruct_80043310 *view);
void func_80021420(UnkStruct_8001FADC *p, UnkStruct_800219C4 *by, s32 kind, UnkStruct_80043310 *view, s32 arg4);
void func_800219C4(UnkStruct_800219C4 *unit);
void func_80021B78(UnkStruct_800219C4 *unit);
void func_80021BA8(UnkStruct_800219C4 *unit, s32 kind, s32 scale);
void func_80021D9C(UnkStruct_800219C4 *unit, s32 arg1, u32 kind, s16 x, s16 z, struct UnkStruct_8002F184 *arg5);
void func_80023044(UnkStruct_800219C4 *unit);
void func_800230E4(UnkStruct_800219C4 *unit);
void func_800231A8(UnkStruct_800219C4 *unit);
void func_800232E0(UnkStruct_800219C4 *unit);
void func_80023348(UnkStruct_800219C4 *unit, s32 k);
void func_80023388(UnkStruct_800219C4 *unit);
void func_8002411C(UnkStruct_800219C4 *unit, s32 weapon, UnkStruct_80043310 *camera, s32 arg3);
void func_80024F7C(UnkStruct_800219C4 *unit);
void func_80024FA4(UnkStruct_800219C4 *unit);
void func_80024FCC(UnkStruct_800219C4 *unit, UnkStruct_80043310 *camera);
void func_80025034(UnkStruct_800219C4 *unit, UnkStruct_80043310 *camera);
void func_800250C4(UnkStruct_800219C4 *unit, UnkStruct_80043310 *camera);
void func_800250EC(UnkStruct_800219C4 *unit, UnkStruct_80043310 *camera);
void func_80025114(UnkStruct_800219C4 *unit, s32 *slot, s32 step, s32 skip, s32 which);
void func_800252E0(UnkStruct_800219C4 *unit, s32 step, s32 skip);
void func_80025310(UnkStruct_800219C4 *unit, s32 step, s32 skip);
void func_80025344(UnkStruct_800219C4 *unit);
void func_80025370(UnkStruct_800219C4 *unit, s16 angle);
void func_80025410(UnkStruct_800219C4 *unit);
void func_80025424(UnkStruct_800219C4 *unit);
void func_80025470(UnkStruct_800219C4 *unit);
void func_800259C8(UnkStruct_800219C4 *unit);
void func_80025A70(UnkStruct_800219C4 *unit);
void func_80025DEC(UnkStruct_800219C4 *unit);
void func_80025E94(UnkStruct_800219C4 *unit);
void func_80026210(UnkStruct_800219C4 *unit);
void func_800262B8(UnkStruct_800219C4 *unit);
void func_80026634(UnkStruct_800219C4 *unit);
void func_800266DC(UnkStruct_800219C4 *unit);
void func_80026A58(UnkStruct_800219C4 *unit);
void func_80027120(UnkStruct_800219C4 *unit);
void func_800272DC(UnkStruct_800219C4 *unit);
void func_80027968(UnkStruct_800219C4 *unit);
void func_80027B24(UnkStruct_800219C4 *unit);
void func_800281C0(UnkStruct_800219C4 *unit);
void func_8002837C(UnkStruct_800219C4 *unit);
void func_80028A14(UnkStruct_800219C4 *unit);
void func_80028BD0(UnkStruct_800219C4 *unit);
void func_80028C44(UnkStruct_800219C4 *unit);
void func_80028D28(UnkStruct_800219C4 *unit, s32 dy);
void func_80028E4C(UnkStruct_800219C4 *unit);
void func_800292A8(UnkStruct_800219C4 *unit, s32 how, s16 angle);
void func_80029660(UnkStruct_800219C4 *unit);
void func_800296AC(UnkStruct_800219C4 *unit);
void func_80029944(UnkStruct_800219C4 *unit, UnkStruct_800219C4 *by, s32 kind, s16 heading);
void func_80029CC0(UnkStruct_80043310 *views);
void func_80029E2C(s16 range);
void func_80029FA0(void);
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
