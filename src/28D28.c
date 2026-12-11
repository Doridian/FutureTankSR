/* 28D28: the level loader (include/28D28.h). */
#include "common.h"
#include "psyq/libc.h"
#include "game/heap.h"
#include "48A24.h"
#include "1C4B8.h"
#include "28D28.h"

/* .sdata of the 3370 piece reached through $gp: declared here as the
   original's file did (tentative definitions, docs/DECOMPILING.md,
   "Globals and $gp"), defined by the asm. */
char *D_801F8890; /* the tag every .LVL chunk starts with */

/* 28D28's .sbss, still defined by the asm (its users aren't all C yet):
   tentative definitions, for $gp. */
s32 D_801F8A60; /* the kind of .LVL file: 2 and 0 parse differently */
s32 D_801F8A6C; /* the vehicle being loaded */

/* Copies a file name's pattern, its first ~ replaced by n's tens and the
   others by its units. */
void func_80038528(char *pattern, char *dst, s32 n) {
    s32 count = 0;
    char c;

    while ((c = *pattern) != 0) {
        if (c == '~') {
            count++;
            if (count == 1) {
                *dst = n / 10 + '0';
            } else {
                *dst = n % 10 + '0';
            }
        } else {
            *dst = c;
        }
        pattern++;
        dst++;
    }
    *dst = 0;
}

#ifdef NON_MATCHING
/* 166 differing words (us 166, eu 166): the level pointer is copied to $v1 at the start and stored after the `if` */
/* Loads a level: its .TUN file, its .LVL file, its vehicles' and its .AI
   file; 0 (and the CD reset) if any fails. */
s32 func_800385B8(UnkStruct_800D8DE8 *level, s32 at, s32 percent) {
    char name[40];
    char ai[40];
    s32 ret;

    D_801F8580 = at;
    if (at == 0) {
        D_801F8584 = 0;
    }
    level->unkC = heap_bottom(&D_8010304C);
    D_801F8578 = percent;
    D_801F85EC = heap_bottom(&D_8010304C);
    if (func_80062424(&D_801DF20C, at) == 0) {
        goto fail;
    }
    D_801F85EC = heap_bottom(&D_8010304C) - D_801F85EC;
    if (func_8002BEA0(D_801F8580, D_801F8578) == 0) {
        goto fail;
    }
    func_8002C348(D_801F8580 == 0 ? "\\STEEL\\LA\\LA0A1.LVL;1" : "\\STEEL\\L@\\L@$%.LVL;1", name);
    D_801F8618 = heap_bottom(&D_8010304C);
    if (func_80038878(name) == 0) {
        goto fail;
    }
    if (D_801F8580 > 0) {
        for (D_801F857C = 0; D_801F857C < D_801F8578; D_801F857C++) {
            if (D_8009130C[D_801F8514[D_801F857C]].unk0 == 0) {
                func_80038528("\\STEEL\\VEHICLE\\V~~.LVL;1", name, D_801F8514[D_801F857C]);
                D_801F8A6C = D_801F8514[D_801F857C];
                if (func_80038878(name) == 0) {
                    goto fail;
                }
            }
        }
    }
    D_801F8618 = heap_bottom(&D_8010304C) - D_801F8618;
    if (D_801F8580 > 0) {
        func_8002C43C("\\STEEL\\L#\\L#$%.AI;1", ai, D_801F8580, D_801F8584, D_801F8578);
        func_80033094(&D_800D82D8, ai);
    }
    D_801F8634 = heap_bottom(&D_8010304C);
    if (func_8001C3DC(&D_80085CE8) != 0) {
        D_801F8634 = D_8010304C.unk4 - D_801F8634;
        D_801F861C = D_8010304C.unk4;
        ret = 1;
    } else {
    fail:
        func_80058224(&D_801F88F0);
        D_801F8580 = -1;
        ret = 0;
    }
    return ret;
}
#else
INCLUDE_ASM("asm/nonmatchings/28D28", func_800385B8);
#endif

#ifdef NON_MATCHING
/* 236 differing words (us 236, eu 236): the heap's address goes in other registers, and the top after each release is reloaded rather than known to be the mark */
/* Reads a .LVL file's chunks in turn, each into words off the heap's top
   (given back after it is parsed); 0 if any is missing or bad. */
s32 func_80038878(char *name) {
    s32 pos;
    u8 unused[20]; /* not used: the frame has room for it */
    UnkStruct_80038878 chunk;
    s32 size;
    s32 mark = heap_mark(&D_8010304C);
    s32 ok;
    u32 *buf;

    if (func_8005863C(&pos, name) == 0) {
        goto fail;
    }
    size = 0x800;
    buf = heap_alloc_top(&D_8010304C, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(&pos, buf, size >> 11) == 0) {
        goto fail;
    }
    ok = 0;
    if (func_80038CA8(&D_800D8DE8, &chunk, &size) == 0) {
        goto done;
    }
    D_8010304C.unk0 = mark;
    buf = heap_alloc_top(&D_8010304C, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(&pos, buf, size >> 11) == 0) {
        goto fail;
    }
    ok = 0;
    if (func_80038D54(&D_800D8DE8, &chunk, &size) == 0) {
        goto done;
    }
    D_8010304C.unk0 = mark;
    buf = heap_alloc_top(&D_8010304C, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(&pos, buf, size >> 11) == 0) {
        goto fail;
    }
    if (D_801F8A60 == 2 ? func_8003AF58(&chunk, &size) : func_8003B074(&chunk, &size)) {
    } else {
        ok = 0;
        goto done;
    }
    D_8010304C.unk0 = mark;
    buf = heap_alloc_top(&D_8010304C, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(&pos, buf, size >> 11) == 0) {
        goto fail;
    }
    if (D_801F8A60 == 2 ? func_8003B38C(&chunk, &size) : func_8003BB30(&D_800D8DE8, &chunk, &size)) {
    } else {
        ok = 0;
        goto done;
    }
    D_8010304C.unk0 = mark;
    buf = heap_alloc_top(&D_8010304C, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(&pos, buf, size >> 11) == 0) {
        goto fail;
    }
    ok = 0;
    if (func_8003D178(&D_800D8DE8, &chunk, &size) == 0) {
        goto done;
    }
    D_8010304C.unk0 = mark;
    ok = 1;
    if (D_801F8A60 != 0) {
        goto done;
    }
    buf = heap_alloc_top(&D_8010304C, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(&pos, buf, size >> 11) == 0) {
        goto fail;
    }
    ok = 1;
    if (func_8003C5EC(&D_800D8DE8, &chunk, &size) != 0) {
        goto done;
    }
fail:
    ok = 0;
done:
    func_8005868C(&pos);
    D_8010304C.unk0 = mark;
    return ok;
}
#else
INCLUDE_ASM("asm/nonmatchings/28D28", func_80038878);
#endif

/* Checks a chunk's tag and takes its size: 0 if the tag isn't
   D_801F8890's. */
s32 func_80038CA8(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size) {
    s32 i;
    char *tag;

    memcpy(level->unk14, chunk->unk4, 4);
    chunk->unk4 += 4;
    level->unk18 = 0;
    tag = D_801F8890;
    for (i = 0; i < 4; i++, tag++) {
        if (level->unk14[i] != *tag) {
            return 0;
        }
    }
    return *size = *((s32 *) chunk->unk4)++;
}

INCLUDE_ASM("asm/nonmatchings/28D28", func_80038D54);

INCLUDE_ASM("asm/nonmatchings/28D28", func_8003AF58);

INCLUDE_ASM("asm/nonmatchings/28D28", func_8003B074);

INCLUDE_ASM("asm/nonmatchings/28D28", func_8003B38C);

INCLUDE_ASM("asm/nonmatchings/28D28", func_8003BB30);

s32 func_8003C588(s32 arg0) {
    switch (arg0) {
        case 1:
            return 0x13;
        case 2:
            return 0x14;
        case 3:
            return 0x15;
        case 4:
            return 0x11;
        case 5:
            return 0x16;
        case 6:
            return 0x12;
        default:
            return 0xF;
    }
}

INCLUDE_ASM("asm/nonmatchings/28D28", func_8003C5EC);

INCLUDE_ASM("asm/nonmatchings/28D28", func_8003D178);
