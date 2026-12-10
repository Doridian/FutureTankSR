/* B9E8: the display (game/display.h): flipping the display and
   ordering-table buffers, the drawing environments of the screen's parts,
   the primitive pools. */
#ifndef OBJ_B9E8_H
#define OBJ_B9E8_H

#include "common.h"
#include "game/display.h"

/* A second arena, bottom-up only, with no bounds check (func_8001C3DC
   takes the POLY_GT4 pools from it when D_801F8580 is set).  In .data (the
   3370 piece), just before game/heap.h's D_8010304C; not C yet. */
typedef struct UnkStruct_80103040 {
    /* 0x0 */ s32 unk0;  /* its size in words (0x4000) */
    /* 0x4 */ s32 unk4;  /* index into unk8 of the first word not handed out */
    /* 0x8 */ u32 *unk8; /* its words: D_801E7D08 */
} UnkStruct_80103040;
SIZE_CHECK(UnkStruct_80103040, 0xC);

extern UnkStruct_80103040 D_80103040;
/* the words D_80103040 hands out (in libpress's .data piece) */
extern u32 D_801E7D08[];
/* the word after the heap's arena (game/heap.h), 0xC0C0C0C0 while nothing
   ran over it */
extern u32 D_801DE734;
/* .sdata (3370's): selects func_8001C3DC's pool sizes */
extern s32 D_801F8580;
/* .sdata (3370's): set with the drawing environment (D_801F85D8 0xF0,
   0x76 or 0x78, D_801F85DC 0x200 or 0xFC: as high and as wide as the part
   drawn into, give or take); 34B68 reads them */
extern s32 D_801F85D8;
extern s32 D_801F85DC;

void func_8001B1E8(UnkStruct_80085CE8 *s);
void func_8001B218(UnkStruct_80085CE8 *s);
void func_8001B248(UnkStruct_80085CE8 *s);
void func_8001B2A8(UnkStruct_80085CE8 *s);
void func_8001B310(UnkStruct_80085CE8 *s);
void func_8001B36C(UnkStruct_80085CE8 *s);
void func_8001B3C8(UnkStruct_80085CE8 *s);
void func_8001B424(void);
void func_8001B468(UnkStruct_80085CE8 *s);
void func_8001B4EC(UnkStruct_80085CE8 *s);
void func_8001B570(UnkStruct_80085CE8 *s);
void func_8001B5F4(UnkStruct_80085CE8 *s);
void func_8001B678(UnkStruct_80085CE8 *s);
void func_8001B6FC(UnkStruct_80085CE8 *s);
void func_8001B780(UnkStruct_80085CE8 *s);
void func_8001B804(UnkStruct_80085CE8 *s);
void func_8001B888(UnkStruct_80085CE8 *s);
void func_8001B930(UnkStruct_80085CE8 *s);
void func_8001BA78(UnkStruct_80085CE8 *s);
void func_8001BE0C(void);
void func_8001BEC4(UnkStruct_8001B248 *db, s32 r, s32 g, s32 b);
void func_8001BEEC(UnkStruct_8001B248 *db, s32 r, s32 g, s32 b);
s32 func_8001BF88(UnkStruct_80085CE8 *s);
void func_8001C088(UnkStruct_80085CE8 *s);
s32 func_8001C3DC(UnkStruct_80085CE8 *s);
void func_8001CABC(UnkStruct_80085CE8 *s);
void func_8001CE44(UnkStruct_80085CE8 *s);
void func_8001D078(UnkStruct_80085CE8 *s);

#endif /* OBJ_B9E8_H */
