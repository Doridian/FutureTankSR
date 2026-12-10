/* 28D28: the level loader.  A level is read from its .LVL files
   ("\STEEL\LA\LA0A1.LVL;1", "\STEEL\L@\L@$%.LVL;1", the vehicles'
   "\STEEL\VEHICLE\V~~.LVL;1") a chunk at a time into words taken off the
   heap's top (game/heap.h), each chunk tagged and parsed into the level
   (D_800D8DE8) and the level's tables at the heap's bottom; then the
   .TUN file (1C4B8) and the .AI file ("\STEEL\L#\L#$%.AI;1"). */
#ifndef OBJ_28D28_H
#define OBJ_28D28_H

#include "common.h"

/* The level (.data, the 3370 piece: 0x800D8DE8 on, at least 0x286BC bytes;
   used by many objects).  Only what 28D28's C so far touches is a field;
   the rest isn't known yet. */
typedef struct UnkStruct_800D8DE8 {
    /* 0x00000 */ u8 unk0[0xC];
    /* 0x0000C */ s32 unkC;     /* the heap's bottom when the level started loading */
    /* 0x00010 */ u8 unk10[4];
    /* 0x00014 */ char unk14[4]; /* the last chunk's tag (func_80038CA8) */
    /* 0x00018 */ char unk18;    /* its terminator */
    /* 0x00019 */ u8 unk19[0x286BC - 0x19];
} UnkStruct_800D8DE8;
SIZE_CHECK(UnkStruct_800D8DE8, 0x286BC);

extern UnkStruct_800D8DE8 D_800D8DE8;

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
extern s32 D_801F8514[];                /* the level's vehicles, by number (.sdata) */
extern s32 D_801F857C;                  /* the vehicle being loaded (.sdata) */
extern s32 D_801F85EC;                  /* heap words: the time spent... measured as heap use (.sdata) */
extern s32 D_801F8618;
extern s32 D_801F861C;
extern s32 D_801F8634;
extern struct UnkStruct_801DF20C D_801DF20C; /* (.data) given to func_80062424 */
extern struct UnkStruct_800D82D8 D_800D82D8; /* (.data) given to func_80033094 with the .AI file's name */
extern struct UnkStruct_80085CE8 D_80085CE8; /* (.data) given to func_8001C3DC */
s32 func_8001C3DC(struct UnkStruct_80085CE8 *arg0);                /* B9E8 */
void func_80033094(struct UnkStruct_800D82D8 *arg0, char *name);   /* 259C4 */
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
