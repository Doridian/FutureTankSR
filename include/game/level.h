/* The level: D_800D8DE8, in .data (the 3370 piece, 0x800D8DE8 on, at least
   0x286BC bytes; its owner isn't C yet).  28D28 loads it from the .LVL
   files; 3370 passes &D_800D8DE8 to 34B68's HUD functions as their first
   argument; 2E710 measures the ground's height on its cells.  The asm's
   labels D_800D93E0 (the cells), D_801013E0 (after them) and D_80101484..
   are inside it.  Used by 3370, 8E34, D924, 259C4, 28D28, 2E710, 33060,
   34B68, 4B16C, 53F38 and 5DD08.
   Only the fields some object's C touches are fields; the rest isn't known
   yet. */
#ifndef GAME_LEVEL_H
#define GAME_LEVEL_H

#include "common.h"
#include "psyq/libgpu.h"
#include "53F38.h" /* the ground's patches and their pools, which the level holds */

/* What stands on a cell of kind 0x1000 (2E710): 28D28's func_8003C5EC reads
   it (its kind 2); 1F950 frees it to the level's free list (unk5EC), as
   kind 0x5000's */
typedef struct UnkStruct_8003E0FC {
    /* 0x00 */ s16 unk0; /* its top */
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8; /* passed to func_8003EC44 */
    /* 0x0A */ s16 unkA; /* an id: an index into D_800D8DE8.unk5C8, or negative (2E710's
                            func_8003F7B0); 259C4's func_80038300 sends the things with the
                            level's unk5E0 a message */
    /* 0x0C */ u8 unkC[8];
} UnkStruct_8003E0FC;
SIZE_CHECK(UnkStruct_8003E0FC, 0x14);

/* What stands on a cell of kind 0x2000 */
typedef struct UnkStruct_8003E0FC_2000 {
    /* 0x0 */ u8 unk0; /* how far below the ground's height (in 256ths) */
} UnkStruct_8003E0FC_2000;
SIZE_CHECK(UnkStruct_8003E0FC_2000, 0x1);

/* A cell's layers, which 53F38 draws over its ground: unk0 of them, each
   with an image (D_801F85D4's index) per brightness */
/* One layer of a cell: its images, one per D_800D8DE8.unk58 */
typedef struct UnkStruct_80064E7C_4 {
    /* 0x0 */ s16 unk0[4];
} UnkStruct_80064E7C_4;
SIZE_CHECK(UnkStruct_80064E7C_4, 0x8);
typedef struct UnkStruct_80064E7C {
    /* 0x0 */ u8 unk0;       /* how many */
    /* 0x1 */ u8 unk1;
    /* 0x2 */ s16 unk2;      /* three bits a layer, the first's lowest */
    /* 0x4 */ UnkStruct_80064E7C_4 unk4[0]; /* [unk0]: the layers (28D28's func_8003C5EC fills them) */
} UnkStruct_80064E7C;
SIZE_CHECK(UnkStruct_80064E7C, 0x4);

/* A thing on a cell of kind 0x4000: a kind of D_800927FC's, drawn as its
   sprites (34B68's func_8004F540); 28D28's func_8003C5EC reads it (its
   kind 4) */
typedef struct UnkStruct_8003F498 {
    /* 0x0 */ SVECTOR unk0; /* where (vy over the ground's height there until
                               28D28 adds it) */
    /* 0x8 */ s32 unk8;     /* its kind: index into D_800927FC and 1C4B8's
                               D_800D2D18 */
} UnkStruct_8003F498;
SIZE_CHECK(UnkStruct_8003F498, 0xC);

/* What stands on a cell of kind 0x5000: 28D28's func_8003C5EC reads it (its
   kind 5), 1F950's func_80030C94 puts one there, off the level's free list
   (D_800D8DE8.unk5EC), where kind 0x1000's go back too (func_80030AE4).
   Starts as UnkStruct_8003F498 does. */
typedef struct UnkStruct_80030C94 {
    /* 0x00 */ union {
        struct UnkStruct_80030C94 *next; /* while free */
        SVECTOR pos;                     /* where (vx, vy, vz) */
    } unk0;
    /* 0x08 */ SVECTOR unk8; /* its angles (1F950's func_800313F8 turns by vx and vy) */
    /* 0x10 */ s32 unk10;    /* its kind: index into 1C4B8's D_800D2190, and into D_80091304 (34B68) */
} UnkStruct_80030C94;
SIZE_CHECK(UnkStruct_80030C94, 0x14);

/* one of a kind of thing's sprites */
typedef struct UnkStruct_800927FC_28 {
    /* 0x0 */ SVECTOR unk0; /* where, from the thing */
    /* 0x8 */ s16 unk8;     /* half its width */
    /* 0xA */ s16 unkA;     /* half its height */
    /* 0xC */ s16 unkC;     /* its image (D_801F85A4's) */
    /* 0xE */ u8 unkE[2];
} UnkStruct_800927FC_28;
SIZE_CHECK(UnkStruct_800927FC_28, 0x10);

/* A kind of thing a .LVL file describes after the vehicles (D_800927FC,
   .data, the 3370 piece; 28D28's func_8003D178 fills it, 34B68 draws its sprites) */
typedef struct UnkStruct_800927FC {
    /* 0x00 */ s16 unk0; /* its own index once loaded, 0x48 before */
    /* 0x02 */ s16 unk2; /* how many unk28 */
    /* 0x04 */ s32 unk4; /* a sound (func_8003C588's), 0x11 before */
    /* four points of three halfwords each, read first, third, second, fourth */
    /* 0x08 */ SVECTOR unk8;
    /* 0x10 */ SVECTOR unk10;
    /* 0x18 */ SVECTOR unk18;
    /* 0x20 */ SVECTOR unk20;
    /* 0x28 */ UnkStruct_800927FC_28 *unk28;
} UnkStruct_800927FC;
SIZE_CHECK(UnkStruct_800927FC, 0x2C);

extern UnkStruct_800927FC D_800927FC[];

/* What stands on a cell of kind 0x3000 */
typedef struct UnkStruct_8003E4F8 {
    /* 0x0 */ s16 unk0; /* index into D_801F85D4 */
    /* 0x2 */ u8 unk2;  /* passed to func_8003EC44 */
    /* 0x3 */ u8 unk3;  /* flags: 2, 4 */
    /* 0x4 */ s32 unk4; /* a sound, played when unk0 moves on (2E710's func_8003F0BC) */
} UnkStruct_8003E4F8;
SIZE_CHECK(UnkStruct_8003E4F8, 0x8);

/* A cell of the ground's grid, 256 units square (2E710; D924 tests what
   stands on it) */
typedef struct UnkStruct_800D8DE8_5F8 {
    /* 0x00 */ u16 unk0; /* & 0x7000: what stands on it (unk10) */
    /* 0x02 */ u16 unk2; /* a nibble per quarter (x half << 3 | z half << 2) */
    /* 0x04 */ s16 unk4; /* index into D_801F85D4 */
    /* 0x06 */ s16 unk6; /* the height at its corner (the lowest x and z) */
    /* 0x08 */ s16 unk8; /* the height at its centre */
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;  /* its distance from the camera, in 64ths (259C4's func_800352C0) */
    /* 0x0C */ s16 unkC; /* flags (53F38): 0xF the quarters with layers to draw, 0x1000 a
                            flat patch to make, 0x20/0x100/0x810/0x80 a patch kept */
    /* 0x0E */ u8 unkE;  /* the CLUT of D_801F85A4's images the things on it (34B68)
                             and its layers (53F38) are drawn with, 0-15 from its distance */
    /* 0x0F */ u8 unkF;  /* how far its brightness goes toward 0x80 (or 0), in 128ths
                             (34B68; 53F38 its layers') */
    /* 0x10 */ union {
        UnkStruct_8003E0FC *unk1000;
        UnkStruct_8003E0FC_2000 *unk2000;
        UnkStruct_8003E4F8 *unk3000;
        UnkStruct_8003F498 *unk4000; /* kind 0x4000 (also how 28D28 reaches 0x5000's start) */
        UnkStruct_80030C94 *unk5000; /* kind 0x5000; 0x1000's too, freed (1F950) */
        UnkStruct_80064E7C *unk53F38; /* its layers (53F38) */
    } unk10;
} UnkStruct_800D8DE8_5F8;
SIZE_CHECK(UnkStruct_800D8DE8_5F8, 0x14);

/* A CLUT kept in RAM: its colours and where it is in VRAM (28D28's
   func_8003BB30 reads them back with StoreImage) */
typedef struct UnkStruct_800D8DE8_158 {
    /* 0x000 */ u16 unk0[256];
    /* 0x200 */ u16 unk200; /* x */
    /* 0x202 */ u16 unk202; /* y */
    /* 0x204 */ s32 unk204; /* how many colours */
} UnkStruct_800D8DE8_158;
SIZE_CHECK(UnkStruct_800D8DE8_158, 0x208);

/* One of D_80101484.unk1C: a place (1F950). */
typedef struct UnkStruct_801014A0 {
    /* 0x0 */ SVECTOR unk0; /* where (34B68's radar passes it whole) */
    /* 0x8 */ s16 unk8; /* its id, which the scripts name it by */
    /* 0xA */ s16 unkA; /* set and cleared by the scripts */
} UnkStruct_801014A0;
SIZE_CHECK(UnkStruct_801014A0, 0xC);

/* The level's units and things the scripts name by id: D_80101484, at
   D_800D8DE8 + 0x2869C (the level's unk2869C, below).  1F950 reaches it
   whole; D924 through labels of its own for its parts: D_8010148C (unk8),
   D_80101498 (unk14), D_8010149C (unk18), D_80101490 (unkC). */
typedef struct UnkStruct_80101484 {
    /* 0x00 */ struct UnkStruct_800219C4 *unk0[2]; /* the players' units, D_801F8578 of them */
    /* 0x08 */ s32 unk8;  /* how many unk14 */
    /* 0x0C */ s32 unkC;  /* how many unk18 */
    /* 0x10 */ s32 unk10; /* how many unk1C */
    /* 0x14 */ struct UnkStruct_8001D7C4 *unk14; /* the spawn points, the paths (game/unit.h) */
    /* 0x18 */ struct UnkStruct_8001DB40 *unk18; /* (include/D924.h) */
    /* 0x1C */ UnkStruct_801014A0 *unk1C;         /* the places */
} UnkStruct_80101484;
SIZE_CHECK(UnkStruct_80101484, 0x20);

typedef struct UnkStruct_800D8DE8 {
    /* 0x00000 */ u8 unk0[4];
    /* 0x00004 */ s16 unk4[2];    /* a player's texture page, an index into 28D28's tables (func_8003AF58) */
    /* 0x00008 */ s16 unk8[2];    /* 0: the player's page loaded 0x80 lower in VRAM (func_8003AF58) */
    /* 0x0000C */ s32 unkC;       /* the heap's bottom when the level started loading (28D28) */
    /* 0x00010 */ s32 unk10;      /* the heap's bottom (D_80103050) while the level is played (259C4) */
    /* 0x00014 */ char unk14[4];  /* the last chunk's tag (28D28's func_80038CA8) */
    /* 0x00018 */ char unk18;     /* its terminator */
    /* 0x00019 */ u8 unk19[3];
    /* 0x0001C */ u16 unk1C;      /* the largest x (33060) */
    /* 0x0001E */ u16 unk1E;      /* the largest z */
    /* 0x00020 */ s16 unk20;      /* the highest of the cells' heights (28D28's func_8003C5EC) */
    /* 0x00022 */ s16 unk22;      /* the lowest */
    /* 0x00024 */ s16 unk24;      /* an image (D_801F85A4), or negative: unk26 and unk2C say where it is in VRAM */
    /* 0x00026 */ s16 unk26;      /* its CLUT's x and y */
    /* 0x00028 */ s16 unk28;
    /* 0x0002A */ u8 unk2A[2];
    /* 0x0002C */ RECT unk2C;     /* its pixels (28D28's func_8003BB30) */
    /* 0x00034 */ u32 *unk34;     /* its pixels, loaded into VRAM at unk2C (34B68) */
    /* 0x00038 */ s16 unk38;      /* (the level header, 28D28's func_80038D54) */
    /* 0x0003A */ u8 unk3A[2];
    /* 0x0003C */ CVECTOR unk3C;   /* the sky's colour above its images (34B68); the colour the
                                      CLUTs fade to (28D28's func_8003B38C) */
    /* 0x00040 */ s32 unk40;       /* non-zero: the things' brightness goes toward 0, else 0x80
                                      (34B68), as the cells' layers' (53F38); unk3C is black, the
                                      CLUTs don't fade (28D28) */
    /* 0x00044 */ s32 unk44;       /* where the cells' fog starts, in percent of how far is seen (259C4) */
    /* 0x00048 */ s32 unk48;      /* (the level header) */
    /* 0x0004C */ s32 unk4C;      /* (the level header) */
    /* 0x00050 */ s32 unk50;      /* non-zero: 2E710's func_8003EF94 does nothing */
    /* 0x00054 */ s32 unk54;      /* (the level header) */
    /* 0x00058 */ s16 unk58[6];   /* a brightness per layer of a cell (53F38) */
    /* 0x00064 */ u16 unk64[6];   /* a brightness per side of a thing on a cell (34B68's func_80044F7C):
                                     the header's unk58, the last two the mean of the second and third */
    /* 0x00070 */ s16 unk70[16];  /* images (D_801F85A4) the menus draw, or negative (4B16C); a
                                     form's pictures index on into unk90.  The level header has
                                     0x35 images in a row from here to unkDA (28D28's
                                     func_80038D54 reads them as unk70[0..0x34]) */
    /* 0x00090 */ s16 unk90[3];   /* images (D_801F85A4), or negative; unk5AC says where they are in VRAM */
    /* 0x00096 */ s16 unk96;       /* an image: an empty memory card slot (4B16C) */
    /* 0x00098 */ s16 unk98[17]; /* images of the level header's row (unk70's note) */
    /* 0x000BA */ s16 unkBA;      /* an image (D_801F85A4), or negative; unk5A4 says where it is in VRAM;
                                     its columns are the memory card's slots, its rows an animation (4B16C) */
    /* 0x000BC */ s16 unkBC;       /* the map's image (D_801F85A4), shown when D_801F8580 is set (4B16C) */
    /* 0x000BE */ s16 unkBE;       /* the radar's images (D_801F85A4), or negative (34B68's
                                      func_80054820): its shields' quad, */
    /* 0x000C0 */ s16 unkC0;       /* its frame, */
    /* 0x000C2 */ s16 unkC2;       /* its arrow (CLUT 1 or 2: whose radar), */
    /* 0x000C4 */ s16 unkC4;       /* its ring, turned by the heading */
    /* 0x000C6 */ s16 unkC6;       /* an image of D_801F85A4, centred on the screen (34B68) */
    /* 0x000C8 */ s16 unkC8;       /* an image of D_801F85A4, on a unit's unk558's spot (34B68) */
    /* 0x000CA */ s16 unkCA[8];  /* images of the level header's row (unk70's note) */
    /* 0x000DA */ s16 unkDA[18][3]; /* images of D_801F85A4, one row per 1C4B8's D_800D1F5C.unk0
                                      (34B68) */
    /* 0x00146 */ s16 unk146[8];   /* the radar's arrow, an image per eighth of a turn (34B68) */
    /* 0x00156 */ u8 unk156[2];
    /* 0x00158 */ UnkStruct_800D8DE8_158 unk158[2]; /* two CLUTs, kept (28D28's func_8003BB30) */
    /* 0x00568 */ s16 unk568[15][2]; /* places in VRAM (x, y), when unkBA isn't negative */
    /* 0x005A4 */ s16 unk5A4[2];  /* where unkBA's image is in VRAM (x, y) */
    /* 0x005A8 */ s16 unk5A8[2];  /* a place in VRAM (x, y), when unk90[0] isn't negative */
    /* 0x005AC */ s16 unk5AC[3][2]; /* where unk90's images are in VRAM (x, y) */
    /* 0x005B8 */ s16 unk5B8[2];  /* (the level header) where each player starts: x (3370's func_80012D50) */
    /* 0x005BC */ s16 unk5BC[2];  /* z */
    /* 0x005C0 */ s16 unk5C0[2];
    /* 0x005C4 */ s32 unk5C4;     /* how many unk5C8 */
    /* 0x005C8 */ s32 *unk5C8;    /* counts the cells of kind 0x1000 with each id (their unkA);
                                     2E710's func_8003F7B0 takes from them */
    /* a wave spreading out from unk5E4, every unk5D4 frames (259C4's func_80038300), once one
       of unk5C8 has run out (2E710's func_8003F7B0) */
    /* 0x005CC */ s32 unk5CC;     /* non-zero while it spreads */
    /* 0x005D0 */ s32 unk5D0;     /* how far it has reached */
    /* 0x005D4 */ s32 unk5D4;     /* frames between steps */
    /* 0x005D8 */ s32 unk5D8;     /* the next step's frame (D_801F8538's) */
    /* 0x005DC */ s32 unk5DC;     /* how much further each step */
    /* 0x005E0 */ s32 unk5E0;     /* the id of the things it reaches: which of unk5C8 ran out */
    /* 0x005E4 */ SVECTOR unk5E4; /* where it starts */
    /* 0x005EC */ UnkStruct_80030C94 *unk5EC; /* the free list of what stands on cells, 32
                                                       of them, linked (28D28's func_8003C5EC; 1F950) */
    /* 0x005F0 */ u16 unk5F0;     /* cells along x (2E710) */
    /* 0x005F2 */ u16 unk5F2;     /* a mask of x (34B68) */
    /* 0x005F4 */ u16 unk5F4;     /* cells along z */
    /* 0x005F6 */ u16 unk5F6;     /* a mask of z (34B68) */
    /* 0x005F8 */ UnkStruct_800D8DE8_5F8 unk5F8[64][128]; /* the ground's cells, [x][z] */
    /* 0x285F8 */ UnkStruct_80063C64 unk285F8; /* the ground's primitive pools (53F38) */
    /* each player's patches being drawn (53F38) */
    /* 0x2863C */ UnkStruct_80063D24 *unk2863C[2];
    /* 0x28644 */ UnkStruct_80063E60 *unk28644[2];
    /* 0x2864C */ UnkStruct_80063F9C *unk2864C[2];
    /* 0x28654 */ UnkStruct_80063D24 *unk28654[2];
    /* 0x2865C */ UnkStruct_80063E60 *unk2865C[2];
    /* 0x28664 */ UnkStruct_80063F9C *unk28664[2];
    /* 0x2866C */ UnkStruct_80063938 *unk2866C[2]; /* the cells' layers */
    /* 0x28674 */ UnkStruct_800639DC *unk28674[2]; /* the flat patches */
    /* 0x2867C */ s32 unk2867C;   /* the sky's columns, a power of 2 (34B68) */
    /* 0x28680 */ struct UnkStruct_800467B8 *unk28680; /* the sky's columns (include/34B68.h) */
    /* 0x28684 */ s16 unk28684;   /* the sky's dome: how many points, */
    /* 0x28686 */ s16 unk28686;   /* how many quads, */
    /* 0x28688 */ s16 unk28688;   /* how many triangles, */
    /* 0x2868A */ u8 unk2868A[2];
    /* 0x2868C */ SVECTOR *unk2868C; /* its points, */
    /* 0x28690 */ struct UnkStruct_80045D74 *unk28690; /* its quads */
    /* 0x28694 */ struct UnkStruct_80045D74 *unk28694; /* and its triangles (include/34B68.h) */
    /* 0x28698 */ struct UnkStruct_80036344 *unk28698; /* the rows of cells in view (259C4) */
    /* 0x2869C */ UnkStruct_80101484 unk2869C; /* 3370's D_80101484 */
} UnkStruct_800D8DE8;
SIZE_CHECK(UnkStruct_800D8DE8, 0x286BC);

/* The header's 0x35 images in a row, from unk70 to unkDA (unk70, unk90,
   unk96, unk98, unkBA..unkC8 and unkCA are parts of it): 28D28 reads them
   in one loop, 4B16C's func_8005DE90 takes images 45 to 50.  Read through
   a pointer on the port, as one array: the fields' own bounds are smaller (they are
   all s16 and bytes, so the host lays them out as the PlayStation does). */
#ifdef TARGET_PC
#define LEVEL_IMAGES(level) ((s16 *) (level)->unk70)
#else
#define LEVEL_IMAGES(level) ((level)->unk70)
#endif

extern UnkStruct_800D8DE8 D_800D8DE8;

extern UnkStruct_80101484 D_80101484;

#endif /* GAME_LEVEL_H */
