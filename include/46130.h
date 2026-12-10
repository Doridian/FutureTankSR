/* 46130: a doubly-linked list, a tree built on it (D924, 1F950, 4B16C
   and 5DD08 use them), CD streaming, ... */
#ifndef OBJ_46130_H
#define OBJ_46130_H

#include "common.h"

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

#endif /* OBJ_46130_H */
