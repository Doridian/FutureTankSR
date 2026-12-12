/* 46130's doubly linked lists and the kinds of things it keeps lists of:
   their nodes are the first member of what goes in a list, and D924's
   pools' objects and the units (game/unit.h) embed them.  46130 owns the
   functions (include/46130.h); 1F950, 5DD08, D924 and 4B16C use them. */
#ifndef GAME_LIST_H
#define GAME_LIST_H

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"

/* A list's link: func_80055930 clears it, func_800559D0(a, b) links b
   before a, func_80055AF8 unlinks it. */
typedef struct UnkStruct_80055930 {
    /* 0x0 */ struct UnkStruct_80055930 *unk0; /* the next */
    /* 0x4 */ struct UnkStruct_80055930 *unk4; /* the previous */
} UnkStruct_80055930;
SIZE_CHECK(UnkStruct_80055930, 0x8);

/* A node of D_801F88D4's or D_801F88DC's list: func_80057B58 clears it
   (its node, unk20..unk2A).  One of a unit's controlled quantities (a
   speed, a heading: 1F950), driven towards a target within limits by
   func_80057C70. */
typedef struct UnkStruct_80057B58 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;  /* the rate forwards (x a command's 4096ths) */
    /* 0x10 */ s32 unk10; /* the rate backwards */
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20; /* the rate now */
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A; /* non-zero: unk20 and unk24 are held */
} UnkStruct_80057B58;
SIZE_CHECK(UnkStruct_80057B58, 0x2C);

/* On D_801F88D8's list (func_80057C00 adds, func_80057C3C removes). */
typedef struct UnkStruct_80057C00 {
    /* 0x00 */ UnkStruct_80057B58 unk0;
    /* 0x2C */ s32 unk2C; /* the value now (an angle, << 12: 1F950) */
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
} UnkStruct_80057C00;
SIZE_CHECK(UnkStruct_80057C00, 0x38);

/* On D_801F88DC's list (func_80057DE8 adds, func_80057E24 removes). */
typedef struct UnkStruct_80057DE8 {
    /* 0x00 */ UnkStruct_80057C00 unk0;
    /* 0x38 */ s32 unk38;
} UnkStruct_80057DE8;
SIZE_CHECK(UnkStruct_80057DE8, 0x3C);

/* On D_801F88E0's list (func_80057E58 adds it and unk8 to D_801F88D8's,
   func_80057E9C removes both); func_80057EE4 places it. */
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

/* what D_80102CFC holds (D924's, 2E710's and 4B16C's; 3370's .data) */
typedef struct UnkStruct_80102CFC {
    /* 0x00 */ s16 unk0;  /* how many unkC (4B16C's func_8005E1B4 steps through them) */
    /* 0x02 */ u8 unk2[0xA];
    /* 0x0C */ s16 *unkC; /* images (D_801F85A4's) */
    /* 0x10 */ u8 unk10[0x38];
} UnkStruct_80102CFC;
SIZE_CHECK(UnkStruct_80102CFC, 0x48);
extern UnkStruct_80102CFC D_80102CFC[];

/* One of an animation's frames, in one direction. */
typedef struct UnkStruct_80057680 {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2; /* its image's packed size */
    /* 0x4 */ u8 *unk4; /* its image, packed (func_800567E4) */
} UnkStruct_80057680;
SIZE_CHECK(UnkStruct_80057680, 0x8);

/* A place in VRAM for one of an animation's frames. */
typedef struct UnkStruct_80057634 {
    /* 0x0 */ RECT unk0;
    /* 0x8 */ s16 unk8; /* the direction loaded there, -1 for none */
    /* 0xA */ s16 unkA; /* the frame */
} UnkStruct_80057634;
SIZE_CHECK(UnkStruct_80057634, 0xC);

/* An animation with frames in several directions, loaded into VRAM as
   needed (46130): D_80102C9C's (3370's .data; 28D28's, 5DD08's, D924's and
   46130's).  The fields without a comment aren't seen used (their widths
   are guesses). */
typedef struct UnkStruct_80102C9C {
    /* 0x00 */ s16 unk0;  /* the number of slots (46130); unk0 << unk2 frames (D924) */
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;  /* in use */
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8;  /* the number of frames */
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 *unkC; /* each frame's index into D_801F85A4 (5DD08, 34B68) */
    /* 0x10 */ UnkStruct_80057634 *unk10;  /* the slots */
    /* 0x14 */ UnkStruct_80057680 **unk14; /* the frames, by direction */
} UnkStruct_80102C9C;
SIZE_CHECK(UnkStruct_80102C9C, 0x18);
extern UnkStruct_80102C9C D_80102C9C[0x16];

/* An animation playing (func_800578FC), a node of D_801F88D0's list (a
   unit's unk48, D924). */
typedef struct UnkStruct_80057860 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ UnkStruct_80102C9C *unk8;
    /* 0x0C */ s32 unkC;  /* the frame */
    /* 0x10 */ s32 unk10; /* the direction (func_800578D4) */
    /* 0x14 */ s32 unk14; /* the slot it's loaded in (func_80057680) */
    /* 0x18 */ s32 unk18; /* the frame's unk0 */
} UnkStruct_80057860;
SIZE_CHECK(UnkStruct_80057860, 0x1C); /* as far as it is seen used */

/* An animation's state, on D_801F88CC's list: func_8005779C clears it,
   func_800577DC adds it when unk8 isn't NULL, func_8005782C removes it. */
typedef struct UnkStruct_8005779C {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ struct UnkStruct_80102C9C *unk8; /* which animation (D_80102C9C); in the list only when not NULL */
    /* 0x0C */ s16 unkC;  /* the frame */
    /* 0x0E */ s16 unkE;
    /* 0x10 */ u32 unk10; /* D_801F8538 when it started */
} UnkStruct_8005779C;
SIZE_CHECK(UnkStruct_8005779C, 0x14);

/* func_80057A14(p, value) sets it up, pointing unk18 at a value of the
   object it is part of; on D_801F88C4's list (func_80057AE8 adds,
   func_80057B24 removes) or D_801F88C8's (func_80057A78, func_80057AB4). */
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

/* On D_801F88E4's list (func_80058058 adds it, unk8 and unk34 to
   D_801F88D4's and unk60 to D_801F88DC's; func_800580AC removes them);
   func_80058148 clears it, func_80058194 places it. */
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
    /* 0xB4 */ SVECTOR unkB4; /* angles (4096 a turn); a unit's rotation (1F950) */
    /* 0xBC */ SVECTOR unkBC; /* where it is */
    /* 0xC4 */ SVECTOR unkC4; /* where it was (2E710's func_800415E4 searches between the two) */
    /* 0xCC */ s32 unkCC;
} UnkStruct_80058058;
SIZE_CHECK(UnkStruct_80058058, 0xD0);

/* 46130's functions on them */
void func_80055930(UnkStruct_80055930 *l);
void func_800559D0(UnkStruct_80055930 *a, UnkStruct_80055930 *b);
void func_80055AF8(UnkStruct_80055930 *l);
void func_8005779C(UnkStruct_8005779C *p);
void func_800577DC(UnkStruct_8005779C *p);
void func_8005782C(UnkStruct_8005779C *p);
void func_80057A14(UnkStruct_80057A54 *p, s16 *value);
void func_80057A54(UnkStruct_80057A54 *p, s16 *value);
void func_80057A78(UnkStruct_80057A54 *p);
void func_80057AB4(UnkStruct_80057A54 *p);
void func_80057AE8(UnkStruct_80057A54 *p);
void func_80057B24(UnkStruct_80057A54 *p);
void func_80057B58(UnkStruct_80057B58 *p);
void func_80057C00(UnkStruct_80057C00 *p);
void func_80057C3C(UnkStruct_80057C00 *p);
void func_80057C70(UnkStruct_80057DE8 *axis, s32 target);
void func_80057D74(UnkStruct_80057C00 *p, s16 *angle);
void func_80057DE8(UnkStruct_80057DE8 *p);
void func_80057E24(UnkStruct_80057DE8 *p);
void func_80057E58(UnkStruct_80057E58 *p);
void func_80057E9C(UnkStruct_80057E58 *p);
void func_80057EE4(UnkStruct_80057E58 *p, SVECTOR *pos, s16 a, s16 b, s16 c);
void func_80058004(UnkStruct_80057E58 *p, s32 angle);
void func_80058058(UnkStruct_80058058 *p);
void func_800580AC(UnkStruct_80058058 *p);
void func_80058104(UnkStruct_80058058 *p, SVECTOR pos);
void func_80058148(UnkStruct_80058058 *p);
void func_80058194(UnkStruct_80058058 *p, SVECTOR pos, s32 a, s32 b, s32 c, s32 d);

/* Whether a list's link is in a list (inline in D924). */
static inline s32 list_linked(UnkStruct_80055930 *l) {
    s32 linked = 0;

    if (l->unk0 != NULL || l->unk4 != NULL) {
        linked = 1;
    }
    return linked;
}

#endif /* GAME_LIST_H */
