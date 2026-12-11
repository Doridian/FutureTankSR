/* 28D28: the level loader (include/28D28.h). */
#include "common.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "game/heap.h"
#include "48A24.h"
#include "1C4B8.h"
#include "28D28.h"
#include "2E710.h"
#include "53F38.h"
#include "game/list.h"

/* .sdata of the 3370 piece reached through $gp: declared here as the
   original's file did (tentative definitions, docs/DECOMPILING.md,
   "Globals and $gp"), defined by the asm. */
char *D_801F8890; /* the tag every .LVL chunk starts with */
char D_801F8894[8]; /* "SMPM": the tag of the vehicles' models (func_8003D178) */

/* 28D28's .sbss, still defined by the asm (its users aren't all C yet):
   tentative definitions, for $gp. */
u16 *D_801F8A50; /* (func_8003B074) */
u16 *D_801F8A54; /* (func_8003B074) */
u16 *D_801F8A58; /* (func_8003B074) */
u16 *D_801F8A5C; /* (func_8003B074) */
u32 D_801F8A60; /* the kind of .LVL file: 2 and 0 parse differently */
s32 D_801F8A64; /* (func_8003B38C) */
s32 D_801F8A68; /* (func_8003B38C) */
s32 D_801F8A6C; /* the vehicle being loaded */

/* The next halfword of a chunk. */
static inline u16 chunk_u16(UnkStruct_80038878 *chunk) {
    return *((u16 *) chunk->unk4)++;
}

/* The next byte of a chunk. */
static inline u8 chunk_u8(UnkStruct_80038878 *chunk) {
    return *chunk->unk4++;
}

/* v with the nibble of quarter (i, j) set to bits. */
static inline u16 nibble_set(u16 v, s32 i, s32 j, s32 bits) {
    s32 mask = 0xF;

    if (i != 0) {
        mask = 0xF00;
        bits <<= 8;
    }
    if (j != 0) {
        mask <<= 4;
        bits <<= 4;
    }
    return (v & ~mask) | bits;
}

/* The next signed halfword of a chunk. */
static inline s16 chunk_s16(UnkStruct_80038878 *chunk) {
    return *((s16 *) chunk->unk4)++;
}

/* The next word of a chunk. */
static inline s32 chunk_s32(UnkStruct_80038878 *chunk) {
    return *((s32 *) chunk->unk4)++;
}

/* Takes n halfwords, in words, off the heap's bottom, NULL (and
   D_801DE738 set) when there isn't room. */
static inline void *heap_alloc_bottom_halves(UnkStruct_8010304C *heap, u16 n) {
    u32 words = (u32) (n + 1) >> 1;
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

/* Takes n halfwords, in words, off the heap's top, NULL (and D_801DE738
   set) when there isn't room. */
static inline void *heap_alloc_top_halves(UnkStruct_8010304C *heap, u32 n) {
    u32 words = (u32) (n + 1) >> 1;
    u32 *p;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        p = NULL;
    } else {
        heap->unk0 -= words;
        p = &heap->unk8[heap->unk0];
    }
    return p;
}

/* Takes words off the heap's top, NULL (and D_801DE738 set) when there
   isn't room: heap_alloc_top counted in words, with one return. */
static inline void *heap_alloc_top_words(UnkStruct_8010304C *heap, u32 words) {
    u32 *p;

    if ((u32) (heap->unk0 - heap->unk4) < words) {
        D_801DE738 = 1;
        p = NULL;
    } else {
        heap->unk0 -= words;
        p = &heap->unk8[heap->unk0];
    }
    return p;
}

/* Takes size bytes (a multiple of 4) off the heap's bottom. */
static inline void *heap_alloc_bottom_bytes(UnkStruct_8010304C *heap, u32 size) {
    return heap_alloc_bottom_words(heap, size >> 2);
}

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
/* 0 differing words (us 0, eu 0): the code matches (since 4B16C's func_80062424 took the forms), but its
   .rdata (0x60 bytes) can't be C until 28D28's .rodata before it is */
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
            if (D_80091304[D_801F8514[D_801F857C]].unk8 == NULL) {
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

#ifdef NON_MATCHING
/* 70 differing words (us 70, eu 70): the chunk pointer and the size go in other registers, the early return is a branch over a jump, and the halfwords aren't zero-extended where they are used */
s32 func_8003AF58(UnkStruct_80038878 *chunk, s32 *size) {
    RECT rect;
    u16 bits;
    u16 y;
    s16 page;

    chunk_u16(chunk);
    if (chunk_u16(chunk) != 0xDEAD) {
        return 0;
    }
    chunk_u16(chunk);
    chunk_u16(chunk);
    bits = chunk_u16(chunk);
    chunk_u16(chunk);
    page = D_800D8DE8.unk4[D_801F857C];
    rect.x = D_801F8A54[page];
    y = D_801F8A58[page];
    if (D_800D8DE8.unk8[D_801F857C] == 0) {
        y += 0x80;
    }
    rect.y = y;
    rect.w = 0x100 >> (2 - (bits >> 3));
    rect.h = 0x80;
    LoadImage(&rect, (u32 *) chunk->unk4);
    chunk->unk4 += (bits >> 2) << 15;
    *size = chunk_s32(chunk);
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/28D28", func_8003AF58);
#endif

#ifdef NON_MATCHING
/* 8 differing words (us 8, eu 8): the y read from the chunk goes in a0 rather than a1, which moves LoadTPage's loads */
s32 func_8003B074(UnkStruct_80038878 *chunk, s32 *size) {
    u16 n;
    s32 i;
    u16 x;
    u16 y;
    u16 bits;
    s32 abr;

    n = chunk_u16(chunk);
    if (chunk_u16(chunk) != 0xDEAD) {
        return 0;
    }
    D_801F8A50 = heap_alloc_bottom_halves(&D_8010304C, n);
    D_801F8A54 = heap_alloc_bottom_halves(&D_8010304C, n);
    D_801F8A58 = heap_alloc_bottom_halves(&D_8010304C, n);
    D_801F8A5C = heap_alloc_bottom_halves(&D_8010304C, n);
    if (D_801F8A50 == NULL || D_801F8A54 == NULL || D_801F8A58 == NULL || D_801F8A5C == NULL) {
        return 0;
    }
    i = 0;
loop:
    if (i < n) {
        x = chunk_u16(chunk);
        y = chunk_u16(chunk);
        bits = chunk_u16(chunk);
        abr = chunk_s16(chunk);
        D_801F8A54[i] = x;
        D_801F8A58[i] = y;
        D_801F8A5C[i] = bits;
        D_801F8A50[i] = LoadTPage((u32 *) chunk->unk4, bits >> 3, abr, x, y, 0x100, 0x100);
        i++;
        chunk->unk4 += (bits >> 2) << 15;
        goto loop;
    }
    *size = chunk_s32(chunk);
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/28D28", func_8003B074);
#endif

#ifdef NON_MATCHING
/* 464 differing words (us 464, eu 464): register allocation from the first loop on (the original spills more, other registers) */
s32 func_8003B38C(UnkStruct_80038878 *chunk, s32 *size) {
    RECT rect;
    u16 x0;
    u16 y0;
    u16 n;
    u16 *cluts;
    u16 *buf;
    s32 count;
    s32 r;
    s32 g;
    s32 b;
    u16 *clut;
    s32 i;
    s32 j;
    s32 k;
    s32 row;
    s32 x;
    s32 w;
    u16 *data;
    u16 *src;
    u16 *dst;
    u16 c;
    s32 cr;
    s32 cg;
    s32 cb;
    u16 *hdr;
    UnkStruct_801F85A4 *img;
    u16 m;
    s32 at;
    u16 rx;
    u16 ry;
    s32 t;
    s32 u;

    hdr = (u16 *) chunk->unk4;
    n = chunk_u16(chunk);
    chunk->unk4 += 2;
    cluts = heap_alloc_top_words(&D_8010304C, n * 8);
    if (cluts == NULL) {
        return 0;
    }
    row = hdr[1];
    chunk->unk4 += 4;
    y0 = D_801F8A68;
    x = 0;
    D_801F8A68 += row;
    x0 = D_801F8A64;
    buf = heap_alloc_top_words(&D_8010304C, 0x80);
    count = n;
    clut = cluts;
    i = 0;
    while (1) {
        if (i >= count) {
            break;
        }
        rx = chunk_u16(chunk);
        ry = chunk_u16(chunk);
        w = chunk_u16(chunk);
        chunk->unk4 += 2;
        data = (u16 *) chunk->unk4;
        rect.x = x0 + rx;
        rect.y = y0 + ry;
        rect.w = w;
        r = D_800D8DE8.unk3C.r;
        g = D_800D8DE8.unk3C.g;
        rect.h = 1;
        b = D_800D8DE8.unk3C.b;
        LoadImage(&rect, (u32 *) data);
        *clut = GetClut(rect.x, rect.y);
        j = 1;
        if (D_800D8DE8.unk40 == 0) {
            do {
                k = 0;
                dst = buf;
                src = data;
                do {
                    c = *src;
                    cr = (c & 0x1F) << 3;
                    cr += (r - cr) * j / 15;
                    cg = (c >> 2) & 0xF8;
                    cg += (g - cg) * j / 15;
                    cb = (c >> 7) & 0xF8;
                    cb += (b - cb) * j / 15;
                    src++;
                    k++;
                    *dst = (c & 0x8000) | ((cb >> 3) << 10) | ((cg >> 3) << 5) | (cr >> 3);
                    dst++;
                } while (k < 0x100);
                if (0x100 - x < w) {
                    x = 0;
                    row++;
                }
                at = count + i * 15 + j - 1;
                rect.w = w;
                rect.x = x0 + x;
                rect.y = y0 + row;
                rect.h = 1;
                LoadImage(&rect, (u32 *) buf);
                x += w;
                cluts[at] = GetClut(rect.x, rect.y);
                if (rect.y >= D_801F8A68) {
                    D_801F8A68 = rect.y + 1;
                }
                j++;
            } while (j < 16);
        }
        clut++;
        chunk->unk4 += 0x200;
        i++;
    }
    k = 0;
    while (1) {
        if (k >= 6) {
            break;
        }
        k++;
        chunk->unk4 += 2;
    }
    D_801F8610 = heap_bottom(&D_8010304C);
    m = chunk_u16(chunk);
    chunk->unk4 += 2;
    if (m > 0x800) {
        return 0;
    }
    D_801F85A8[D_801F857C] = heap_alloc_bottom_words(&D_8010304C, m * 13);
    if (D_801F85A8[D_801F857C] == NULL) {
        return 0;
    }
    memcpy(D_801F85A8[D_801F857C], chunk->unk4, m * sizeof(UnkStruct_801F85A4));
    chunk->unk4 += m * sizeof(UnkStruct_801F85A4);
    for (t = 0; t < m; t++) {
        D_801F85A8[D_801F857C][t].unk20 = D_801F8A50[D_800D8DE8.unk4[D_801F857C]];
        if (D_800D8DE8.unk8[D_801F857C] == 0) {
            D_801F85A8[D_801F857C][t].unk24[1] += 0x80;
            D_801F85A8[D_801F857C][t].unk24[3] += 0x80;
            D_801F85A8[D_801F857C][t].unk24[5] += 0x80;
            D_801F85A8[D_801F857C][t].unk24[7] += 0x80;
        }
        if (D_800D8DE8.unk40 != 0) {
            u = 1;
            while (1) {
                if (u >= 16) {
                    break;
                }
                D_801F85A8[D_801F857C][t].unk0[u] = D_801F85A8[D_801F857C][t].unk0[0];
                u++;
            }
        } else {
            for (u = 1; u < 16; u++) {
                D_801F85A8[D_801F857C][t].unk0[u] = n + D_801F85A8[D_801F857C][t].unk0[0] * 15 + u - 1;
            }
        }
        for (u = 0; u < 16; u++) {
            D_801F85A8[D_801F857C][t].unk0[u] = cluts[D_801F85A8[D_801F857C][t].unk0[u]];
        }
    }
    D_801F8610 = heap_bottom(&D_8010304C) - D_801F8610;
    *size = chunk_s32(chunk);
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/28D28", func_8003B38C);
#endif

#ifdef NON_MATCHING
/* 398 differing words (us 398, eu 398): the loops' registers (the original keeps the images' table in one) and the slots' arithmetic */
s32 func_8003BB30(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size) {
    RECT rect;
    u16 n;
    u16 *cluts;
    u16 *clut;
    s32 i;
    s32 j;
    u16 x0;
    u16 y0;
    u16 rx;
    u16 ry;
    u16 w;
    u16 m;
    s32 shift;
    UnkStruct_80102C9C *anim;
    UnkStruct_801F85A4 *img;
    UnkStruct_801F85D4 *rec;

    n = chunk_u16(chunk);
    D_801F8A68 = chunk_u16(chunk);
    cluts = heap_alloc_top_halves(&D_8010304C, n);
    i = 0;
    if (cluts == NULL) {
        return 0;
    }
    clut = cluts;
    x0 = chunk_u16(chunk);
    y0 = chunk_u16(chunk);
    D_801F8A64 = x0;
    D_801F8A68 += y0;
    while (1) {
        if (i >= n) {
            break;
        }
        rx = chunk_u16(chunk);
        ry = chunk_u16(chunk);
        w = chunk_u16(chunk);
        chunk->unk4 += 2;
        rect.h = 1;
        rect.x = x0 + rx;
        rect.y = y0 + ry;
        rect.w = w;
        LoadImage(&rect, (u32 *) chunk->unk4);
        chunk->unk4 += 0x200;
        i++;
        *clut++ = GetClut(rect.x, rect.y);
    }
    level->unk158[0].unk200 = chunk_u16(chunk);
    level->unk158[0].unk202 = chunk_u16(chunk);
    level->unk158[0].unk204 = chunk_s16(chunk);
    level->unk158[1].unk200 = chunk_u16(chunk);
    level->unk158[1].unk202 = chunk_u16(chunk);
    level->unk158[1].unk204 = chunk_s16(chunk);
    rect.x = x0 + level->unk158[0].unk200;
    rect.y = y0 + level->unk158[0].unk202;
    rect.w = level->unk158[0].unk204;
    rect.h = 1;
    level->unk158[0].unk200 = rect.x;
    level->unk158[0].unk202 = rect.y;
    StoreImage(&rect, (u32 *) level->unk158[0].unk0);
    rect.x = x0 + level->unk158[1].unk200;
    rect.y = y0 + level->unk158[1].unk202;
    rect.w = level->unk158[1].unk204;
    rect.h = 1;
    level->unk158[1].unk200 = rect.x;
    level->unk158[1].unk202 = rect.y;
    StoreImage(&rect, (u32 *) level->unk158[1].unk0);
    i = 0;
    if (level->unkBA >= 0) {
        i = 0;
        while (1) {
            if (i >= 15) {
                break;
            }
            level->unk568[i][0] = x0 + chunk_s16(chunk);
            level->unk568[i][1] = y0 + chunk_s16(chunk);
            i++;
        }
    }
    if (level->unk90[0] >= 0) {
        level->unk5A8[0] = x0 + chunk_s16(chunk);
        level->unk5A8[1] = y0 + chunk_s16(chunk);
    }
    D_801F8610 = heap_bottom(&D_8010304C);
    m = chunk_u16(chunk);
    chunk->unk4 += 2;
    if (m > 0x800) {
        return 0;
    }
    D_801F85B0 = m;
    D_801F85A4 = heap_alloc_bottom_words(&D_8010304C, m * 13);
    if (D_801F85A4 == NULL) {
        return 0;
    }
    memcpy(D_801F85A4, chunk->unk4, D_801F85B0 * sizeof(UnkStruct_801F85A4));
    chunk->unk4 += D_801F85B0 * sizeof(UnkStruct_801F85A4);
    i = 0;
    if (level->unk24 >= 0) {
        level->unk26 = x0;
        level->unk28 = y0 + D_801F85A4[level->unk24].unk0[0];
        level->unk2C.x = D_801F8A54[D_801F85A4[level->unk24].unk20] + D_801F85A4[level->unk24].unk24[0];
        level->unk2C.y = D_801F8A58[D_801F85A4[level->unk24].unk20] + D_801F85A4[level->unk24].unk24[1];
        level->unk2C.w = D_801F85A4[level->unk24].unk2C + 1;
        level->unk2C.h = D_801F85A4[level->unk24].unk32 + 1;
    }
    while (1) {
        if (i >= 0x16) {
            break;
        }
        anim = &D_80102C9C[i];
        if (anim->unk0 != 0 && anim->unk4 != 0 && anim->unk10 != NULL) {
            for (j = 0; j < anim->unk0; j++) {
                img = &D_801F85A4[anim->unkC[j]];
                shift = 2 - (D_801F8A5C[img->unk20] >> 3);
                anim->unk10[j].unk0.x = D_801F8A54[img->unk20] + (img->unk24[0] >> shift);
                anim->unk10[j].unk0.y = D_801F8A58[img->unk20] + img->unk24[1];
                anim->unk10[j].unk0.w = (img->unk2C + 1) >> shift;
                anim->unk10[j].unk0.h = img->unk32 + 1;
            }
        }
        i++;
    }
    if (level->unkBA >= 0) {
        img = &D_801F85A4[level->unkBA];
        shift = 2 - (D_801F8A5C[img->unk20] >> 3);
        level->unk5A4[0] = D_801F8A54[img->unk20] + (img->unk24[0] >> shift);
        level->unk5A4[1] = D_801F8A58[img->unk20] + img->unk24[1];
    }
    for (i = 0; i < 3; i++) {
        if (level->unk90[i] >= 0) {
            img = &D_801F85A4[level->unk90[i]];
            shift = 2 - (D_801F8A5C[img->unk20] >> 3);
            level->unk5AC[i][0] = D_801F8A54[img->unk20] + (img->unk24[0] >> shift);
            level->unk5AC[i][1] = D_801F8A58[img->unk20] + img->unk24[1];
        }
    }
    i = 0;
    img = D_801F85A4;
    while (1) {
        j = 0;
        if (i >= D_801F85B0) {
            break;
        }
        img->unk20 = D_801F8A50[img->unk20];
        for (j = 0; j < 16; j++) {
            img->unk0[j] = cluts[img->unk0[j]];
        }
        img++;
        i++;
    }
    D_801F8610 = heap_bottom(&D_8010304C) - D_801F8610;
    D_801F8614 = heap_bottom(&D_8010304C);
    D_801F85D0 = chunk_u16(chunk);
    chunk->unk4 += 2;
    D_801F85D4 = heap_alloc_bottom_words(&D_8010304C, D_801F85D0 * 41);
    i = 0;
    if (D_801F85D4 == NULL) {
        return 0;
    }
    rec = D_801F85D4;
    while (1) {
        if (i >= D_801F85D0) {
            break;
        }
        j = 0;
        while (1) {
            if (j >= 0x40) {
                break;
            }
            j++;
            rec->unk0[j - 1] = chunk_u16(chunk);
        }
        j = 0;
        while (1) {
            if (j >= 0x10) {
                break;
            }
            j++;
            rec->unk80[j - 1] = chunk_u16(chunk);
        }
        rec->unkA0 = chunk_u16(chunk);
        rec->unkA2 = chunk_u16(chunk);
        i++;
        rec++;
    }
    D_801F8614 = heap_bottom(&D_8010304C) - D_801F8614;
    *size = chunk_s32(chunk);
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/28D28", func_8003BB30);
#endif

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

#ifdef NON_MATCHING
/* 2 differing words (us 2, eu 2): the layers' loop adds a row's offset and the pointer the other way round */
s32 func_8003C5EC(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size) {
    char tag[8];
    UnkStruct_800D8DE8_5F8 *cell;
    UnkStruct_80030C94 *p;
    s32 x;
    s32 z;
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    s32 mark;
    u8 n;

    level->unk5F0 = chunk_u16(chunk);
    level->unk5F2 = level->unk5F0 - 1;
    level->unk5F4 = chunk_u16(chunk);
    level->unk5F6 = level->unk5F4 - 1;
    level->unk20 = -10000;
    level->unk22 = 10000;
    level->unk5CC = 0;
    level->unk1C = (level->unk5F0 - 1) << 8;
    level->unk1E = (level->unk5F4 - 1) << 8;
    /* the pools, as 53F38 clears them */
    func_80063A18((UnkStruct_80063A18 *) &level->unk285F8);
    level->unk2863C[0] = NULL;
    level->unk28644[0] = NULL;
    level->unk2864C[0] = NULL;
    level->unk2863C[1] = NULL;
    level->unk28644[1] = NULL;
    level->unk2864C[1] = NULL;
    level->unk28654[0] = NULL;
    level->unk2865C[0] = NULL;
    level->unk28664[0] = NULL;
    level->unk28654[1] = NULL;
    level->unk2865C[1] = NULL;
    level->unk28664[1] = NULL;
    level->unk2866C[0] = NULL;
    level->unk2866C[1] = NULL;
    level->unk28674[0] = NULL;
    level->unk28674[1] = NULL;
    for (x = 0; x < level->unk5F0; x++) {
        for (z = 0; z < level->unk5F4; z++) {
            level->unk5F8[x][z].unkC = 0;
        }
    }
    level->unk5EC = heap_alloc_bottom_words(&D_8010304C, 32 * sizeof(UnkStruct_80030C94) / 4);
    p = level->unk5EC;
    for (x = 0; x + 1 < 32; x++) {
        p->unk0.next = p + 1;
        p = p + 1;
    }
    level->unk5EC[31].unk0.next = NULL;
    D_801F85F0 = 0;
    D_801F85F4 = 0;
    D_801F85F8 = 0;
    D_801F85FC = 0;
    D_801F8600 = 0;
    D_801F85E0 = level->unk5F0;
    D_801F85E4 = level->unk5F4;
    x = 0;
    while (1) {
        if (x >= level->unk5F0) {
            break;
        }
        z = 0;
        while (1) {
            if (z >= level->unk5F4) {
                break;
            }
            cell = &level->unk5F8[x][z];
            cell->unk0 = chunk_u16(chunk);
            cell->unk2 = 0;
            i = 0;
            while (1) {
                if (i >= 2) {
                    break;
                }
                j = 0;
                while (1) {
                    if (j >= 2) {
                        break;
                    }
                    cell->unk2 = nibble_set(cell->unk2, i, j, chunk_u8(chunk));
                    j++;
                }
                i++;
            }
            cell->unkA = chunk_u8(chunk);
            chunk->unk4 += 3;
            cell->unk6 = chunk_u16(chunk);
            chunk->unk4 += 4;
            cell->unk8 = chunk_u16(chunk);
            chunk->unk4 += 2;
            cell->unk4 = chunk_s32(chunk);
            switch (chunk_s32(chunk)) {
                case 1:
                    mark = heap_bottom(&D_8010304C);
                    n = chunk_u8(chunk);
                    chunk->unk4 += 3;
                    cell->unk10.unk53F38 = heap_alloc_bottom_words(&D_8010304C, n * 2 | 1);
                    if (cell->unk10.unk53F38 == NULL) {
                        return 0;
                    }
                    cell->unk10.unk53F38->unk0 = n;
                    k = 0;
                    while (1) {
                        if (k >= n) {
                            break;
                        }
                        m = 0;
                        while (1) {
                            if (m >= 4) {
                                break;
                            }
                            (cell->unk10.unk53F38->unk4 + k)[0][m] = chunk_u16(chunk);
                            if ((cell->unk10.unk53F38->unk4 + k)[0][m] < 0) {
                                (cell->unk10.unk53F38->unk4 + k)[0][m] = 0;
                            }
                            m++;
                        }
                        k++;
                    }
                    D_801F85F0 += heap_bottom(&D_8010304C) - mark;
                    break;
                case 2:
                    mark = heap_bottom(&D_8010304C);
                    cell->unk10.unkC5EC_2 = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_8003C5EC_2) / 4);
                    if (cell->unk10.unkC5EC_2 == NULL) {
                        return 0;
                    }
                    cell->unk10.unkC5EC_2->unk0 = chunk_u16(chunk);
                    cell->unk10.unkC5EC_2->unk2 = chunk_u16(chunk);
                    cell->unk10.unkC5EC_2->unk4 = chunk_u16(chunk);
                    cell->unk10.unkC5EC_2->unk6 = chunk_u16(chunk);
                    cell->unk10.unkC5EC_2->unk8 = chunk_u16(chunk);
                    cell->unk10.unkC5EC_2->unkA = chunk_u16(chunk);
                    D_801F85F4 += heap_bottom(&D_8010304C) - mark;
                    break;
                case 3:
                    mark = heap_bottom(&D_8010304C);
                    cell->unk10.unk3000 = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_8003E4F8) / 4);
                    if (cell->unk10.unk3000 == NULL) {
                        return 0;
                    }
                    cell->unk10.unk3000->unk0 = chunk_u16(chunk);
                    cell->unk10.unk3000->unk2 = chunk_u8(chunk);
                    cell->unk10.unk3000->unk3 = chunk_u8(chunk);
                    cell->unk10.unk3000->unk4 = func_8003C588(chunk_s32(chunk));
                    D_801F8600 += heap_bottom(&D_8010304C) - mark;
                    break;
                case 4:
                    mark = heap_bottom(&D_8010304C);
                    cell->unk10.unkC5EC_4 = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_8003C5EC_4) / 4);
                    if (cell->unk10.unkC5EC_4 == NULL) {
                        return 0;
                    }
                    cell->unk10.unkC5EC_4->unk8 = chunk_s16(chunk);
                    cell->unk10.unkC5EC_4->unk0 = chunk_s16(chunk) + (x << 8);
                    cell->unk10.unkC5EC_4->unk2 = chunk_u16(chunk);
                    cell->unk10.unkC5EC_4->unk4 = chunk_s16(chunk) + (z << 8);
                    D_801F85FC += heap_bottom(&D_8010304C) - mark;
                    break;
                case 5:
                    mark = heap_bottom(&D_8010304C);
                    cell->unk10.unkC5EC_5 = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_8003C5EC_5) / 4);
                    if (cell->unk10.unkC5EC_5 == NULL) {
                        return 0;
                    }
                    cell->unk10.unkC5EC_5->unk10 = chunk_s32(chunk);
                    cell->unk10.unkC5EC_5->unk0 = chunk_s16(chunk) + (x << 8);
                    cell->unk10.unkC5EC_5->unk2 = chunk_u16(chunk);
                    cell->unk10.unkC5EC_5->unk4 = chunk_s16(chunk) + (z << 8);
                    cell->unk10.unkC5EC_5->unk8 = chunk_u16(chunk);
                    cell->unk10.unkC5EC_5->unkA = chunk_u16(chunk);
                    cell->unk10.unkC5EC_5->unkC = chunk_u16(chunk);
                    D_801F85F8 += heap_bottom(&D_8010304C) - mark;
                    break;
            }
            if (level->unk20 < cell->unk6) {
                level->unk20 = cell->unk6;
            }
            if (level->unk20 < cell->unk8) {
                level->unk20 = cell->unk8;
            }
            if (cell->unk6 < level->unk22) {
                level->unk22 = cell->unk6;
            }
            if (cell->unk8 < level->unk22) {
                level->unk22 = cell->unk8;
            }
            z++;
        }
        x++;
    }
    x = 0;
    while (1) {
        if (x >= level->unk5F0) {
            break;
        }
        z = 0;
        while (1) {
            if (z >= level->unk5F4) {
                break;
            }
            cell = &level->unk5F8[x][z];
            if ((cell->unk0 & 0x7000) == 0x4000 || (cell->unk0 & 0x7000) == 0x5000) {
                cell->unk10.unkC5EC_4->unk2 += func_8003DF10(level, cell->unk10.unkC5EC_4->unk0, cell->unk10.unkC5EC_4->unk4);
            }
            z++;
        }
        x++;
    }
    memcpy(tag, chunk->unk4, 3);
    chunk->unk4 += 3;
    tag[4] = '\0';
    if (tag[0] != 'E' || tag[1] != 'O' || tag[2] != 'F') {
        return 0;
    }
    *size = 0;
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/28D28", func_8003C5EC);
#endif

#ifdef NON_MATCHING
/* 21 differing words (us 21, eu 21): the faces' inner loops and the last loop swap two registers, the frame is 8 bytes smaller, and a parent's link is reached from the other end */
s32 func_8003D178(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size) {
    UnkStruct_8003D178 *parents[32];
    UnkStruct_8003D178 *node;
    s32 i;
    s32 n;
    s32 kind;
    s32 depth;
    s32 k;
    s32 m;
    s32 count;

    if (D_801F8A60 < 2) {
        for (i = 0; i < 0x7A; i++) {
            D_80091304[i].unk0 = 0x7A;
            D_80091304[i].unk8 = NULL;
            D_80091304[i].unk4 = NULL;
        }
        D_801F8620 = heap_bottom(&D_8010304C);
    }
    n = chunk_s32(chunk);
    i = 0;
    if (n == *(s32 *) D_801F8894) {
        n = chunk_s32(chunk);
        while (1) {
            if (i >= n) {
                break;
            }
            kind = chunk_s32(chunk);
            if (D_801F8A60 == 2 && kind != D_801F8A6C) {
                kind = D_801F8A6C;
            }
            D_80091304[kind].unk0 = kind;
            if (D_801F8A60 < 2) {
                D_80091304[kind].unk4 = D_801F85A4;
            } else {
                D_80091304[kind].unk4 = D_801F85A8[D_801F857C];
            }
            D_80091304[kind].unk24.vx = chunk_u16(chunk);
            D_80091304[kind].unk24.vy = chunk_u16(chunk);
            D_80091304[kind].unk24.vz = chunk_u16(chunk);
            D_80091304[kind].unk1C.vx = chunk_u16(chunk);
            D_80091304[kind].unk1C.vy = chunk_u16(chunk);
            D_80091304[kind].unk1C.vz = chunk_u16(chunk);
            D_80091304[kind].unk14.vx = chunk_u16(chunk);
            D_80091304[kind].unk14.vy = chunk_u16(chunk);
            D_80091304[kind].unk14.vz = chunk_u16(chunk);
            D_80091304[kind].unkC.vx = chunk_u16(chunk);
            D_80091304[kind].unkC.vy = chunk_u16(chunk);
            D_80091304[kind].unkC.vz = chunk_u16(chunk);
            for (depth = 31; depth >= 0; depth--) {
                parents[depth] = NULL;
            }
            depth = chunk_s32(chunk);
            while (1) {
                if (depth < 0) {
                    break;
                }
                node = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_8003D178) / 4);
                if (node == NULL) {
                    return 0;
                }
                if (D_80091304[kind].unk8 == NULL) {
                    D_80091304[kind].unk8 = node;
                }
                node->unk0 = NULL;
                node->unk4 = NULL;
                node->unk8 = chunk_u16(chunk);
                node->unkA = chunk_u16(chunk);
                node->unkC = chunk_u16(chunk);
                chunk_u16(chunk);
                node->unk16 = chunk_u16(chunk);
                node->unk10 = chunk_s16(chunk);
                node->unk18 = heap_alloc_bottom_bytes(&D_8010304C, node->unk10 * sizeof(UnkStruct_8003D178_18));
                if (node->unk18 == NULL) {
                    return 0;
                }
                k = 0;
                while (1) {
                    if (k >= node->unk10) {
                        break;
                    }
                    node->unk18[k].unk0 = chunk_u16(chunk);
                    node->unk18[k].unk2 = chunk_u16(chunk);
                    node->unk18[k].unk4 = chunk_u16(chunk);
                    chunk_u16(chunk);
                    k++;
                }
                node->unk12 = chunk_u16(chunk);
                chunk_u16(chunk);
                node->unk1C = heap_alloc_bottom_bytes(&D_8010304C, node->unk12 * sizeof(UnkStruct_8003D178_1C));
                if (node->unk1C == NULL) {
                    return 0;
                }
                k = 0;
                while (1) {
                    if (k >= node->unk12) {
                        break;
                    }
                    node->unk1C[k].unk0 = chunk_u16(chunk);
                    chunk_u16(chunk);
                    m = 0;
                    while (1) {
                        if (m >= 4) {
                            break;
                        }
                        node->unk1C[k].unk2[m] = chunk_u16(chunk);
                        m++;
                    }
                    m = 0;
                    while (1) {
                        if (m >= 4) {
                            break;
                        }
                        node->unk1C[k].unkA[m] = chunk_u8(chunk);
                        node->unk1C[k].unkE[m] = chunk_u8(chunk);
                        m++;
                    }
                    k++;
                }
                node->unk14 = chunk_u16(chunk);
                chunk_u16(chunk);
                node->unk20 = heap_alloc_bottom_bytes(&D_8010304C, node->unk14 * sizeof(UnkStruct_8003D178_20));
                if (node->unk20 == NULL) {
                    return 0;
                }
                k = 0;
                while (1) {
                    if (k >= node->unk14) {
                        break;
                    }
                    node->unk20[k].unk0 = chunk_u16(chunk);
                    m = 0;
                    while (1) {
                        if (m >= 3) {
                            break;
                        }
                        node->unk20[k].unk2[m] = chunk_u16(chunk);
                        m++;
                    }
                    m = 0;
                    while (1) {
                        if (m >= 3) {
                            break;
                        }
                        node->unk20[k].unk8[m] = chunk_u8(chunk);
                        node->unk20[k].unkB[m] = chunk_u8(chunk);
                        m++;
                    }
                    chunk_u16(chunk);
                    k++;
                }
                if (parents[depth] != NULL) {
                    parents[depth]->unk0 = node;
                    parents[depth] = node;
                } else if (depth == 0) {
                    parents[0] = node;
                } else {
                    parents[depth - 1]->unk4 = node;
                    parents[depth] = node;
                }
                depth = chunk_s32(chunk);
                for (k = depth + 1; k < 32; k++) {
                    parents[k] = NULL;
                }
            }
            i++;
        }
    }
    if (D_801F8A60 < 2) {
        D_801F8620 = heap_bottom(&D_8010304C) - D_801F8620;
    }
    n = chunk_s32(chunk);
    if (D_801F8A60 < 2) {
        D_801F8624 = heap_bottom(&D_8010304C);
        for (i = 0; i < 0x48; i++) {
            D_800927FC[i].unk0 = 0x48;
            D_800927FC[i].unk2 = 0;
            D_800927FC[i].unk28 = NULL;
            D_800927FC[i].unk4 = 0x11;
        }
    }
    while (1) {
        if (--n == -1) {
            break;
        }
        i = chunk_s32(chunk);
        D_800927FC[i].unk4 = func_8003C588(chunk_s16(chunk));
        D_800927FC[i].unk8 = chunk_u16(chunk);
        D_800927FC[i].unkA = chunk_u16(chunk);
        D_800927FC[i].unkC = chunk_u16(chunk);
        D_800927FC[i].unk18 = chunk_u16(chunk);
        D_800927FC[i].unk1A = chunk_u16(chunk);
        D_800927FC[i].unk1C = chunk_u16(chunk);
        D_800927FC[i].unk10 = chunk_u16(chunk);
        D_800927FC[i].unk12 = chunk_u16(chunk);
        D_800927FC[i].unk14 = chunk_u16(chunk);
        D_800927FC[i].unk20 = chunk_u16(chunk);
        D_800927FC[i].unk22 = chunk_u16(chunk);
        D_800927FC[i].unk24 = chunk_u16(chunk);
        count = chunk_s16(chunk);
        D_800927FC[i].unk0 = i;
        D_800927FC[i].unk2 = count;
        D_800927FC[i].unk28 = heap_alloc_bottom_bytes(&D_8010304C, count * sizeof(UnkStruct_800927FC_28));
        if (D_800927FC[i].unk28 == NULL) {
            return 0;
        }
        k = 0;
        while (1) {
            if (k >= count) {
                break;
            }
            D_800927FC[i].unk28[k].unkC = chunk_u16(chunk);
            D_800927FC[i].unk28[k].unk0.vx = chunk_u16(chunk);
            D_800927FC[i].unk28[k].unk0.vy = chunk_u16(chunk);
            D_800927FC[i].unk28[k].unk0.vz = chunk_u16(chunk);
            D_800927FC[i].unk28[k].unk8 = chunk_u16(chunk);
            D_800927FC[i].unk28[k].unkA = chunk_u16(chunk);
            k++;
        }
    }
    if (D_801F8A60 < 2) {
        D_801F8624 = heap_bottom(&D_8010304C) - D_801F8624;
    }
    *size = chunk_s32(chunk);
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/28D28", func_8003D178);
#endif
