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
   own (docs/DECOMPILING.md, "Pitfalls").  The two words after the arena
   are the struct's too: func_800130C8 reads and clears unkDB6EC through
   one register holding its address, as GCC does for a field too far from
   the struct's start for a 16-bit offset, not for a word of its own. */
#ifndef GAME_HEAP_H
#define GAME_HEAP_H

#include "common.h"

/* The arena's words.  The port's are a quarter more: what the game keeps
   there (the level's tables, 53F38's primitive pools, 4B16C's forms) is
   allocated by the host's sizeof, larger where it holds pointers or
   primitives, and in even words (heap_words_pc).  Measured against the
   emulator's RAM at the same places of the missions script (us), the
   host's bottom is 1.19 to 1.20 times the PlayStation's (the first
   mission 175,412 words to 147,274; the third, at its fullest, frame 8534,
   222,932 to 187,819), the top's files the same bytes: so whatever fills
   the PlayStation's 224,696 words fits in 1.25 times as many (280,870)
   with room to spare.  (With the PlayStation's own count the third
   mission came within 1,764 words of running short.) */
#ifdef TARGET_PC
#define HEAP_WORDS (0x36DB8 / 4 * 5)
#else
#define HEAP_WORDS 0x36DB8
#endif

typedef struct UnkStruct_8010304C {
    /* 0x0 */ s32 unk0;        /* index into unk8 of the lowest word handed out from the top */
    /* 0x4 */ s32 unk4;        /* index into unk8 of the first word not handed out from the bottom */
#ifdef TARGET_PC
    u32 unk8[HEAP_WORDS] __attribute__((aligned(8))); /* (heap_words_pc) */
#else
    /* 0x8 */ u32 unk8[HEAP_WORDS];
#endif
    /* 0xDB6E8 */ u32 unkDB6E8; /* the word after the arena: 0xC0C0C0C0
                                   while nothing ran over it (func_8001428C
                                   sets it, B9E8's func_8001C3DC checks it) */
    /* 0xDB6EC */ s32 unkDB6EC; /* set to 1 when the arena has no room for an
                                   allocation (func_800130C8 clears it) */
} UnkStruct_8010304C;
SIZE_CHECK(UnkStruct_8010304C, 0xDB6F0);

extern UnkStruct_8010304C D_8010304C;

#ifdef TARGET_PC
/* The fewest words the heap has had left, an allocation's taken out (below
   0: one that didn't fit), for the port's report (port/host/main.c). */
extern s32 port_heap_low;

/* An allocation's words on the port: even, so that every block is 8-aligned
   (the words start 8-aligned, and the marks the game gives back are its
   own, even too), as the host's 8-byte fields and pointers want; noted for
   the report. */
static inline u32 heap_words_pc(UnkStruct_8010304C *heap, u32 words) {
    s32 left;

    words = (words + 1) & ~1u;
    left = heap->unk0 - heap->unk4 - (s32) words;
    if (left < port_heap_low) {
        port_heap_low = left;
    }
    return words;
}
#endif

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

/* Takes size bytes, in words, off the heap's top; NULL (and unkDB6EC
   set) when there isn't room. */
static inline void *heap_alloc_top(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;

#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
        return NULL;
    }
    heap->unk0 -= words;
    return &heap->unk8[heap->unk0];
}

/* Takes size bytes, in words, off the heap's bottom. */
static inline void *heap_alloc_bottom(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;

#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
        return NULL;
    }
    heap->unk4 += words;
    return &heap->unk8[heap->unk4] - words;
}

/* Takes words off the heap's bottom, NULL (and unkDB6EC set) when there
   isn't room: heap_alloc_bottom counted in words, with one return (53F38's
   pools; written as heap_alloc_bottom, GCC makes other code). */
static inline void *heap_alloc_bottom_words(UnkStruct_8010304C *heap, u32 words) {
    u32 *p;

#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
        p = NULL;
    } else {
        heap->unk4 += words;
        p = &heap->unk8[heap->unk4] - words;
    }
    return p;
}

#endif /* GAME_HEAP_H */
