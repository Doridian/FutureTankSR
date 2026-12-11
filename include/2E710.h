/* 2E710 (us 0x8003DF10-0x80042860): the ground.  The map is a grid of
   cells, 256 units square, each with a height at its corner and one at
   its centre; func_8003DF10 interpolates them over the four triangles a
   cell makes.  Something can stand on a cell (its flags' 0x7000), which
   the other height functions take into account. */
#ifndef OBJ_2E710_H
#define OBJ_2E710_H

#include "common.h"
#include "psyq/libgte.h"
#include "game/level.h"
#include "game/message.h"
#include "game/unit.h"

/* Others' (not C yet), declared here until their owners are. */
/* A record D_801F85D4 points to an array of (.sdata, not 2E710's) */
typedef struct UnkStruct_801F85D4 {
    /* 0x00 */ u16 unk0[64]; /* images (D_801F85A4), an 8 by 8 grid's (53F38) */
    /* 0x80 */ u16 unk80[16]; /* a 4 by 4 grid's */
    /* 0xA0 */ u16 unkA0;     /* one for the whole */
    /* 0xA2 */ s16 unkA2; /* another record's index, or negative */
} UnkStruct_801F85D4;
SIZE_CHECK(UnkStruct_801F85D4, 0xA4);
extern UnkStruct_801F85D4 *D_801F85D4;

/* in address order */
s16 func_8003DF10(UnkStruct_800D8DE8 *map, s16 x, s16 z);
s16 func_8003E0FC(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y);
s16 func_8003E214(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y, UnkStruct_800219C4 *unit);
s16 func_8003E404(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y);
s16 func_8003E4F8(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y, s32 *on);
s16 func_8003E80C(UnkStruct_800D8DE8 *map, s16 x, s16 z, s16 y, s16 *on);
s32 func_8003E920(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *a, UnkStruct_800219C4 *b); /* whether a sees b */
s32 func_8003E9EC(UnkStruct_800D8DE8 *map, SVECTOR *a, SVECTOR *b);
s32 func_8003EC44(s32 side, s32 x, s32 z, UnkStruct_8003EC44 *out, s32 w);
s32 func_8003ED90(UnkStruct_800D8DE8 *map, SVECTOR *pos, s32 all);
void func_8003EF94(UnkStruct_800D8DE8 *map, SVECTOR *pos);
void func_8003F0BC(UnkStruct_800D8DE8 *map, UnkStruct_800D8DE8_5F8 *cell, s32 a, s32 b, s32 c);
void func_8003F17C(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit);
s32 func_8003F498(UnkStruct_8003F498 *thing);
void func_8003F4C0(UnkStruct_800D8DE8_5F8 *cell, SVECTOR *pos);
s32 func_8003F61C(UnkStruct_80030C94 *thing);
void func_8003F64C(UnkStruct_800D8DE8_5F8 *cell, SVECTOR *pos);
void func_8003F7B0(UnkStruct_800D8DE8 *map, SVECTOR *pos, s32 kind);
void func_8003F958(UnkStruct_800D8DE8 *map, SVECTOR *pos);
void func_8003F9C0(UnkStruct_800D8DE8 *map, SVECTOR *pos, UnkStruct_800219C4 *unit);
s32 func_8003FCDC(UnkStruct_800D8DE8 *map, s32 kind, UnkStruct_80057E58 *body, UnkStruct_800219C4 *owner);
void func_800406AC(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *unit, UnkStruct_800219C4_5C0 *wheel);
void func_800415E4(UnkStruct_800219C4 *unit, s32 lo, s32 target, s32 hi);
s32 func_8004173C(UnkStruct_800219C4 *unit, s32 cx, s32 cz); /* whether it ran into something */
void func_80041AA8(UnkStruct_800D8DE8 *map);
void func_80041A74(UnkStruct_800219C4 *unit);
void func_800423D8(UnkStruct_800D8DE8 *map);
void func_800426F0(UnkStruct_800D8DE8 *map);

#endif /* OBJ_2E710_H */
