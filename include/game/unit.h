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

/* one of a unit's four wheels (33060) */
typedef struct UnkStruct_800219C4_5C0 {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ s16 unk10; /* x */
    /* 0x12 */ s16 unk12; /* y: the ground's height under it */
    /* 0x14 */ s16 unk14; /* z */
    /* 0x16 */ u8 unk16[0x16];
    /* 0x2C */ u16 unk2C; /* taken off unk12, then cleared */
    /* 0x2E */ s16 unk2E; /* index into D_800114CC */
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ u16 unk34; /* unk36's previous value */
    /* 0x36 */ u16 unk36; /* written by 2E710's func_8003E80C */
} UnkStruct_800219C4_5C0;
SIZE_CHECK(UnkStruct_800219C4_5C0, 0x38);

/* what a unit's unk580 points at (33060's func_80043310 follows it) */
typedef struct UnkStruct_800219C4_580 {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 unk10[0x44];
    /* 0x54 */ s16 unk54;     /* heading */
    /* 0x56 */ u8 unk56[2];
    /* 0x58 */ SVECTOR unk58; /* position */
    /* 0x60 */ SVECTOR unk60;
} UnkStruct_800219C4_580;
SIZE_CHECK(UnkStruct_800219C4_580, 0x68);

typedef struct UnkStruct_800219C4 {
    /* 0x000 */ u8 unk0[8];
    /* 0x008 */ s32 unk8;         /* its kind: index into D_80091304 (33060) */
    /* 0x00C */ s32 unkC;         /* how a camera follows it (33060's func_80043310); 4: 34B68 draws no gauges */
    /* 0x010 */ u8 unk10[0x88];
    /* 0x098 */ s32 unk98;
    /* 0x09C */ u8 unk9C[0x54];
    /* 0x0F0 */ s32 unkF0;
    /* 0x0F4 */ u8 unkF4[0x2C];
    /* 0x120 */ SVECTOR unk120;   /* vx: tilt about x, vy: heading, vz: tilt about z */
    /* 0x128 */ SVECTOR unk128;   /* position */
    /* 0x130 */ u8 unk130[0xAC];
    /* 0x1DC */ s32 unk1DC;
    /* 0x1E0 */ u8 unk1E0[0x58];
    /* 0x238 */ s32 unk238;       /* added to the heading (>> 12) when D924's func_80021330 says so */
    /* 0x23C */ u8 unk23C[0x38];
    /* 0x274 */ s32 unk274;
    /* 0x278 */ u8 unk278[0xC];
    /* 0x284 */ s16 unk284;       /* unk120.vx's previous value */
    /* 0x286 */ s16 unk286;       /* unk120.vz's previous value */
    /* 0x288 */ u8 unk288[0x2B0];
    /* 0x538 */ s16 unk538;       /* on the screen: x */
    /* 0x53A */ s16 unk53A;       /* on the screen: y */
    /* 0x53C */ u8 unk53C[4];
    /* 0x540 */ s32 unk540;       /* flags */
    /* 0x544 */ u8 unk544[0x10];
    /* 0x554 */ s32 unk554;
    /* 0x558 */ struct UnkStruct_800219C4 *unk558; /* another unit: the nearest, what it aims at */
    /* 0x55C */ struct UnkStruct_800219C4 *unk55C;
    /* 0x560 */ u8 unk560[4];
    /* 0x564 */ s32 *unk564;      /* where it came from; *unk564 a kind: 500..505 */
    /* 0x568 */ s32 unk568;
    /* 0x56C */ u8 unk56C[0x14];
    /* 0x580 */ UnkStruct_800219C4_580 *unk580;
    /* 0x584 */ u8 unk584[0x20];
    /* 0x5A4 */ s16 unk5A4;
    /* 0x5A6 */ s16 unk5A6;
    /* 0x5A8 */ s16 unk5A8;
    /* 0x5AA */ s16 unk5AA;
    /* 0x5AC */ s16 unk5AC;
    /* 0x5AE */ s16 unk5AE;
    /* 0x5B0 */ u8 unk5B0[0x10];
    /* 0x5C0 */ UnkStruct_800219C4_5C0 unk5C0[4]; /* the wheels */
    /* 0x6A0 */ u8 unk6A0[0x100];
    /* 0x7A0 */ s32 unk7A0;       /* an index into unk7A8, drawn on the HUD's right */
    /* 0x7A4 */ s32 unk7A4;       /* an index into unk7A8, drawn on the left */
    /* 0x7A8 */ UnkStruct_8001D124 unk7A8[18];
    /* 0x8EC */ u8 unk8EC[0x20];
} UnkStruct_800219C4;
SIZE_CHECK(UnkStruct_800219C4, 0x90C);

/* the players' units (3370's .data), D_801F8578 of them */
extern UnkStruct_800219C4 *D_80101484[2];

#endif /* GAME_UNIT_H */
