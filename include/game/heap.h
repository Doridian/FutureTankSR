/* The game's own allocator's arena (docs/DECOMPILING.md, "Headers"): one
   array of words in .data, handed out from the top down (unk0) and from
   the bottom up (unk4).  48A24's func_800584B8 and 28D28's level loader
   take a file's words off the top and give them back by restoring unk0;
   1C4B8 and 28D28 keep the level's tables at the bottom.  The debug menu's
   "Chantemar Heap:", "High Alloc:" and "Low Alloc:" probably show it;
   until the code that prints them says so, the names stay the addresses'.
   Defined in .data (the 3370 piece); its owner isn't C yet.

   The arithmetic is inline functions taking the heap's address, as the
   game's code has it: GCC 2.7.2 keeps that address in a register of its
   own (docs/DECOMPILING.md, "Pitfalls"). */
#ifndef GAME_HEAP_H
#define GAME_HEAP_H

#include "common.h"

typedef struct UnkStruct_8010304C {
    /* 0x0 */ s32 unk0;        /* index into unk8 of the lowest word handed out from the top */
    /* 0x4 */ s32 unk4;        /* index into unk8 of the first word not handed out from the bottom */
    /* 0x8 */ u32 unk8[0x36DB8]; /* up to D_801DE734 */
} UnkStruct_8010304C;
SIZE_CHECK(UnkStruct_8010304C, 0xDB6E8);

extern UnkStruct_8010304C D_8010304C;
/* set to 1 when the arena has no room for an allocation */
extern s32 D_801DE738;

/* The bytes left between the heap's bottom and top. */
static inline s32 heap_free(UnkStruct_8010304C *heap) {
    return (heap->unk0 - heap->unk4) * 4;
}

/* The heap's top: where it goes back to. */
static inline s32 heap_mark(UnkStruct_8010304C *heap) {
    return heap->unk0;
}

/* The heap's bottom: where the words taken from it so far end. */
static inline s32 heap_bottom(UnkStruct_8010304C *heap) {
    return heap->unk4;
}

/* Takes size bytes, in words, off the heap's top; NULL (and D_801DE738
   set) when there isn't room. */
static inline void *heap_alloc_top(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        return NULL;
    }
    heap->unk0 -= words;
    return &heap->unk8[heap->unk0];
}

/* Takes size bytes, in words, off the heap's bottom. */
static inline void *heap_alloc_bottom(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        return NULL;
    }
    heap->unk4 += words;
    return &heap->unk8[heap->unk4] - words;
}

/* Takes words off the heap's bottom, NULL (and D_801DE738 set) when there
   isn't room: heap_alloc_bottom counted in words, with one return (53F38's
   pools; written as heap_alloc_bottom, GCC makes other code). */
static inline void *heap_alloc_bottom_words(UnkStruct_8010304C *heap, u32 words) {
    u32 *p;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        p = NULL;
    } else {
        heap->unk4 += words;
        p = &heap->unk8[heap->unk4] - words;
    }
    return p;
}

#endif /* GAME_HEAP_H */
