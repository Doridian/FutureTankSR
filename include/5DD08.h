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

/* A node of 46130's doubly linked lists (46130 isn't C yet: its
   func_80055930 clears one, func_800559D0 links its second argument
   before its first, func_80055AF8 unlinks one). */
typedef struct UnkStruct_80055930 {
    /* 0x0 */ struct UnkStruct_80055930 *unk0; /* the next node */
    /* 0x4 */ struct UnkStruct_80055930 *unk4; /* the previous node */
} UnkStruct_80055930;
SIZE_CHECK(UnkStruct_80055930, 0x8);

/* An entry of D_80102C9C (an animation's frames, 46130's and 28D28's). */
typedef struct UnkStruct_80102C9C {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s16 *unkC; /* each frame's index into D_801F85A4 */
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
} UnkStruct_80102C9C;
SIZE_CHECK(UnkStruct_80102C9C, 0x18);

/* An animation's state (46130's func_8005779C starts one, its
   func_800577DC and func_8005782C move it between 46130's lists). */
typedef struct UnkStruct_8005779C {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ UnkStruct_80102C9C *unk8; /* which animation (D_80102C9C) */
    /* 0x0C */ s16 unkC;                 /* the frame */
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s32 unk10;                /* D_801F8538 when it started */
} UnkStruct_8005779C;
SIZE_CHECK(UnkStruct_8005779C, 0x14);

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

/* Others' (not C yet), declared here until their owners are. */
/* 3370's .data: a stack of words beside the CPU's, D_8008EBC4.  A
   function takes its scratch space off the top (D_8008EBC4[unk0], growing
   down) and gives it back by restoring unk0; func_800633F0 (53BF0,
   handwritten) runs a function with $sp moved onto it.  unk4 is taken
   from the bottom up. */
typedef struct UnkStruct_8008EBC8 {
    /* 0x0 */ s32 unk0; /* the top: index into D_8008EBC4 */
    /* 0x4 */ s32 unk4; /* the bottom: index into D_8008EBC4 */
} UnkStruct_8008EBC8;
SIZE_CHECK(UnkStruct_8008EBC8, 0x8);
extern s32 *D_8008EBC4;
extern UnkStruct_8008EBC8 D_8008EBC8;

/* 46130: its lists and animations */
void func_80055930(UnkStruct_80055930 *node);
void func_800559D0(UnkStruct_80055930 *at, UnkStruct_80055930 *node);
void func_80055AF8(UnkStruct_80055930 *node);
void func_8005779C(UnkStruct_8005779C *anim);
void func_800577DC(UnkStruct_8005779C *anim);
void func_8005782C(UnkStruct_8005779C *anim);
extern UnkStruct_80102C9C D_80102C9C[];
/* .sdata, not 5DD08's (us 0x801F8538) */
extern s32 D_801F8538;

/* func_80070A04's scratch space, on D_8008EBC4's stack */
typedef struct UnkStruct_80070A04 {
    /* 0x00 */ VECTOR unk0;   /* the blended point */
    /* 0x10 */ SVECTOR unk10; /* from (x and y) */
    /* 0x18 */ SVECTOR unk18; /* to (x and y) */
} UnkStruct_80070A04;
SIZE_CHECK(UnkStruct_80070A04, 0x20);

/* in address order */
void func_800708BC(UnkStruct_801DFA34 *line);
void func_800708C4(UnkStruct_801DFA34 *line);
void func_800708FC(SVECTOR *from, SVECTOR *to, s32 size);
void func_80070A04(UnkStruct_801DFA34 *line);
void func_80070BE0(UnkStruct_801DFA34 *line);
void func_80071A0C(UnkStruct_801DFA34 *line);
void func_80071A4C(UnkStruct_801DFA34 *line, s32 anim);
void func_80071AA8(UnkStruct_801DFA34_Pool *pool);
void func_80071B38(UnkStruct_801DFA34_Pool *pool, UnkStruct_801DFA34 *line);
void func_80071BB4(UnkStruct_801DFA34_Pool *pool, UnkStruct_801DFA34 *line);
void func_80071C30(UnkStruct_801DFA34_Pool *pool);
void func_80071CA0(void);

#endif /* OBJ_5DD08_H */
