/* A camera (a player's view): its rotation and position, the 0x44-byte
   entries 33060's func_80042DC8 and func_80043310 point at a unit, 3370
   passes to 259C4's func_80037164 (third argument) and that on to 34B68's
   sprite functions (RotMatrix() turns unk0 into its matrix), and D924's
   func_8001DB40 measures distances from.  Their owner (3370) isn't C yet. */
#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H

#include "common.h"
#include "psyq/libgte.h"

typedef struct UnkStruct_80043310 {
    /* 0x00 */ SVECTOR unk0;  /* rotation */
    /* 0x08 */ VECTOR unk8;   /* position */
    /* 0x18 */ MATRIX unk18;  /* the view: the world turned and moved by unk0 and unk8 (259C4's
                                 func_80037164); t 0, 0, 0x200 to start (1CCE8's func_8002C4E8) */
    /* 0x38 */ s32 unk38;     /* the screen's distance (SetGeomScreen) */
    /* 0x3C */ s32 unk3C;     /* the projection's scale across (34B68) */
    /* 0x40 */ s32 unk40;     /* the projection's scale down */
} UnkStruct_80043310;
SIZE_CHECK(UnkStruct_80043310, 0x44);

#endif /* GAME_CAMERA_H */
