/* 1C4B8: a level's .TUN file ("\STEEL\L#\L-_%.TUN;1") read into the
   level's tables (func_8002BEA0), the file names' patterns filled in
   (func_8002C348, func_8002C43C), and the 15 slots of D_800D62E0 walked. */
#ifndef OBJ_1C4B8_H
#define OBJ_1C4B8_H

#include "common.h"
#include "game/globals.h"
#include "game/hud.h"
#include "game/tun.h"
#include "game/unit.h"

/* Read whole from the .TUN file (func_8002BEA0 reads 0x42 bytes into it,
   and as many into D_800D6324 after it).  1C4B8's .data. */
typedef struct UnkStruct_800D62E0 {
    /* 0x00 */ u8 unk0[0x10];  /* slots 1-15: non-zero when in use (func_8002BD2C) */
    /* 0x10 */ u8 unk10[0x10]; /* slots 1-15: func_8002BE10 cycles through those non-zero */
    /* 0x20 */ u8 unk20[0x10];
    /* 0x30 */ u8 unk30[0x10]; /* by D_801F8580: a CD track (3370's func_8001482C plays it) */
    /* 0x40 */ u8 unk40;
    /* 0x41 */ u8 unk41;
} UnkStruct_800D62E0;
SIZE_CHECK(UnkStruct_800D62E0, 0x42);

extern UnkStruct_800D62E0 D_800D62E0;
extern UnkStruct_800D62E0 D_800D6324;

/* The rest of what func_8002BEA0 reads from the .TUN file, whole, into
   1C4B8's .data; their layouts aren't known yet (each is the size read
   into it); those D924 knows are game/tun.h's. */
/* one of UnkStruct_800D1F5C's: 34B68's func_80050BA8 colours a model with it */
typedef struct UnkStruct_800D1F5C_0 {
    /* 0x00 */ u8 unk0[3];   /* a colour (r, g, b) */
    /* 0x03 */ u8 unk3[5];
    /* 0x08 */ u8 unk8[3];   /* the colour of a model drawn with the one image */
    /* 0x0B */ u8 unkB[0xB];
} UnkStruct_800D1F5C_0;
SIZE_CHECK(UnkStruct_800D1F5C_0, 0x16);
typedef struct UnkStruct_800D1F5C {
    /* 0x000 */ UnkStruct_800D1F5C_0 unk0[18];
} UnkStruct_800D1F5C;
SIZE_CHECK(UnkStruct_800D1F5C, 0x18C);
/* one of UnkStruct_800D20E8's: 2E710's func_8003F7B0 takes its unk6 off a
   count of the level's (D_800D8DE8.unk5C8) */
typedef struct UnkStruct_800D20E8_0 {
    /* 0x0 */ s32 unk0; /* nonzero: shields don't stop it (D924's func_80029944) */
    /* 0x4 */ s16 unk4; /* what it takes off a shield */
    /* 0x6 */ s16 unk6; /* what it takes off the armour */
} UnkStruct_800D20E8_0;
SIZE_CHECK(UnkStruct_800D20E8_0, 0x8);
typedef struct UnkStruct_800D20E8 {
    /* 0x000 */ UnkStruct_800D20E8_0 unk0[19];
} UnkStruct_800D20E8;
SIZE_CHECK(UnkStruct_800D20E8, 0x98);
/* one of UnkStruct_800D2190's, a kind of thing on a cell of kind 0x5000
   (game/level.h's UnkStruct_80030C94.unk10); also indexed by a unit's kind
   (its unk8, as D_80091304; 5DD08's func_8006D938) */
typedef struct UnkStruct_800D2190_0 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4; /* the kind it becomes when it goes (2E710's func_8003F64C;
                            itself when it can't, func_8003F61C) */
    /* D924's func_80021D9C copies unk8..unk10 and unk14 into a unit's
       unk540 flags, a bit each: unk8[0] bit 4, unk8[1..4] bits 0-3,
       unk8[5] bit 7, unkE bit 5, unkF bit 6, unk10 bit 8, unk14 bit 9 */
    /* 0x08 */ u8 unk8[6];
    /* 0x0E */ u8 unkE;  /* non-zero: a unit running into it makes it go (2E710's func_80041AA8) */
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 unk10; /* non-zero: the wheels bounce off it */
    /* 0x11 */ u8 unk11; /* a unit's unk2B6 to start with */
    /* 0x12 */ u8 unk12; /* non-zero: what it runs into gets func_80029944's kind 0x10 (5DD08) */
    /* 0x13 */ u8 unk13; /* which of two units' boxes are tested against the other's wheels (5DD08) */
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ s16 unk16; /* the damage a unit running into it takes (D924's func_80023348);
                             a unit's unk550 to start with */
} UnkStruct_800D2190_0;
SIZE_CHECK(UnkStruct_800D2190_0, 0x18);
typedef struct UnkStruct_800D2190 {
    /* 0x000 */ UnkStruct_800D2190_0 unk0[0x7B];
} UnkStruct_800D2190;
SIZE_CHECK(UnkStruct_800D2190, 0xB88);
/* one of UnkStruct_800D2D18's, a kind of thing on a cell of kind 0x4000
   (game/level.h's UnkStruct_8003F498.unk8) */
typedef struct UnkStruct_800D2D18_0 {
    /* 0x0 */ s32 unk0; /* the kind it becomes when it goes (2E710's func_8003F4C0;
                           itself when it can't, func_8003F498) */
    /* 0x4 */ u8 unk4;  /* non-zero: a unit running into it makes it go (2E710's func_80041AA8) */
    /* 0x5 */ u8 unk5;  /* non-zero: the wheels climb it */
    /* 0x6 */ s16 unk6; /* the damage a unit running into it takes (D924's func_80023348) */
} UnkStruct_800D2D18_0;
SIZE_CHECK(UnkStruct_800D2D18_0, 0x8);
typedef struct UnkStruct_800D2D18 {
    /* 0x000 */ UnkStruct_800D2D18_0 unk0[73];
} UnkStruct_800D2D18;
SIZE_CHECK(UnkStruct_800D2D18, 0x248);
/* one of UnkStruct_800D2FA8's, by a unit's kind (D924's func_80021D9C):
   unk4[0] for the unit's unk3C4, unk4[1..3] for its unk3F0[0..2], each
   their unk14, unk10, unkC, unk8 in that order */
typedef struct UnkStruct_800D2FA8_0 {
    /* 0x00 */ s32 unk0;       /* the kind, 0x7A after the last */
    /* 0x04 */ s32 unk4[4][4];
} UnkStruct_800D2FA8_0;
SIZE_CHECK(UnkStruct_800D2FA8_0, 0x44);
typedef struct UnkStruct_800D2FA8 {
    /* 0x000 */ UnkStruct_800D2FA8_0 unk0[34];
} UnkStruct_800D2FA8;
SIZE_CHECK(UnkStruct_800D2FA8, 0x908);
/* a vehicle kind's (a unit's unk8) */
typedef struct UnkStruct_800D38B0_0 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s16 unk4; /* D924's func_80021BA8: percentages of a unit's rates (unk6C.unk8's unk18) */
    /* 0x06 */ s16 unk6; /* (unk1C) */
    /* 0x08 */ s16 unk8; /* (unk14, unkC, unk10) */
    /* 0x0A */ s16 unkA; /* (unk8) */
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ s16 unk22;
    /* 0x24 */ UnkStruct_80029944 unk24; /* a unit's armour, each side (its unk6BC: D924's func_80021D9C) */
    /* 0x2C */ UnkStruct_80029944 unk2C; /* its shields (unk6CC) */
    /* 0x34 */ s16 unk34;     /* -1: none of unk20C's and unk248's unk2C..unk34 (func_80021D9C) */
    /* 0x36 */ s16 unk36;
} UnkStruct_800D38B0_0;
SIZE_CHECK(UnkStruct_800D38B0_0, 0x38);
typedef struct UnkStruct_800D38B0 {
    /* 0x000 */ UnkStruct_800D38B0_0 unk0[45];
} UnkStruct_800D38B0;
SIZE_CHECK(UnkStruct_800D38B0, 0x9D8);
/* one of UnkStruct_800D45DC's and UnkStruct_800D475C's: a value for each
   of a unit's 18 gauges (D924's func_80021D9C) */
typedef struct UnkStruct_800D45DC_0 {
    /* 0x00 */ s32 unk0;     /* the kind (D_800D45DC's; D_800D475C's row is the same one's) */
    /* 0x04 */ u8 unk4[18];
    /* 0x16 */ u8 unk16[2];
} UnkStruct_800D45DC_0;
SIZE_CHECK(UnkStruct_800D45DC_0, 0x18);
/* D_800D45DC: by a kind, each gauge's unkC (D924's func_80021D9C) */
typedef struct UnkStruct_800D45DC {
    /* 0x000 */ UnkStruct_800D45DC_0 unk0[16];
} UnkStruct_800D45DC;
SIZE_CHECK(UnkStruct_800D45DC, 0x180);
/* D_800D475C: each gauge's unkA is multiplied by it; for a player's
   unit, 0 clears the gauge's unk0 */
typedef struct UnkStruct_800D475C {
    /* 0x000 */ UnkStruct_800D45DC_0 unk0[16];
} UnkStruct_800D475C;
SIZE_CHECK(UnkStruct_800D475C, 0x180);
/* D924's func_80029944: a player's unit's hits, by its kind (D_800D20E8's are by how) */
typedef struct UnkStruct_800D48DC {
    /* 0x000 */ UnkStruct_800D20E8_0 unk0[16];
} UnkStruct_800D48DC;
SIZE_CHECK(UnkStruct_800D48DC, 0x80);
/* a unit's 18 gauges to start with (D924's func_80021D9C) */
typedef struct UnkStruct_800D495C {
    /* 0x000 */ UnkStruct_8001D124 unk0[19];
} UnkStruct_800D495C;
SIZE_CHECK(UnkStruct_800D495C, 0x156);
/* by a unit's kind: a player's unit's eighth gauge (D924's func_80021D9C) */
typedef struct UnkStruct_800D4AB4 {
    /* 0x000 */ UnkStruct_8001D124 unk0[16];
} UnkStruct_800D4AB4;
SIZE_CHECK(UnkStruct_800D4AB4, 0x120);
typedef struct UnkStruct_800D50E0 {
    /* 0x000 */ s16 unk0[48][48]; /* by height and distance, in 64ths: a pitch, 0x800 for none (D924's func_80021420) */
} UnkStruct_800D50E0;
SIZE_CHECK(UnkStruct_800D50E0, 0x1200);

extern UnkStruct_800D1F5C D_800D1F5C;
extern UnkStruct_800D20E8 D_800D20E8;
extern UnkStruct_800D2190 D_800D2190;
extern UnkStruct_800D2D18 D_800D2D18;
extern UnkStruct_800D2FA8 D_800D2FA8;
extern UnkStruct_800D38B0 D_800D38B0;
extern UnkStruct_800D45DC D_800D45DC;
extern UnkStruct_800D475C D_800D475C;
extern UnkStruct_800D48DC D_800D48DC;
extern UnkStruct_800D495C D_800D495C;
extern UnkStruct_800D4AB4 D_800D4AB4;
extern UnkStruct_800D50E0 D_800D50E0;

/* four tables of D_801F8878 words each, taken off the heap's bottom by
   func_8002BEA0 (1C4B8's .data) */
extern s32 *D_800D2180[4];

/* 1C4B8's .sdata (src/1C4B8.c); 34B68's func_80054820 colours the radar
   with them (D_801F8870's words are colours, CVECTORs) */
extern s32 D_801F886C;
extern s32 *D_801F8870;
extern s32 D_801F8874;
extern s32 D_801F8878;
extern s16 **D_801F887C;

/* 0xE3 makes func_8002BCB8 and func_8002BCFC true (.data) */
extern s16 D_801014CE;

/* .sdata of the 3370 piece, reached with lui (externs) */
extern s32 D_801F8544; /* set to 7 by func_8002C31C */
extern s32 D_801F8568; /* with D_800D62E0.unk40, func_8002BCB8 */
extern s32 D_801F856C; /* non-zero: the slot walkers answer a fixed slot */
/* what the file names' pattern characters stand for (func_8002C348; '%',
   '@' and '#' are game/globals.h's D_801F8578, D_801F8580, D_801F8588) */
extern s32 D_801F8560; /* '{' */
extern s32 D_801F8584; /* '$' */
extern s32 D_801F858C; /* '^' */

s32 func_8002BCB8(UnkStruct_800D62E0 *slots);
s32 func_8002BCFC(UnkStruct_800D62E0 *slots);
s32 func_8002BD2C(UnkStruct_800D62E0 *slots);
s32 func_8002BD74(UnkStruct_800D62E0 *slots, s32 slot);
s32 func_8002BDC8(UnkStruct_800D62E0 *slots);
s32 func_8002BE10(UnkStruct_800D62E0 *slots);
s32 func_8002BEA0(s32 at, s32 percent);
void func_8002C31C(void);
/* empty; 8E34 passes it the level (game/level.h) */
struct UnkStruct_800D8DE8;
void func_8002C330(struct UnkStruct_800D8DE8 *level);
void func_8002C338(void);
void func_8002C340(void);
void func_8002C348(char *pattern, char *dst);
void func_8002C43C(const char *pattern, char *dst, s32 at, s32 dollar, s32 percent);

#endif /* OBJ_1C4B8_H */
