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
#include "game/text.h"
#include "game/unit.h"
#include "D924.h"
#include "34B68.h"
#include "46130.h"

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
#ifdef TARGET_PC
    /* (a cast as an lvalue is GCC 2's extension; the disc's bytes,
       little-endian, whatever the host's order) */
    const u8 *b = chunk->unk4;
    u16 v = (u16) (b[0] | b[1] << 8);

    chunk->unk4 += sizeof(u16);
    return v;
#else
    return *((u16 *) chunk->unk4)++;
#endif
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

/* Where a chunk is read from next (a value of its own, as the original's
   LoadTPage call has it). */
static inline u8 *chunk_at(UnkStruct_80038878 *chunk) {
    return chunk->unk4;
}

/* The next signed halfword of a chunk. */
static inline s16 chunk_s16(UnkStruct_80038878 *chunk) {
#ifdef TARGET_PC
    /* (a cast as an lvalue is GCC 2's extension; the disc's bytes,
       little-endian, whatever the host's order) */
    const u8 *b = chunk->unk4;
    s16 v = (s16) (b[0] | b[1] << 8);

    chunk->unk4 += sizeof(s16);
    return v;
#else
    return *((s16 *) chunk->unk4)++;
#endif
}

/* The next word of a chunk. */
static inline s32 chunk_s32(UnkStruct_80038878 *chunk) {
#ifdef TARGET_PC
    /* (a cast as an lvalue is GCC 2's extension; the disc's bytes,
       little-endian, whatever the host's order) */
    const u8 *b = chunk->unk4;
    s32 v = (s32) (b[0] | b[1] << 8 | b[2] << 16 | (u32) b[3] << 24);

    chunk->unk4 += sizeof(s32);
    return v;
#else
    return *((s32 *) chunk->unk4)++;
#endif
}

/* Takes n halfwords, in words, off the heap's bottom, NULL (and
   unkDB6EC set) when there isn't room. */
static inline void *heap_alloc_bottom_halves(UnkStruct_8010304C *heap, u16 n) {
    u32 words = (u32) (n + 1) >> 1;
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

/* Takes n halfwords, in words, off the heap's top, NULL (and unkDB6EC
   set) when there isn't room. */
static inline void *heap_alloc_top_halves(UnkStruct_8010304C *heap, u32 n) {
    u32 words = (u32) (n + 1) >> 1;
    u32 *p;

#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
        p = NULL;
    } else {
        heap->unk0 -= words;
        p = &heap->unk8[heap->unk0];
    }
    return p;
}

/* Takes words off the heap's top, NULL (and unkDB6EC set) when there
   isn't room: heap_alloc_top counted in words, with one return. */
static inline void *heap_alloc_top_words(UnkStruct_8010304C *heap, u32 words) {
    u32 *p;

#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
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

/* Takes size bytes, in words, off the heap's bottom, NULL (and unkDB6EC
   set) when there isn't room: heap_alloc_bottom with one return. */
static inline void *heap_alloc_bottom_rounded(UnkStruct_8010304C *heap, s32 size) {
    u32 words = (u32) (size + 3) >> 2;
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

/* Gives the words taken off the heap's top since mark back. */
static inline void heap_release(UnkStruct_8010304C *heap, s32 mark) {
    heap->unk0 = mark;
}

/* Gives the heap's top back to mark, then takes size bytes, in words, off
   it: NULL (and unkDB6EC set) when there isn't room. */
static inline void *heap_realloc_top(UnkStruct_8010304C *heap, s32 mark, s32 size) {
    u32 words;
    u32 *p;

    heap->unk0 = mark;
    words = (u32) (size + 3) >> 2;
#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - heap->unk4) < words) {
        heap->unkDB6EC = 1;
        p = NULL;
    } else {
        heap->unk0 -= words;
        p = &heap->unk8[heap->unk0];
    }
    return p;
}

/* heap_alloc_top_words with the heap's bottom given (read by the caller
   before it tests anything, as func_80038878 has it). */
static inline void *heap_alloc_top_above(UnkStruct_8010304C *heap, s32 bottom, u32 words) {
    u32 *p;

#ifdef TARGET_PC
    words = heap_words_pc(heap, words);
#endif
    if ((u32) (heap->unk0 - bottom) < words) {
        heap->unkDB6EC = 1;
        p = NULL;
    } else {
        heap->unk0 -= words;
        p = &heap->unk8[heap->unk0];
    }
    return p;
}

/* Takes size bytes, in words, off the heap's top: heap_alloc_top_above
   counted in bytes (an inline through another, as 3370's
   heap_alloc_top_bytes: the words' copy, srl into one register and moved
   to another, comes from it). */
static inline void *heap_alloc_top_above_bytes(UnkStruct_8010304C *heap, s32 bottom, s32 size) {
    return heap_alloc_top_above(heap, bottom, (u32) (size + 3) >> 2);
}

/* Copies the chunk's next n bytes to dst. */
static inline void chunk_read(UnkStruct_80038878 *chunk, void *dst, s32 n) {
    memcpy(dst, chunk->unk4, n);
    chunk->unk4 += n;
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

/* Reads a .LVL file's chunks in turn, each into words off the heap's top
   (given back after it is parsed); 0 if any is missing or bad. */
s32 func_80038878(char *name) {
    s32 pos[6]; /* the file's (unused by func_8005863C and the others) */
    UnkStruct_80038878 chunk;
    s32 size;
    s32 mark = heap_mark(&D_8010304C);
    s32 ok;
    u32 *buf;
    s32 bottom;

    if (func_8005863C(pos, name) == 0) {
        goto fail;
    }
    size = 0x800;
    buf = heap_alloc_top_words(&D_8010304C, (u32) (size + 3) >> 2);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(pos, buf, size >> 11) == 0) {
        goto fail;
    }
    if (func_80038CA8(&D_800D8DE8, &chunk, &size) == 0) {
        ok = 0;
        goto done;
    }
    buf = heap_realloc_top(&D_8010304C, mark, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(pos, buf, size >> 11) == 0) {
        goto fail;
    }
    if (func_80038D54(&D_800D8DE8, &chunk, &size) == 0) {
        ok = 0;
        goto done;
    }
    buf = heap_realloc_top(&D_8010304C, mark, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(pos, buf, size >> 11) == 0) {
        goto fail;
    }
    if (!(D_801F8A60 == 2 ? func_8003AF58(&chunk, &size) : func_8003B074(&chunk, &size))) {
        ok = 0;
        goto done;
    }
    buf = heap_realloc_top(&D_8010304C, mark, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(pos, buf, size >> 11) == 0) {
        goto fail;
    }
    if (!(D_801F8A60 == 2 ? func_8003B38C(&chunk, &size) : func_8003BB30(&D_800D8DE8, &chunk, &size))) {
        ok = 0;
        goto done;
    }
    buf = heap_realloc_top(&D_8010304C, mark, size);
    if (buf == NULL) {
        goto fail;
    }
    chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
    if (func_80058664(pos, buf, size >> 11) == 0) {
        goto fail;
    }
    if (func_8003D178(&D_800D8DE8, &chunk, &size) != 0) {
        heap_release(&D_8010304C, mark);
        bottom = heap_bottom(&D_8010304C); /* read before the test, as the original loads it */
        if (D_801F8A60 == 0) {
            buf = heap_alloc_top_above_bytes(&D_8010304C, bottom, size);
            if (buf == NULL) {
                goto fail;
            }
            chunk.unk0 = (u32 *) (chunk.unk4 = (u8 *) buf);
            if (func_80058664(pos, buf, size >> 11) == 0) {
                goto fail;
            }
            if (func_8003C5EC(&D_800D8DE8, &chunk, &size) == 0) {
                goto fail;
            }
        }
        ok = 1;
        goto done;
    }
    ok = 0;
    goto done;
fail:
    ok = 0;
done:
    func_8005868C(pos);
    D_8010304C.unk0 = mark;
    return ok;
}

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
#ifdef TARGET_PC
    return *size = chunk_s32(chunk);
#else
    return *size = *((s32 *) chunk->unk4)++;
#endif
}

/* The level header: the level's settings, its fonts' images, the sky,
   the units' spawn points, the things the scripts name, the animations
   (D_80102C9C) and the sky's image; for a .LVL file of kind 2 (a
   vehicle's) only its size. */
s32 func_80038D54(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size) {
    UnkStruct_80038D54 unused;
    s32 i;
    s32 j;
    u16 v;
    u16 font0;
    u16 font1;
    u16 font2;
    s32 n;
    UnkStruct_80102C9C *anim;
    s32 dir;
    s32 frame;
    s32 word; /* the last word read: a count, a size, a value */

    D_801F8A60 = chunk_s32(chunk);
    if (D_801F8A60 < 2) {
        func_80043C68();
        level->unk5F0 = 0;
        level->unk5F4 = 0;
        i = 0;
        while (1) {
            if (!(i < 2)) {
                break;
            }
            level->unk4[i] = chunk_u16(chunk);
            level->unk8[i] = chunk_u16(chunk);
            i++;
        }
        unused.unk0 = chunk_u16(chunk);
        unused.unk2 = chunk_u16(chunk);
        i = 0;
        while (1) {
            if (!(i < 3)) {
                break;
            }
            unused.unk4[i] = chunk_u16(chunk);
            unused.unkA[i] = chunk_u16(chunk);
            unused.unk10[i] = chunk_u16(chunk);
            unused.unk16[i] = chunk_u16(chunk);
            i++;
        }
        word = chunk_s32(chunk);
        level->unk24 = word;
        word = chunk_s32(chunk);
        level->unk38 = word;
        word = chunk_s32(chunk);
        level->unk48 = word;
        word = chunk_s32(chunk);
        level->unk4C = word;
        word = chunk_s32(chunk);
        level->unk50 = word;
        word = chunk_s32(chunk);
        level->unk54 = word;
        level->unk44 = chunk_s32(chunk);
        level->unk3C.r = chunk_u8(chunk);
        level->unk3C.g = chunk_u8(chunk);
        level->unk3C.b = chunk_u8(chunk);
        level->unk40 = level->unk3C.b + (level->unk3C.r + level->unk3C.g) == 0;
        chunk->unk4++;
        i = 0;
        while (1) {
            if (!(i < 6)) {
                break;
            }
            v = chunk_u16(chunk);
            level->unk58[i] = v;
            level->unk64[i] = v;
            i++;
        }
        level->unk64[4] = level->unk64[5] = (u32) ((s16) level->unk64[1] + (s16) level->unk64[2]) >> 1;
        font0 = chunk_u16(chunk);
        font1 = chunk_u16(chunk);
        font2 = chunk_u16(chunk);
        chunk_u16(chunk);
        /* 0x35 images in a row, unk70 on to unkDA */
        i = 0;
        while (1) {
            if (!(i < 0x35)) {
                break;
            }
            LEVEL_IMAGES(level)[i] = chunk_u16(chunk);
            i++;
        }
        chunk_u16(chunk);
        i = 0;
        while (1) {
            if (!(i < 18)) {
                break;
            }
            j = 0;
            while (1) {
                if (!(j < 3)) {
                    break;
                }
                level->unkDA[i][j] = chunk_u16(chunk);
                j++;
            }
            i++;
        }
        i = 0;
        while (1) {
            if (!(i < 8)) {
                break;
            }
            level->unk146[i] = chunk_u16(chunk);
            i++;
        }
        i = 0;
        while (1) {
            if (!(i < 2)) {
                break;
            }
            level->unk5B8[i] = chunk_u16(chunk);
            level->unk5BC[i] = chunk_u16(chunk);
            level->unk5C0[i] = chunk_u16(chunk);
            i++;
        }
        func_800625A0(&D_80085CC4, &D_801DF6F0, font2);
        func_800625A0(&D_80085CD0, &D_801DF5DC, font1);
        func_800625A0(&D_80085CDC, &D_801DF4C8, font0);

        D_801F8604 = heap_bottom(&D_8010304C);
        word = chunk_s32(chunk);
        level->unk2867C = word;
        level->unk28680 = heap_alloc_bottom_bytes(&D_8010304C, word * sizeof(UnkStruct_800467B8));
        if (level->unk28680 == NULL) {
            return 0;
        }
        i = 0;
        while (1) {
            if (!(i < level->unk2867C)) {
                break;
            }
            level->unk28680[i].unk0.vx = chunk_u16(chunk);
            level->unk28680[i].unk0.vy = chunk_u16(chunk);
            level->unk28680[i].unk0.vz = chunk_u16(chunk);
            level->unk28680[i].unk8.vx = chunk_u16(chunk);
            level->unk28680[i].unk8.vy = chunk_u16(chunk);
            level->unk28680[i].unk8.vz = chunk_u16(chunk);
            level->unk28680[i].unk10.vx = chunk_u16(chunk);
            level->unk28680[i].unk10.vy = chunk_u16(chunk);
            level->unk28680[i].unk10.vz = chunk_u16(chunk);
            level->unk28680[i].unk18 = chunk_u16(chunk);
            level->unk28680[i].unk1A = chunk_u16(chunk);
            chunk_u16(chunk);
            i++;
        }
        word = chunk_s32(chunk);
        level->unk28684 = word;
        word = chunk_s32(chunk);
        level->unk28686 = word;
        word = chunk_s32(chunk);
        level->unk28688 = word;
        level->unk2868C = heap_alloc_bottom_bytes(&D_8010304C, level->unk28684 * sizeof(SVECTOR));
        level->unk28690 = heap_alloc_bottom_bytes(&D_8010304C, level->unk28686 * sizeof(UnkStruct_80045D74));
        level->unk28694 = heap_alloc_bottom_bytes(&D_8010304C, level->unk28688 * sizeof(UnkStruct_80045D74));
        if (level->unk2868C == NULL || level->unk28690 == NULL || level->unk28694 == NULL) {
            return 0;
        }
        i = 0;
        while (1) {
            if (!(i < level->unk28684)) {
                break;
            }
            level->unk2868C[i].vx = chunk_u16(chunk);
            level->unk2868C[i].vy = chunk_u16(chunk);
            level->unk2868C[i].vz = chunk_u16(chunk);
            i++;
        }
        i = 0;
        while (1) {
            if (!(i < level->unk28686)) {
                break;
            }
            level->unk28690[i].unk0[0] = chunk_u16(chunk);
            level->unk28690[i].unk0[1] = chunk_u16(chunk);
            level->unk28690[i].unk0[2] = chunk_u16(chunk);
            level->unk28690[i].unk0[3] = chunk_u16(chunk);
            level->unk28690[i].unk8[0][0] = chunk_u8(chunk);
            level->unk28690[i].unk8[0][1] = chunk_u8(chunk);
            level->unk28690[i].unk8[0][2] = chunk_u8(chunk);
            level->unk28690[i].unk8[1][0] = chunk_u8(chunk);
            level->unk28690[i].unk8[1][1] = chunk_u8(chunk);
            level->unk28690[i].unk8[1][2] = chunk_u8(chunk);
            level->unk28690[i].unk8[2][0] = chunk_u8(chunk);
            level->unk28690[i].unk8[2][1] = chunk_u8(chunk);
            level->unk28690[i].unk8[2][2] = chunk_u8(chunk);
            level->unk28690[i].unk8[3][0] = chunk_u8(chunk);
            level->unk28690[i].unk8[3][1] = chunk_u8(chunk);
            level->unk28690[i].unk8[3][2] = chunk_u8(chunk);
            i++;
        }
        i = 0;
        while (1) {
            if (!(i < level->unk28688)) {
                break;
            }
            level->unk28694[i].unk0[0] = chunk_u16(chunk);
            level->unk28694[i].unk0[1] = chunk_u16(chunk);
            level->unk28694[i].unk0[2] = chunk_u16(chunk);
            level->unk28694[i].unk0[3] = chunk_u16(chunk);
            level->unk28694[i].unk8[0][0] = chunk_u8(chunk);
            level->unk28694[i].unk8[0][1] = chunk_u8(chunk);
            level->unk28694[i].unk8[0][2] = chunk_u8(chunk);
            level->unk28694[i].unk8[1][0] = chunk_u8(chunk);
            level->unk28694[i].unk8[1][1] = chunk_u8(chunk);
            level->unk28694[i].unk8[1][2] = chunk_u8(chunk);
            level->unk28694[i].unk8[2][0] = chunk_u8(chunk);
            level->unk28694[i].unk8[2][1] = chunk_u8(chunk);
            level->unk28694[i].unk8[2][2] = chunk_u8(chunk);
            level->unk28694[i].unk8[3][0] = chunk_u8(chunk);
            level->unk28694[i].unk8[3][1] = chunk_u8(chunk);
            level->unk28694[i].unk8[3][2] = chunk_u8(chunk);
            i++;
        }
        D_801F8604 = heap_bottom(&D_8010304C) - D_801F8604;

        level->unk5C4 = chunk_s32(chunk);
        level->unk5C8 = heap_alloc_bottom_bytes(&D_8010304C, level->unk5C4 * sizeof(s32));
        i = 0;
        while (1) {
            if (!(i < level->unk5C4)) {
                break;
            }
            level->unk5C8[i] = chunk_s32(chunk);
            i++;
        }

        D_801F8608 = heap_bottom(&D_8010304C);
        level->unk2869C.unk8 = chunk_s32(chunk);
        level->unk2869C.unk14 = heap_alloc_bottom_bytes(&D_8010304C, level->unk2869C.unk8 * sizeof(UnkStruct_8001D7C4));
        if (level->unk2869C.unk14 == NULL) {
            return 0;
        }
        i = 0;
        while (1) {
            if (!(i < level->unk2869C.unk8)) {
                break;
            }
            level->unk2869C.unk14[i].unk0.unk0 = chunk_s16(chunk);
            level->unk2869C.unk14[i].unk0.unk4.vx = chunk_u16(chunk);
            level->unk2869C.unk14[i].unk0.unk4.vy = chunk_u16(chunk);
            level->unk2869C.unk14[i].unk0.unk4.vz = chunk_u16(chunk);
            level->unk2869C.unk14[i].unk0.unkC = chunk_s32(chunk);
            level->unk2869C.unk14[i].unk0.unk14 = chunk_u16(chunk);
            level->unk2869C.unk14[i].unk0.unk16 = chunk_u16(chunk);
            level->unk2869C.unk14[i].unk0.unk18 = chunk_s32(chunk);
            level->unk2869C.unk14[i].unk0.unk10 = chunk_s32(chunk);
            level->unk2869C.unk14[i].unk0.unk1A = chunk_s32(chunk);
            level->unk2869C.unk14[i].unk0.unk1C = chunk_s32(chunk);
            level->unk2869C.unk14[i].unk0.unk20 = chunk_s32(chunk);
            level->unk2869C.unk14[i].unk0.unk24 = chunk_s32(chunk);
            level->unk2869C.unk14[i].unk3C = chunk_s16(chunk);
            level->unk2869C.unk14[i].unk40 = chunk_s16(chunk);
            level->unk2869C.unk14[i].unk44 = chunk_s32(chunk);
            level->unk2869C.unk14[i].unk48 = chunk_u16(chunk);
            level->unk2869C.unk14[i].unk4A = chunk_u16(chunk);
            level->unk2869C.unk14[i].unk4C = chunk_u16(chunk);
            level->unk2869C.unk14[i].unk50 = chunk_s16(chunk);
            level->unk2869C.unk14[i].unk54 = heap_alloc_bottom_bytes(&D_8010304C, level->unk2869C.unk14[i].unk50 * sizeof(SVECTOR));
            j = 0;
            while (1) {
                if (!(j < level->unk2869C.unk14[i].unk50)) {
                    break;
                }
                level->unk2869C.unk14[i].unk54[j].vx = chunk_u16(chunk);
                level->unk2869C.unk14[i].unk54[j].vy = chunk_u16(chunk);
                level->unk2869C.unk14[i].unk54[j].vz = chunk_u16(chunk);
                chunk_u16(chunk);
                j++;
            }
            i++;
        }
        D_801F8608 = heap_bottom(&D_8010304C) - D_801F8608;

        D_801F860C = heap_bottom(&D_8010304C);
        level->unk2869C.unkC = chunk_s32(chunk);
        level->unk2869C.unk18 = heap_alloc_bottom_bytes(&D_8010304C, level->unk2869C.unkC * sizeof(UnkStruct_8001DB40));
        if (level->unk2869C.unk18 == NULL) {
            return 0;
        }
        i = 0;
        while (1) {
            if (!(i < level->unk2869C.unkC)) {
                break;
            }
            level->unk2869C.unk18[i].unk0.unk0 = chunk_s16(chunk);
            level->unk2869C.unk18[i].unk44 = 0;
            level->unk2869C.unk18[i].unk0.unk4.vx = chunk_u16(chunk);
            level->unk2869C.unk18[i].unk0.unk4.vy = chunk_u16(chunk);
            level->unk2869C.unk18[i].unk0.unk4.vz = chunk_u16(chunk);
            level->unk2869C.unk18[i].unk0.unkC = chunk_s32(chunk);
            level->unk2869C.unk18[i].unk0.unk14 = chunk_u16(chunk);
            level->unk2869C.unk18[i].unk0.unk16 = chunk_u16(chunk);
            level->unk2869C.unk18[i].unk0.unk18 = chunk_s32(chunk);
            level->unk2869C.unk18[i].unk0.unk10 = chunk_s32(chunk);
            level->unk2869C.unk18[i].unk0.unk1A = chunk_s32(chunk);
            level->unk2869C.unk18[i].unk0.unk1C = chunk_s32(chunk);
            level->unk2869C.unk18[i].unk0.unk20 = chunk_s32(chunk);
            level->unk2869C.unk18[i].unk0.unk24 = chunk_s32(chunk);
            level->unk2869C.unk18[i].unk3C = chunk_s32(chunk);
            level->unk2869C.unk18[i].unk40 = 0;
            level->unk2869C.unk18[i].unk42 = 0x7F;
            i++;
        }
        D_801F860C = heap_bottom(&D_8010304C) - D_801F860C;

        level->unk2869C.unk10 = chunk_s32(chunk);
        level->unk2869C.unk1C = heap_alloc_bottom_bytes(&D_8010304C, level->unk2869C.unk10 * sizeof(UnkStruct_801014A0));
        if (level->unk2869C.unk1C == NULL) {
            return 0;
        }
        i = 0;
        while (1) {
            if (!(i < level->unk2869C.unk10)) {
                break;
            }
            level->unk2869C.unk1C[i].unk0.vx = chunk_u16(chunk);
            level->unk2869C.unk1C[i].unk0.vy = chunk_u16(chunk);
            level->unk2869C.unk1C[i].unk0.vz = chunk_u16(chunk);
            level->unk2869C.unk1C[i].unk8 = chunk_u16(chunk);
            level->unk2869C.unk1C[i].unkA = 0;
            i++;
        }

        i = 0; /* (first, as the original has it) */
        D_801F862C = heap_bottom(&D_8010304C);
        {
            UnkStruct_80102C9C *p = D_80102C9C;

            for (; i < 0x16; i++) {
                p->unk8 = 0;
                p->unk0 = 0;
                p++;
            }
        }
        n = chunk_s32(chunk);
        while (1) {
            if (--n == -1) {
                break;
            }
            anim = &D_80102C9C[chunk_s16(chunk)];
            anim->unk0 = chunk_u16(chunk);
            anim->unk2 = chunk_u16(chunk);
            anim->unk4 = chunk_u16(chunk);
            anim->unk6 = chunk_u16(chunk);
            anim->unk8 = chunk_u16(chunk);
            /* 4 bytes for each of the unk0 halfwords read into it */
            anim->unkC = heap_alloc_bottom_bytes(&D_8010304C, anim->unk0 * 4);
            anim->unk14 = heap_alloc_bottom_words(&D_8010304C, 8 * sizeof(UnkStruct_80057680 *) / 4); /* a direction each */
            if (anim->unkC == NULL || anim->unk14 == NULL) {
                return 0;
            }
            dir = 0;
            while (1) {
                if (!(dir < 8)) {
                    break;
                }
                anim->unk14[dir] = heap_alloc_bottom_bytes(&D_8010304C, anim->unk8 * sizeof(UnkStruct_80057680));
                if (anim->unk14[dir] == NULL) {
                    return 0;
                }
                dir++;
            }
            i = 0;
            while (1) {
                if (!(i < anim->unk0)) {
                    break;
                }
                anim->unkC[i] = chunk_u16(chunk);
                i++;
            }
            if (anim->unk0 & 1) {
                chunk_u16(chunk);
            }
            dir = 0;
            while (1) {
                if (!(dir < 8)) {
                    break;
                }
                frame = 0;
                while (1) {
                    if (!(frame < anim->unk8)) {
                        break;
                    }
                    word = chunk_s32(chunk);
                    if (word != 0) {
                        anim->unk14[dir][frame].unk4 = heap_alloc_bottom_rounded(&D_8010304C, word);
                        if (anim->unk14[dir][frame].unk4 == NULL) {
                            return 0;
                        }
                        anim->unk14[dir][frame].unk2 = word;
                        memcpy(anim->unk14[dir][frame].unk4, chunk->unk4, word);
                        chunk->unk4 += word;
                    } else {
                        anim->unk14[dir][frame].unk4 = NULL;
                    }
                    frame++;
                }
                dir++;
            }
            dir = 0;
            while (1) {
                if (!(dir < 8)) {
                    break;
                }
                frame = 0;
                while (1) {
                    UnkStruct_80057680 *f;
                    s32 from;

                    if (!(frame < anim->unk8)) {
                        break;
                    }
                    f = &anim->unk14[dir][frame];
                    if (f->unk4 != NULL) {
                        f->unk0 = 0;
                    } else {
                        if (dir == 0) {
                            from = 4;
                        } else if (dir == 4) {
                            from = 0;
                        } else {
                            from = 8 - dir;
                        }
                        f->unk0 = 1;
                        if (anim->unk14[from][frame].unk4 == NULL) {
                            for (from = 0; from < 8; from++) {
                                if (anim->unk14[from][frame].unk4 != NULL) {
                                    break;
                                }
                            }
                        }
                        f->unk4 = anim->unk14[from][frame].unk4;
                        f->unk2 = anim->unk14[from][frame].unk2;
                    }
                    frame++;
                }
                dir++;
            }
            if (anim->unk4 != 0) {
                anim->unk10 = heap_alloc_bottom_bytes(&D_8010304C, anim->unk0 * sizeof(UnkStruct_80057634));
                if (anim->unk10 == NULL) {
                    return 0;
                }
            } else {
                anim->unk10 = NULL;
            }
        }

        D_801F88E8 = chunk_s32(chunk);
        D_801F88EC = heap_alloc_bottom_rounded(&D_8010304C, D_801F88E8);
        if (D_801F88EC == NULL) {
            return 0;
        }
        word = chunk_s32(chunk);
        level->unk34 = heap_alloc_bottom_rounded(&D_8010304C, word);
        if (level->unk34 == NULL) {
            return 0;
        }
        memcpy(level->unk34, chunk->unk4, word);
#ifdef TARGET_PC
        port_le16(level->unk34, (u32) word >> 1); /* (pixels: LoadImage's) */
#endif
        chunk->unk4 += word;
        D_801F862C = heap_bottom(&D_8010304C) - D_801F862C;
    }
    *size = chunk_s32(chunk);
    return 1;
}

/* A texture page's image loaded into VRAM at x and y (0x80 lower when the
   player's D_800D8DE8.unk8 is 0), and skipped in the chunk. */
static inline void page_load(UnkStruct_80038878 *chunk, u16 x, u16 y, u16 bits) {
    RECT rect;

    rect.x = x;
    rect.y = y + (D_800D8DE8.unk8[D_801F857C] == 0 ? 0x80 : 0);
    rect.w = 0x100 >> (2 - (bits >> 3));
    rect.h = 0x80;
#ifdef TARGET_PC
    port_le16(chunk->unk4, (bits >> 2) << 14);
#endif
    LoadImage(&rect, (u32 *) chunk->unk4);
    chunk->unk4 += (bits >> 2) << 15;
}

/* A kind 2 .LVL file's texture page: one image, loaded at the player's
   page (D_800D8DE8.unk4) of func_8003B074's tables. */
s32 func_8003AF58(UnkStruct_80038878 *chunk, s32 *size) {
    u16 bits;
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
    page_load(chunk, D_801F8A54[page], D_801F8A58[page], bits);
    *size = chunk_s32(chunk);
    return 1;
}

/* A .LVL file's texture pages: each loaded into VRAM (LoadTPage), its
   place, its depth and its id kept in D_801F8A54-D_801F8A5C and D_801F8A50. */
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
#ifdef TARGET_PC
        port_le16(chunk_at(chunk), (bits >> 2) << 14);
#endif
        D_801F8A50[i] = LoadTPage((u32 *) chunk_at(chunk), bits >> 3, abr, x, y, 0x100, 0x100);
        i++;
        chunk->unk4 += (bits >> 2) << 15;
        goto loop;
    }
    *size = chunk_s32(chunk);
    return 1;
}

/* A kind 2 .LVL file's CLUTs, loaded into VRAM, each with 15 more fading
   it toward D_800D8DE8.unk3C (unless unk40), then the player's images
   (D_801F85A8), their CLUT indices made CLUTs. */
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
    u16 rows;
    u16 m;
    s32 at;
    u16 rx;
    u16 ry;
    s32 t;
    s32 u;

    n = chunk_u16(chunk);
    rows = chunk_u16(chunk);
    cluts = heap_alloc_top_words(&D_8010304C, n * 8);
    if (cluts == NULL) {
        return 0;
    }
    row = rows;
    chunk->unk4 += 4;
    y0 = D_801F8A68;
    x = 0;
    D_801F8A68 += row;
    x0 = D_801F8A64;
    buf = heap_alloc_top_words(&D_8010304C, 0x80);
    count = n;
    i = 0;
    while (1) {
        if (i >= count) {
            break;
        }
        rx = chunk_u16(chunk);
        ry = chunk_u16(chunk);
        w = chunk_u16(chunk);
        chunk->unk4 += 2;
#ifdef TARGET_PC
        port_le16(chunk->unk4, 0x100);
#endif
        data = (u16 *) chunk->unk4;
        rect.x = x0 + rx;
        rect.y = y0 + ry;
        rect.w = w;
        r = D_800D8DE8.unk3C.r;
        g = D_800D8DE8.unk3C.g;
        rect.h = 1;
        b = D_800D8DE8.unk3C.b;
        LoadImage(&rect, (u32 *) data);
        cluts[i] = GetClut(rect.x, rect.y);
        if (D_800D8DE8.unk40 == 0) {
            j = 1;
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
                    cr >>= 3;
                    cg >>= 3;
                    cb >>= 3;
                    *dst = (c & 0x8000) | (cb << 10) | (cg << 5) | cr;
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
        chunk->unk4 += 0x200;
        i++;
    }
    {
        s32 half;

        half = 0;
        while (1) {
            if (half >= 6) {
                break;
            }
            half++;
            chunk->unk4 += 2;
        }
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
    chunk_read(chunk, D_801F85A8[D_801F857C], m * sizeof(UnkStruct_801F85A4));
#ifdef TARGET_PC
    port_le_array(D_801F85A8[D_801F857C], m, UnkStruct_801F85A4);
#endif
    for (t = 0; t < m; t++) {
        D_801F85A8[D_801F857C][t].unk20 = D_801F8A50[D_800D8DE8.unk4[D_801F857C]];
        if (D_800D8DE8.unk8[D_801F857C] == 0) {
            D_801F85A8[D_801F857C][t].unk24[1] += 0x80;
            D_801F85A8[D_801F857C][t].unk24[3] += 0x80;
            D_801F85A8[D_801F857C][t].unk24[5] += 0x80;
            D_801F85A8[D_801F857C][t].unk24[7] += 0x80;
        }
        if (D_800D8DE8.unk40 != 0) {
            for (u = 1; u < 16; u++) {
                D_801F85A8[D_801F857C][t].unk0[u] = D_801F85A8[D_801F857C][t].unk0[0];
            }
        } else {
            i = D_801F85A8[D_801F857C][t].unk0[0];
            for (u = 1; u < 16; u++) {
                at = n + i * 15 + u - 1;
                D_801F85A8[D_801F857C][t].unk0[u] = at;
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

/* A .LVL file's CLUTs, loaded into VRAM (two of them kept in the level),
   then the images (D_801F85A4), where the level's and the animations' are
   in VRAM, and D_801F85D4's records. */
s32 func_8003BB30(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size) {
    RECT rect;
    u16 n;
    u16 *cluts;
    u16 *clut;
    s32 i;
    s32 j;
    s32 k;
    u16 x0;
    u16 y0;
    u16 rx;
    u16 ry;
    u16 w;
    u16 m;
    s32 shift;
    UnkStruct_80102C9C *anim;
    UnkStruct_801F85A4 *img;
    UnkStruct_801F85A4 *images;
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
#ifdef TARGET_PC
        port_le16(chunk->unk4, 0x100);
#endif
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
    if (level->unkBA >= 0) {
        k = 0;
        while (1) {
            if (k >= 15) {
                break;
            }
            level->unk568[k][0] = x0 + chunk_s16(chunk);
            level->unk568[k][1] = y0 + chunk_s16(chunk);
            k++;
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
    chunk_read(chunk, D_801F85A4, D_801F85B0 * sizeof(UnkStruct_801F85A4));
#ifdef TARGET_PC
    port_le_array(D_801F85A4, D_801F85B0, UnkStruct_801F85A4);
#endif
    k = 0;
    if (level->unk24 >= 0) {
        level->unk26 = x0;
        level->unk28 = y0 + D_801F85A4[level->unk24].unk0[0];
        level->unk2C.x = D_801F8A54[D_801F85A4[level->unk24].unk20] + D_801F85A4[level->unk24].unk24[0];
        level->unk2C.y = D_801F8A58[D_801F85A4[level->unk24].unk20] + D_801F85A4[level->unk24].unk24[1];
        level->unk2C.w = D_801F85A4[level->unk24].unk2C + 1;
        level->unk2C.h = D_801F85A4[level->unk24].unk32 + 1;
    }
    images = D_801F85A4;
    while (1) {
        if (k >= 0x16) {
            break;
        }
        anim = &D_80102C9C[k];
        if (anim->unk0 != 0 && anim->unk4 != 0 && anim->unk10 != NULL) {
            for (j = 0; j < anim->unk0; j++) {
                s32 at = anim->unkC[j];

                shift = 2 - (D_801F8A5C[images[at].unk20] >> 3);
                anim->unk10[j].unk0.x = D_801F8A54[images[at].unk20] + (images[at].unk24[0] >> shift);
                anim->unk10[j].unk0.y = D_801F8A58[images[at].unk20] + images[at].unk24[1];
                anim->unk10[j].unk0.w = (images[at].unk2C + 1) >> shift;
                anim->unk10[j].unk0.h = images[at].unk32 + 1;
            }
        }
        k++;
    }
    if (level->unkBA >= 0) {
        s32 at = level->unkBA;

        shift = 2 - (D_801F8A5C[D_801F85A4[at].unk20] >> 3);
        level->unk5A4[0] = D_801F8A54[D_801F85A4[at].unk20] + (D_801F85A4[at].unk24[0] >> shift);
        level->unk5A4[1] = D_801F8A58[D_801F85A4[at].unk20] + D_801F85A4[at].unk24[1];
    }
    for (k = 0; k < 3; k++) {
        if (level->unk90[k] >= 0) {
            s32 at = level->unk90[k];

            shift = 2 - (D_801F8A5C[D_801F85A4[at].unk20] >> 3);
            level->unk5AC[k][0] = D_801F8A54[D_801F85A4[at].unk20] + (D_801F85A4[at].unk24[0] >> shift);
            level->unk5AC[k][1] = D_801F8A58[D_801F85A4[at].unk20] + D_801F85A4[at].unk24[1];
        }
    }
    {
        s32 a = 0;
        s32 b;

        while (1) {
            if (!(a < D_801F85B0)) {
                break;
            }
            img = &D_801F85A4[a];
            img->unk20 = D_801F8A50[img->unk20];
            for (b = 0; b < 16; b++) {
                img->unk0[b] = cluts[img->unk0[b]];
            }
            a++;
        }
    }
    D_801F8610 = heap_bottom(&D_8010304C) - D_801F8610;
    D_801F8614 = heap_bottom(&D_8010304C);
    D_801F85D0 = chunk_u16(chunk);
    chunk->unk4 += 2;
    D_801F85D4 = heap_alloc_bottom_bytes(&D_8010304C, D_801F85D0 * sizeof(UnkStruct_801F85D4));
    k = 0;
    if (D_801F85D4 == NULL) {
        return 0;
    }
    rec = D_801F85D4;
loop:
    if (k < D_801F85D0) {
        s32 c;

        c = 0;
        while (1) {
            if (!(c < 0x40)) {
                break;
            }
            rec->unk0[c] = chunk_u16(chunk);
            c++;
        }
        c = 0;
        while (1) {
            if (!(c < 0x10)) {
                break;
            }
            rec->unk80[c] = chunk_u16(chunk);
            c++;
        }
        rec->unkA0 = chunk_u16(chunk);
        rec->unkA2 = chunk_u16(chunk);
        k++;
        rec++;
        goto loop;
    }
    D_801F8614 = heap_bottom(&D_8010304C) - D_801F8614;
    *size = chunk_s32(chunk);
    return 1;
}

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
    func_80063A18(&level->unk285F8);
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
                            cell->unk10.unk53F38->unk4[k].unk0[m] = chunk_u16(chunk);
                            if (cell->unk10.unk53F38->unk4[k].unk0[m] < 0) {
                                cell->unk10.unk53F38->unk4[k].unk0[m] = 0;
                            }
                            m++;
                        }
                        k++;
                    }
                    D_801F85F0 += heap_bottom(&D_8010304C) - mark;
                    break;
                case 2:
                    mark = heap_bottom(&D_8010304C);
                    cell->unk10.unk1000 = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_8003E0FC) / 4);
                    if (cell->unk10.unk1000 == NULL) {
                        return 0;
                    }
                    cell->unk10.unk1000->unk0 = chunk_u16(chunk);
                    cell->unk10.unk1000->unk2 = chunk_u16(chunk);
                    cell->unk10.unk1000->unk4 = chunk_u16(chunk);
                    cell->unk10.unk1000->unk6 = chunk_u16(chunk);
                    cell->unk10.unk1000->unk8 = chunk_u16(chunk);
                    cell->unk10.unk1000->unkA = chunk_u16(chunk);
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
                    cell->unk10.unk4000 = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_8003F498) / 4);
                    if (cell->unk10.unk4000 == NULL) {
                        return 0;
                    }
                    cell->unk10.unk4000->unk8 = chunk_s16(chunk);
                    cell->unk10.unk4000->unk0.vx = chunk_s16(chunk) + (x << 8);
                    cell->unk10.unk4000->unk0.vy = chunk_u16(chunk);
                    cell->unk10.unk4000->unk0.vz = chunk_s16(chunk) + (z << 8);
                    D_801F85FC += heap_bottom(&D_8010304C) - mark;
                    break;
                case 5:
                    mark = heap_bottom(&D_8010304C);
                    cell->unk10.unk5000 = heap_alloc_bottom_words(&D_8010304C, sizeof(UnkStruct_80030C94) / 4);
                    if (cell->unk10.unk5000 == NULL) {
                        return 0;
                    }
                    cell->unk10.unk5000->unk10 = chunk_s32(chunk);
                    cell->unk10.unk5000->unk0.pos.vx = chunk_s16(chunk) + (x << 8);
                    cell->unk10.unk5000->unk0.pos.vy = chunk_u16(chunk);
                    cell->unk10.unk5000->unk0.pos.vz = chunk_s16(chunk) + (z << 8);
                    cell->unk10.unk5000->unk8.vx = chunk_u16(chunk);
                    cell->unk10.unk5000->unk8.vy = chunk_u16(chunk);
                    cell->unk10.unk5000->unk8.vz = chunk_u16(chunk);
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
                cell->unk10.unk4000->unk0.vy += func_8003DF10(level, cell->unk10.unk4000->unk0.vx, cell->unk10.unk4000->unk0.vz);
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

/* A .LVL file's vehicles' models (an "SMPM" chunk: each vehicle's tree of
   parts, with their lists), then the things after them (D_800927FC). */
s32 func_8003D178(UnkStruct_800D8DE8 *level, UnkStruct_80038878 *chunk, s32 *size) {
    UnkStruct_8003D178 *parents[32];
    UnkStruct_8003D178 *node;
    s32 i;
    s32 n;
    s32 kind;
    s32 depth;
    s32 k;
    s32 m;
    s32 j;
    s32 count;
    s32 e;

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
#ifdef TARGET_PC
    /* (the tag's bytes as the chunk's word, little-endian) */
    if (n == (s32) ((u8) D_801F8894[0] | (u8) D_801F8894[1] << 8 | (u8) D_801F8894[2] << 16
                    | (u32) (u8) D_801F8894[3] << 24)) {
#else
    if (n == *(s32 *) D_801F8894) {
#endif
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
                node->unk18 = heap_alloc_bottom_bytes(&D_8010304C, node->unk10 * sizeof(SVECTOR));
                if (node->unk18 == NULL) {
                    return 0;
                }
                k = 0;
                while (1) {
                    if (k >= node->unk10) {
                        break;
                    }
                    node->unk18[k].vx = chunk_u16(chunk);
                    node->unk18[k].vy = chunk_u16(chunk);
                    node->unk18[k].vz = chunk_u16(chunk);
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
                    j = 0;
                    while (1) {
                        if (j >= 4) {
                            break;
                        }
                        node->unk1C[k].unkA[j] = chunk_u8(chunk);
                        node->unk1C[k].unkE[j] = chunk_u8(chunk);
                        j++;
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
                    j = 0;
                    while (1) {
                        if (j >= 3) {
                            break;
                        }
                        node->unk20[k].unk8[j] = chunk_u8(chunk);
                        node->unk20[k].unkB[j] = chunk_u8(chunk);
                        j++;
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
        D_800927FC[i].unk8.vx = chunk_u16(chunk);
        D_800927FC[i].unk8.vy = chunk_u16(chunk);
        D_800927FC[i].unk8.vz = chunk_u16(chunk);
        D_800927FC[i].unk18.vx = chunk_u16(chunk);
        D_800927FC[i].unk18.vy = chunk_u16(chunk);
        D_800927FC[i].unk18.vz = chunk_u16(chunk);
        D_800927FC[i].unk10.vx = chunk_u16(chunk);
        D_800927FC[i].unk10.vy = chunk_u16(chunk);
        D_800927FC[i].unk10.vz = chunk_u16(chunk);
        D_800927FC[i].unk20.vx = chunk_u16(chunk);
        D_800927FC[i].unk20.vy = chunk_u16(chunk);
        D_800927FC[i].unk20.vz = chunk_u16(chunk);
        count = chunk_s16(chunk);
        D_800927FC[i].unk0 = i;
        D_800927FC[i].unk2 = count;
        D_800927FC[i].unk28 = heap_alloc_bottom_bytes(&D_8010304C, count * sizeof(UnkStruct_800927FC_28));
        if (D_800927FC[i].unk28 == NULL) {
            return 0;
        }
        e = 0;
        while (1) {
            if (e >= count) {
                break;
            }
            D_800927FC[i].unk28[e].unkC = chunk_u16(chunk);
            D_800927FC[i].unk28[e].unk0.vx = chunk_u16(chunk);
            D_800927FC[i].unk28[e].unk0.vy = chunk_u16(chunk);
            D_800927FC[i].unk28[e].unk0.vz = chunk_u16(chunk);
            D_800927FC[i].unk28[e].unk8 = chunk_u16(chunk);
            D_800927FC[i].unk28[e].unkA = chunk_u16(chunk);
            e++;
        }
    }
    if (D_801F8A60 < 2) {
        D_801F8624 = heap_bottom(&D_8010304C) - D_801F8624;
    }
    *size = chunk_s32(chunk);
    return 1;
}
