/* The display: two buffers of drawing and display environments flipped
   every frame, two ordering-table buffers flipped with them, and two sets
   of primitive pools (B9E8's functions keep them; 3370, 8E34, 28D28,
   34B68, 4B16C, 53F38, 259C4 and 5DD08 use them).  D_8008EED0 - 0x1000, a
   label splat makes for game/trig.h's sine table, falls inside it.  Defined in .data (the
   3370 piece); its owner isn't C yet. */
#ifndef GAME_DISPLAY_H
#define GAME_DISPLAY_H

#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"

/* One display buffer: a frame's drawing environments and its display
   environment (func_8001BA78 sets them up, func_8001B248 flips them). */
typedef struct UnkStruct_8001B248 {
    /* 0x000 */ DRAWENV unk0[9]; /* [0] the whole frame (512x240), [1..8] parts of it, for
                                    func_8001B468..func_8001B804 */
    /* 0x33C */ DISPENV unk33C;
    /* 0x350 */ struct UnkStruct_8001B248 *unk350; /* the other buffer */
} UnkStruct_8001B248;
SIZE_CHECK(UnkStruct_8001B248, 0x354);

/* One ordering-table buffer (func_8001B2A8 flips them). */
typedef struct UnkStruct_8001B2A8 {
    /* 0x0000 */ OT_TAG unk0[0x800];    /* ordering table, ClearOTagR */
    /* 0x2000 */ OT_TAG unk2000[0x800]; /* ordering table, ClearOTagR */
    /* 0x4000 */ DR_ENV unk4000;     /* SetDrawEnv: func_8001B468's and func_8001B570's environments */
    /* 0x4040 */ DR_ENV unk4040;     /* SetDrawEnv: func_8001B4EC's and func_8001B5F4's */
    /* 0x4080 */ struct UnkStruct_8001B2A8 *unk4080; /* the other buffer */
    /* 0x4084 */ OT_TAG unk4084[2];     /* ordering table, ClearOTagR */
    /* 0x408C */ OT_TAG unk408C[2];     /* ordering table, ClearOTagR */
    /* 0x4094 */ DR_ENV unk4094;     /* SetDrawEnv: func_8001B780's */
    /* 0x40D4 */ DR_ENV unk40D4;     /* SetDrawEnv: func_8001B804's */
} UnkStruct_8001B2A8;
SIZE_CHECK(UnkStruct_8001B2A8, 0x4114);

/* A number of each kind of primitive (func_8001BF88 adds their sizes up). */
typedef struct UnkStruct_8001BF88 {
    /* 0x00 */ s32 unk0;  /* POLY_GT3 */
    /* 0x04 */ s32 unk4;  /* POLY_GT4 */
    /* 0x08 */ s32 unk8;  /* POLY_FT3 */
    /* 0x0C */ s32 unkC;  /* POLY_FT4 */
    /* 0x10 */ s32 unk10; /* POLY_G3 */
    /* 0x14 */ s32 unk14; /* POLY_G4 */
    /* 0x18 */ s32 unk18; /* POLY_F3 */
    /* 0x1C */ s32 unk1C; /* POLY_F4 */
    /* 0x20 */ s32 unk20; /* LINE_G2 */
} UnkStruct_8001BF88;
SIZE_CHECK(UnkStruct_8001BF88, 0x24);

/* A primitive of each kind (func_8001C088 sets the pools' up). */
typedef struct UnkStruct_8001C088 {
    /* 0x00 */ POLY_GT3 *unk0;
    /* 0x04 */ POLY_GT4 *unk4;
    /* 0x08 */ POLY_FT3 *unk8;
    /* 0x0C */ POLY_FT4 *unkC;
    /* 0x10 */ POLY_G3 *unk10;
    /* 0x14 */ POLY_G4 *unk14;
    /* 0x18 */ POLY_F3 *unk18;
    /* 0x1C */ POLY_F4 *unk1C;
    /* 0x20 */ LINE_G2 *unk20;
} UnkStruct_8001C088;
SIZE_CHECK(UnkStruct_8001C088, 0x24);

/* One frame's primitive pools (func_8001C3DC allocates them). */
typedef struct UnkStruct_8001C3DC {
    /* 0x00 */ struct UnkStruct_8001C3DC *unk0; /* the other frame's */
    /* 0x04 */ UnkStruct_8001C088 unk4;          /* each pool's first primitive */
} UnkStruct_8001C3DC;
SIZE_CHECK(UnkStruct_8001C3DC, 0x28);

/* The frame's ordering table and primitive pools: D_80085CE8's last part.
   34B68 reaches it by the label of its own the original's code had for it,
   D_8008E5C0 (= &D_80085CE8.unk88D8): func_80044368 addresses the ordering
   table and a cursor's limit from the cursor's address, which offsets from
   D_80085CE8 would be too large for. */
typedef struct UnkStruct_8008E5C0 {
    /* 0x00 */ OT_TAG *unk0;                /* the ordering table: its first entry */
    /* 0x04 */ OT_TAG *unk4;                /* its last entry, where ClearOTagR starts */
    /* 0x08 */ UnkStruct_8001C3DC unk8[2];
    /* 0x58 */ UnkStruct_8001C3DC *unk58; /* this frame's pools */
    /* 0x5C */ UnkStruct_8001BF88 unk5C;  /* each pool's size, in primitives */
    /* 0x80 */ UnkStruct_8001BF88 unk80;  /* each pool's primitives used (func_8001CE44; 34B68's
                                             func_800541AC shows them, 8E34 sets them) */
    /* 0xA4 */ UnkStruct_8001C088 unkA4;  /* each pool's next free primitive */
    /* 0xC8 */ UnkStruct_8001C088 unkC8;  /* each pool's last primitive */
} UnkStruct_8008E5C0;
SIZE_CHECK(UnkStruct_8008E5C0, 0xEC);

typedef struct UnkStruct_80085CE8 {
    /* 0x0000 */ UnkStruct_8001B248 unk0[2];
    /* 0x06A8 */ UnkStruct_8001B2A8 unk6A8[2];
    /* 0x88D0 */ UnkStruct_8001B248 *unk88D0; /* the display buffer being drawn */
    /* 0x88D4 */ UnkStruct_8001B2A8 *unk88D4; /* the ordering-table buffer being drawn */
    /* 0x88D8 */ UnkStruct_8008E5C0 unk88D8;
} UnkStruct_80085CE8;
SIZE_CHECK(UnkStruct_80085CE8, 0x89C4);

extern UnkStruct_80085CE8 D_80085CE8;
extern UnkStruct_8008E5C0 D_8008E5C0; /* D_80085CE8.unk88D8 (34B68) */

/* the geometry's scale: the diagonal set to (0x6000, 0x3000, 0x1000) or
   (0x3000, 0x1800, 0x1000) with the drawing environment, the rest 0 */
extern MATRIX D_8008EE2C;

#endif /* GAME_DISPLAY_H */
