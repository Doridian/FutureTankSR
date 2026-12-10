/* 3370's .sdata words that other objects use (3370 isn't C yet).  Each is a
   plain extern: maspsx reaches an extern through lui/addiu, not $gp
   (docs/DECOMPILING.md, "Data"), as the original's files did. */
#ifndef GAME_GLOBALS_H
#define GAME_GLOBALS_H

#include "common.h"

extern u32 D_801F8538; /* a frame counter: messages', one-shots', animations' time (49BA0, 33060, D924, 46130, 5DD08) */
extern u32 D_801F853C; /* a frame counter: the CD track's time (49BA0) */
extern u16 D_801F8540; /* (33060 scales the cameras' steps by it; D924) */
extern s32 D_801F8550; /* (4B16C, D924) */
extern s32 D_801F8578; /* the number of players, 1 or 2 ('%' in 1C4B8's file names' patterns, 33060, D924) */
extern s32 D_801F857C; /* the player whose messages are shown; the vehicle being loaded (49BA0, 28D28, 34B68) */
extern s32 D_801F8580; /* selects B9E8's func_8001C3DC's pool sizes ('@' in 1C4B8's file names' patterns) */
extern s32 D_801F8588; /* the player whose items are counted ('#' in 1C4B8's file names' patterns, 4B16C) */
/* set with the drawing environment (B9E8): D_801F85D8 0xF0, 0x76 or 0x78,
   D_801F85DC 0x200 or 0xFC, as high and as wide as the part drawn into,
   give or take; 34B68 places the HUD with them */
extern s32 D_801F85D8;
extern s32 D_801F85DC;

#endif /* GAME_GLOBALS_H */
