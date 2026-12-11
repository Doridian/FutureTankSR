/* 1CCE8: the players' controls: each player's pad drives their unit
   (game/unit.h) through its controlled quantities (game/list.h's
   UnkStruct_80057B58: speed, turning, the turret's turn and tilt) by one of
   three schemes and the pad's buttons as a table maps them; and the
   cameras' set-up (game/camera.h). */
#ifndef OBJ_1CCE8_H
#define OBJ_1CCE8_H

#include "common.h"
#include "game/camera.h"
#include "game/unit.h"

/* The pad's buttons for each action, as bits of one pad (D_800851D0,
   D_80085220, D_80085270: tables of pointers to them, in .data, the 3370
   piece).  The fields without a comment aren't seen used. */
typedef struct UnkStruct_8002D324_4 {
    /* 0x00 */ u32 unk0;  /* pause */
    /* 0x04 */ u32 unk4;  /* the camera; with unk40, something else (one player) */
    /* 0x08 */ u32 unk8;
    /* 0x0C */ u32 unkC;
    /* 0x10 */ u32 unk10; /* forwards (when the unit is in unk580) */
    /* 0x14 */ u32 unk14; /* backwards (when the unit is in unk580) */
    /* 0x18 */ u32 unk18;
    /* 0x1C */ u32 unk1C;
    /* 0x20 */ u32 unk20; /* the turret up */
    /* 0x24 */ u32 unk24; /* the turret down */
    /* 0x28 */ u32 unk28; /* the turret right */
    /* 0x2C */ u32 unk2C; /* the turret left */
    /* 0x30 */ u32 unk30;
    /* 0x34 */ u32 unk34; /* out of unk580 */
    /* 0x38 */ u32 unk38;
    /* 0x3C */ u32 unk3C; /* out of unk580 */
    /* 0x40 */ u32 unk40;
} UnkStruct_8002D324_4;
SIZE_CHECK(UnkStruct_8002D324_4, 0x44);

/* A player's controls (3370 keeps two, 0x60 apart; func_8002D324 sets one
   up, func_8002ED00 runs it each frame). */
typedef struct UnkStruct_8002D324 {
    /* 0x00 */ s32 unk0;                   /* the pad */
    /* 0x04 */ UnkStruct_8002D324_4 *unk4; /* the buttons now: unk8, unk10 or unkC by the pad's kind */
    /* 0x08 */ UnkStruct_8002D324_4 *unk8; /* for a digital pad */
    /* 0x0C */ UnkStruct_8002D324_4 *unkC; /* for an analog pad (kind 2) */
    /* 0x10 */ UnkStruct_8002D324_4 *unk10; /* for an analog pad (kind 1) */
    /* 0x14 */ s32 unk14;                  /* the scheme: which of the sticks' axes drive what */
    /* 0x18 */ UnkStruct_800219C4 *unk18;  /* the unit */
    /* 0x1C */ s32 unk1C;                  /* the unit flies (unk540 bit 1, or kind 0x13) */
    /* 0x20 */ s32 unk20;                  /* the turret turns (func_80021330 non-zero) */
    /* 0x24 */ s32 unk24;                  /* the turret tilts (func_80021330 2 or 3) */
    /* 0x28 */ UnkStruct_80043310 *unk28;  /* the camera */
    /* 0x2C */ UnkStruct_800219C4 *unk2C;  /* the unit aimed at (the unit's unk55C) */
    /* 0x30 */ s32 unk30;                  /* how far it is across the ground */
    /* 0x34 */ u8 unk34[0xC];
    /* 0x40 */ s16 unk40;                  /* from the unit's gun to it: x, y, z */
    /* 0x42 */ s16 unk42;
    /* 0x44 */ s16 unk44;
    /* 0x46 */ u8 unk46[2];
    /* 0x48 */ s16 unk48;                  /* its direction: up, */
    /* 0x4A */ s16 unk4A;                  /* across */
    /* 0x4C */ u8 unk4C[0x14];
} UnkStruct_8002D324;
SIZE_CHECK(UnkStruct_8002D324, 0x60);

/* A view's set-up (func_8002C4E8; 3370's and 4B16C's). */
typedef struct UnkStruct_8002C4E8 {
    /* 0x00 */ s32 unk0;  /* the free camera's step this frame (func_8002CFD4) */
    /* 0x04 */ s32 unk4;  /* its turn this frame */
    /* 0x08 */ s32 unk8;  /* its step */
    /* 0x0C */ s32 unkC;  /* its turn (x 3) */
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
} UnkStruct_8002C4E8;
SIZE_CHECK(UnkStruct_8002C4E8, 0x2C);

/* the geometry's screen distance (SetGeomScreen) last set (.sdata, the
   3370 piece) */
extern s32 D_801F8638;

void func_8002C4E8(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera);
void func_8002C59C(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera);
void func_8002CF00(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera);
void func_8002CFD4(UnkStruct_8002C4E8 *view, UnkStruct_80043310 *camera);
void func_8002D324(UnkStruct_8002D324 *ctl, s32 pad, UnkStruct_8002D324_4 *digital, UnkStruct_8002D324_4 *analog2,
                   UnkStruct_8002D324_4 *analog1, s32 scheme, UnkStruct_800219C4 *unit, UnkStruct_800219C4 *target);
void func_8002D390(UnkStruct_8002D324 *ctl);
void func_8002D460(UnkStruct_8002D324 *ctl);
void func_8002D48C(UnkStruct_8002D324 *ctl);
void func_8002D97C(UnkStruct_8002D324 *ctl, s32 turn, s32 speed);
void func_8002DA34(UnkStruct_8002D324 *ctl, s32 turn, s32 tilt);
void func_8002DBD8(UnkStruct_8002D324 *ctl);
void func_8002DD88(UnkStruct_8002D324 *ctl);
void func_8002EC98(UnkStruct_8002D324 *ctl);
void func_8002ED00(UnkStruct_8002D324 *ctl, UnkStruct_80043310 *camera);

#endif /* OBJ_1CCE8_H */
