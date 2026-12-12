/* 53BF0 (us 0x800633F0-0x80063738, eu 0x800638FC-0x80063C44): handwritten
   asm (docs/LAYOUT.md, "Handwritten code").  GCC can't match it, so the
   PlayStation build keeps asm/53BF0.s; this C is the port's (TARGET_PC
   only: tools/layout.py doesn't count it as the object's C), and gives the
   asm's results bit for bit, for every input the game can give it:
   tools/src/equiv_53BF0.c runs both on the same inputs (`make
   port-equiv-check`, docs/DECOMPILING.md "Handwritten code"). */
#ifdef TARGET_PC

#include <stdint.h>
#include "common.h"
#include "game/level.h"
#include "5DD08.h"
#include "53BF0.h"

/* 0x800633F0-0x80063420.  fn(arg) with $sp at sp - 4 bytes, back on the
   caller's stack after.  sp is on D_8008EBC4's stack, which is the
   scratchpad (3370's func_8001428C sets D_8008EBC4 to 0x1F800000, its top
   to 0x100 words): the
   switch is for speed, the callee's frames in the 1 KB of on-chip RAM.
   Nothing else depends on it: the callees (259C4's func_80035BA8 and
   func_80038014, 5DD08's func_8006D508) are ordinary compiled C that only
   touch their own frames, nothing yields or switches back mid-call, and
   the only code that reads the stack for what it holds, the gauges below,
   has no caller.  func_8006D534 sizes the room it gives the sort from the
   sort's depth (4 bytes a level).  So the port calls fn on its own stack. */
void func_800633F0(void *sp, void (*fn)(void *), void *arg) {
    (void) sp;
    fn(arg);
}

/* 0x80063420-0x800634AC.  The products are the asm's mult: bits 16-47 of
   the 64-bit product (two's complement, so taken unsigned), compared
   signed with the cap, then stored as their low byte (a negative scale
   stores what it wraps to, as the asm does). */
void func_80063420(s16 dist, UnkStruct_800D8DE8_5F8 *cell, s32 near, s32 scale) {
    u32 d;
    s32 a;
    s32 b;

    if (dist < near) {
        cell->unkE = 0;
        cell->unkF = 0;
        return;
    }
    d = (u32) (s32) dist - (u32) near;
    a = (s32) (u32) ((u64) ((s64) (s32) (d << 4) * scale) >> 16);
    b = (s32) (u32) ((u64) ((s64) (s32) (d << 7) * scale) >> 16);
    if (a >= 0x10) {
        a = 0xF;
    }
    cell->unkE = (u8) a;
    if (b >= 0x7F) {
        b = 0x7F;
    }
    cell->unkF = (u8) b;
}

/* 0x800634AC-0x800634E4.  a * a is multiplied and its result overwritten:
   the root is of b * b + b * b (the low 32 bits). */
s32 func_800634AC(s32 a, s32 b) {
    u32 bb = (u32) b * (u32) b;

    (void) a;
    return func_800634E4((s32) (bb + bb));
}

/* 0x800634E4-0x80063530.  Below -0x10000, 0xFFFF; else the asm's bit-by-bit
   loop as it is: 16 steps, one bit of the root a step, the compare signed
   and the shifts unsigned.  For x >= 0 that is the root rounded to the
   nearest (checked for every such x); x from -0x10000 to -1 goes through
   the loop too and gives 0 (the remainder stays negative, so no bit is
   ever set). */
s32 func_800634E4(s32 x) {
    u32 rem = (u32) x;
    u32 root;
    u32 bit = 0x80000000;

    if (x < (s32) 0xFFFF0000) {
        return 0xFFFF;
    }
    root = 0xFFFF0000 ^ bit;
    do {
        root >>= 1;
        if ((s32) root < (s32) rem) {
            rem -= root;
            root |= bit;
        }
        bit >>= 2;
        root ^= bit;
    } while (bit != 0);
    return (s32) (root >> 1);
}

static void swap(UnkStruct_8006D534_Entry *a, UnkStruct_8006D534_Entry *b) {
    UnkStruct_8006D534_Entry t = *a;

    *a = *b;
    *b = t;
}

/* 0x80063530-0x80063670.  The quicksort of base[lo..hi) by unk4 (signed),
   ascending, not stable: the middle entry ((lo + hi) / 2) is the pivot,
   swapped to lo; each later entry below it is swapped up to the end of the
   run below; the pivot is swapped to that run's end, at m; then [lo, m)
   and [m + 1, hi).  Ranges of fewer than two entries are left alone.

   Between the two halves the asm keeps one word on its stack, state << 24
   | m << 8 | hi (hi not masked), and takes the second half's ends back as
   ((word >> 8) & 0xFF) + 1 and word & 0xFF: a list of 256 entries or more
   loses the high bits of its ends there, and the C keeps that word too.
   The state (which return to take) is 0, 1 or 2 while m < 0x10000; past
   that the asm returns into the wrong place, which no list the game makes
   comes near (its lists are on the 1 KB scratchpad or 3370's 2 KB stack,
   8 bytes an entry).  The second half is the asm's last call, so it is a
   loop here; the first is a call, as deep as the asm's. */
static void func_80063530(UnkStruct_8006D534_Entry *base, s32 lo, s32 hi) {
    UnkStruct_8006D534_Entry *first;
    UnkStruct_8006D534_Entry *end;
    UnkStruct_8006D534_Entry *mid;
    UnkStruct_8006D534_Entry *last;
    UnkStruct_8006D534_Entry *e;
    s16 pivot;
    u32 m;
    u32 word;

    while (lo < hi - 1) {
        first = &base[lo];
        end = &base[hi];
        mid = &base[(u32) (lo + hi) >> 1];
        pivot = mid->unk4;
        swap(first, mid);
        last = first;
        e = first + 1;
        do {
            if (e->unk4 < pivot) {
                last++;
                swap(last, e);
            }
            e++;
        } while (e < end);
        swap(last, first);
        m = (u32) (last - base);
        word = (m << 8) | (u32) hi;
        func_80063530(base, lo, (s32) m);
        lo = (s32) ((word >> 8) & 0xFF) + 1;
        hi = (s32) (word & 0xFF);
    }
}

/* 0x80063670-0x8006369C (an entry inside func_80063530's asm).  The count
   is the asm's, 8 bytes an entry, the byte distance shifted unsigned
   (which matters only for an end before start, which the game never
   passes). */
void func_80063670(UnkStruct_8006D534_Entry *start, UnkStruct_8006D534_Entry *end) {
    u32 n = ((u32) (end - start) << 3) >> 3;

    func_80063530(start, 0, (s32) n);
}

/* 0x8006369C-0x800636C4.  The n words below sp (from sp[-1] down), as the
   asm's below $sp. */
u32 *func_8006369C(u32 *sp, s32 n) {
    u32 count = (u32) n;
    u32 i;

    for (i = 0; i != count; i++) {
        *(sp - 1 - i) = 0xAAAAAAAA;
    }
    return sp;
}

/* 0x800636C4-0x80063738.  Scans down from the word below sp: the first run
   of 0xAAAAAAAA that lasts to lo gives its top; a run that stops above lo
   is passed over.  The asm compares the addresses signed; the C compares
   them as integers so that it never points below lo. */
u32 *func_800636C4(u32 *sp, u32 *lo) {
    intptr_t p = (intptr_t) (sp - 1);
    intptr_t bottom = (intptr_t) lo;
    intptr_t top;

    for (;;) {
        if (p < bottom) {
            return NULL;
        }
        if (*(u32 *) p == 0xAAAAAAAA) {
            top = p;
            do {
                p -= sizeof(u32);
                if (p < bottom) {
                    return (u32 *) top;
                }
            } while (*(u32 *) p == 0xAAAAAAAA);
        } else {
            p -= sizeof(u32);
        }
    }
}

#endif /* TARGET_PC */
