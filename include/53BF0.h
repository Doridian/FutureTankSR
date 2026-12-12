/* 53BF0 (us 0x800633F0-0x80063738): handwritten asm (docs/LAYOUT.md,
   "Handwritten code"), which the PlayStation build keeps.  src/53BF0.c has
   the port's C (TARGET_PC only), which tools/src/equiv_53BF0.c checks
   against the asm (`make port-equiv-check`). */
#ifndef OBJ_53BF0_H
#define OBJ_53BF0_H

#include "common.h"

struct UnkStruct_800D8DE8_5F8; /* game/level.h */
struct UnkStruct_8006D534_Entry; /* 5DD08.h */

/* in address order */

/* fn(arg) with $sp at sp - 4 bytes (on D_8008EBC4's stack, game/stack.h) */
void func_800633F0(void *sp, void (*fn)(void *), void *arg);

/* 259C4's func_800351E4 with the division done beforehand: cell's unkE and
   unkF from its distance dist, 0 nearer than near, else (dist - near) times
   scale (0x10000 / (far - near)) in 16ths (to 15) and 128ths (to 0x7F) */
void func_80063420(s16 dist, struct UnkStruct_800D8DE8_5F8 *cell, s32 near, s32 scale);

/* func_800634E4(b * b * 2): a's square is worked out and dropped (nothing
   calls it) */
s32 func_800634AC(s32 a, s32 b);

/* the square root of x, rounded to the nearest (0 from -0x10000 to 0,
   0xFFFF below -0x10000) */
s32 func_800634E4(s32 x);

/* sorts start..end by unk4, a quicksort (func_80063530, inside it) */
void func_80063670(struct UnkStruct_8006D534_Entry *start, struct UnkStruct_8006D534_Entry *end);

#ifdef TARGET_PC
/* The two stack gauges, which nothing calls: the asm works from $sp, the
   port's C from sp. */
/* fills the n words below sp with 0xAAAAAAAA; returns sp */
u32 *func_8006369C(u32 *sp, s32 n);
/* the top of the run of 0xAAAAAAAA words below sp that reaches down to lo
   (how deep the stack never went); NULL when lo's word isn't one */
u32 *func_800636C4(u32 *sp, u32 *lo);
#endif

#endif /* OBJ_53BF0_H */
