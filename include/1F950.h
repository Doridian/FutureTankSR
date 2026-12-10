/* What 1F950 (us 0x8002F150-0x800351C4) defines and the structs it shows
   best, by address (docs/DECOMPILING.md, "Headers").  1F950 runs the
   units' scripts: func_80033388 interprets a script (its jump table is
   1F950's .rdata), each command one of the functions before it, which take
   the unit's script context (UnkStruct_8002F184) first.

   UnkStruct_8002F248 (a unit), its axes (UnkStruct_80057C70) and its path
   (UnkStruct_8001D790) are used by other objects too (46130, D924, ...):
   they are here until their owner is known. */
#ifndef OBJ_1F950_H
#define OBJ_1F950_H

#include "common.h"
#include "psyq/libgte.h"

/* A node of a doubly linked list, 46130's (func_80055930 clears one,
   func_800559D0 links one in before another, func_80055AF8 unlinks one):
   the first field of what is listed.  Here until 46130.h has it. */
typedef struct UnkStruct_80055930 {
    /* 0x0 */ struct UnkStruct_80055930 *unk0; /* the next */
    /* 0x4 */ struct UnkStruct_80055930 *unk4; /* the previous */
} UnkStruct_80055930;
SIZE_CHECK(UnkStruct_80055930, 0x8);

/* One of a unit's controlled quantities (a heading, a speed): driven
   towards a target within limits by 46130's func_80057C70.  The first
   0x2C bytes; UnkStruct_80057C70 has more. */
typedef struct UnkStruct_8002F918 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;  /* the rate forwards (x a command's 4096ths) */
    /* 0x10 */ s32 unk10; /* the rate backwards */
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20; /* the rate now */
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A; /* non-zero: unk20 and unk24 are held */
} UnkStruct_8002F918;
SIZE_CHECK(UnkStruct_8002F918, 0x2C);

typedef struct UnkStruct_80057C70 {
    /* 0x00 */ UnkStruct_8002F918 unk0;
    /* 0x2C */ s32 unk2C; /* the value now (an angle, << 12) */
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38;
} UnkStruct_80057C70;
SIZE_CHECK(UnkStruct_80057C70, 0x3C);

/* A path: points to go to, in order (the level's, D_80101484's unk14;
   a unit follows one, its unk564).  D924's func_8001D790 and
   func_8001D8D4 put a unit on one. */
typedef struct UnkStruct_8001D790 {
    /* 0x00 */ s32 unk0;         /* its id, which the scripts name it by */
    /* 0x04 */ SVECTOR unk4;     /* the point when there are no points */
    /* 0x0C */ s32 unkC[5];
    /* 0x20 */ s32 unk20;        /* what unk32 is set back to */
    /* 0x24 */ s32 unk24[3];
    /* 0x30 */ s16 unk30;
    /* 0x32 */ s16 unk32;
    /* 0x34 */ s32 unk34[7];
    /* 0x50 */ s32 unk50;        /* how many points */
    /* 0x54 */ SVECTOR *unk54;   /* the points */
    /* 0x58 */ s32 unk58;
} UnkStruct_8001D790;
SIZE_CHECK(UnkStruct_8001D790, 0x5C);

/* One of a unit's 0x12-byte records from 0x7A8 on. */
typedef struct UnkStruct_80031FAC {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10;
} UnkStruct_80031FAC;
SIZE_CHECK(UnkStruct_80031FAC, 0x12);

/* A unit (a tank, a building, ...): the game keeps them in lists through
   unk0 (D_800B77AC).  Only the fields 1F950 uses are named; its size isn't
   known yet (the last field 1F950 uses ends it here). */
typedef struct UnkStruct_8002F248 {
    /* 0x000 */ struct UnkStruct_8002F248 *unk0; /* the next in its list */
    /* 0x004 */ s32 unk4;
    /* 0x008 */ s32 unk8;
    /* 0x00C */ u8 unkC[0x68 - 0xC];
    /* 0x068 */ s16 unk68;            /* a point it goes to (x, z) */
    /* 0x06A */ s16 unk6A;
    /* 0x06C */ u8 unk6C[0x74 - 0x6C];
    /* 0x074 */ UnkStruct_8002F918 unk74; /* its speed */
    /* 0x0A0 */ UnkStruct_8002F918 unkA0;
    /* 0x0CC */ UnkStruct_80057C70 unkCC; /* its heading */
    /* 0x108 */ u8 unk108[0x120 - 0x108];
    /* 0x120 */ SVECTOR unk120;       /* its rotation */
    /* 0x128 */ SVECTOR unk128;       /* its position */
    /* 0x130 */ u8 unk130[0x20C - 0x130];
    /* 0x20C */ UnkStruct_80057C70 unk20C;
    /* 0x248 */ UnkStruct_80057C70 unk248;
    /* 0x284 */ u8 unk284[0x298 - 0x284];
    /* 0x298 */ s16 unk298;
    /* 0x29A */ u8 unk29A[0x2B2 - 0x29A];
    /* 0x2B2 */ s16 unk2B2;
    /* 0x2B4 */ s16 unk2B4;
    /* 0x2B6 */ s16 unk2B6;           /* non-zero: it is destroyed */
    /* 0x2B8 */ u8 unk2B8[0x53E - 0x2B8];
    /* 0x53E */ s16 unk53E;
    /* 0x540 */ s32 unk540;
    /* 0x544 */ u8 unk544[0x552 - 0x544];
    /* 0x552 */ s16 unk552;
    /* 0x554 */ s32 unk554;
    /* 0x558 */ struct UnkStruct_8002F248 *unk558;
    /* 0x55C */ struct UnkStruct_8002F248 *unk55C;
    /* 0x560 */ s32 unk560;           /* the point of unk564 it goes to */
    /* 0x564 */ UnkStruct_8001D790 *unk564; /* its path */
    /* 0x568 */ s32 unk568;
    /* 0x56C */ struct UnkStruct_8002F248 *unk56C;
    /* 0x570 */ u8 unk570[0x584 - 0x570];
    /* 0x584 */ s32 unk584;
    /* 0x588 */ u8 unk588[0x5B0 - 0x588];
    /* 0x5B0 */ s32 unk5B0;           /* flags the scripts set and clear */
    /* 0x5B4 */ u8 unk5B4[0x5EE - 0x5B4];
    /* 0x5EE */ s16 unk5EE;
    /* 0x5F0 */ u8 unk5F0[0x626 - 0x5F0];
    /* 0x626 */ s16 unk626;
    /* 0x628 */ u8 unk628[0x65E - 0x628];
    /* 0x65E */ s16 unk65E;
    /* 0x660 */ u8 unk660[0x696 - 0x660];
    /* 0x696 */ s16 unk696;
    /* 0x698 */ u8 unk698[0x7A0 - 0x698];
    /* 0x7A0 */ s32 unk7A0;
    /* 0x7A4 */ s32 unk7A4;
    /* 0x7A8 */ UnkStruct_80031FAC unk7A8[1];
    /* 0x7BA */ u8 unk7BA[2];
} UnkStruct_8002F248;
SIZE_CHECK(UnkStruct_8002F248, 0x7BC);

/* A scheduled script event: kept sorted by time (unk10) in D_800912FC,
   free ones in D_80091300. */
typedef struct UnkStruct_8002F978 {
    /* 0x00 */ struct UnkStruct_8002F978 *unk0;
    /* 0x04 */ u8 unk4;   /* its kind */
    /* 0x05 */ u8 unk5;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10; /* when (D_801F8538's count) */
    /* 0x14 */ SVECTOR unk14; /* where */
    /* 0x1C */ SVECTOR unk1C;
} UnkStruct_8002F978;
SIZE_CHECK(UnkStruct_8002F978, 0x24);

/* The events being handled this frame (func_800331D0 runs the scripts'
   event handler once for each). */
typedef struct UnkStruct_80090E78 {
    /* 0x000 */ UnkStruct_8002F978 unk0[16];
    /* 0x240 */ s32 unk240; /* how many */
} UnkStruct_80090E78;
SIZE_CHECK(UnkStruct_80090E78, 0x244);

/* A unit's script context. */
typedef struct UnkStruct_8002F184 {
    /* 0x00 */ UnkStruct_80055930 unk0; /* in D_800D63D0's lists */
    /* 0x08 */ UnkStruct_8002F248 *unk8;  /* the unit */
    /* 0x0C */ UnkStruct_8002F248 *unkC;  /* its target */
    /* 0x10 */ UnkStruct_8002F248 *unk10;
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
    /* 0x78 */ UnkStruct_8002F978 *unk78; /* the event being handled */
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

/* One of the level's D_80101484.unk18. */
typedef struct UnkStruct_8010149C {
    /* 0x00 */ s32 unk0;  /* its id, which the scripts name it by */
    /* 0x04 */ s32 unk4[7];
    /* 0x20 */ s32 unk20; /* what unk32 is set back to */
    /* 0x24 */ s32 unk24[3];
    /* 0x30 */ s16 unk30;
    /* 0x32 */ s16 unk32;
    /* 0x34 */ s32 unk34[4];
    /* 0x44 */ s32 unk44; /* set and cleared by the scripts */
    /* 0x48 */ s32 unk48;
} UnkStruct_8010149C;
SIZE_CHECK(UnkStruct_8010149C, 0x4C);

/* One of the level's D_80101484.unk1C: a place. */
typedef struct UnkStruct_801014A0 {
    /* 0x0 */ s16 unk0; /* x */
    /* 0x2 */ s16 unk2;
    /* 0x4 */ s16 unk4; /* z */
    /* 0x6 */ s16 unk6;
    /* 0x8 */ s16 unk8; /* its id, which the scripts name it by */
    /* 0xA */ s16 unkA; /* set and cleared by the scripts */
} UnkStruct_801014A0;
SIZE_CHECK(UnkStruct_801014A0, 0xC);

/* The level's things the scripts name by id. */
typedef struct UnkStruct_80101484 {
    /* 0x00 */ UnkStruct_8002F248 *unk0; /* the player's unit */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;  /* how many unk14 */
    /* 0x0C */ s32 unkC;  /* how many unk18 */
    /* 0x10 */ s32 unk10; /* how many unk1C */
    /* 0x14 */ UnkStruct_8001D790 *unk14;
    /* 0x18 */ UnkStruct_8010149C *unk18;
    /* 0x1C */ UnkStruct_801014A0 *unk1C;
} UnkStruct_80101484;
SIZE_CHECK(UnkStruct_80101484, 0x20);

/* The camera's parameters the scripts set (func_80031204 on), passed to
   D924's func_8001ECC4 and func_8001F04C; D_800D4288 has 8 presets. */
typedef struct UnkStruct_800D6368 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s16 unk40;
    /* 0x42 */ s16 unk42;
    /* 0x44 */ s16 unk44;
    /* 0x46 */ s16 unk46;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ s16 unk60;
    /* 0x62 */ u16 unk62;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
} UnkStruct_800D6368;
SIZE_CHECK(UnkStruct_800D6368, 0x68);

/* 46130's, declared here until 46130.h has them */
void func_80055930(UnkStruct_80055930 *node);
void func_800559D0(UnkStruct_80055930 *at, UnkStruct_80055930 *node);
void func_80055AF8(UnkStruct_80055930 *node);
void func_80057C70(UnkStruct_80057C70 *axis, s32 target);

extern UnkStruct_800D6368 D_800D6368;
extern UnkStruct_80090E78 D_80090E78;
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
/* the scheduled events, by time, and the free ones */
extern UnkStruct_8002F978 *D_800912FC;
extern UnkStruct_8002F978 *D_80091300;
extern s32 D_8008E6C8;
/* a frame count (3370's .sdata; 3370's func_800141DC steps it) */
extern s32 D_801F8538;
extern UnkStruct_800D6368 D_800D4288[8];

/* other objects' units: D924's lists of them, and the player's */
extern UnkStruct_8002F248 *D_800B77AC;
extern UnkStruct_80101484 D_80101484;
/* D924's list of units being removed (its type isn't known yet) */
typedef struct UnkStruct_800934AC UnkStruct_800934AC;
extern UnkStruct_800934AC D_800934AC;
/* the scripts' code's size, for the debug display? (.sdata) */
extern s32 D_801F8628;

/* D924's, declared here until D924.h has them */
void func_8001D70C(UnkStruct_8001D790 *path);
void func_8001D790(UnkStruct_8001D790 *path, UnkStruct_8002F248 *unit);
UnkStruct_8002F248 *func_8001D8D4(UnkStruct_8001D790 *path, UnkStruct_8002F248 *unit, SVECTOR *at);
void func_800292A8(UnkStruct_8002F248 *unit, s32 arg1, s32 arg2);
void func_8002A6E4(UnkStruct_800934AC *list, UnkStruct_8002F248 *unit);
void func_8002BB50(UnkStruct_80090E78 *events);

void func_8002F150(UnkStruct_8002F184 *ctx);
void func_8002F184(UnkStruct_8002F184 *ctx);
void func_8002F248(UnkStruct_8002F184 *ctx);
void func_8002F600(UnkStruct_8002F184 *ctx, s32 angle);
void func_80032694(UnkStruct_8002F184 *ctx, s32 id);
void func_80032AA8(UnkStruct_8002F184 *ctx);
void func_80032F44(UnkStruct_800D63D0 *pool, UnkStruct_8002F184 *ctx);
void func_800331D0(UnkStruct_800D82D8 *scripts);
void func_80033388(UnkStruct_800D82D8 *scripts, s32 pc);

#endif /* OBJ_1F950_H */
