/* The HUD's layout and colours: D_8008EE4C, in .data (the 3370 piece, zero
   in the executable; its owner isn't C yet).  1C4B8's func_8002BEA0 reads
   its 0x84 bytes whole from the level's .TUN file; 34B68 draws the HUD's
   gauges with them. */
#ifndef GAME_HUD_H
#define GAME_HUD_H

#include "common.h"
#include "psyq/libgte.h"

typedef struct UnkStruct_8008EE4C {
    /* 0x00 */ s32 unk0;      /* gauges' heights and their gaps (34B68's func_80055514) */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ CVECTOR unk1C; /* gauges' colours */
    /* 0x20 */ CVECTOR unk20;
    /* 0x24 */ CVECTOR unk24;
    /* 0x28 */ CVECTOR unk28;
    /* 0x2C */ CVECTOR unk2C;
    /* the radar's colours, by D_801F8A8C (blinking: 34B68's func_8005292C) */
    /* 0x30 */ CVECTOR unk30[2]; /* the mark at its centre */
    /* 0x38 */ CVECTOR unk38[2]; /* its box's sides, its top and bottom (4B16C's D_8008EE84) */
    /* 0x40 */ CVECTOR unk40[2]; /* the units on it */
    /* 0x48 */ CVECTOR unk48[2]; /* arrows to the units from spawn points 500 to 505 */
    /* 0x50 */ CVECTOR unk50[2]; /* D_80101484.unk18's that went off */
    /* 0x58 */ CVECTOR unk58[2]; /* arrows to the places (one player) */
    /* 0x60 */ CVECTOR unk60[2]; /* the places */
    /* 0x68 */ CVECTOR unk68;
    /* 0x6C */ CVECTOR unk6C;
    /* 0x70 */ CVECTOR unk70; /* the radar's ring (34B68's func_8005292C) */
    /* 0x74 */ CVECTOR unk74;
    /* 0x78 */ CVECTOR unk78; /* the radar's colours (34B68's func_80054820) */
    /* 0x7C */ CVECTOR unk7C;
    /* 0x80 */ CVECTOR unk80;
} UnkStruct_8008EE4C;
SIZE_CHECK(UnkStruct_8008EE4C, 0x84);

extern UnkStruct_8008EE4C D_8008EE4C;

#endif /* GAME_HUD_H */
