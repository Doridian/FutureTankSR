/* 4B16C: the memory card (the save files "bu00:BASCUS-94902" plus a letter,
   D_801DED1C), the saved game (D_801014A4) and the menus (D_801F8AA8). */
#ifndef OBJ_4B16C_H
#define OBJ_4B16C_H

#include "common.h"
#include "psyq/libapi.h"

/* the memory card's files (D_801DED1C, in .data of the 3370 piece) */
typedef struct UnkStruct_801DED1C {
    /* 0x000 */ s32 unk0;
    /* 0x004 */ s32 unk4;                /* the state: 5 idle, 6 saving, 7 loading, 3 done, 8/9 failed, ... */
    /* 0x008 */ s32 unk8;                /* the files in unkC (up to 15) */
    /* 0x00C */ struct DIRENTRY unkC[16]; /* the card's files */
    /* 0x28C */ char unk28C[15][32];     /* each file's title */
    /* 0x46C */ s32 unk46C[15];          /* the list's files: an index into unkC, -1 for none */
    /* 0x4A8 */ s32 unk4A8;              /* 1 once unkC is read */
    /* 0x4AC */ char unk4AC[0x1E];       /* func_8005AC20's file name ("bu00:" ...) */
    /* 0x4CA */ char unk4CA[0x22];       /* func_8005AC80's title */
    /* 0x4EC */ s32 unk4EC;
} UnkStruct_801DED1C;
SIZE_CHECK(UnkStruct_801DED1C, 0x4F0);

/* a record of the saved game (D_801014A4's unk94) */
typedef struct UnkStruct_801014A4_94 {
    /* 0x00 */ u8 unk0[16];
    /* 0x10 */ s16 unk10;
} UnkStruct_801014A4_94;
SIZE_CHECK(UnkStruct_801014A4_94, 0x12);

/* the saved game (D_801014A4): what a save file holds, with a sum of its
   words after them (func_8005B47C) */
typedef struct UnkStruct_801014A4 {
    /* 0x000 */ s32 unk0;   /* 0x1002 in a valid file */
    /* 0x004 */ s32 unk4[2];
    /* 0x00C */ s32 unkC[2];
    /* 0x014 */ s32 unk14;
    /* 0x018 */ s32 unk18[2];
    /* 0x020 */ s32 unk20;
    /* 0x024 */ u16 unk24;
    /* 0x026 */ u16 unk26;
    /* 0x028 */ u16 unk28;
    /* 0x02A */ s16 unk2A;
    /* 0x02C */ s32 unk2C;
    /* 0x030 */ s32 unk30;
    /* 0x034 */ s32 unk34[14];
    /* 0x06C */ u8 unk6C[32];
    /* 0x08C */ s32 unk8C;
    /* 0x090 */ s32 unk90;
    /* 0x094 */ UnkStruct_801014A4_94 unk94[18];
    /* 0x1D8 */ u8 unk1D8[16][6];  /* per player (D_801F8588): items 500..505 held */
    /* 0x238 */ u16 unk238[16];    /* per player: a count (func_8005B98C) */
    /* 0x258 */ u16 unk258[16];    /* per player: a count of 500..550 (func_8005B9C0) */
    /* 0x278 */ u8 unk278[16];
    /* 0x288 */ s32 unk288;        /* the sum of the words before it */
} UnkStruct_801014A4;
SIZE_CHECK(UnkStruct_801014A4, 0x28C);

/* a menu (func_800609B8; not typed yet) */
typedef struct UnkStruct_800609B8 UnkStruct_800609B8;

extern UnkStruct_801014A4 D_801014A4;
extern UnkStruct_801DED1C D_801DED1C;
extern char *D_801DECDC[];  /* the files' titles' words: " ALPHA", " BRAVO", ... */
extern s32 D_801F8588;      /* the player whose items are counted */
extern s32 D_801F8550;
extern s32 D_801F8AF0;      /* a common, after the libraries' .sbss */

/* What 3370 defines that 4B16C calls (not C yet). */
void func_80016ED0(void);
void func_80017204(void);
s32 func_80017300(void);   /* the card's state: 1 when it is there */
void func_800175A8(char *name);
s8 func_800179AC(char *name, void *buf, s32 size);

void func_8005A96C(UnkStruct_801DED1C *card);
void func_8005A9D0(UnkStruct_801DED1C *card);
void func_8005AA24(UnkStruct_801DED1C *card);
void func_8005AA44(UnkStruct_801DED1C *card, s32 file);
s32 func_8005AA74(UnkStruct_801DED1C *card, s32 file, char *prefix);
#if VERSION_EU
s32 func_8005ADA4_eu(UnkStruct_801DED1C *card, s32 file, char *prefix);
#endif
void func_8005AADC(UnkStruct_801DED1C *card, char *dst, s32 as_word);
char *func_8005AC20(UnkStruct_801DED1C *card);
char *func_8005AC80(UnkStruct_801DED1C *card);
void func_8005ACD0(UnkStruct_801DED1C *card);
s8 func_8005B090(UnkStruct_801DED1C *card, s32 file, void *buf, s32 size);
s32 func_8005B0CC(UnkStruct_801DED1C *card, char *name, void *buf, s32 size);
s32 func_8005B37C(UnkStruct_801014A4 *save);
void func_8005B388(UnkStruct_801014A4 *save, s32 player);
void func_8005B3C4(UnkStruct_801014A4 *save);
void func_8005B434(UnkStruct_801014A4 *save);
s32 func_8005B47C(UnkStruct_801014A4 *save);
void func_8005B98C(UnkStruct_801014A4 *save, s32 item);
void func_8005B9C0(UnkStruct_801014A4 *save, s32 item);
s32 func_8005B9FC(UnkStruct_801014A4 *save);
u16 func_8005BA4C(UnkStruct_801014A4 *save);
u16 func_8005BA6C(UnkStruct_801014A4 *save);
void func_8005C6CC(s32 n, char *dst);
void func_8005CB98(void);
void func_8005CBA0(void);
void func_8005CBA8(void);
void func_8005CBB0(void);
void func_8006031C(void);
void func_80060324(void);
void func_800609B8(UnkStruct_800609B8 *menu, s32 arg1);
void func_800621D4(void);
void func_800624C4(void);
void func_80062658(void);

#endif /* OBJ_4B16C_H */
