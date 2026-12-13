/* 8E34: the pads as the menus read them (a direction held or pressed, a
   button pressed), and the menus: lists of items (UnkStruct_8001AED4),
   each a number or one of some strings, drawn with game/text.h's text. */
#ifndef OBJ_8E34_H
#define OBJ_8E34_H

#include "common.h"
#include "game/pad.h"
#include "game/text.h"

/* A menu's item (lists of them in .data, the 3370 piece: D_80090558 ...;
   the list ends with an item whose unk8 is NULL). */
typedef struct UnkStruct_8001A460 {
    /* 0x00 */ s32 unk0;    /* 1: a heading, skipped by the cursor; 0: it can be chosen */
    /* 0x04 */ s32 unk4;    /* 0: unk14 is a number, 1: an index into unkC */
    /* 0x08 */ char *unk8;  /* its label */
    /* 0x0C */ char **unkC; /* unk14's strings (unk4 1) */
    /* 0x10 */ s32 unk10;   /* what func_8001A68C gives when it is chosen */
    /* 0x14 */ s32 unk14;   /* its value, unk18..unk1C */
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;   /* the step of a number's value (unk4 0) */
} UnkStruct_8001A460;
SIZE_CHECK(UnkStruct_8001A460, 0x24);

/* A menu (D_801F8AF8, and on the stack of its callers). */
typedef struct UnkStruct_8001AED4 {
    /* 0x00 */ s32 unk0;                 /* the item at the cursor */
    /* 0x04 */ UnkStruct_8001A460 *unk4; /* its items */
    /* 0x08 */ const char *unk8;         /* its title */
    /* 0x0C */ s32 unkC;                 /* non-zero: with sounds */
    /* 0x10 */ UnkStruct_80062DA0 unk10; /* its text */
    /* 0x3C */ u32 unk3C;                /* when left, right, up, down began to be held (D_801F8538) */
    /* 0x40 */ u32 unk40;
    /* 0x44 */ u32 unk44;
    /* 0x48 */ u32 unk48;
    /* 0x4C */ s32 unk4C;                /* left, right, up, down held */
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ u32 unk5C;                /* frames held before it repeats (0x14) */
    /* 0x60 */ u32 unk60;                /* then every so many frames (4) */
    /* 0x64 */ s32 unk64;                /* left's or right's repeats with a sound (0x10) */
    /* 0x68 */ s32 unk68;                /* left's or right's repeats */
    /* 0x6C */ u8 unk6C[4];
} UnkStruct_8001AED4;
SIZE_CHECK(UnkStruct_8001AED4, 0x70);

/* pad i's direction held: up, down, left, right */
s32 func_80018634(UnkStruct_8008E6AC *pads, s32 i);
s32 func_80018710(UnkStruct_8008E6AC *pads, s32 i);
s32 func_800187F0(UnkStruct_8008E6AC *pads, s32 i);
s32 func_800188CC(UnkStruct_8008E6AC *pads, s32 i);
/* pad i's direction pressed (since the last call): up, down, left, right */
s32 func_800189AC(UnkStruct_8008E6AC *pads, s32 i);
s32 func_80018B1C(UnkStruct_8008E6AC *pads, s32 i);
s32 func_80018C8C(UnkStruct_8008E6AC *pads, s32 i);
s32 func_80018DFC(UnkStruct_8008E6AC *pads, s32 i);
/* func_80018F6C (cross or start pressed): game/pad.h */
/* triangle pressed */
s32 func_8001906C(UnkStruct_8008E6AC *pads, s32 i);
void func_800190FC(void);
/* Looks the pads' last buttons up in a list of cheat codes (func_800181CC's
   sequences) and does what the one found says; level: where a level
   chosen goes.  Non-zero when the game's state (D_801F8544) changed. */
s32 func_80019228(s32 *seq, s32 *level);
s32 func_8001944C(s32 *level);
s32 func_80019478(s32 *level);
void func_800194A4(void);
void func_800194E0(s32 missing, s32 arg1, const char *title, s32 level, s32 arg4, s32 players);
void func_800194E8(s32 *level);
void func_80019D30(s32 *level);
void func_8001A0E4(s32 *level);
void func_8001A460(UnkStruct_8001A460 *item, s32 sound);
void func_8001A544(UnkStruct_8001A460 *item, s32 sound);
void func_8001A624(UnkStruct_8001AED4 *menu);
/* A frame of a menu with pad i: what the item chosen gives, or -1. */
s32 func_8001A68C(UnkStruct_8001AED4 *menu, s32 i);
void func_8001AED4(UnkStruct_8001AED4 *menu, s32 y);
void func_8001B0CC(UnkStruct_8001AED4 *menu);
s32 func_8001B130(UnkStruct_8001AED4 *menu, s32 i);

/* The menus' items and the cheat codes (.data, the 3370 piece) */
extern UnkStruct_8001A460 D_8008FF44[]; /* the debug menu (func_800194E8) */
extern UnkStruct_8001A460 D_800900D0[11]; /* the sound test (func_800194E8) */
extern UnkStruct_8001A460 D_80090318[]; /* the debug menu (func_80019D30) */
extern UnkStruct_8001A460 D_80090558[]; /* Polygon Statistics */
extern UnkStruct_8001A460 D_800906C0[]; /* Memory Usage */
extern UnkStruct_8001A460 D_80090870[]; /* Level Breakdown */
/* The strings of the items whose value is one of them (their unkC, unk4
   1), as many as the link's labels hold: the 3370 piece's .data
   (D_8008FF44's and D_80090318's items, D_80090428) and .sdata */
extern char *D_8008FF04[9];
extern char *D_8008FF28[7];
extern char *D_8009025C[5];
extern char *D_80090270[33];
extern char *D_800902F4[6];
extern char *D_8009030C[3];
extern char *D_801F8668[2];
extern char *D_801F8694[2];
extern s32 D_80090A68[];
extern s32 D_80090B3C[];

#endif /* OBJ_8E34_H */
