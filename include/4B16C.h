/* 4B16C: the memory card (the save files "bu00:BASCUS-94902" plus a letter,
   D_801DED1C), the saved game (D_801014A4) and the menus (D_801F8AA8). */
#ifndef OBJ_4B16C_H
#define OBJ_4B16C_H

#include "common.h"
#include "game/globals.h"
#include "psyq/libapi.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "game/camera.h"
#include "game/list.h"
#include "game/text.h"
#include "49BA0.h"
#include "game/pad.h"
#include "game/unit.h"

/* the memory card's files (D_801DED1C, in .data of the 3370 piece) */
typedef struct UnkStruct_801DED1C {
    /* 0x000 */ s32 unk0;
    /* 0x004 */ s32 unk4;                /* the state: 5 idle, 6 saving, 7 loading, 3 done, 8/9 failed, ... */
    /* 0x008 */ s32 unk8;                /* the files in unkC (up to 15) */
    /* 0x00C */ struct DIRENTRY unkC[16]; /* the card's files */
    /* 0x28C */ char unk28C[15][32];     /* each file's title */
    /* 0x46C */ s32 unk46C[15];          /* the list's files: an index into unkC, -1 for none
                                            (the original's code reaches it as D_801DF188 too) */
    /* 0x4A8 */ s32 unk4A8;              /* 1 once unkC is read */
    /* 0x4AC */ char unk4AC[0x1E];       /* func_8005AC20's file name ("bu00:" ...) */
    /* 0x4CA */ char unk4CA[0x22];       /* func_8005AC80's title */
    /* 0x4EC */ s32 unk4EC;
} UnkStruct_801DED1C;
SIZE_CHECK(UnkStruct_801DED1C, 0x4F0);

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
    /* 0x034 */ UnkStruct_800219C4_10 unk34; /* the player's unit's unk10 (func_8005B4AC) */
    /* 0x06C */ UnkStruct_80029944 unk6C;  /* its armour (unk6B4): unk6C * 100 / unk74, form items 200 + side (func_8005BCE0) */
    /* 0x074 */ UnkStruct_80029944 unk74;
    /* 0x07C */ UnkStruct_80029944 unk7C;  /* its shields (unk6C4): unk7C * 100 / unk84, form items 100 + side */
    /* 0x084 */ UnkStruct_80029944 unk84;
    /* 0x08C */ s32 unk8C;  /* the unit's unk7A0 */
    /* 0x090 */ s32 unk90;  /* its unk7A4 */
    /* 0x094 */ UnkStruct_8001D124 unk94[18]; /* the player's unit's gauges (its unk7A8, func_8005B4AC) */
    /* 0x1D8 */ u8 unk1D8[16][6];  /* per player (D_801F8588): items 500..505 held */
    /* 0x238 */ u16 unk238[16];    /* per player: a count (func_8005B98C) */
    /* 0x258 */ u16 unk258[16];    /* per player: a count of 500..550 (func_8005B9C0) */
    /* 0x278 */ u8 unk278[16];     /* by a vehicle's number: it may be chosen (func_8005FD88; D924
                                      sets one as its pick-up is taken, 8E34's codes the next or all) */
    /* 0x288 */ s32 unk288;        /* the sum of the words before it */
} UnkStruct_801014A4;
SIZE_CHECK(UnkStruct_801014A4, 0x28C);

/* A save file as it is on the memory card (func_8005C12C writes one,
   func_8005C564 reads one): the card's header (its title, its icon),
   then the saved game. */
typedef union UnkStruct_8005C12C {
    u8 bytes[0x800]; /* (func_8005C12C clears them) */
    struct {
        /* 0x000 */ char unk0[2];      /* "SC" */
        /* 0x002 */ u8 unk2;           /* the icon: 0x13, three frames */
        /* 0x003 */ u8 unk3;           /* how many blocks (1) */
        /* 0x004 */ u8 unk4[64];       /* the title, in Shift-JIS (3370's func_80017A8C) */
        /* 0x044 */ u8 unk44[0x1C];
        /* 0x060 */ u16 unk60[16];     /* the icon's CLUT (D_800D8DE8.unk5A8's, in VRAM) */
        /* 0x080 */ u8 unk80[3][0x80]; /* the icon's frames (D_800D8DE8.unk5AC's) */
        /* 0x200 */ UnkStruct_801014A4 unk200; /* the saved game */
    } file;
} UnkStruct_8005C12C;
SIZE_CHECK(UnkStruct_8005C12C, 0x800);

/* The forms (menus) of MENU0.MNU (func_800621DC reads them into
   D_801DF20C): each a list of items, of texts and of pictures, read off a
   stream of words onto the heap's bottom (game/heap.h). */

/* What an item of kind 8 shows: a unit (a vehicle) (its unk48). */
typedef struct UnkStruct_8005C9B0 {
    /* 0x00 */ SVECTOR unk0;  /* the camera's position */
    /* 0x08 */ SVECTOR unk8;  /* the camera's rotation */
    /* 0x10 */ struct UnkStruct_800219C4 *unk10; /* the unit shown */
    /* 0x14 */ UnkStruct_80043310 unk14; /* the camera */
} UnkStruct_8005C9B0;
SIZE_CHECK(UnkStruct_8005C9B0, 0x58);

/* An item of a form: something to select (func_8005C79C clears one,
   func_8005C9B0 reads one). */
typedef struct UnkStruct_8005C79C {
    /* 0x00 */ UnkStruct_80055930 unk0; /* in the form's list */
    /* 0x08 */ u8 unk8;   /* its kind (6 a number, 8 a unit, 9, 10, 12 the cursor, ...) */
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ DVECTOR unkC; /* where: x, y (func_8005DC38 copies it whole) */
    /* 0x10 */ s16 unk10; /* width */
    /* 0x12 */ s16 unk12; /* height */
    /* 0x14 */ char *unk14; /* its text (in D_801DF20C.unkAC) */
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C; /* its id; kinds 9, 10: an index of D_801DED1C.unk46C */
    /* 0x1E */ s16 unk1E; /* the id of the item paired with it (unk24) */
#if defined(TARGET_PC) && PORT_BIG_ENDIAN
    /* (a big-endian host lays bitfields out from the word's top: these are
       the PlayStation's bits of the word's value, the last first) */
    u32 unk20_13 : 19;
    u32 unk20_12 : 1;
    u32 unk20_11 : 1;
    s32 unk20_10 : 1;
    u32 unk20_9 : 1;
    u32 unk20_8 : 1;
    u32 unk20_0 : 8;
#else
    /* 0x20 */ u32 unk20_0 : 8; /* the player it is for: 0 either, 1, 2 */
    /* 0x21 */ u32 unk20_8 : 1; /* it can be selected */
    u32 unk20_9 : 1; /* its value steps (func_8005FF90) */
    s32 unk20_10 : 1; /* drawn semi-transparent (func_8005D514) */
    u32 unk20_11 : 1;
    u32 unk20_12 : 1;
    u32 unk20_13 : 19;
#endif
    /* 0x24 */ struct UnkStruct_8005C79C *unk24; /* the item paired with it */
    /* 0x28 */ CVECTOR unk28[4];
    /* 0x38 */ union {
        char **unk38;   /* its values' texts, in D_801DF20C.unkAC */
        u32 time;       /* kind 12: when it was shown (D_801F8538's) */
    } unk38;
    /* 0x3C */ s16 unk3C; /* its value */
    /* 0x3E */ s16 unk3E; /* the least */
    /* 0x40 */ s16 unk40; /* the most */
    /* 0x42 */ s16 unk42; /* the step */
    /* 0x44 */ u8 unk44;
    /* 0x45 */ u8 unk45;
    /* 0x46 */ u8 unk46;
    /* 0x47 */ u8 unk47;
    /* 0x48 */ UnkStruct_8005C9B0 *unk48; /* kind 8: the unit shown */
} UnkStruct_8005C79C;
SIZE_CHECK(UnkStruct_8005C79C, 0x4C);

/* A text of a form (func_8005C924 reads one, func_8005F810 draws it). */
typedef struct UnkStruct_8005C924 {
    /* 0x00 */ UnkStruct_80055930 unk0; /* in the form's list */
    /* 0x08 */ s16 unk8;  /* x; < 0: where the cursor is */
    /* 0x0A */ s16 unkA;  /* y */
    /* 0x0C */ char *unkC; /* in D_801DF20C.unkAC */
    /* 0x10 */ u8 unk10;  /* r */
    /* 0x11 */ u8 unk11;  /* g */
    /* 0x12 */ u8 unk12;  /* b */
    /* 0x13 */ u8 unk13;
} UnkStruct_8005C924;
SIZE_CHECK(UnkStruct_8005C924, 0x14);

/* A picture of a form (func_8005C8D4 reads one, func_8005D15C draws it). */
typedef struct UnkStruct_8005C8D4 {
    /* 0x00 */ UnkStruct_80055930 unk0; /* in the form's list */
    /* 0x08 */ s32 unk8;  /* its kind, 0..23: which of the level's images (D_800D8DE8.unk70) */
    /* 0x0C */ s16 unkC;  /* x */
    /* 0x0E */ s16 unkE;  /* y */
    /* 0x10 */ s16 unk10; /* width; 0: the image's */
    /* 0x12 */ s16 unk12; /* height */
} UnkStruct_8005C8D4;
SIZE_CHECK(UnkStruct_8005C8D4, 0x14);

/* A form as the file has it (func_800600A8 reads one). */
typedef struct UnkStruct_800600A8 {
    /* 0x00 */ UnkStruct_80055930 unk0; /* in D_801DF20C.unk0's list */
    /* 0x08 */ s32 unk8;  /* its number */
    /* 0x0C */ UnkStruct_8005C79C *unkC; /* its items */
    /* 0x10 */ UnkStruct_8005C924 *unk10; /* its texts */
    /* 0x14 */ UnkStruct_8005C8D4 *unk14; /* its pictures */
    /* 0x18 */ char *unk18; /* its background's file name's pattern (1C4B8's func_8002C348) */
    /* 0x1C */ char *unk1C; /* the file name, made from unk18 */
} UnkStruct_800600A8;
SIZE_CHECK(UnkStruct_800600A8, 0x20);

/* The form shown (func_8006032C sets it up from one of the file's;
   D_801F8AA8 points at it). */
typedef struct UnkStruct_800609B8 {
    /* 0x00 */ UnkStruct_8005C79C *unk0; /* the items */
    /* 0x04 */ UnkStruct_8005C924 *unk4; /* the texts */
    /* 0x08 */ UnkStruct_8005C8D4 *unk8; /* the pictures */
    /* 0x0C */ UnkStruct_8005C79C *unkC[2]; /* each player's selected item */
    /* 0x14 */ UnkStruct_8005C79C *unk14; /* the item of kind 12 */
    /* 0x18 */ s32 unk18[2];
    /* 0x20 */ s32 unk20; /* 0: both players choose, 1 or 2: that one */
    /* 0x24 */ s32 unk24; /* an item's id (0xFFFF: none) */
    /* 0x28 */ s32 unk28; /* an item's id (0xFFFF: none) */
    /* 0x2C */ s32 unk2C[2];
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 unk38; /* 1: it has a background (unk50) */
    /* 0x3C */ char unk3C[0x14]; /* the background's file name */
    /* 0x50 */ TIM_IMAGE unk50; /* the background */
    /* 0x64 */ s32 unk64; /* the heap's top before the background (D_8010304C.unk0) */
    /* 0x68 */ u32 *unk68; /* the background's file, off the heap's top */
    /* 0x6C */ s32 unk6C[2][4]; /* per player */
    /* 0x8C */ s32 unk8C;
    /* 0x90 */ s32 unk90;
    /* 0x94 */ s32 unk94; /* the greatest of the 16 vehicles' (D_800D38B0) */
    /* 0x98 */ s32 unk98;
    /* 0x9C */ s32 unk9C;
    /* 0xA0 */ s32 unkA0;
    /* 0xA4 */ s32 unkA4; /* the memory card is used: D_801DED1C is polled (func_8005B208) */
#if VERSION_EU
    /* 0xA8 */ s32 unkA8; /* it has an item of kind 9 (func_8005A9D0) */
    /* 0xAC */ s32 unkAC; /* it has an item of kind 10 */
#endif
} UnkStruct_800609B8;
#if VERSION_EU
SIZE_CHECK(UnkStruct_800609B8, 0xB0);
#else
SIZE_CHECK(UnkStruct_800609B8, 0xA8);
#endif

/* The forms (D_801DF20C, .data of the 3370 piece; 28D28 loads them with
   func_80062424). */
typedef struct UnkStruct_801DF20C {
    /* 0x00 */ UnkStruct_800600A8 *unk0; /* the file's forms */
    /* 0x04 */ UnkStruct_800609B8 unk4;  /* the form shown */
    /* 0xAC */ char *unkAC; /* the file's texts (the items', texts' text); eu: 0xB4 */
} UnkStruct_801DF20C;
#if VERSION_EU
SIZE_CHECK(UnkStruct_801DF20C, 0xB8);
#else
SIZE_CHECK(UnkStruct_801DF20C, 0xB0);
#endif

extern UnkStruct_801014A4 D_801014A4;
extern UnkStruct_801DED1C D_801DED1C;
extern char *D_801DECDC[];  /* the files' titles' words: " ALPHA", " BRAVO", ... */
extern s32 D_801F8AF0;      /* a common, after the libraries' .sbss */
extern UnkStruct_801DF20C D_801DF20C;
/* colours in .data (the 3370 piece; zero there, set where the asm doesn't
   name them), declared without a size (func_8005E528 keeps the address of
   [0] in a register, as GCC does for an array of unknown size): [0] the
   map's frame's sides, [1] its top and bottom (func_8005E528) */
extern CVECTOR D_8008EE84[];

/* What 3370 defines that 4B16C calls (not C yet). */
s32 func_80016ED0(void);   /* 0 when the card's events can't be opened */
void func_80017204(void);
s32 func_80017300(void);   /* the card's state: 1 when it is there */
s32 func_80017D6C(UnkStruct_8008E6AC *pads, s32 i);
/* 3370's .sdata, by player (3370's main sets them up; the saved game
   keeps them, func_8005BA8C) */
extern s32 D_801F8594[2];
extern s32 D_801F85C0[2];
extern s32 D_801F85C8[2];

void func_8005A96C(UnkStruct_801DED1C *card);
void func_8005A9D0(UnkStruct_801DED1C *card);
void func_8005AA24(UnkStruct_801DED1C *card);
void func_8005AA44(UnkStruct_801DED1C *card, s32 file);
s32 func_8005AA74(UnkStruct_801DED1C *card, s32 file, char *prefix);
void func_8005AADC(UnkStruct_801DED1C *card, char *dst, s32 as_word);
char *func_8005AC20(UnkStruct_801DED1C *card);
char *func_8005AC80(UnkStruct_801DED1C *card);
void func_8005ACD0(UnkStruct_801DED1C *card);
void func_8005AD24(UnkStruct_801DED1C *card);
#if VERSION_EU
s32 func_8005ADA4_eu(UnkStruct_801DED1C *card, s32 file, char *prefix);
#endif
s32 func_8005B090(UnkStruct_801DED1C *card, s32 file, void *buf, s32 size);
s32 func_8005B0CC(UnkStruct_801DED1C *card, char *name, void *buf, s32 size);
void func_8005B208(UnkStruct_801DED1C *card);
s32 func_8005B37C(UnkStruct_801014A4 *save);
void func_8005B388(UnkStruct_801014A4 *save, s32 player);
void func_8005B3C4(UnkStruct_801014A4 *save);
void func_8005B434(UnkStruct_801014A4 *save);
s32 func_8005B47C(UnkStruct_801014A4 *save);
void func_8005B4AC(UnkStruct_801014A4 *save);
void func_8005B750(UnkStruct_801014A4 *save, s32 item);
s32 func_8005B8C4(UnkStruct_801014A4 *save, s32 item);
void func_8005B98C(UnkStruct_801014A4 *save, s32 item);
void func_8005B9C0(UnkStruct_801014A4 *save, s32 item);
s32 func_8005B9FC(UnkStruct_801014A4 *save);
s32 func_8005BA4C(UnkStruct_801014A4 *save);
s32 func_8005BA6C(UnkStruct_801014A4 *save);
void func_8005BA8C(UnkStruct_801014A4 *save);
s32 func_8005BB38(UnkStruct_801014A4 *save);
void func_8005BCE0(UnkStruct_801014A4 *save, UnkStruct_800609B8 *form);
s32 func_8005C12C(UnkStruct_801014A4 *save, s32 slot);
s32 func_8005C3F0(UnkStruct_801014A4 *save);
s32 func_8005C564(UnkStruct_801014A4 *save, s32 slot);
void func_8005C6CC(s32 n, char *dst);
void func_8005C79C(UnkStruct_8005C79C *item);
void func_8005C8A0(UnkStruct_8005C79C *item);
void func_8005C8D4(UnkStruct_8005C8D4 *pic, UnkStruct_800593A0 *stream);
void func_8005C924(UnkStruct_8005C924 *text, UnkStruct_800593A0 *stream);
void func_8005C9B0(UnkStruct_8005C79C *item, UnkStruct_800593A0 *stream);
void func_8005CB98(void);
void func_8005CBA0(void);
void func_8005CBA8(void);
void func_8005CBB0(void);
void func_8005CBB8(UnkStruct_8005C79C *item);
void func_8005CC60(UnkStruct_8005C79C *item, s32 dx);
void func_8005CD3C(UnkStruct_8005C79C *item);
void func_8005CD84(UnkStruct_8005C79C *item);
void func_8005CF9C(UnkStruct_8005C79C *item);
void func_8005D15C(UnkStruct_8005C8D4 *pic);
void func_8005D328(UnkStruct_8005C8D4 *pic, s16 image);
void func_8005D514(UnkStruct_8005C79C *item, s16 image, s32 centre, s32 turns, s32 flip, s32 on_corner);
void func_8005D814(UnkStruct_8005C79C *item);
void func_8005DC38(UnkStruct_8005C79C *item);
void func_8005DE90(UnkStruct_8005C79C *item);
void func_8005E1B4(UnkStruct_8005C79C *item, s32 on_corner);
void func_8005E528(UnkStruct_8005C79C *item);
void func_8005F134(UnkStruct_8005C79C *item);
void func_8005F314(UnkStruct_8005C79C *item);
void func_8005F4F0(UnkStruct_8005C79C *item);
void func_8005F810(UnkStruct_8005C924 *text);
void func_8005F8D0(UnkStruct_8005C79C *item);
void func_8005FC30(UnkStruct_8005C79C *item);
s32 func_8005FCC0(UnkStruct_8005C79C *item);
s32 func_8005FD88(UnkStruct_8005C79C *item);
s32 func_8005FE8C(UnkStruct_8005C79C *item);
s32 func_8005FF90(UnkStruct_8005C79C *item);
s32 func_8005FFE8(UnkStruct_8005C79C *item);
s32 func_80060040(UnkStruct_8005C79C *item);
void func_8006004C(UnkStruct_8005C79C *item, s32 value);
void func_8006006C(UnkStruct_800600A8 *form);
void func_800600A8(UnkStruct_800600A8 *form, UnkStruct_800593A0 *stream);
void func_8006031C(void);
void func_80060324(void);
void func_8006032C(UnkStruct_800609B8 *form, UnkStruct_800600A8 *def);
void func_80060624(UnkStruct_800609B8 *form);
UnkStruct_8005C79C *func_800606B8(UnkStruct_800609B8 *form, s32 id);
s32 func_800606E0(UnkStruct_800609B8 *form, s32 id);
void func_80060720(UnkStruct_800609B8 *form, s32 id, s32 value);
void func_8006078C(UnkStruct_800609B8 *form);
void func_800608F8(UnkStruct_800609B8 *form);
/* (UnkStruct_800609B8 *form, s32 arg1), without a prototype: func_8005ACD0
   passes arg1, the other callers don't */
void func_800609B8();
void func_80060A90(UnkStruct_800609B8 *form);
void func_80060BD8(UnkStruct_800609B8 *form);
void func_80060C00(UnkStruct_800609B8 *form, s32 players);
s32 func_80060E68(UnkStruct_800609B8 *form, s32 player);
s32 func_80060F78(UnkStruct_800609B8 *form, s32 player);
s32 func_80061038(UnkStruct_800609B8 *form, s32 player);
s32 func_80061148(UnkStruct_800609B8 *form, s32 player);
void func_8006126C(UnkStruct_800609B8 *form, s32 player);
void func_80061804(UnkStruct_800609B8 *form);
void func_800618B4(UnkStruct_800609B8 *form);
void func_80061A38(UnkStruct_800609B8 *form);
s32 func_80061AF8(UnkStruct_800609B8 *form, const char *question);
s32 func_80061D68(UnkStruct_800609B8 *form, s32 player);
void func_80061DA0(UnkStruct_800609B8 *form, s32 player, s32 id);
s32 func_80061DEC(UnkStruct_800609B8 *form);
s32 func_80061E1C(UnkStruct_800609B8 *form, s32 player);
s32 func_80061E3C(UnkStruct_800609B8 *form);
void func_80061E70(UnkStruct_800609B8 *form, s32 id);
UnkStruct_800609B8 *func_8006213C(UnkStruct_801DF20C *forms, s32 n);
void func_800621D4(void);
s32 func_800621DC(UnkStruct_801DF20C *forms, char *name);
void func_8006241C(UnkStruct_801DF20C *forms);
s32 func_80062424(UnkStruct_801DF20C *forms, s32 which);
void func_800624C4(UnkStruct_801DF20C *forms);
void func_800624CC(char *s);
void func_80062658(void);
#if VERSION_EU
void func_80062920_eu(UnkStruct_801DF20C *forms, s32 dy);
#endif

#endif /* OBJ_4B16C_H */
