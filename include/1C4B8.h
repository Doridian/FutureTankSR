/* 1C4B8: a level's .TUN file ("\STEEL\L#\L-_%.TUN;1") read into the
   level's tables (func_8002BEA0), the file names' patterns filled in
   (func_8002C348, func_8002C43C), and the 15 slots of D_800D62E0 walked. */
#ifndef OBJ_1C4B8_H
#define OBJ_1C4B8_H

#include "common.h"

/* Read whole from the .TUN file (func_8002BEA0 reads 0x42 bytes into it,
   and as many into D_800D6324 after it).  Defined in .data (the 3370
   piece). */
typedef struct UnkStruct_800D62E0 {
    /* 0x00 */ u8 unk0[0x10];  /* slots 1-15: non-zero when in use (func_8002BD2C) */
    /* 0x10 */ u8 unk10[0x10]; /* slots 1-15: func_8002BE10 cycles through those non-zero */
    /* 0x20 */ u8 unk20[0x20];
    /* 0x40 */ u8 unk40;
    /* 0x41 */ u8 unk41;
} UnkStruct_800D62E0;
SIZE_CHECK(UnkStruct_800D62E0, 0x42);

extern UnkStruct_800D62E0 D_800D62E0;
extern UnkStruct_800D62E0 D_800D6324;

/* The rest of what func_8002BEA0 reads from the .TUN file, whole, in .data
   (the 3370 piece); their layouts aren't known yet, so their types are
   declared, not defined (the size read into each in the comment). */
extern struct UnkStruct_8008EE4C D_8008EE4C; /* 0x84 */
extern struct UnkStruct_800D1F5C D_800D1F5C; /* 0x18C */
extern struct UnkStruct_800D20E8 D_800D20E8; /* 0x98 */
extern struct UnkStruct_800D2190 D_800D2190; /* 0xB88 */
extern struct UnkStruct_800D2D18 D_800D2D18; /* 0x248 */
extern struct UnkStruct_800D2F60 D_800D2F60; /* 0x48 */
extern struct UnkStruct_800D2FA8 D_800D2FA8; /* 0x908 */
extern struct UnkStruct_800D38B0 D_800D38B0; /* 0x9D8 */
extern struct UnkStruct_800D4288 D_800D4288; /* 0x340 */
extern struct UnkStruct_800D45C8 D_800D45C8; /* 0x14 */
extern struct UnkStruct_800D45DC D_800D45DC; /* 0x180 */
extern struct UnkStruct_800D475C D_800D475C; /* 0x180 */
extern struct UnkStruct_800D48DC D_800D48DC; /* 0x80 */
extern struct UnkStruct_800D495C D_800D495C; /* 0x156 */
extern struct UnkStruct_800D4AB4 D_800D4AB4; /* 0x120 */
extern struct UnkStruct_800D4BD4 D_800D4BD4; /* 0x50C */
extern struct UnkStruct_800D50E0 D_800D50E0; /* 0x1200 */

/* four tables of D_801F8878 words each, taken off the heap's bottom by
   func_8002BEA0 (.data, the 3370 piece) */
extern s32 *D_800D2180[4];

/* 0xE3 makes func_8002BCB8 and func_8002BCFC true (.data) */
extern s16 D_801014CE;

/* .sdata, the 3370 piece, reached with lui (externs) */
extern s32 D_801F8544; /* set to 7 by func_8002C31C */
extern s32 D_801F8568; /* with D_800D62E0.unk40, func_8002BCB8 */
extern s32 D_801F856C; /* non-zero: the slot walkers answer a fixed slot */
/* what the file names' pattern characters stand for (func_8002C348) */
extern s32 D_801F8560; /* '{' */
extern s32 D_801F8578; /* '%' */
extern s32 D_801F8580; /* '@' */
extern s32 D_801F8584; /* '$' */
extern s32 D_801F8588; /* '#' */
extern s32 D_801F858C; /* '^' */

s32 func_8002BCB8(UnkStruct_800D62E0 *slots);
s32 func_8002BCFC(UnkStruct_800D62E0 *slots);
s32 func_8002BD2C(UnkStruct_800D62E0 *slots);
s32 func_8002BD74(UnkStruct_800D62E0 *slots, s32 slot);
s32 func_8002BDC8(void);
s32 func_8002BE10(UnkStruct_800D62E0 *slots);
s32 func_8002BEA0(s32 at, s32 percent);
void func_8002C31C(void);
void func_8002C330(void);
void func_8002C338(void);
void func_8002C340(void);
void func_8002C348(char *pattern, char *dst);
void func_8002C43C(char *pattern, char *dst, s32 at, s32 dollar, s32 percent);

#endif /* OBJ_1C4B8_H */
