/* What 1F950 (us 0x8002F150-0x800351C4) defines and the structs it shows
   best, by address (docs/DECOMPILING.md, "Headers").  1F950 runs the
   units' scripts: func_80033388 interprets a script (its jump table is
   1F950's .rdata), each command one of the functions before it, which take
   the unit's script context (UnkStruct_8002F184) first.

   The unit (game/unit.h), its axes (game/list.h's UnkStruct_80057B58 and
   UnkStruct_80057DE8), its path (game/unit.h's UnkStruct_8001D7C4), the
   events (game/message.h) and the level's things the scripts name by id
   (game/level.h's D_80101484) are shared with other objects. */
#ifndef OBJ_1F950_H
#define OBJ_1F950_H

#include "common.h"
#include "psyq/libgte.h"
#include "game/globals.h"
#include "game/heap.h"
#include "game/level.h"
#include "game/list.h"
#include "game/message.h"
#include "game/unit.h"
#include "game/tun.h"
#include "D924.h"

/* A unit's script context. */
typedef struct UnkStruct_8002F184 {
    /* 0x00 */ UnkStruct_80055930 unk0; /* in D_800D63D0's lists */
    /* 0x08 */ UnkStruct_800219C4 *unk8;  /* the unit */
    /* 0x0C */ UnkStruct_800219C4 *unkC;  /* its target */
    /* 0x10 */ UnkStruct_800219C4 *unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C[10];
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s16 unk58; /* where the target is from the unit */
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
    /* 0x60 */ s16 unk60;
    /* 0x62 */ u16 unk62; /* the target's heading from the unit */
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s16 unk68; /* where the path's point is from the unit */
    /* 0x6A */ s16 unk6A;
    /* 0x6C */ s16 unk6C;
    /* 0x6E */ s16 unk6E;
    /* 0x70 */ s16 unk70;
    /* 0x72 */ u16 unk72; /* the path point's heading from the unit */
    /* 0x74 */ s32 unk74;
    /* 0x78 */ UnkStruct_8002BB90 *unk78; /* the event being handled */
} UnkStruct_8002F184;
SIZE_CHECK(UnkStruct_8002F184, 0x7C);

/* The script contexts: 64, each in one of two lists. */
typedef struct UnkStruct_800D63D0 {
    /* 0x0000 */ UnkStruct_8002F184 unk0[64];
    /* 0x1F00 */ UnkStruct_8002F184 *unk1F00; /* the ones in use */
    /* 0x1F04 */ UnkStruct_8002F184 *unk1F04; /* the free ones */
} UnkStruct_800D63D0;
SIZE_CHECK(UnkStruct_800D63D0, 0x1F08);

/* The scripts, loaded from a file (func_80033094): 0xA68 bytes of header,
   then the code.  The header's offsets into the code are where
   func_80033388 starts. */
typedef struct UnkStruct_800D82D8 {
    /* 0x000 */ s32 unk0;            /* 0xA12C, or the file is no good */
    /* 0x004 */ s32 unk4[7];         /* [0] at the start, [unkAF8] next, [6] for each event */
    /* 0x020 */ s32 unk20[0x21][18]; /* [0][0] every frame, [ctx unk14][0] and [unk14][unk18] */
    /* 0x968 */ u8 unk968[0xA68 - 0x968];
    /* 0xA68 */ u8 unkA68[0xAEC - 0xA68];
    /* 0xAEC */ s32 unkAEC;          /* the heap's bottom before the code */
    /* 0xAF0 */ s32 unkAF0;          /* the code's size in words */
    /* 0xAF4 */ s32 *unkAF4;         /* the code; NULL: no scripts */
    /* 0xAF8 */ s32 unkAF8;
    /* 0xAFC */ UnkStruct_8002F184 *unkAFC; /* the context being run */
} UnkStruct_800D82D8;
SIZE_CHECK(UnkStruct_800D82D8, 0xB00);

extern UnkStruct_800D6368 D_800D6368;
extern UnkStruct_800D63D0 D_800D63D0;
extern UnkStruct_800D82D8 D_800D82D8;
/* D_800D82D8's unkAF4 and unkAFC, which 1F950 reaches as symbols of their
   own: its accesses to them don't share D_800D82D8's address */
extern s32 *D_800D8DCC;
extern UnkStruct_8002F184 *D_800D8DD4;
/* D_800D63D0's unk1F00 and unk1F04, the same way */
extern UnkStruct_8002F184 *D_800D82D0;
extern UnkStruct_8002F184 *D_800D82D4;
/* the heap's unk4 (game/heap.h's D_8010304C), the same way */
extern s32 D_80103050;
/* D_800910BC's unk240 and unk244 (game/message.h), the same way: the
   scheduled events, by time, and the free ones */
extern UnkStruct_8002BB90 *D_800912FC;
extern UnkStruct_8002BB90 *D_80091300;
extern s32 D_8008E6C8;

/* the units in use: D924's D_800934AC.unk24300, reached as a label of
   its own */
extern UnkStruct_800219C4 *D_800B77AC;
/* the scripts' code's size, for the debug display? (.sdata) */
extern s32 D_801F8628;

void func_8002F150(UnkStruct_8002F184 *ctx);
void func_8002F184(UnkStruct_8002F184 *ctx);
void func_8002F1B8(UnkStruct_8002F184 *ctx, UnkStruct_800219C4 *unit);
void func_8002F218(UnkStruct_8002F184 *ctx, UnkStruct_800219C4 *target, s32 arg2);
void func_8002F248(UnkStruct_8002F184 *ctx);
void func_8002F600(UnkStruct_8002F184 *ctx, s32 angle);
void func_80032694(UnkStruct_8002F184 *ctx, s32 id);
void func_80032AA8(UnkStruct_8002F184 *ctx);
void func_80032ED0(UnkStruct_800D63D0 *pool, UnkStruct_8002F184 *ctx);
void func_80032F44(UnkStruct_800D63D0 *pool, UnkStruct_8002F184 *ctx);
void func_8003307C(UnkStruct_800D82D8 *scripts);
void func_80033094(UnkStruct_800D82D8 *scripts, char *name); /* loads the scripts (28D28 gives it the .AI file) */
void func_800331D0(UnkStruct_800D82D8 *scripts);
void func_80033388(UnkStruct_800D82D8 *scripts, s32 pc);

#endif /* OBJ_1F950_H */
