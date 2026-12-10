/* What 3370 (us 0x80012B70-0x80018634, the game's first object) defines
   that other objects use, and the structs it shows best, by address
   (docs/DECOMPILING.md, "Headers").  3370 starts and stops the machine
   (func_8001420C, func_80014254, func_8001428C), keeps the frame count,
   shows the CD-wait blinker (func_80014398, func_800144E8), reads the
   memory card (func_80017300 on) and the pads (func_80017C34 on). */
#ifndef OBJ_3370_H
#define OBJ_3370_H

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

/* The pads (D_8008E6AC). */
typedef struct UnkStruct_8008E6AC {
    /* 0x000 */ s32 unk0;   /* the buttons down, 16 bits a pad */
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

/* the frame count, stepped by the VSync callback (func_800141DC) */
extern s32 D_801F8538;
extern s32 D_801F853C;

void func_800141DC(void);
/* polled while a CD read is waiting (48A24): non-zero gives up on it */
s32 func_800144E8(void);
void func_80017C34(UnkStruct_80018284 *pad);
void func_80017C84(UnkStruct_8008E6AC *pads);
void func_800181AC(UnkStruct_8008E6AC *pads);

#endif /* OBJ_3370_H */
