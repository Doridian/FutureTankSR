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
    /* 0x48 */ s32 unk48; /* how far the target is */
    /* 0x4C */ s16 unk4C; /* the unit's heading from the target's */
    /* 0x4E */ s16 unk4E; /* the unit's heading */
    /* 0x50 */ s32 unk50; /* how far the path's point is */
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
    /* 0x74 */ s16 unk74;
    /* 0x76 */ s16 unk76;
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
    /* 0x968 */ s32 unk968[0x40];    /* the scripts' variables */
    /* 0xA68 */ s32 unkA68[0x20];    /* the stack, a ring */
    /* 0xAE8 */ s32 unkAE8;          /* the stack's top (unkA68's next word) */
    /* 0xAEC */ s32 unkAEC;          /* the heap's bottom before the code */
    /* 0xAF0 */ s32 unkAF0;          /* the code's size in words */
    /* 0xAF4 */ s32 *unkAF4;         /* the code; NULL: no scripts */
    /* 0xAF8 */ s32 unkAF8;
    /* 0xAFC */ UnkStruct_8002F184 *unkAFC; /* the context being run */
    /* 0xB00 */ s32 unkB00;          /* func_80033388's pc */
    /* 0xB04 */ s32 unkB04;
    /* 0xB08 */ s32 unkB08;          /* how deep in loops (0x10, 0x11) */
    /* 0xB0C */ s32 unkB0C;          /* the loop's count, 0 first */
} UnkStruct_800D82D8;
SIZE_CHECK(UnkStruct_800D82D8, 0xB10);

/* What a message of kind 2 points at with its unk8 (an s32 in
   game/message.h): func_800313F8 turns by unk10's unk8 and unkA,
   func_800309F0 sets unk10's unk10 (to a kind, D_800D2190's). */
typedef struct UnkStruct_800313F8_10 {
    /* 0x00 */ u8 unk0[0x8];
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u8 unkC[0x4];
    /* 0x10 */ s32 unk10;
} UnkStruct_800313F8_10;
SIZE_CHECK(UnkStruct_800313F8_10, 0x14);

typedef struct UnkStruct_800313F8 {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ UnkStruct_800313F8_10 *unk10;
} UnkStruct_800313F8;
SIZE_CHECK(UnkStruct_800313F8, 0x14);

/* What stands on a cell of kind 0x5000 (func_80030C94 puts one there), off
   the level's free list (game/level.h's D_800D8DE8.unk5EC), where kind
   0x1000's go back too (func_80030AE4) */
typedef struct UnkStruct_80030C94 {
    /* 0x00 */ union {
        struct UnkStruct_80030C94 *next; /* while free */
        SVECTOR pos;                     /* where (vx, vy, vz) */
    } unk0;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s32 unk10;
} UnkStruct_80030C94;
SIZE_CHECK(UnkStruct_80030C94, 0x14);

/* D924's D_800B77B4.unk880 (its objects in use), the same way */
extern UnkStruct_8002A88C *D_800B8034;

/* 3370's .sdata: func_80033388's 0xD 0x28-0x2A set them (D_801F8544 to 14),
   its 0x3 6 reads D_801F854C */
extern s32 D_801F8548;
extern s32 D_801F854C;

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

/* D924's, which include/D924.h doesn't declare yet: set up one of its
   pools' objects from the camera's parameters (game/tun.h) */
void func_8001ECC4(UnkStruct_8001EC14 *obj, SVECTOR *pos, UnkStruct_800D6368 *params);
void func_8001F04C(UnkStruct_8001EFC4 *obj, SVECTOR *pos, UnkStruct_800D6368 *params);

void func_8002F150(UnkStruct_8002F184 *ctx);
void func_8002F184(UnkStruct_8002F184 *ctx);
void func_8002F1B8(UnkStruct_8002F184 *ctx, UnkStruct_800219C4 *unit);
void func_8002F218(UnkStruct_8002F184 *ctx, UnkStruct_800219C4 *target, s32 arg2);
void func_8002F248(UnkStruct_8002F184 *ctx);
s32 func_8002F3BC(UnkStruct_8002F184 *ctx);
s32 func_8002F3D0(UnkStruct_8002F184 *ctx);
s32 func_8002F420(UnkStruct_8002F184 *ctx);
s32 func_8002F444(UnkStruct_8002F184 *ctx);
s32 func_8002F468(UnkStruct_8002F184 *ctx);
s32 func_8002F48C(UnkStruct_8002F184 *ctx);
s32 func_8002F4B0(UnkStruct_8002F184 *ctx);
void func_8002F4D4(UnkStruct_8002F184 *ctx, s32 angle, s32 speed);
void func_8002F578(UnkStruct_8002F184 *ctx, s32 angle);
void func_8002F600(UnkStruct_8002F184 *ctx, s32 angle);
void func_8002F634(UnkStruct_8002F184 *ctx, s32 angle);
void func_8002F660(UnkStruct_8002F184 *ctx);
void func_8002F6A0(UnkStruct_8002F184 *ctx);
void func_8002F6E0(UnkStruct_8002F184 *ctx, s32 angle);
void func_8002F720(UnkStruct_8002F184 *ctx);
void func_8002F774(UnkStruct_8002F184 *ctx);
void func_8002F7C8(UnkStruct_8002F184 *ctx);
void func_8002F7F0(UnkStruct_8002F184 *ctx);
void func_8002F818(UnkStruct_8002F184 *ctx, s32 angle);
void func_8002F844(UnkStruct_8002F184 *ctx);
void func_8002F884(UnkStruct_8002F184 *ctx);
void func_8002F8C4(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8002F8D0(UnkStruct_8002F184 *ctx);
void func_8002F918(UnkStruct_8002F184 *ctx, s32 speed);
void func_8002F978(UnkStruct_8002F184 *ctx, s32 delay, s32 kind, s32 unused, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
void func_80030AE4(UnkStruct_8002F184 *ctx, u32 cx, u32 cz);
void func_80030C30(UnkStruct_8002F184 *ctx);
void func_80030C94(UnkStruct_8002F184 *ctx, s32 arg1, s32 x, s32 y, s32 z, s32 arg5, s32 arg6);
void func_80030D94(UnkStruct_8002F184 *ctx, s32 arg1, s32 dx, s32 unused, s32 dz, s32 arg5, s32 arg6);
s32 func_80030E44(UnkStruct_8002F184 *ctx, u32 cx, u32 cz);
s32 func_80030E98(UnkStruct_8002F184 *ctx);
s32 func_80030F04(UnkStruct_8002F184 *ctx, s32 x, s32 z);
s32 func_80030F84(UnkStruct_8002F184 *ctx);
s32 func_80030FE4(UnkStruct_8002F184 *ctx, s32 wheel);
s32 func_8003106C(UnkStruct_8002F184 *ctx, u32 flag);
s32 func_80031094(UnkStruct_8002F184 *ctx);
void func_800310B0(UnkStruct_8002F184 *ctx, s32 x, s32 z, s32 v);
void func_80031134(UnkStruct_8002F184 *ctx, s32 v);
void func_8003118C(UnkStruct_8002F184 *ctx, u32 i);
void func_80031204(UnkStruct_8002F184 *ctx, s32 arg1);
void func_80031214(UnkStruct_8002F184 *ctx, s32 arg1);
void func_80031224(UnkStruct_8002F184 *ctx, s32 arg1);
void func_80031234(UnkStruct_8002F184 *ctx, s32 arg1);
void func_80031244(UnkStruct_8002F184 *ctx, s32 arg1);
void func_80031254(UnkStruct_8002F184 *ctx, s32 arg1);
void func_80031264(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2);
void func_8003127C(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2);
void func_80031294(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2);
void func_800312AC(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2);
void func_800312C4(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2);
void func_800312DC(UnkStruct_8002F184 *ctx, s32 arg1);
void func_800312EC(UnkStruct_8002F184 *ctx, s32 arg1, s32 arg2, s32 arg3);
void func_8003130C(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8003131C(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8003132C(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8003133C(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8003134C(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8003135C(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8003136C(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8003137C(UnkStruct_8002F184 *ctx, s32 arg1);
void func_8003138C(UnkStruct_8002F184 *ctx, s32 bit, s32 set);
void func_80031C18(UnkStruct_8002F184 *ctx, s32 arg1);
void func_80031C28(UnkStruct_8002F184 *ctx);
void func_80031C30(UnkStruct_8002F184 *ctx, s32 on);
void func_80031C5C(UnkStruct_8002F184 *ctx);
void func_80031D00(UnkStruct_8002F184 *ctx, s32 point);
void func_80031D80(UnkStruct_8002F184 *ctx);
s32 func_80031D94(UnkStruct_8002F184 *ctx);
void func_80031DDC(UnkStruct_8002F184 *ctx, s32 angle, s32 speed);
void func_80031E80(UnkStruct_8002F184 *ctx);
void func_80031EC8(UnkStruct_8002F184 *ctx, s32 angle, s32 unused);
s32 func_80031F30(UnkStruct_8002F184 *ctx);
void func_80031FAC(UnkStruct_8002F184 *ctx, s32 i);
void func_80032018(UnkStruct_8002F184 *ctx);
void func_800320E0(UnkStruct_8002F184 *ctx, s32 arg1);
s32 func_800320EC(UnkStruct_8002F184 *ctx, s32 id);
s32 func_800321AC(UnkStruct_8002F184 *ctx, s32 x, s32 z);
s32 func_80032214(UnkStruct_8002F184 *ctx, s32 point);
void func_800322F4(UnkStruct_8002F184 *ctx, s32 id);
void func_80032360(UnkStruct_8002F184 *ctx, s32 id);
void func_800323C8(UnkStruct_8002F184 *ctx, s32 id);
void func_80032434(UnkStruct_8002F184 *ctx, s32 id);
s32 func_800324B8(UnkStruct_8002F184 *ctx, s32 id);
void func_80032534(UnkStruct_8002F184 *ctx, s32 id);
void func_800325CC(UnkStruct_8002F184 *ctx, s32 id);
void func_80032694(UnkStruct_8002F184 *ctx, s32 id);
void func_80032704(UnkStruct_8002F184 *ctx, s32 id, s32 angle, s32 dist);
void func_80032850(UnkStruct_8002F184 *ctx, s32 id);
void func_800328DC(UnkStruct_8002F184 *ctx, s32 id, s32 arg2);
s32 func_8003295C(UnkStruct_8002F184 *ctx, s32 id);
s32 func_800329A4(UnkStruct_8002F184 *ctx, s32 id);
void func_80032A60(UnkStruct_8002F184 *ctx);
void func_80032AA8(UnkStruct_8002F184 *ctx);
void func_80032D00(UnkStruct_8002F184 *ctx, s32 path);
void func_80032D78(UnkStruct_8002F184 *ctx);
void func_80032D8C(UnkStruct_8002F184 *ctx);
s32 func_80032DB4(UnkStruct_8002F184 *ctx);
void func_80032DE0(void);
void func_80032E40(UnkStruct_800D63D0 *pool);
void func_80032ED0(UnkStruct_800D63D0 *pool, UnkStruct_8002F184 *ctx);
void func_80032F44(UnkStruct_800D63D0 *pool, UnkStruct_8002F184 *ctx);
void func_80032FB8(UnkStruct_800D63D0 *pool);
void func_80033028(UnkStruct_800D82D8 *scripts);
void func_8003307C(UnkStruct_800D82D8 *scripts);
void func_80033094(UnkStruct_800D82D8 *scripts, char *name); /* loads the scripts (28D28 gives it the .AI file) */
void func_800331C8(void);
void func_800331D0(UnkStruct_800D82D8 *scripts);
void func_80033388(UnkStruct_800D82D8 *scripts, s32 pc);

#endif /* OBJ_1F950_H */
