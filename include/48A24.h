/* 48A24: reading files from the CD (CdSearchFile, CdRead) into the heap's
   top (game/heap.h) and from there into the callers' buffers.  The
   functions that take an `s32 *` take the reading position (a sector
   number, CdPosToInt's) and update it; the four wrappers at the end take
   one too and ignore it, using D_801F88F0. */
#ifndef OBJ_48A24_H
#define OBJ_48A24_H

#include "common.h"

/* a file loaded whole by func_800584B8, read from with func_800585B4 */
typedef struct UnkStruct_800584B8 {
    /* 0x0 */ s32 unk0; /* 1 once loaded */
    /* 0x4 */ s32 unk4; /* the heap's unk0 before the load, given back by func_80058618 */
    /* 0x8 */ u8 *unk8; /* the file's first byte */
    /* 0xC */ u8 *unkC; /* the next byte func_800585B4 reads */
} UnkStruct_800584B8;
SIZE_CHECK(UnkStruct_800584B8, 0x10);

/* the reading position the wrappers use: .sdata, defined elsewhere (us's
   0x801F88F0, before 48EB4's .sdata) */
extern s32 D_801F88F0;

void func_80058224(s32 *pos);
s32 func_80058244(s32 *pos, char *name);
s32 func_80058284(s32 *pos, char *name);
s32 func_800582EC(s32 *pos, u32 *buf, s32 sectors);
void func_800583BC(s32 *pos);
s32 func_800583C4(s32 *pos, char *name, u32 *buf);
s32 func_800584B8(UnkStruct_800584B8 *file, char *name);
s32 func_800585B4(UnkStruct_800584B8 *file, void *dst, s32 n);
void func_80058618(UnkStruct_800584B8 *file);
s32 func_8005863C(s32 *pos, char *name);
s32 func_80058664(s32 *pos, u32 *buf, s32 sectors);
void func_8005868C(s32 *pos);

#endif /* OBJ_48A24_H */
