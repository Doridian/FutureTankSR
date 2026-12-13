/* Text: fonts (glyphs in one of the images, game/globals.h's D_801F85A4)
   and a text cursor that draws strings with them as POLY_FT4s, one a
   character, into the frame's pools (game/display.h).  4B16C has the
   functions (func_80062DA0 sets a cursor up, func_800628CC draws a string,
   func_800625FC starts a new line); 8E34's menus, 34B68 and 28D28 (which
   loads the fonts) use them.  Owner: 4B16C. */
#ifndef GAME_TEXT_H
#define GAME_TEXT_H

#include "common.h"

/* A character of a font: where in the image, and how wide. */
typedef struct UnkStruct_80085CC4_4 {
    /* 0x0 */ u8 unk0; /* u */
    /* 0x1 */ u8 unk1; /* v */
    /* 0x2 */ u8 unk2; /* width */
} UnkStruct_80085CC4_4;
SIZE_CHECK(UnkStruct_80085CC4_4, 0x3);

/* A font (D_80085CC4, D_80085CD0: .data, the 3370 piece). */
typedef struct UnkStruct_80085CC4 {
    /* 0x0 */ u8 unk0;                    /* the first character it has */
    /* 0x1 */ u8 unk1;                    /* its characters' height */
    /* 0x2 */ u8 unk2;
    /* 0x3 */ u8 unk3;
    /* 0x4 */ UnkStruct_80085CC4_4 *unk4; /* its characters, from unk0 on */
    /* 0x8 */ s16 unk8;                   /* its image (D_801F85A4's); < 0: none */
    /* 0xA */ u8 unkA[2];
} UnkStruct_80085CC4;
SIZE_CHECK(UnkStruct_80085CC4, 0xC);

/* A font's file, as func_800625A0 reads it. */
typedef struct UnkStruct_800625A0 {
    /* 0x0 */ u8 unk0;                    /* the first character it has */
    /* 0x1 */ u8 unk1;                    /* its characters' height */
    /* 0x2 */ u8 unk2;
    /* 0x3 */ UnkStruct_80085CC4_4 unk3[1]; /* its characters, from unk0 on */
} UnkStruct_800625A0;
SIZE_CHECK(UnkStruct_800625A0, 0x6);

/* A text cursor (func_80062DA0 sets one up). */
typedef struct UnkStruct_80062DA0 {
    /* 0x00 */ s16 unk0;  /* x */
    /* 0x02 */ s16 unk2;  /* y */
    /* 0x04 */ s16 unk4;  /* the characters' width, times (unk8 a shift) */
    /* 0x06 */ s16 unk6;  /* their height, times */
    /* 0x08 */ s16 unk8;  /* the shift of unk4 and unk6 */
    /* 0x0A */ s16 unkA;  /* the space between lines */
    /* 0x0C */ s16 unkC;  /* x of a new line */
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10; /* r */
    /* 0x12 */ s16 unk12; /* g */
    /* 0x14 */ s16 unk14; /* b */
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ s32 unk18; /* semi-transparent, and the bounds below are kept (func_80062DDC) */
    /* 0x1C */ s32 unk1C; /* the ordering table's entry */
    /* 0x20 */ s16 unk20; /* the bounds of what was drawn: x0, y0, x1, y1 */
    /* 0x22 */ s16 unk22;
    /* 0x24 */ s16 unk24;
    /* 0x26 */ s16 unk26;
    /* 0x28 */ UnkStruct_80085CC4 *unk28; /* the font */
} UnkStruct_80062DA0;
SIZE_CHECK(UnkStruct_80062DA0, 0x2C);

/* A text cursor on the stack is declared with this after its name:
   func_80062DA0 leaves its bounds (unk20 to unk26) as they were, and
   func_800628CC widens them with every character drawn, but only
   func_80062DDC's are read (func_80062DFC).  On the PlayStation they start
   as what the stack held, and never show; on the port they start at 0, not
   at whatever the host's stack held. */
#ifdef TARGET_PC
#define TEXT_ON_STACK = { 0 }
#else
#define TEXT_ON_STACK
#endif

extern UnkStruct_80085CC4 D_80085CC4;
extern UnkStruct_80085CC4 D_80085CD0;
extern UnkStruct_80085CC4 D_80085CDC;

void func_800625A0(UnkStruct_80085CC4 *font, UnkStruct_800625A0 *file, s16 image);
/* the height of a line */
s32 func_800625D0(UnkStruct_80062DA0 *text);
void func_800625FC(UnkStruct_80062DA0 *text);
/* the width of a string */
s16 func_80062660(UnkStruct_80062DA0 *text, char *s);
void func_800626F0(UnkStruct_80062DA0 *text, char *s, s16 width, s32 align);
void func_80062794(UnkStruct_80062DA0 *text, char *s);
/* draws a number */
void func_80062868(UnkStruct_80062DA0 *text, s32 n, s16 x, s16 y);
void func_800628CC(UnkStruct_80062DA0 *text, char *s, s16 x, s16 y);
void func_80062DA0(UnkStruct_80062DA0 *text, s32 ot);
void func_80062DDC(UnkStruct_80062DA0 *text);
void func_80062DFC(UnkStruct_80062DA0 *text);

#endif /* GAME_TEXT_H */
