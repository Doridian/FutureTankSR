/* FutureTankSR: DecDCTvlc (port/mdec/vlc.h).

   The decoding follows libpress's own (asm/libpress/vlc.s in an extracted
   tree), step for step, so that what comes out is the same for every
   input, a damaged one included: the same lookups in tables of the same
   layout, the same bit buffer, the same places the output limit is
   checked.  The tables are generated here from MPEG-1's code tables;
   tools/src/mdec_check.c compares them with the executable's, byte for
   byte, and runs the executable's DecDCTvlc against this one. */
#include "vlc.h"

#include <string.h>

/* ISO/IEC 11172-2 table B.14 without its sign bit: the code (right
   aligned), its length, the run, the level */
static const struct {
    uint16_t code;
    uint8_t len, run, level;
} ac_codes[] = {
    {0x0003,  2,  0,  1}, {0x0003,  3,  1,  1}, {0x0004,  4,  0,  2}, {0x0005,  4,  2,  1},
    {0x0005,  5,  0,  3}, {0x0006,  5,  4,  1}, {0x0007,  5,  3,  1}, {0x0004,  6,  7,  1},
    {0x0005,  6,  6,  1}, {0x0006,  6,  1,  2}, {0x0007,  6,  5,  1}, {0x0004,  7,  2,  2},
    {0x0005,  7,  9,  1}, {0x0006,  7,  0,  4}, {0x0007,  7,  8,  1}, {0x0020,  8, 13,  1},
    {0x0021,  8,  0,  6}, {0x0022,  8, 12,  1}, {0x0023,  8, 11,  1}, {0x0024,  8,  3,  2},
    {0x0025,  8,  1,  3}, {0x0026,  8,  0,  5}, {0x0027,  8, 10,  1}, {0x0008, 10, 16,  1},
    {0x0009, 10,  5,  2}, {0x000A, 10,  0,  7}, {0x000B, 10,  2,  3}, {0x000C, 10,  1,  4},
    {0x000D, 10, 15,  1}, {0x000E, 10, 14,  1}, {0x000F, 10,  4,  2}, {0x0010, 12,  0, 11},
    {0x0011, 12,  8,  2}, {0x0012, 12,  4,  3}, {0x0013, 12,  0, 10}, {0x0014, 12,  2,  4},
    {0x0015, 12,  7,  2}, {0x0016, 12, 21,  1}, {0x0017, 12, 20,  1}, {0x0018, 12,  0,  9},
    {0x0019, 12, 19,  1}, {0x001A, 12, 18,  1}, {0x001B, 12,  1,  5}, {0x001C, 12,  3,  3},
    {0x001D, 12,  0,  8}, {0x001E, 12,  6,  2}, {0x001F, 12, 17,  1}, {0x0010, 13, 10,  2},
    {0x0011, 13,  9,  2}, {0x0012, 13,  5,  3}, {0x0013, 13,  3,  4}, {0x0014, 13,  2,  5},
    {0x0015, 13,  1,  7}, {0x0016, 13,  1,  6}, {0x0017, 13,  0, 15}, {0x0018, 13,  0, 14},
    {0x0019, 13,  0, 13}, {0x001A, 13,  0, 12}, {0x001B, 13, 26,  1}, {0x001C, 13, 25,  1},
    {0x001D, 13, 24,  1}, {0x001E, 13, 23,  1}, {0x001F, 13, 22,  1}, {0x0010, 14,  0, 31},
    {0x0011, 14,  0, 30}, {0x0012, 14,  0, 29}, {0x0013, 14,  0, 28}, {0x0014, 14,  0, 27},
    {0x0015, 14,  0, 26}, {0x0016, 14,  0, 25}, {0x0017, 14,  0, 24}, {0x0018, 14,  0, 23},
    {0x0019, 14,  0, 22}, {0x001A, 14,  0, 21}, {0x001B, 14,  0, 20}, {0x001C, 14,  0, 19},
    {0x001D, 14,  0, 18}, {0x001E, 14,  0, 17}, {0x001F, 14,  0, 16}, {0x0010, 15,  0, 40},
    {0x0011, 15,  0, 39}, {0x0012, 15,  0, 38}, {0x0013, 15,  0, 37}, {0x0014, 15,  0, 36},
    {0x0015, 15,  0, 35}, {0x0016, 15,  0, 34}, {0x0017, 15,  0, 33}, {0x0018, 15,  0, 32},
    {0x0019, 15,  1, 14}, {0x001A, 15,  1, 13}, {0x001B, 15,  1, 12}, {0x001C, 15,  1, 11},
    {0x001D, 15,  1, 10}, {0x001E, 15,  1,  9}, {0x001F, 15,  1,  8}, {0x0010, 16,  1, 18},
    {0x0011, 16,  1, 17}, {0x0012, 16,  1, 16}, {0x0013, 16,  1, 15}, {0x0014, 16,  6,  3},
    {0x0015, 16, 16,  2}, {0x0016, 16, 15,  2}, {0x0017, 16, 14,  2}, {0x0018, 16, 13,  2},
    {0x0019, 16, 12,  2}, {0x001A, 16, 11,  2}, {0x001B, 16, 31,  1}, {0x001C, 16, 30,  1},
    {0x001D, 16, 29,  1}, {0x001E, 16, 28,  1}, {0x001F, 16, 27,  1},
};
#define N_AC (sizeof ac_codes / sizeof ac_codes[0])

#define HW_EOB    0xFE00 /* `10` */
#define HW_ESCAPE 0x7C1F /* `000001`: the next 16 bits are the halfword */

/* MPEG-1's DC size codes: the code, its length, by size 0-8 */
static const uint8_t dc_luma_codes[9][2] = {
    {0x4, 3}, {0x0, 2}, {0x1, 2}, {0x5, 3}, {0x6, 3}, {0xE, 4}, {0x1E, 5}, {0x3E, 6}, {0x7E, 7},
};
static const uint8_t dc_chroma_codes[9][2] = {
    {0x0, 2}, {0x1, 2}, {0x2, 2}, {0x6, 3}, {0xE, 4}, {0x1E, 5}, {0x3E, 6}, {0x7E, 7}, {0xFE, 8},
};

/* The one symbol (an AC code and its sign, the end or the escape) that
   the top `avail` bits of the `width`-bit `bits` start with: its length,
   its halfword in *hw; 0 when none fits. */
static unsigned symbol(uint32_t bits, unsigned width, unsigned avail, uint16_t *hw) {
    for (size_t i = 0; i < N_AC; i++) {
        unsigned len = ac_codes[i].len + 1u;
        if (len > avail)
            continue;
        uint32_t top = bits >> (width - len);
        if ((top >> 1) == ac_codes[i].code) {
            unsigned level = ac_codes[i].level;
            *hw = (uint16_t)(ac_codes[i].run << 10 | ((top & 1) ? (0x400 - level) & 0x3FF : level));
            return len;
        }
    }
    if (avail >= 2 && bits >> (width - 2) == 2) {
        *hw = HW_EOB;
        return 2;
    }
    if (avail >= 6 && bits >> (width - 6) == 1) {
        *hw = HW_ESCAPE;
        return 6;
    }
    return 0;
}

static PsxVlcTables tables;
static int tables_made;

static void make_tables(void) {
    memset(&tables, 0, sizeof tables);
    /* by 13 bits: up to three symbols, stopping after the end or an escape */
    for (uint32_t i = 0; i < 8192; i++) {
        uint16_t hw[3];
        unsigned n = 0, used = 0;
        while (n < 3) {
            unsigned len = symbol((i << used) & 0x1FFF, 13, 13 - used, &hw[n]);
            if (!len)
                break;
            used += len;
            if (hw[n++] == HW_EOB || hw[n - 1] == HW_ESCAPE)
                break;
        }
        if (!n)
            continue;
        tables.ac[i][0] = (uint32_t)hw[0] << 16 | used;
        tables.ac[i][1] = (n > 1 ? hw[1] : 0) | (n > 2 ? (uint32_t)hw[2] << 16 : 0);
    }
    /* the codes starting with 8 zeroes, by the 9 bits after them */
    for (uint32_t i = 0; i < 512; i++) {
        uint16_t hw;
        unsigned len = symbol(i, 17, 17, &hw);
        if (len)
            tables.ac_long[i] = (uint32_t)hw << 16 | (len - 8);
    }
    for (uint32_t i = 0; i < 256; i++)
        for (unsigned size = 0; size < 9; size++) {
            unsigned l = dc_luma_codes[size][1], c = dc_chroma_codes[size][1];
            if (i >> (8 - l) == dc_luma_codes[size][0])
                tables.dc_luma[i] = l | size << 16;
            if (i >> (8 - c) == dc_chroma_codes[size][0])
                tables.dc_chroma[i] = c | size << 16;
        }
    tables_made = 1;
}

const PsxVlcTables *psx_vlc_tables(void) {
    if (!tables_made)
        make_tables();
    return &tables;
}

void psx_vlc_init(PsxVlc *v) {
    memset(v, 0, sizeof *v);
    v->limit = 0xFFFFFF;
}

uint32_t psx_vlc_size(PsxVlc *v, int32_t n) {
    uint32_t old = v->limit;
    v->limit = n - 1 > 0 ? (uint32_t)n << 1 : 0xFFFFFF;
    return old;
}

static uint16_t hw_at(const uint8_t *p) {
    return (uint16_t)(p[0] | p[1] << 8);
}

static void put(PsxVlc *v, uint16_t hw) {
    uint32_t *w = &v->out[v->out_hw >> 1];
    if (v->out_hw & 1)
        *w = (*w & 0xFFFF) | (uint32_t)hw << 16;
    else
        *w = (*w & 0xFFFF0000u) | hw;
    v->out_hw++;
}

/* n bits used (n <= 16): the next halfword in when 16 more are used up */
static void consume(PsxVlc *v, unsigned n) {
    v->bits <<= n;
    v->used += n;
    if (v->used & 0x10) {
        v->used &= 0xF;
        v->bits |= (uint32_t)hw_at(v->in) << v->used;
        v->in += 2;
    }
}

int psx_vlc_decode(PsxVlc *v, const void *bs, uint32_t *out) {
    const PsxVlcTables *t = psx_vlc_tables();
    size_t limit;

    if (bs) {
        const uint8_t *p = bs;
        v->dc[0] = v->dc[1] = v->dc[2] = 0;
        v->out = out;
        v->out_hw = 0;
        limit = (size_t)v->limit * 2;              /* bytes: twice the word kept */
        v->block = hw_at(p + 6) >= 3 ? 1 : 0;      /* the version */
        v->qscale = (uint32_t)hw_at(p + 4) << 10;
        v->bits = (uint32_t)hw_at(p + 8) << 16 | hw_at(p + 10);
        v->used = 0;
        v->in = p + 12;
        put(v, hw_at(p));                          /* the MDEC's command */
        put(v, hw_at(p + 2));
        v->out_hw--; /* libpress's pointer sits on the command's top half */
        goto dc;
    }
    limit = (size_t)v->limit * 2 + v->out_hw * 2; /* from where it goes on */
    goto ac;

dc:
    for (;;) {
        /* a block's DC, or the frame's end */
        uint32_t top10 = v->bits >> 22;
        v->out_hw++;
        if (v->block == 0) {
            if (top10 == 0x1FF)
                goto end;
            consume(v, 10);
            put(v, (uint16_t)(v->qscale | top10));
            v->out_hw--;
        } else {
            if (top10 == 0x3FF)
                goto end;
            uint32_t e = (v->block < 3 ? t->dc_chroma : t->dc_luma)[v->bits >> 24];
            unsigned len = e & 0xFFFF, size = e >> 16;
            int32_t diff = 0;
            v->bits <<= len;
            if (size) {
                diff = (int32_t)(v->bits >> (32 - size));
                if (!(v->bits & 0x80000000u))
                    diff -= (int32_t)(0xFFFFFFFFu >> (32 - size));
                v->bits <<= size;
                v->used += size;
            }
            v->used += len;
            if (v->used & 0x10) {
                v->used &= 0xF;
                v->bits |= (uint32_t)hw_at(v->in) << v->used;
                v->in += 2;
            } else {
                v->used &= 0xF;
            }
            int32_t *pred = &v->dc[v->block > 2 ? 2 : v->block - 1];
            *pred += diff;
            put(v, (uint16_t)(v->qscale | ((uint32_t)*pred << 2 & 0x3FF)));
            v->out_hw--;
            if (++v->block == 7)
                v->block = 1;
        }
        /* the limit, checked after each DC */
        if (v->out_hw * 2 >= limit) {
            v->out_hw++;
            return 1;
        }
        v->out_hw++;

    ac:
        for (;;) {
            uint32_t w0, w1;
            const uint32_t *e = t->ac[v->bits >> 19];
            if (e[0]) {
                w0 = e[0];
                w1 = e[1];
            } else {
                consume(v, 8);
                w0 = t->ac_long[v->bits >> 23];
                w1 = 0;
            }
            consume(v, w0 & 0xFF);
            uint16_t hw[3] = {(uint16_t)(w0 >> 16), (uint16_t)w1, (uint16_t)(w1 >> 16)};
            int k;
            for (k = 0; k < 3; k++) {
                if (k && !hw[k])
                    break;
                if (hw[k] == HW_ESCAPE) {
                    put(v, (uint16_t)(v->bits >> 16));
                    v->bits <<= 16;
                    v->bits |= (uint32_t)hw_at(v->in) << v->used;
                    v->in += 2;
                    break;
                }
                put(v, hw[k]);
                if (hw[k] == HW_EOB) {
                    v->out_hw--;
                    goto next_block;
                }
            }
        }
    next_block:;
    }

end:
    for (int i = 0; i < 65; i++)
        put(v, HW_EOB);
    return 0;
}
