/* Messages: D924 queues them in D_80090E78 to be handled this frame or
   holds them in D_800910BC until their time (both in .data, the 3370
   piece; their owner isn't C yet); 1F950, 259C4 and 2E710 send them. */
#ifndef GAME_MESSAGE_H
#define GAME_MESSAGE_H

#include "common.h"
#include "psyq/libgte.h"

/* a message: queued in D_80090E78 to be handled this frame, or held in
   D_800910BC until the frame count reaches unk10 (also 1F950's and
   259C4's) */
typedef struct UnkStruct_8002BB90 {
    /* 0x00 */ struct UnkStruct_8002BB90 *next;
    /* 0x04 */ u8 unk4;  /* what it is */
    /* 0x05 */ u8 unk5;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ union {
        s32 value;                          /* a script's (1F950's func_8002F978) */
        struct UnkStruct_800D8DE8_5F8 *cell; /* kinds 2 and 3: the cell whose thing goes (2E710) */
    } unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10; /* when, in D_801F8538's frames */
    /* 0x14 */ SVECTOR unk14; /* where */
    /* 0x1C */ SVECTOR unk1C;
} UnkStruct_8002BB90;
SIZE_CHECK(UnkStruct_8002BB90, 0x24);

/* this frame's messages: unk0[0..unk240) (1F950's func_800331D0 runs the
   scripts' event handler for each) */
typedef struct UnkStruct_80090E78 {
    /* 0x000 */ UnkStruct_8002BB90 unk0[16];
    /* 0x240 */ s32 unk240;
} UnkStruct_80090E78;
SIZE_CHECK(UnkStruct_80090E78, 0x244);

/* messages held for later: unk240 those waiting, sorted by time (1F950's
   scheduled script events), unk244 the free ones; 1F950 reaches them as
   labels of their own, D_800912FC and D_80091300 */
typedef struct UnkStruct_800910BC {
    /* 0x000 */ UnkStruct_8002BB90 unk0[16];
    /* 0x240 */ UnkStruct_8002BB90 *unk240;
    /* 0x244 */ UnkStruct_8002BB90 *unk244;
} UnkStruct_800910BC;
SIZE_CHECK(UnkStruct_800910BC, 0x248);

extern UnkStruct_80090E78 D_80090E78;
extern UnkStruct_800910BC D_800910BC;

/* The next free message of this frame's queue, NULL when it is full
   (inline in D924's func_8002BB90, 1F950, 259C4 and 2E710). */
static inline UnkStruct_8002BB90 *func_8002BB90_new(void) {
    UnkStruct_80090E78 *queue = &D_80090E78;

    if (queue->unk240 < 16) {
        return &queue->unk0[queue->unk240++];
    }
    return NULL;
}

#endif /* GAME_MESSAGE_H */
