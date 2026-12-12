/* A stack of words beside the CPU's: D_8008EBC4 points at its words and
   D_8008EBC8 holds its two ends, in .data (the 3370 piece; its owner isn't
   C yet).  A function takes its scratch space off the top
   (&D_8008EBC4[unk0 -= n], growing down) and gives it back by restoring
   unk0; func_800633F0 (53BF0.h, handwritten) runs a function with $sp moved
   onto it.  unk4 is taken from the bottom up.  Used by 34B68 and 5DD08.

   D_8008EBC8 must stay a struct of 8 bytes: GCC 2.7.2 -G8 sees it as small
   data, as the original's code did. */
#ifndef GAME_STACK_H
#define GAME_STACK_H

#include "common.h"

typedef struct UnkStruct_8008EBC8 {
    /* 0x0 */ s32 unk0; /* the top: index into D_8008EBC4 */
    /* 0x4 */ s32 unk4; /* the bottom: index into D_8008EBC4 */
} UnkStruct_8008EBC8;
SIZE_CHECK(UnkStruct_8008EBC8, 0x8);

/* A word of the stack.  On the port it is 8 bytes: a function's frame is
   counted in words, and its structures hold pointers, 8 bytes on the host
   (docs/PORT.md, "Where pointers are 8 bytes"). */
#ifdef TARGET_PC
typedef s64 StackWord;
#else
typedef s32 StackWord;
#endif

extern StackWord *D_8008EBC4;
extern UnkStruct_8008EBC8 D_8008EBC8;

/* A second such stack, of 0x200 words (3370's D_80085448; main sets it
   up), in .data (3370's): 5DD08 takes its lists from it when D_8008EBC4's
   is short of room.  Three words, each its own symbol: the original's
   code reaches each with its own lui, as GCC -G8 does a small one. */
extern s32 D_80085C48;  /* the top: index into D_80085C50 */
extern s32 D_80085C4C;  /* the bottom: index into D_80085C50 */
extern s32 *D_80085C50; /* its words */

#endif /* GAME_STACK_H */
