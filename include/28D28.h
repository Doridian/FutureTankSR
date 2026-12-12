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
#include "33060.h"
#include "game/model.h"


/* A chunk of a .LVL file being parsed: where it starts and the next word. */
typedef struct UnkStruct_80038878 {
    /* 0x0 */ u32 *unk0; /* the chunk's first word */
    /* 0x4 */ u8 *unk4;  /* the next byte to parse */
} UnkStruct_80038878;
SIZE_CHECK(UnkStruct_80038878, 0x8);

/* Halfwords of the level header that func_80038D54 reads into a local and
   doesn't use (the frame has them). */
typedef struct UnkStruct_80038D54 {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4[3];
    /* 0x0A */ s16 unkA[3];
    /* 0x10 */ s16 unk10[3];
    /* 0x16 */ s16 unk16[3];
} UnkStruct_80038D54;
SIZE_CHECK(UnkStruct_80038D54, 0x1C);

/* What 28D28 uses of other objects (not C yet). */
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
extern s32 D_801F85E0; /* the cells along x and z (3370's .sdata) */
extern s32 D_801F85E4;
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
/* the fonts' files, for D_80085CDC, D_80085CD0 and D_80085CC4 (.data, the
   3370 piece) */
extern struct UnkStruct_800625A0 D_801DF4C8;
extern struct UnkStruct_800625A0 D_801DF5DC;
extern struct UnkStruct_800625A0 D_801DF6F0;
s32 func_80062424(struct UnkStruct_801DF20C *forms, s32 which);   /* 4B16C */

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
