/* A unit: a vehicle on the map, the player's tank among them.  D924 keeps
   them in the pool D_800934AC and sets one up (func_800219C4); 3370's
   D_80101484[] points at the players' (3370 passes *D_80101484 to 34B68's
   HUD functions); 33060 sets its height and tilt from its four wheels and
   points the cameras at it.  Only the fields some object's C touches are
   fields. */
#ifndef GAME_UNIT_H
#define GAME_UNIT_H

#include "common.h"
#include "psyq/libgte.h"
#include "game/list.h"

/* A gauge (D924's func_8001D124, func_8001D184): it empties by unk8 a step
   and fills by unk6 a frame up to unk4; 34B68 draws two of a unit's on the
   HUD (func_80051A10, func_80051CD8). */
typedef struct UnkStruct_8001D124 {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;   /* set when it ran empty */
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;  /* above 0: 34B68 draws it full */
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10;
} UnkStruct_8001D124;
SIZE_CHECK(UnkStruct_8001D124, 0x12);

/* a value for each of a unit's four sides (D924's func_80029944 picks the
   side a hit comes from); a unit's armour and shields, which the saved game
   keeps (4B16C's func_8005B4AC) */
typedef struct UnkStruct_80029944 {
    /* 0x0 */ s16 unk0[4];
} UnkStruct_80029944;
SIZE_CHECK(UnkStruct_80029944, 0x8);

/* what a unit keeps from one level to the next: the saved game holds the
   player's (4B16C's func_8005B4AC, func_8005BB38) */
typedef struct UnkStruct_800219C4_10 {
    /* 0x00 */ s32 unk0[14];
} UnkStruct_800219C4_10;
SIZE_CHECK(UnkStruct_800219C4_10, 0x38);

/* where a wheel is against the side of something (2E710's func_8003EC44
   says which side and how far in) */
typedef struct UnkStruct_8003EC44 {
    /* 0x0 */ SVECTOR unk0; /* where (2E710's func_800406AC) */
    /* 0x8 */ s16 unk8;     /* the side's direction, an angle (0, 0x200, ... 0xC00) */
    /* 0xA */ s16 unkA;     /* how far in */
} UnkStruct_8003EC44;
SIZE_CHECK(UnkStruct_8003EC44, 0xC);

/* one of a unit's four wheels (33060) */
typedef struct UnkStruct_800219C4_5C0 {
    /* 0x00 */ VECTOR unk0;   /* where, in the unit's frame (34B68's func_8004B3CC) */
    /* 0x10 */ SVECTOR unk10; /* where: vy the ground's height under it */
    /* 0x18 */ UnkStruct_8003EC44 unk18; /* what it is against (D924 compares how far in) */
    /* 0x24 */ s16 unk24; /* non-zero: D924's func_800259C8 and the like turn the unit about it */
    /* 0x26 */ u8 unk26[0x2];
    /* 0x28 */ s16 unk28; /* where, from the unit's position: the angle from its heading (34B68) */
    /* 0x2A */ s16 unk2A; /* and how far */
    /* 0x2C */ u16 unk2C; /* taken off unk10.vy, then cleared */
    /* 0x2E */ s16 unk2E; /* index into D_800114CC */
    /* 0x30 */ s16 unk30; /* the ground's slope under it, along x (2E710's func_800406AC; D924's func_80023388 sums them) */
    /* 0x32 */ s16 unk32; /* and along z */
    /* 0x34 */ s16 unk34; /* unk36's previous value */
    /* 0x36 */ s16 unk36; /* written by 2E710's func_8003E80C: -1, 0 or 1 */
} UnkStruct_800219C4_5C0;
SIZE_CHECK(UnkStruct_800219C4_5C0, 0x38);

/* the objects of D924's D_800B803C pool (func_8001FADC sets one up), what
   a unit's unk580 points at, the vehicle it is in (33060's func_80043310
   follows it) */
typedef struct UnkStruct_8001FADC {
    /* 0x00 */ struct UnkStruct_8001FADC *next;
    /* 0x04 */ struct UnkStruct_8001FADC *prev;
    /* 0x08 */ s32 unk8; /* its model: index into D_80091304, 0x7A for none (34B68) */
    /* 0x0C */ s32 unkC; /* its kind: 5, 10 (33060); 0x12 once gone (2E710's func_800426F0) */
    /* 0x10 */ UnkStruct_80057E58 unk10; /* unk44 its heading, unk48 its position (33060) */
    /* 0x68 */ UnkStruct_80057DE8 unk68; /* its speed (1CCE8's func_8002D4C8 drives it) */
    /* 0xA4 */ s16 unkA4;
    /* 0xA6 */ s16 unkA6;
    /* 0xA8 */ s32 unkA8;
    /* 0xAC */ u32 unkAC; /* a frame count (D_801F8538): when it goes (func_80029FA0) */
    /* 0xB0 */ struct UnkStruct_800219C4 *unkB0; /* the unit in it (2E710's func_800426F0) */
    /* 0xB4 */ struct UnkStruct_800219C4 *unkB4; /* a unit (D924's func_8002411C) */
    /* 0xB8 */ SVECTOR unkB8; /* where it started (D924's func_80021420) */
} UnkStruct_8001FADC;
SIZE_CHECK(UnkStruct_8001FADC, 0xC0);

/* what a spawn point (UnkStruct_8001D7C4) and a UnkStruct_8001DB40
   start with: func_8001D42C says when it goes off */
typedef struct UnkStruct_8001D42C {
    /* 0x00 */ s32 unk0;      /* its id, which the scripts name it by (1F950) */
    /* 0x04 */ SVECTOR unk4; /* where: a path's point when it has no points */
    /* 0x0C */ u32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16; /* another spawn point's unk0 */
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ u8 unk1E[0x2];
    /* 0x20 */ s32 unk20; /* how many times it goes off: what unk32 is set back to */
    /* 0x24 */ u32 unk24; /* frames between two */
    /* 0x28 */ u32 unk28;
    /* 0x2C */ u32 unk2C; /* a frame count (D_801F8538): the last time */
    /* 0x30 */ s16 unk30;
    /* 0x32 */ s16 unk32; /* how many times it went off */
} UnkStruct_8001D42C;
SIZE_CHECK(UnkStruct_8001D42C, 0x34);

/* what D_80101498 points at, D_8010148C of them: where the objects of
   D_800934AC's pool come from, a unit's path: points to go to, in order
   (also 3370's, 1F950's, 8E34's, 4B16C's; game/level.h's D_80101484).
   D924's func_8001D790 and func_8001D8D4 put a unit on one. */
typedef struct UnkStruct_8001D7C4 {
    /* 0x00 */ UnkStruct_8001D42C unk0;
    /* 0x34 */ u8 unk34[0x8];
    /* 0x3C */ u32 unk3C;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 unk44; /* how many of its objects may be out */
    /* 0x48 */ s16 unk48;
    /* 0x4A */ s16 unk4A;
    /* 0x4C */ s16 unk4C;
    /* 0x4E */ u8 unk4E[0x2];
    /* 0x50 */ s32 unk50; /* how many points: unk54 is where, not unk0.unk4 */
    /* 0x54 */ SVECTOR *unk54; /* the points */
    /* 0x58 */ s32 unk58; /* how many of its objects are out */
} UnkStruct_8001D7C4;
SIZE_CHECK(UnkStruct_8001D7C4, 0x5C);

/* D924's func_8001F670 sets it up (a unit's unk8EC; D_801F8860's list) */
typedef struct UnkStruct_8001F670 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ struct UnkStruct_800219C4 *unk8;
    /* 0x0C */ struct UnkStruct_80102C9C *unkC; /* animations (D_80102C9C's), only tested for NULL */
    /* 0x10 */ struct UnkStruct_80102C9C *unk10;
    /* 0x14 */ s16 unk14; /* frames between two */
    /* 0x16 */ s16 unk16;
    /* 0x18 */ u32 unk18; /* frame counts (D_801F8538) */
    /* 0x1C */ u32 unk1C;
} UnkStruct_8001F670;
SIZE_CHECK(UnkStruct_8001F670, 0x20);

typedef struct UnkStruct_800219C4 {
    /* 0x000 */ struct UnkStruct_800219C4 *next; /* in D_800934AC's lists (1F950: D_800B77AC's) */
    /* 0x004 */ struct UnkStruct_800219C4 *prev;
    /* 0x008 */ s32 unk8;         /* its kind: index into D_80091304 (33060) */
    /* 0x00C */ s32 unkC;         /* how a camera follows it (33060's func_80043310); 4: 34B68 draws no gauges */
    /* 0x010 */ UnkStruct_800219C4_10 unk10; /* kept in the saved game (4B16C) */
    /* 0x048 */ UnkStruct_80057860 unk48;  /* played when it is destroyed (D924's func_800292A8) */
    /* 0x064 */ struct UnkStruct_8002F184 *unk64; /* a script told when it is destroyed (1F950) */
    /* 0x068 */ s16 unk68;        /* a point it goes to (x, z: 1F950) */
    /* 0x06A */ s16 unk6A;
    /* 0x06C */ UnkStruct_80058058 unk6C;  /* unkB4: tilt about x, heading, tilt about z; unkBC: position;
                                              unk8: its speed, unk60: its heading (1F950) */
    /* 0x13C */ UnkStruct_80058058 unk13C;
    /* 0x20C */ UnkStruct_80057DE8 unk20C; /* unk0.unk2C: added to the heading (>> 12) when D924's func_80021330 says so */
    /* 0x248 */ UnkStruct_80057DE8 unk248;
    /* 0x284 */ s16 unk284;       /* unk6C.unkB4.vx's previous value (33060) */
    /* 0x286 */ s16 unk286;       /* unk6C.unkB4.vz's previous value */
    /* 0x288 */ s32 unk288;       /* unk6C.unk8's and unk6C.unk34's unk8 (D924's func_80023388) */
    /* 0x28C */ s32 unk28C;       /* unk6C.unk60's unk8 */
    /* 0x290 */ u32 unk290;       /* a frame count (D_801F8538) */
    /* 0x294 */ s16 unk294[2];    /* toward each player (D_80101484) */
    /* 0x298 */ s16 unk298[2];    /* whether each player sees it */
    /* 0x29C */ s32 unk29C[2];    /* how far from each player */
    /* 0x2A4 */ s32 unk2A4[2];
    /* 0x2AC */ s16 unk2AC;       /* an angle, stepped by unk2AE (D924's func_80023388) */
    /* 0x2AE */ s16 unk2AE;
    /* 0x2B0 */ s16 unk2B0;       /* the ground's height under it */
    /* 0x2B2 */ s16 unk2B2;
    /* 0x2B4 */ s16 unk2B4;
    /* 0x2B6 */ s16 unk2B6;       /* non-zero: it is destroyed (1F950) */
    /* 0x2B8 */ UnkStruct_80057E58 unk2B8;
    /* 0x310 */ UnkStruct_80057DE8 unk310[3];
    /* 0x3C4 */ UnkStruct_80057A54 unk3C4;
    /* 0x3F0 */ UnkStruct_80057A54 unk3F0[3];
    /* 0x474 */ s16 unk474;       /* angles of its turned frame (34B68's func_80047FA0) */
    /* 0x476 */ s16 unk476;
    /* 0x478 */ u8 unk478[18];    /* where each of D_800D2F60's rows is (func_80021D9C clears 18) */
    /* 0x48A */ u8 unk48A[0x2];
    /* 0x48C */ s32 unk48C;       /* which of unk490 there are, a bit each */
    /* 0x490 */ SVECTOR unk490[16];
    /* 0x510 */ s16 unk510[16];
    /* 0x530 */ s16 unk530;       /* x, from its position, of where it is aimed at (5DD08) */
    /* 0x532 */ s16 unk532;       /* the height it is aimed at */
    /* 0x534 */ s16 unk534;       /* z (5DD08) */
    /* 0x536 */ u8 unk536[0x2];
    /* 0x538 */ s16 unk538;       /* on the screen: x (34B68) */
    /* 0x53A */ s16 unk53A;       /* on the screen: y */
    /* 0x53C */ s16 unk53C;       /* 1 while unk538, unk53A are on the screen (34B68) */
    /* 0x53E */ s16 unk53E;
    /* 0x540 */ s32 unk540;       /* flags */
    /* 0x544 */ u32 unk544;       /* a frame count (D_801F8538): D924's func_8002411C sets unk55C's 300 ahead */
    /* 0x548 */ s32 unk548;
    /* 0x54C */ u32 unk54C;       /* a frame count (D_801F8538): D924's func_8002411C waits for it */
    /* 0x550 */ s16 unk550;       /* its kind's D_800D2190 unk16 (func_80021D9C) */
    /* 0x552 */ s16 unk552;
    /* 0x554 */ s32 unk554;
    /* 0x558 */ struct UnkStruct_800219C4 *unk558; /* another unit: what it aims at, the nearest (34B68) */
    /* 0x55C */ struct UnkStruct_800219C4 *unk55C;
    /* 0x560 */ s32 unk560;       /* the point of unk564's path it goes to (1F950) */
    /* 0x564 */ struct UnkStruct_8001D7C4 *unk564; /* where it came from, its path (its unk0.unk0
                                                      500..505: 34B68) */
    /* 0x568 */ s32 unk568;
    /* 0x56C */ struct UnkStruct_800219C4 *unk56C;
    /* 0x570 */ u32 unk570;       /* when it was last hit (D924's func_80029944: D_801F8538) */
    /* 0x574 */ SVECTOR unk574;        /* where it was hit (D924's func_800292A8) */
    /* 0x57C */ s32 unk57C;            /* the scripts read the first player's (1F950) */
    /* 0x580 */ UnkStruct_8001FADC *unk580; /* the vehicle it is in */
    /* 0x584 */ s32 unk584;
    /* 0x588 */ struct UnkStruct_801DFA34 *unk588; /* 5DD08's jagged lines it carries: to unk558 */
    /* 0x58C */ struct UnkStruct_801DFA34 *unk58C; /* another to unk558 */
    /* 0x590 */ struct UnkStruct_801DFA34 *unk590[4]; /* about its kind's first box, corner to corner */
    /* 0x5A0 */ u32 unk5A0;       /* a frame count (D_801F8538): D924's func_8002411C waits 7 past it */
    /* 0x5A4 */ union {
        struct {
            s16 unk0;         /* how many of its wheels are on ground of kind 3 (2E710's func_800406AC) */
            s16 unk2;         /* of kind 4 */
        } h;
        s32 w;                /* both at once: none of either (D924's func_8002411C) */
    } unk5A4;
    /* 0x5A8 */ s16 unk5A8;
    /* 0x5AA */ s16 unk5AA;
    /* 0x5AC */ s16 unk5AC;
    /* 0x5AE */ s16 unk5AE;
    /* 0x5B0 */ s32 unk5B0;       /* flags the scripts set and clear (1F950) */
    /* 0x5B4 */ u8 unk5B4[0x4];
    /* 0x5B8 */ u32 unk5B8;       /* a frame count (D_801F8538): D924's func_80023388 waits for it */
    /* 0x5BC */ s32 unk5BC;
    /* 0x5C0 */ UnkStruct_800219C4_5C0 unk5C0[4]; /* the wheels */
    /* 0x6A0 */ s32 unk6A0;       /* sounds whose volume D924's func_80023388 sets (49BA0's func_8005A280) */
    /* 0x6A4 */ s32 unk6A4;
    /* 0x6A8 */ s32 unk6A8;
    /* 0x6AC */ s32 unk6AC;
    /* 0x6B0 */ s32 unk6B0;
    /* 0x6B4 */ UnkStruct_80029944 unk6B4; /* armour, each side: destroyed at 0 (D924's func_80029944) */
    /* 0x6BC */ UnkStruct_80029944 unk6BC; /* unk6B4's most (D924's func_800231A8) */
    /* 0x6C4 */ UnkStruct_80029944 unk6C4; /* shields, each side: taken first */
    /* 0x6CC */ UnkStruct_80029944 unk6CC; /* unk6C4's most */
    /* 0x6D4 */ u32 unk6D4[4];    /* a side's shield was hit until this time (D924's func_80029944) */
    /* 0x6E4 */ s16 unk6E4[4];
    /* 0x6EC */ UnkStruct_80057A54 unk6EC[4];
    /* 0x79C */ s32 unk79C;       /* unk6BC and unk6CC are multiplied by it, in quarters (func_80021D9C) */
    /* 0x7A0 */ s32 unk7A0;       /* an index into unk7A8, drawn on the HUD's right */
    /* 0x7A4 */ s32 unk7A4;       /* an index into unk7A8, drawn on the left */
    /* 0x7A8 */ UnkStruct_8001D124 unk7A8[18];
    /* 0x8EC */ UnkStruct_8001F670 unk8EC;
} UnkStruct_800219C4;
SIZE_CHECK(UnkStruct_800219C4, 0x90C);


#endif /* GAME_UNIT_H */
