/* The pads' state: D_8008E6AC, in .data (the 3370 piece, 0x518 bytes; the
   word stack's D_8008EBC4 follows it, game/stack.h).  3370 reads the pads
   into it (func_80017C34 on, func_80017EEC each frame); 8E34's
   func_80018F6C tests a button.  Used by 48EB4 and 49BA0 too; 1CCE8 uses
   unk4, D_8008E6B0.

   The original's files didn't all declare it alike, and GCC 2.7.2 -G8
   makes other code for each: 49BA0's code needs an object GCC doesn't take
   for small data (it keeps the address in a register, func_8005A458), as
   the whole 0x518 bytes are; 48EB4's needs one of 8 bytes or less (it then
   thinks the address is cheap and loads through it again, func_80058ECC),
   so 48EB4 reads the buttons through D_8008E6AC_48EB4 below, the same
   symbol seen as a one-word struct. */
#ifndef GAME_PAD_H
#define GAME_PAD_H

#include "common.h"

/* One pad, as InitPAD fills it, with each analog axis's calibration. */
typedef struct UnkStruct_80018284 {
    /* 0x000 */ u8 unk0[0x22];    /* InitPAD's buffer: [0] 0 when read, [1] the type
                                     (0x41 digital, 0x53 and 0x73 analog), [2] on the
                                     buttons, [4] on the axes */
    /* 0x022 */ u8 unk22[2];
    /* 0x024 */ s32 unk24;        /* the buffer's size: 0x22 */
    /* 0x028 */ s32 unk28[0x22];  /* each byte's lowest */
    /* 0x0B0 */ s32 unkB0[0x22];  /* each byte's dead zone's low end */
    /* 0x138 */ s32 unk138[0x22]; /* each byte's highest */
    /* 0x1C0 */ s32 unk1C0[0x22]; /* each byte's dead zone's high end */
    /* 0x248 */ s32 unk248;
    /* 0x24C */ s32 unk24C;
    /* 0x250 */ s32 unk250;
    /* 0x254 */ s32 unk254;
} UnkStruct_80018284;
SIZE_CHECK(UnkStruct_80018284, 0x258);

/* The pads. */
typedef struct UnkStruct_8008E6AC {
    /* 0x000 */ s32 unk0;   /* the buttons down, 16 bits a pad (0x40 skips a movie: 48EB4) */
    /* 0x004 */ s32 unk4;
    /* 0x008 */ s32 unk8;   /* the buttons down before */
    /* 0x00C */ s32 unkC;
    /* 0x010 */ s32 unk10;
    /* 0x014 */ s32 unk14;
    /* 0x018 */ s32 unk18;
    /* 0x01C */ s32 unk1C;
    /* 0x020 */ s32 unk20[16]; /* the last buttons pressed, for func_800181CC's sequences */
    /* 0x060 */ s32 unk60;     /* how many of unk20 */
    /* 0x064 */ s32 unk64;
    /* 0x068 */ UnkStruct_80018284 unk68[2];
} UnkStruct_8008E6AC;
SIZE_CHECK(UnkStruct_8008E6AC, 0x518);

extern UnkStruct_8008E6AC D_8008E6AC;

/* 48EB4's view (above): the buttons down, as an object of one word */
typedef struct UnkStruct_8008E6AC_48EB4 {
    /* 0x0 */ u32 unk0;
} UnkStruct_8008E6AC_48EB4;
SIZE_CHECK(UnkStruct_8008E6AC_48EB4, 0x4);
extern UnkStruct_8008E6AC_48EB4 D_8008E6AC_48EB4 __asm__(ASM_NAME("D_8008E6AC"));

void func_80017EEC(UnkStruct_8008E6AC *pad);            /* 3370: reads the pads */
s32 func_80018F6C(UnkStruct_8008E6AC *pads, s32 i); /* 8E34: pad i's cross or start pressed */

#endif /* GAME_PAD_H */
