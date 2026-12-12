/* A model: a tree of parts, each with its points and its faces.  28D28's
   func_8003D178 reads a .LVL file's vehicles' models into it (33060's
   D_80091304[kind].unk8); 34B68 draws them, and D_800926FC's (.data, the
   3370 piece). */
#ifndef GAME_MODEL_H
#define GAME_MODEL_H

#include "common.h"
#include "psyq/libgte.h"

/* a face of four points (a quad) */
typedef struct UnkStruct_8003D178_1C {
    /* 0x00 */ s16 unk0;    /* its image (D_801F85A4's: 34B68) */
    /* 0x02 */ s16 unk2[4]; /* its corners: indices into the part's unk18 */
    /* 0x0A */ u8 unkA[4];  /* added to the image's u, per corner */
    /* 0x0E */ u8 unkE[4];  /* added to the image's v */
    /* 0x12 */ u8 unk12[2];
} UnkStruct_8003D178_1C;
SIZE_CHECK(UnkStruct_8003D178_1C, 0x14);

/* a face of three points (a triangle) */
typedef struct UnkStruct_8003D178_20 {
    /* 0x00 */ s16 unk0;    /* its image */
    /* 0x02 */ s16 unk2[3]; /* its corners: indices into the part's unk18 */
    /* 0x08 */ u8 unk8[3];  /* added to the image's u, per corner */
    /* 0x0B */ u8 unkB[3];  /* added to the image's v */
    /* 0x0E */ u8 unkE[2];
} UnkStruct_8003D178_20;
SIZE_CHECK(UnkStruct_8003D178_20, 0x10);

/* a part of a model */
typedef struct UnkStruct_8003D178 {
    /* 0x00 */ struct UnkStruct_8003D178 *unk0; /* the next part at its depth */
    /* 0x04 */ struct UnkStruct_8003D178 *unk4; /* its first child */
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s16 unk10;                       /* how many unk18 */
    /* 0x12 */ s16 unk12;                       /* how many unk1C */
    /* 0x14 */ s16 unk14;                       /* how many unk20 */
    /* 0x16 */ s16 unk16;                       /* 9: it and what follows drawn with the one image (34B68) */
    /* 0x18 */ SVECTOR *unk18;                  /* its points */
    /* 0x1C */ UnkStruct_8003D178_1C *unk1C;    /* its quads */
    /* 0x20 */ UnkStruct_8003D178_20 *unk20;    /* its triangles */
} UnkStruct_8003D178;
SIZE_CHECK(UnkStruct_8003D178, 0x24);

#endif /* GAME_MODEL_H */
