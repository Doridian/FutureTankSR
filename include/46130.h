/* 46130: a doubly-linked list, a tree built on it (D924, 1F950, 4B16C
   and 5DD08 use them), CD streaming, ... */
#ifndef OBJ_46130_H
#define OBJ_46130_H

#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"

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

/* An image waiting to load (func_8005740C). */
typedef struct UnkStruct_8005740C {
    /* 0x0 */ u8 *unk0;   /* packed (func_800567E4) */
    /* 0x4 */ s32 unk4;   /* its size */
    /* 0x8 */ RECT *unk8; /* where it goes */
} UnkStruct_8005740C;
SIZE_CHECK(UnkStruct_8005740C, 0xC);

/* A queue of images to load, a ring of 8 (D_80102C30). */
typedef struct UnkStruct_80102C30 {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ UnkStruct_8005740C unk4[8];
    /* 0x64 */ s32 unk64; /* the next to load */
    /* 0x68 */ s32 unk68; /* the next free */
} UnkStruct_80102C30;
SIZE_CHECK(UnkStruct_80102C30, 0x6C);

/* One of an animation's frames, in one direction. */
typedef struct UnkStruct_80057680 {
    /* 0x0 */ s16 unk0;
    /* 0x2 */ s16 unk2; /* its image's packed size */
    /* 0x4 */ u8 *unk4; /* its image, packed (func_800567E4) */
} UnkStruct_80057680;
SIZE_CHECK(UnkStruct_80057680, 0x8);

/* A place in VRAM for one of an animation's frames. */
typedef struct UnkStruct_80057634 {
    /* 0x0 */ RECT unk0;
    /* 0x8 */ s16 unk8; /* the direction loaded there, -1 for none */
    /* 0xA */ s16 unkA; /* the frame */
} UnkStruct_80057634;
SIZE_CHECK(UnkStruct_80057634, 0xC);

/* An animation with frames in several directions, loaded into VRAM as
   needed (D_80102C9C).  The fields without a comment aren't seen used
   (their widths are guesses). */
typedef struct UnkStruct_80102C9C {
    /* 0x00 */ s16 unk0; /* the number of slots */
    /* 0x02 */ s16 unk2;
    /* 0x04 */ s16 unk4; /* in use */
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8; /* the number of frames */
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ UnkStruct_80057634 *unk10; /* the slots */
    /* 0x14 */ UnkStruct_80057680 **unk14; /* the frames, by direction */
} UnkStruct_80102C9C;
SIZE_CHECK(UnkStruct_80102C9C, 0x18);

/* .data (3370's piece) */
extern UnkStruct_80102C30 D_80102C30;
extern UnkStruct_80102C9C D_80102C9C[0x16];

/* A node of D_801F88CC's list (func_8005779C). */
typedef struct UnkStruct_8005779C {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ s32 unk8; /* in the list only when nonzero */
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s32 unk10; /* D_801F8538 when made */
} UnkStruct_8005779C;
SIZE_CHECK(UnkStruct_8005779C, 0x14); /* as far as it is seen used */

/* An animation playing (func_800578FC), a node of D_801F88D0's list. */
typedef struct UnkStruct_80057860 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ UnkStruct_80102C9C *unk8;
    /* 0x0C */ s32 unkC;  /* the frame */
    /* 0x10 */ s32 unk10; /* the direction (func_800578D4) */
    /* 0x14 */ s32 unk14; /* the slot it's loaded in (func_80057680) */
    /* 0x18 */ s32 unk18; /* the frame's unk0 */
} UnkStruct_80057860;
SIZE_CHECK(UnkStruct_80057860, 0x1C); /* as far as it is seen used */

/* Made by func_80057A14; the widths are guesses (each is cleared as a
   word). */
typedef struct UnkStruct_80057A54 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
} UnkStruct_80057A54;
SIZE_CHECK(UnkStruct_80057A54, 0x2C); /* as far as it is seen used */

/* A node of D_801F88D4's or D_801F88DC's list (func_80057B58), three of
   them in an UnkStruct_80058058.  unk8 to unk1C aren't seen used here. */
typedef struct UnkStruct_80057B58 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
} UnkStruct_80057B58;
SIZE_CHECK(UnkStruct_80057B58, 0x2C);

/* A node of D_801F88E0's list (func_80057E58). */
typedef struct UnkStruct_80057E58 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ UnkStruct_80055930 unk8; /* the head of a node of D_801F88D8's list */
} UnkStruct_80057E58;
SIZE_CHECK(UnkStruct_80057E58, 0x10); /* as far as it is seen used */

/* A node of D_801F88E4's list (func_80058058); it goes on past unk94. */
typedef struct UnkStruct_80058058 {
    /* 0x00 */ UnkStruct_80055930 unk0;
    /* 0x08 */ UnkStruct_80057B58 unk8;  /* in D_801F88D4's list */
    /* 0x34 */ UnkStruct_80057B58 unk34; /* in D_801F88D4's list */
    /* 0x60 */ UnkStruct_80057B58 unk60; /* in D_801F88DC's list */
    /* 0x8C */ s32 unk8C;
    /* 0x90 */ s32 unk90;
    /* 0x94 */ s32 unk94;
} UnkStruct_80058058;
SIZE_CHECK(UnkStruct_80058058, 0x98); /* as far as it is seen used */

/* 3370's .sdata (an extern, so reached through lui) */
extern s32 D_801F8538;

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
void func_800573B0(UnkStruct_80102C30 *q);
void func_80057404(void);
void func_8005740C(UnkStruct_80102C30 *q, u8 *src, s32 size, RECT *rect);
void func_8005751C(UnkStruct_80102C30 *q);
void func_800575C0(void);
void func_80057634(UnkStruct_80102C9C *anim);
s32 func_80057680(UnkStruct_80102C9C *anim, s16 dir, s16 frame);
void func_8005779C(UnkStruct_8005779C *n);
void func_800577DC(UnkStruct_8005779C *n);
void func_8005782C(UnkStruct_80055930 *l);
void func_80057860(UnkStruct_80057860 *n);
void func_8005789C(UnkStruct_80057860 *n, UnkStruct_80102C9C *anim);
void func_800578D4(UnkStruct_80057860 *n, s16 a, s16 b);
void func_800578FC(UnkStruct_80057860 *n);
void func_80057990(UnkStruct_80057860 *n);
void func_800579E0(UnkStruct_80055930 *l);
void func_80057A14(UnkStruct_80057A54 *n, s32 x);
void func_80057A54(UnkStruct_80057A54 *n, s32 x);
void func_80057A78(UnkStruct_80055930 *l);
void func_80057AB4(UnkStruct_80055930 *l);
void func_80057AE8(UnkStruct_80055930 *l);
void func_80057B24(UnkStruct_80055930 *l);
void func_80057B58(UnkStruct_80057B58 *n);
void func_80057B90(UnkStruct_80055930 *l);
void func_80057BCC(UnkStruct_80055930 *l);
void func_80057C00(UnkStruct_80055930 *l);
void func_80057C3C(UnkStruct_80055930 *l);
void func_80057DE8(UnkStruct_80055930 *l);
void func_80057E24(UnkStruct_80055930 *l);
void func_80057E58(UnkStruct_80057E58 *n);
void func_80057E9C(UnkStruct_80057E58 *n);
void func_80058058(UnkStruct_80058058 *n);
void func_800580AC(UnkStruct_80058058 *n);
void func_80058148(UnkStruct_80058058 *n);

#endif /* OBJ_46130_H */
