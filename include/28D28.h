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


/* A chunk of a .LVL file being parsed: where it starts and the next word. */
typedef struct UnkStruct_80038878 {
    /* 0x0 */ u32 *unk0; /* the chunk's first word */
    /* 0x4 */ u8 *unk4;  /* the next byte to parse */
} UnkStruct_80038878;
SIZE_CHECK(UnkStruct_80038878, 0x8);

/* A part of a model (a vehicle's, 28D28's func_8003D178): its vertices
   and faces, its next sibling and its first child. */
typedef struct UnkStruct_8003D178_1C { /* a face of four vertices */
    /* 0x00 */ u16 unk0;
    /* 0x02 */ u16 unk2[4]; /* its vertices, indices into unk18 */
    /* 0x0A */ u8 unkA[4];  /* their u */
    /* 0x0E */ u8 unkE[4];  /* their v */
    /* 0x12 */ u8 unk12[2];
} UnkStruct_8003D178_1C;
SIZE_CHECK(UnkStruct_8003D178_1C, 0x14);

typedef struct UnkStruct_8003D178_20 { /* a face of three vertices */
    /* 0x00 */ u16 unk0;
    /* 0x02 */ u16 unk2[3]; /* its vertices, indices into unk18 */
    /* 0x08 */ u8 unk8[3];  /* their u */
    /* 0x0B */ u8 unkB[3];  /* their v */
    /* 0x0E */ u8 unkE[2];
} UnkStruct_8003D178_20;
SIZE_CHECK(UnkStruct_8003D178_20, 0x10);

typedef struct UnkStruct_8003D178_18 { /* a vertex */
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s16 unk4;
    /* 0x6 */ u8 unk6[2];
} UnkStruct_8003D178_18;
SIZE_CHECK(UnkStruct_8003D178_18, 0x8);

typedef struct UnkStruct_8003D178 {
    /* 0x00 */ struct UnkStruct_8003D178 *unk0; /* the next part at its depth */
    /* 0x04 */ struct UnkStruct_8003D178 *unk4; /* its first child */
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s16 unk10; /* how many unk18 */
    /* 0x12 */ s16 unk12; /* how many unk1C */
    /* 0x14 */ s16 unk14; /* how many unk20 */
    /* 0x16 */ s16 unk16;
    /* 0x18 */ UnkStruct_8003D178_18 *unk18;
    /* 0x1C */ UnkStruct_8003D178_1C *unk1C;
    /* 0x20 */ UnkStruct_8003D178_20 *unk20;
} UnkStruct_8003D178;
SIZE_CHECK(UnkStruct_8003D178, 0x24);

/* One of D_800927FC's records (28D28's func_8003D178) */
typedef struct UnkStruct_800927FC_28 {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s16 unk4;
    /* 0x6 */ u8 unk6[2];
    /* 0x8 */ s16 unk8;
    /* 0xA */ s16 unkA;
    /* 0xC */ s16 unkC;
    /* 0xE */ u8 unkE[2];
} UnkStruct_800927FC_28;
SIZE_CHECK(UnkStruct_800927FC_28, 0x10);

/* A kind of thing a .LVL file describes after the vehicles (D_800927FC,
   .data, the 3370 piece; 28D28's func_8003D178 fills it) */
typedef struct UnkStruct_800927FC {
    /* 0x00 */ s16 unk0; /* its own index once loaded, 0x48 before */
    /* 0x02 */ s16 unk2; /* how many unk28 */
    /* 0x04 */ s32 unk4; /* a sound (func_8003C588's), 0x11 before */
    /* four points of three halfwords each, read first, third, second, fourth */
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ u8 unk1E[2];
    /* 0x20 */ s16 unk20;
    /* 0x22 */ s16 unk22;
    /* 0x24 */ s16 unk24;
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ UnkStruct_800927FC_28 *unk28;
} UnkStruct_800927FC;
SIZE_CHECK(UnkStruct_800927FC, 0x2C);
extern UnkStruct_800927FC D_800927FC[0x48];

/* What a .LVL file's cells point at (UnkStruct_800D8DE8_5F8's unk10),
   by the kind 28D28's func_8003C5EC reads for each */
typedef struct UnkStruct_8003C5EC_2 {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u8 unkC[8];
} UnkStruct_8003C5EC_2;
SIZE_CHECK(UnkStruct_8003C5EC_2, 0x14);

typedef struct UnkStruct_8003C5EC_4 {
    /* 0x0 */ s16 unk0; /* x */
    /* 0x2 */ s16 unk2; /* y, over the ground's height there */
    /* 0x4 */ s16 unk4; /* z */
    /* 0x6 */ u8 unk6[2];
    /* 0x8 */ s32 unk8;
} UnkStruct_8003C5EC_4;
SIZE_CHECK(UnkStruct_8003C5EC_4, 0xC);

typedef struct UnkStruct_8003C5EC_5 {
    /* 0x00 */ s16 unk0; /* x */
    /* 0x02 */ s16 unk2; /* y, over the ground's height there */
    /* 0x04 */ s16 unk4; /* z */
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s32 unk10;
} UnkStruct_8003C5EC_5;
SIZE_CHECK(UnkStruct_8003C5EC_5, 0x14);

/* 32 of them, linked, at UnkStruct_800D8DE8's unk5EC */
typedef struct UnkStruct_800D8DE8_5EC {
    /* 0x00 */ struct UnkStruct_800D8DE8_5EC *unk0; /* the next */
    /* 0x04 */ u8 unk4[0x10];
} UnkStruct_800D8DE8_5EC;
SIZE_CHECK(UnkStruct_800D8DE8_5EC, 0x14);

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
