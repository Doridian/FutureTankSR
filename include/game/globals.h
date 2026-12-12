/* 3370's .sdata words that other objects use (3370 isn't C yet).  Each is a
   plain extern: maspsx reaches an extern through lui/addiu, not $gp
   (docs/DECOMPILING.md, "Data"), as the original's files did. */
#ifndef GAME_GLOBALS_H
#define GAME_GLOBALS_H

#include "common.h"
#include "psyq/libgte.h"

/* An image (sprite) in VRAM: D_801F85A4 points at an array of them (at
   D_800D8EA6's, D924 says); the HUD (34B68) and D924 index it. */
typedef struct UnkStruct_801F85A4 {
    /* 0x00 */ u16 unk0[16];    /* CLUTs: [0] its own, [1..15] it faded towards the level's
                                   colour, a step each (28D28); 34B68 draws things of the map
                                   with the one their cell says, 53F38 its patches with
                                   their cell's unkE */
    /* 0x20 */ u16 unk20;       /* a texture page */
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ u8 unk24[8];     /* the corners' u, v */
    /* 0x2C */ s16 unk2C;       /* width (u along its first edge) */
    /* 0x2E */ s16 unk2E;       /* v along its first edge (53F38) */
    /* 0x30 */ s16 unk30;       /* u along its second edge (53F38) */
    /* 0x32 */ s16 unk32;       /* height (v along its second edge) */
} UnkStruct_801F85A4;
SIZE_CHECK(UnkStruct_801F85A4, 0x34);

/* the players' vehicles, by number (28D28; D924 reads the first): two
   words that the game indexes by player as (&D_801F8514)[i], but 3370
   defines as two variables (func_80015388 reaches the second through $gp
   as a symbol of its own, where an array's [1] would be its address in a
   register) */
extern s32 D_801F8514;
extern s32 D_801F8518;
extern s32 D_801F8534; /* 1: the frame was drawn already (func_800141C8 sets it, 8E34's func_8001B0CC then skips DrawSync) */
extern u32 D_801F8538; /* the frame count, stepped by 3370's VSync callback (func_800141DC): messages', one-shots', animations' time (49BA0, 33060, D924, 46130, 5DD08) */
extern u32 D_801F853C; /* a frame counter, stepped with it: the CD track's time (49BA0) */
extern u16 D_801F8540; /* (33060 scales the cameras' steps by it; D924) */
extern u16 D_801F8542; /* (34B68's debug line shows it) */
extern s32 D_801F8548; /* 0..6 while D_801F8544 is 14: which message 34B68's func_800541AC shows */
extern s32 D_801F8550; /* (4B16C, D924; a cheat code toggles it, 8E34) */
extern s32 D_801F8554; /* (a cheat code toggles it, 8E34) */
extern s32 D_801F8570; /* non-zero: func_80057C70 sets an axis's value to its target once it is within its limits (46130; D924, 34B68; a cheat code sets it, 8E34) */
extern s32 D_801F863C; /* 0..2 (a cheat code steps it, 8E34) */
extern s32 D_801F8640; /* (main clears it; 8E34's debug menu sets it) */
extern s32 D_801F8644; /* (main clears it; 8E34's debug menu sets it) */
extern s32 D_801F8648; /* (main sets it; 8E34's debug menu sets it) */
extern s32 D_801F8578; /* the number of players, 1 or 2 ('%' in 1C4B8's file names' patterns, 33060, D924) */
extern s32 D_801F857C; /* the player whose messages are shown; the vehicle being loaded (49BA0, 28D28, 34B68) */
extern s32 D_801F8580; /* selects B9E8's func_8001C3DC's pool sizes ('@' in 1C4B8's file names' patterns) */
extern s32 D_801F8588; /* the player whose items are counted ('#' in 1C4B8's file names' patterns, 4B16C) */
extern s32 D_801F8598[]; /* by a unit's unk568 (34B68's func_800541AC: a number in a message) */
extern UnkStruct_801F85A4 *D_801F85A4; /* the images (34B68, D924) */
/* set with the drawing environment (B9E8): D_801F85D8 0xF0, 0x76 or 0x78,
   D_801F85DC 0x200 or 0xFC, as high and as wide as the part drawn into,
   give or take; 34B68 places the HUD with them */
extern s32 D_801F85D8;
extern s32 D_801F85DC;
extern SVECTOR D_801F864C; /* a position: 5DD08 copies a thing's there, 34B68's debug line shows its x and z */

#endif /* GAME_GLOBALS_H */
