/* 5DD08 (us 0x8006D508-0x80071CC8).  Its second half keeps a pool of
   eight jagged lines (D_801DFA34) that units carry between two points:
   seventeen points each, the middle ones displaced at random by
   func_800708FC (midpoint displacement) and blended from one shape to the
   next with the GTE's interpolation (func_80070A04), then drawn as
   textured strips (func_80070C94). */
#ifndef OBJ_5DD08_H
#define OBJ_5DD08_H

#include "common.h"
#include "psyq/libgte.h"
#include "game/globals.h"
#include "game/list.h"
#include "game/stack.h"

/* One jagged line of the pool. */
typedef struct UnkStruct_801DFA34 {
    /* 0x000 */ UnkStruct_80055930 unk0;  /* in the pool's unkF00 or unkF04 list */
    /* 0x008 */ SVECTOR unk8[17];         /* the line drawn, from 0 to 4096 */
    /* 0x090 */ s32 unk90;
    /* 0x094 */ s32 unk94;
    /* 0x098 */ UnkStruct_8005779C unk98; /* the texture's animation */
    /* 0x0AC */ u8 unkAC;                 /* colour (r, g, b) */
    /* 0x0AD */ u8 unkAD;
    /* 0x0AE */ u8 unkAE;
    /* 0x0AF */ u8 unkAF;
    /* 0x0B0 */ SVECTOR unkB0;            /* one end */
    /* 0x0B8 */ SVECTOR unkB8;            /* the other end */
    /* 0x0C0 */ SVECTOR unkC0[17];        /* two shapes, blended from *unk1D0 to *unk1D4 */
    /* 0x148 */ SVECTOR unk148[17];
    /* 0x1D0 */ SVECTOR *unk1D0;
    /* 0x1D4 */ SVECTOR *unk1D4;
    /* 0x1D8 */ s16 unk1D8;               /* the displacement's size */
    /* 0x1DA */ s16 unk1DA;               /* the blend's step, up to unk1DC */
    /* 0x1DC */ s16 unk1DC;               /* steps from one shape to the next */
    /* 0x1DE */ s16 unk1DE;
} UnkStruct_801DFA34;
SIZE_CHECK(UnkStruct_801DFA34, 0x1E0);

/* The pool. */
typedef struct UnkStruct_801DFA34_Pool {
    /* 0x000 */ UnkStruct_801DFA34 unk0[8];
    /* 0xF00 */ UnkStruct_801DFA34 *unkF00; /* in use */
    /* 0xF04 */ UnkStruct_801DFA34 *unkF04; /* free */
} UnkStruct_801DFA34_Pool;
SIZE_CHECK(UnkStruct_801DFA34_Pool, 0xF08);

extern UnkStruct_801DFA34_Pool D_801DFA34;

/* func_80070A04's scratch space, on D_8008EBC4's stack */
typedef struct UnkStruct_80070A04 {
    /* 0x00 */ VECTOR unk0;   /* the blended point */
    /* 0x10 */ SVECTOR unk10; /* from (x and y) */
    /* 0x18 */ SVECTOR unk18; /* to (x and y) */
} UnkStruct_80070A04;
SIZE_CHECK(UnkStruct_80070A04, 0x20);

/* func_80070C94's scratch space (func_80071150's, on D_8008EBC4's stack) */
typedef struct UnkStruct_80070C94 {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ SVECTOR unk14; /* the line's frame: across */
    /* 0x1C */ SVECTOR unk1C; /* up, as long as unk24 */
    /* 0x24 */ SVECTOR unk24; /* along: from one end to the other */
    /* 0x2C */ DVECTOR unk2C; /* a point on the screen */
    /* 0x30 */ DVECTOR unk30; /* its strip's corners: this point's */
    /* 0x34 */ DVECTOR unk34;
    /* 0x38 */ DVECTOR unk38; /* and the last point's */
    /* 0x3C */ DVECTOR unk3C;
    /* 0x40 */ s32 unk40;     /* the point's depth */
    /* 0x44 */ MATRIX unk44;  /* unk14, unk1C and unk24 as columns, one end as the translation */
    /* 0x64 */ MATRIX unk64;  /* only t: the translation it found */
    /* 0x84 */ u8 unk84[4];
    /* 0x88 */ SVECTOR unk88[17]; /* the line's points in the world */
} UnkStruct_80070C94;
SIZE_CHECK(UnkStruct_80070C94, 0x110);

/* the first half (func_8006D75C, each frame) finds what is close to what:
   the units and D924's D_800B77B4's objects listed with their places,
   each list sorted by z (53BF0's func_80063670), then swept */
typedef struct UnkStruct_8006D534_Entry {
    /* 0x0 */ union {
        struct UnkStruct_800219C4 *unit;
        struct UnkStruct_8002A88C *obj;
        struct UnkStruct_8001E154 *obj1E154; /* D_800B8C44's (func_8006EAD8) */
        struct UnkStruct_8001E62C *obj1E62C; /* D_800BA84C's (func_8006FE2C) */
    } unk0;
    /* 0x4 */ s16 unk4; /* z */
    /* 0x6 */ s16 unk6; /* x */
} UnkStruct_8006D534_Entry;
SIZE_CHECK(UnkStruct_8006D534_Entry, 0x8);

/* func_8006D75C's lists, on D_8008EBC4's stack */
typedef struct UnkStruct_8006D75C {
    /* 0x00 */ UnkStruct_8006D534_Entry *unk0; /* the range func_8006D508 sorts */
    /* 0x04 */ UnkStruct_8006D534_Entry *unk4;
    /* 0x08 */ s32 unk8;                       /* the units */
    /* 0x0C */ UnkStruct_8006D534_Entry *unkC;
    /* 0x10 */ UnkStruct_8006D534_Entry *unk10; /* D_800B77B4's objects */
    /* 0x14 */ s32 unk14;
} UnkStruct_8006D75C;
SIZE_CHECK(UnkStruct_8006D75C, 0x18);

/* 3370's .sdata (its owner isn't C yet): where the last of D_800BA84C's
   objects whose owner's unk568 is 1 hit (func_800705E4; 34B68 reads it) */
extern SVECTOR D_801F864C;

/* 3370's .data (its owner isn't C yet): units by unk568 (func_80071150
   carries a line to each), and those lines */
extern struct UnkStruct_800219C4 *D_8009344C[3][4];
extern UnkStruct_801DFA34 *D_8009347C[3][4];

/* 53BF0's (handwritten): the square root of x (0xFFFF from 0xFFFF0000 up) */
s32 func_800634E4(s32 x);

/* 53BF0's (handwritten): sorts start..end by unk4 */
void func_80063670(UnkStruct_8006D534_Entry *start, UnkStruct_8006D534_Entry *end);

/* in address order */
void func_8006D508(UnkStruct_8006D75C *lists);
void func_8006D534(UnkStruct_8006D75C *lists, UnkStruct_8006D534_Entry *entries, s32 n);
void func_8006D5FC(UnkStruct_8006D75C *lists);
void func_8006D6AC(UnkStruct_8006D75C *lists);
void func_8006D75C(void);
void func_8006D814(UnkStruct_8006D75C *lists);
void func_8006D938(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800219C4 *a, struct UnkStruct_800219C4 *b);
void func_8006E590(UnkStruct_8006D75C *lists);
void func_8006E708(struct UnkStruct_800D8DE8 *map, struct UnkStruct_800219C4 *unit, struct UnkStruct_8002A88C *obj);
void func_8006EAD8(UnkStruct_8006D75C *lists);
s32 func_8006EE34(struct UnkStruct_8001E154 *obj, struct UnkStruct_800219C4 *unit);
void func_8006FDB4(struct UnkStruct_800D8DE8 *map);
void func_8006FE2C(UnkStruct_8006D75C *lists);
s32 func_800700F0(struct UnkStruct_8001E62C *obj, struct UnkStruct_800219C4 *unit);
void func_800705E4(struct UnkStruct_800D8DE8 *map);
void func_800706B0(struct UnkStruct_800D8DE8 *map);
void func_800708BC(UnkStruct_801DFA34 *line);
void func_800708C4(UnkStruct_801DFA34 *line);
void func_800708FC(SVECTOR *from, SVECTOR *to, s32 size);
void func_80070A04(UnkStruct_801DFA34 *line);
void func_80070BE0(UnkStruct_801DFA34 *line);
void func_80070C94(UnkStruct_80070C94 *tmp, UnkStruct_801DFA34 *line, struct UnkStruct_80043310 *view);
void func_80071150(struct UnkStruct_800D8DE8 *map, struct UnkStruct_80043310 *view); /* map: unused (259C4 passes it) */
void func_80071A0C(UnkStruct_801DFA34 *line);
void func_80071A4C(UnkStruct_801DFA34 *line, s32 anim);
void func_80071AA8(UnkStruct_801DFA34_Pool *pool);
void func_80071B38(UnkStruct_801DFA34_Pool *pool, UnkStruct_801DFA34 *line);
void func_80071BB4(UnkStruct_801DFA34_Pool *pool, UnkStruct_801DFA34 *line);
void func_80071C30(UnkStruct_801DFA34_Pool *pool);
void func_80071CA0(void);

#endif /* OBJ_5DD08_H */
