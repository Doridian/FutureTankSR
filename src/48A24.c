/* 48A24: files read from the CD (include/48A24.h). */
#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libc.h"
#include "game/heap.h"
#include "3370.h"
#include "48A24.h"

void func_80058224(s32 *pos) {
    CdInit();
}

/* The size of a file, in whole sectors' bytes; 0 if it isn't there. */
s32 func_80058244(s32 *pos, char *name) {
    CdlFILE file;
    s32 size;

    if (CdSearchFile(&file, name) == NULL) {
        size = 0;
    } else {
        size = (file.size + 0x7FF) & ~0x7FF;
    }
    return size;
}

/* Seeks to a file: its first sector in *pos (-1 if it isn't there). */
s32 func_80058284(s32 *pos, char *name) {
    CdlFILE file;
    u8 result[8]; /* not used: the frame has room for it */

    *pos = -1;
    if (CdSearchFile(&file, name) != NULL && CdControl(CdlSeekL, (u8 *) &file.pos, NULL)) {
        *pos = CdPosToInt(&file.pos);
        return 1;
    }
    return 0;
}

/* Reads `sectors` sectors from *pos on, and moves *pos past them. */
s32 func_800582EC(s32 *pos, u32 *buf, s32 sectors) {
    u8 result[8];
    CdlLOC loc;
    s32 status;

    CdIntToPos(*pos, &loc);
    if (CdControl(CdlSeekL, (u8 *) &loc, NULL) == 0) {
        return 0;
    }
    if (CdRead(sectors, buf, CdlModeSpeed) == 0) {
        return 0;
    }
    do {
        status = CdReadSync(1, result);
    } while (status > 0 && func_800144E8() == 0);
    if (status != 0) {
        CdInit();
        return 0;
    }
    *pos += sectors;
    return 1;
}

void func_800583BC(s32 *pos) {
}

/* Reads a whole file into buf, trying twice. */
s32 func_800583C4(s32 *pos, char *name, u32 *buf) {
    CdlFILE file;
    u8 result[8];
    s32 tries;
    s32 status;

    tries = 1;
    do {
        if (CdSearchFile(&file, name) != NULL && CdControl(CdlSetloc, (u8 *) &file.pos, NULL)
            && CdRead((file.size + 0x7FF) >> 11, buf, CdlModeSpeed)) {
            do {
                status = CdReadSync(1, result);
            } while (status > 0 && func_800144E8() == 0);
            if (status == 0) {
                func_800583BC(pos);
                return 1;
            }
            CdInit();
        }
    } while (--tries != -1);
    func_800583BC(pos);
    return 0;
}

/* The bytes left between the heap's bottom and top. */
static inline s32 func_800584B8_free(UnkStruct_8010304C *heap) {
    return (heap->unk0 - heap->unk4) * 4;
}

/* The heap's top: where it goes back to. */
static inline s32 func_800584B8_mark(UnkStruct_8010304C *heap) {
    return heap->unk0;
}

/* Takes size bytes, in words, off the heap's top. */
static inline void *func_800584B8_alloc(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        return NULL;
    }
    heap->unk0 -= words;
    return &heap->unk8[heap->unk0];
}

/* Loads a file whole into words taken off the heap's top. */
s32 func_800584B8(UnkStruct_800584B8 *file, char *name) {
    s32 size;
    void *data;

    file->unk0 = 0;
    size = func_80058244(&D_801F88F0, name);
    if (func_800584B8_free(&D_8010304C) >= size) {
        file->unk4 = func_800584B8_mark(&D_8010304C);
        data = func_800584B8_alloc(&D_8010304C, size);
        file->unk8 = file->unkC = data;
        if (func_800583C4(&D_801F88F0, name, data) == 0) {
            D_8010304C.unk0 = file->unk4;
        } else {
            file->unk0 = 1;
        }
    }
    return file->unk0;
}

/* Copies the next n bytes of a loaded file. */
s32 func_800585B4(UnkStruct_800584B8 *file, void *dst, s32 n) {
    if (file->unk0 == 0) {
        return 0;
    }
    memcpy(dst, file->unkC, n);
    file->unkC += n;
    return n;
}

/* Gives a loaded file's words back to the heap. */
void func_80058618(UnkStruct_800584B8 *file) {
    if (file->unk0 != 0) {
        D_8010304C.unk0 = file->unk4;
    }
}

s32 func_8005863C(s32 *pos, char *name) {
    return func_80058284(&D_801F88F0, name);
}

s32 func_80058664(s32 *pos, u32 *buf, s32 sectors) {
    return func_800582EC(&D_801F88F0, buf, sectors);
}

void func_8005868C(s32 *pos) {
    func_800583BC(&D_801F88F0);
}
