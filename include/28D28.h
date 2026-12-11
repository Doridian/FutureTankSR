/* 28D28: the level loader.  A level is read from its .LVL files
   ("\STEEL\LA\LA0A1.LVL;1", "\STEEL\L@\L@$%.LVL;1", the vehicles'
   "\STEEL\VEHICLE\V~~.LVL;1") a chunk at a time into words taken off the
   heap's top (game/heap.h), each chunk tagged and parsed into the level
   (D_800D8DE8) and the level's tables at the heap's bottom; then the
   .TUN file (1C4B8) and the .AI file ("\STEEL\L#\L#$%.AI;1"). */
#ifndef OBJ_28D28_H
#define OBJ_28D28_H

#include "common.h"
#include "game/globals.h"
#include "B9E8.h"
#include "1F950.h"
#include "game/level.h"


/* A chunk of a .LVL file being parsed: where it starts and the next word. */
typedef struct UnkStruct_80038878 {
    /* 0x0 */ u32 *unk0; /* the chunk's first word */
    /* 0x4 */ u8 *unk4;  /* the next byte to parse */
} UnkStruct_80038878;
SIZE_CHECK(UnkStruct_80038878, 0x8);

/* What 28D28 uses of other objects (not C yet). */
typedef struct UnkStruct_8009130C {
    /* 0x00 */ s32 unk0; /* non-zero: the vehicle is loaded already */
    /* 0x04 */ u8 unk4[0x28];
} UnkStruct_8009130C;
SIZE_CHECK(UnkStruct_8009130C, 0x2C);
extern UnkStruct_8009130C D_8009130C[]; /* the vehicles (.data) */
/* The level's use of the heap, in words, by what it holds (.sdata, the
   3370 piece; 8E34's "Memory Usage" and "Level Breakdown" menus show them
   in bytes) */
extern s32 D_801F85E8;
extern s32 D_801F85EC;
extern s32 D_801F85F0;
extern s32 D_801F85F4;
extern s32 D_801F85F8;
extern s32 D_801F85FC;
extern s32 D_801F8600;
extern s32 D_801F8604;
extern s32 D_801F8608;
extern s32 D_801F860C;
extern s32 D_801F8610;
extern s32 D_801F8614;
extern s32 D_801F8618; /* the whole level */
extern s32 D_801F861C;
extern s32 D_801F8620;
extern s32 D_801F8624;
extern s32 D_801F862C;
extern s32 D_801F8630;
extern s32 D_801F8634;
extern s32 D_801F85B0; /* how many images D_801F85A4 has (.sdata, the 3370 piece) */
extern s32 D_801F85D0; /* how many records D_801F85D4 has (.sdata, the 3370 piece) */
extern UnkStruct_801F85A4 *D_801F85A8[2]; /* each player's images (.sdata, the 3370 piece) */
extern struct UnkStruct_801DF20C D_801DF20C; /* (.data) given to func_80062424 */
s32 func_80062424(struct UnkStruct_801DF20C *arg0);                /* 4B16C */

void func_80038528(char *pattern, char *dst, s32 n);
s32 func_800385B8(UnkStruct_800D8DE8 *level, s32 at, s32 percent);
s32 func_80038878(char *name);
s32 func_80038CA8(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size);
s32 func_80038D54(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size);
s32 func_8003AF58(UnkStruct_80038878 *chunk, s32 *size);
s32 func_8003B074(UnkStruct_80038878 *chunk, s32 *size);
s32 func_8003B38C(UnkStruct_80038878 *chunk, s32 *size);
s32 func_8003BB30(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size);
s32 func_8003C588(s32 arg0);
s32 func_8003C5EC(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size);
s32 func_8003D178(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size);

#endif /* OBJ_28D28_H */
