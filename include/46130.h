/* 46130: a doubly-linked list, a tree built on it (D924, 1F950, 4B16C
   and 5DD08 use them), CD streaming, ... */
#ifndef OBJ_46130_H
#define OBJ_46130_H

#include "common.h"
#include "psyq/libcd.h"

/* A list's link: the first member of what goes in the list. */
typedef struct UnkStruct_80055930 {
    /* 0x0 */ struct UnkStruct_80055930 *unk0; /* the next */
    /* 0x4 */ struct UnkStruct_80055930 *unk4; /* the previous */
} UnkStruct_80055930;
SIZE_CHECK(UnkStruct_80055930, 0x8);

/* A tree's node: its siblings are its list. */
typedef struct UnkStruct_80055C70 {
    /* 0x0 */ UnkStruct_80055930 unk0;
    /* 0x8 */ struct UnkStruct_80055C70 *unk8; /* the first child */
    /* 0xC */ struct UnkStruct_80055C70 *unkC; /* the parent (func_80055D18 on) */
} UnkStruct_80055C70;
SIZE_CHECK(UnkStruct_80055C70, 0x10);

/* An ADPCM file queued to play (func_80056360). */
typedef struct UnkStruct_80056360 {
    /* 0x0 */ s32 unk0; /* its first sector; 0 for none */
    /* 0x4 */ s32 unk4; /* the channel */
} UnkStruct_80056360;
SIZE_CHECK(UnkStruct_80056360, 0x8);

/* .sdata */
extern s32 D_801F88B4;   /* an ADPCM file plays */
extern s32 D_801F88B8;   /* paused (func_80056438) */
extern s32 D_801F88BC;   /* its first sector's header read */
extern CdlCB D_801F88C0; /* the CdReadyCallback before func_80056278's */
/* the heads of nine lists (func_800568E8 empties them) */
extern UnkStruct_80055930 *D_801F88C4;
extern UnkStruct_80055930 *D_801F88C8;
extern UnkStruct_80055930 *D_801F88CC;
extern UnkStruct_80055930 *D_801F88D0;
extern UnkStruct_80055930 *D_801F88D4;
extern UnkStruct_80055930 *D_801F88D8;
extern UnkStruct_80055930 *D_801F88DC;
extern UnkStruct_80055930 *D_801F88E0;
extern UnkStruct_80055930 *D_801F88E4;
extern s32 D_801F88E8;  /* func_800567E4's output's size */
extern u32 *D_801F88EC; /* a buffer func_800567E4 fills for LoadImage */

/* .bss: still asm while func_80056360 is (its asm refers to
   D_801F8BE0, &D_801F8B68[15]) */
extern UnkStruct_80056360 D_801F8B68[16]; /* the queue of ADPCM files */
extern s16 D_801F8BE8[0x20];              /* the first sector's header (CdGetSector) */

void func_80055930(UnkStruct_80055930 *l);
void func_8005593C(UnkStruct_80055930 *l);
void func_8005595C(UnkStruct_80055930 *a, UnkStruct_80055930 *b);
void func_80055990(UnkStruct_80055930 *a, UnkStruct_80055930 *b);
void func_800559D0(UnkStruct_80055930 *a, UnkStruct_80055930 *b);
void func_80055A0C(UnkStruct_80055930 *a, UnkStruct_80055930 *b);
void func_80055AF8(UnkStruct_80055930 *l);
s32 func_80055B48(UnkStruct_80055930 *l);
s32 func_80055B64(UnkStruct_80055930 *l);
UnkStruct_80055930 *func_80055B80(UnkStruct_80055930 *l);
UnkStruct_80055930 *func_80055BB0(UnkStruct_80055930 *l);
s16 func_80055BF4(UnkStruct_80055930 *l);
s16 func_80055C34(UnkStruct_80055930 *l);
void func_80055C70(UnkStruct_80055C70 *t);
void func_80055C9C(UnkStruct_80055C70 *t);
void func_80055CF8(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b);
void func_80055D18(UnkStruct_80055C70 *t);
void func_80055D44(UnkStruct_80055C70 *t);
UnkStruct_80055C70 *func_80055D90(UnkStruct_80055C70 *t);
UnkStruct_80055C70 *func_80055DD0(UnkStruct_80055C70 *t, s16 n, s32 clamp);
UnkStruct_80055C70 *func_80055E58(UnkStruct_80055C70 *t);
UnkStruct_80055C70 *func_80055EBC(UnkStruct_80055C70 *t);
s16 func_80055F48(UnkStruct_80055C70 *t);
s16 func_80055FCC(UnkStruct_80055C70 *t);
s16 func_8005600C(UnkStruct_80055C70 *t);
UnkStruct_80055C70 *func_8005604C(UnkStruct_80055C70 *t);
s32 func_8005607C(UnkStruct_80055C70 *t);
s32 func_8005609C(UnkStruct_80055C70 *t);
void func_800560BC(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b);
void func_80056124(UnkStruct_80055C70 *t);
void func_80056180(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b);
void func_800561D4(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b);
void func_80056214(UnkStruct_80055C70 *t, UnkStruct_80055C70 *child);
void func_80056238(UnkStruct_80055C70 *a, UnkStruct_80055C70 *b);
void func_80056278(void);
void func_800562FC(void);
void func_80056360(s32 pos, s32 unused, s32 chan, s32 now);
void func_80056438(void);
void func_80056470(void);
void func_8005649C(void);
s32 func_800564C8(void);
u32 func_800564D4(void);
s32 func_800564E0(CdlLOC *loc);
CdlLOC *func_80056560(u32 pos, CdlLOC *loc);
void func_80056638(void);
void func_8005666C(s32 intr, u8 *result);
void func_80056798(s32 com, u32 pos);
void func_800567E4(u8 *dst, u8 *src, s32 size);
void func_800568E8(void);

#endif /* OBJ_46130_H */
