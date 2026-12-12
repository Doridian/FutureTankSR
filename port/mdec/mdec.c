/* FutureTankSR: the MDEC (port/mdec/mdec.h, port/mdec/README.md).

   The arithmetic is the hardware's as psx-spx describes it and as
   Mednafen and DuckStation found it on the console: the dequantization's
   rounding toward zero and its clamp, the IDCT in two passes (columns,
   then rows) with 15-bit rounding after each and the second clamped to 9
   bits and then to a signed byte, and the colour conversion's fixed-point
   factors with green's partial products truncated.  Written from those
   descriptions; tools/src/mdec_oracle.c checks it against Mednafen's. */
#include "mdec.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

const uint8_t psx_mdec_zigzag[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

/* MPEG-1's default intra quantizer matrix (ISO/IEC 11172-2), row by row */
static const uint8_t mpeg_intra_matrix[64] = {
    8,  16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37,
    19, 22, 26, 27, 29, 34, 34, 38, 22, 22, 26, 27, 29, 34, 37, 40,
    22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
    26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83,
};

void psx_mdec_default_iq(uint8_t iq[64]) {
    for (int k = 0; k < 64; k++)
        iq[k] = mpeg_intra_matrix[psx_mdec_zigzag[k]];
    iq[0] = 2;
}

void psx_mdec_default_idct(int16_t m[64]) {
    const double pi = 3.14159265358979323846;
    for (int u = 0; u < 8; u++)
        for (int x = 0; x < 8; x++) {
            double c = u ? 1.0 : sqrt(0.5);
            m[u * 8 + x] = (int16_t)floor(c * cos((2 * x + 1) * u * pi / 16) * 32768.0);
        }
}

void psx_mdec_init(PsxMdec *m) {
    memset(m, 0, sizeof *m);
}

void psx_mdec_free(PsxMdec *m) {
    free(m->out);
    memset(m, 0, sizeof *m);
}

void psx_mdec_reset(PsxMdec *m) {
    m->cmd = 0;
    m->remaining = 0;
    m->table_pos = 0;
    m->coeff_index = 0;
    m->block = 0;
    m->qscale = 0;
    memset(m->coeff, 0, sizeof m->coeff);
    m->out_len = m->out_pos = 0;
}

static void out_word(PsxMdec *m, uint32_t w) {
    if (m->out_len == m->out_cap) {
        if (m->out_pos) { /* drop what was read */
            memmove(m->out, m->out + m->out_pos, (m->out_len - m->out_pos) * 4);
            m->out_len -= m->out_pos;
            m->out_pos = 0;
        }
        if (m->out_len == m->out_cap) {
            m->out_cap = m->out_cap ? m->out_cap * 2 : 4096;
            m->out = realloc(m->out, m->out_cap * 4);
            if (!m->out)
                abort();
        }
    }
    m->out[m->out_len++] = w;
}

static void out_bytes(PsxMdec *m, const uint8_t *b, size_t n) {
    for (size_t i = 0; i < n; i += 4)
        out_word(m, b[i] | (uint32_t)b[i + 1] << 8 | (uint32_t)b[i + 2] << 16 | (uint32_t)b[i + 3] << 24);
}

/* a 9-bit wrap, then a signed byte's clamp */
static int clamp9(int v) {
    v = (v & 0x1FF) ^ 0x100;
    v -= 0x100;
    return v < -128 ? -128 : v > 127 ? 127 : v;
}

static int round15(int32_t sum) {
    return (sum + 0x4000) >> 15;
}

static void idct(const PsxMdec *m, const int16_t *f, int8_t *out) {
    int16_t tmp[64];
    /* the columns: tmp[y][c] */
    for (int c = 0; c < 8; c++)
        for (int y = 0; y < 8; y++) {
            int32_t sum = 0;
            for (int v = 0; v < 8; v++)
                sum += f[v * 8 + c] * m->idct[v * 8 + y];
            tmp[y * 8 + c] = (int16_t)round15(sum);
        }
    /* the rows */
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            int32_t sum = 0;
            for (int u = 0; u < 8; u++)
                sum += tmp[y * 8 + u] * m->idct[u * 8 + x];
            out[y * 8 + x] = (int8_t)clamp9(round15(sum));
        }
}

static unsigned depth(const PsxMdec *m) {
    return (m->cmd >> 27) & 3;
}

/* one luma block (ybn 0-3, or 0 alone in monochrome) done: its pixels */
static void encode(PsxMdec *m, unsigned ybn, uint8_t *mb) {
    const int sign = (m->cmd >> 26) & 1;
    switch (depth(m)) {
    case 0: { /* 4-bit: two pixels a byte, the first in the low nibble */
        uint8_t b[32];
        const uint8_t xor_ = sign ? 0x00 : 0x88;
        for (int i = 0; i < 32; i++) {
            int p0 = m->y[2 * i] + 8, p1 = m->y[2 * i + 1] + 8;
            uint8_t q0 = (uint8_t)(p0 > 127 ? 127 : p0), q1 = (uint8_t)(p1 > 127 ? 127 : p1);
            b[i] = (uint8_t)(((q0 >> 4) | (q1 & 0xF0)) ^ xor_);
        }
        out_bytes(m, b, 32);
        break;
    }
    case 1: { /* 8-bit */
        uint8_t b[64];
        for (int i = 0; i < 64; i++)
            b[i] = (uint8_t)m->y[i] ^ (sign ? 0x00 : 0x80);
        out_bytes(m, b, 64);
        break;
    }
    default: { /* colour: into the macroblock */
        const int x0 = (ybn & 1) * 8, y0 = (ybn & 2) * 4;
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                int ci = ((y >> 1) | ((ybn & 2) << 1)) * 8 + ((ybn & 1) << 2) + (x >> 1);
                int Y = m->y[y * 8 + x], cb = m->cb[ci], cr = m->cr[ci];
                int r = (clamp9(Y + ((359 * cr + 0x80) >> 8)) ^ 0x80) & 0xFF;
                int g = (clamp9(Y + ((((-88 * cb) & ~0x1F) + ((-183 * cr) & ~0x07) + 0x80) >> 8)) ^ 0x80) & 0xFF;
                int b = (clamp9(Y + ((454 * cb + 0x80) >> 8)) ^ 0x80) & 0xFF;
                int at = (y0 + y) * 16 + x0 + x;
                if (depth(m) == 2) {
                    uint8_t sx = sign ? 0x80 : 0x00;
                    mb[at * 3 + 0] = (uint8_t)(r ^ sx);
                    mb[at * 3 + 1] = (uint8_t)(g ^ sx);
                    mb[at * 3 + 2] = (uint8_t)(b ^ sx);
                } else {
                    int r5 = (r + 4) >> 3, g5 = (g + 4) >> 3, b5 = (b + 4) >> 3;
                    uint16_t p = (uint16_t)((r5 > 31 ? 31 : r5) | (g5 > 31 ? 31 : g5) << 5 |
                                            (b5 > 31 ? 31 : b5) << 10);
                    p ^= (uint16_t)((sign ? 0x4210 : 0) | ((m->cmd >> 25) & 1 ? 0x8000 : 0));
                    mb[at * 2] = (uint8_t)p;
                    mb[at * 2 + 1] = (uint8_t)(p >> 8);
                }
            }
        if (ybn == 3)
            out_bytes(m, mb, depth(m) == 2 ? 768 : 512);
    }
    }
}

static int clamp_coeff(int v) {
    return v < -0x4000 ? -0x4000 : v > 0x3FFF ? 0x3FFF : v;
}

static int sext10(unsigned v) {
    return (int)(v & 0x3FF) - ((v & 0x200) << 1);
}

static void decode_halfword(PsxMdec *m, uint16_t v) {
    const int chroma = m->block < 2;
    const int ci = sext10(v);
    if (m->coeff_index == 0) {
        if (v == 0xFE00) /* padding between blocks */
            return;
        m->qscale = v >> 10;
        int q = m->iq[chroma][0]; /* the DC: no scale */
        int t = q ? ci * q * 16 + (ci ? (ci < 0 ? 8 : -8) : 0) : ci * 2 * 16;
        m->coeff[psx_mdec_zigzag[0]] = (int16_t)clamp_coeff(t);
        m->coeff_index = 1;
    } else if (v == 0xFE00) { /* the block's end */
        while (m->coeff_index < 64)
            m->coeff[psx_mdec_zigzag[m->coeff_index++]] = 0;
    } else {
        for (unsigned run = v >> 10; run && m->coeff_index < 64; run--)
            m->coeff[psx_mdec_zigzag[m->coeff_index++]] = 0;
        if (m->coeff_index < 64) {
            int q = (int)m->qscale * m->iq[chroma][m->coeff_index];
            int t = q ? ((ci * q) >> 3) * 16 + (ci ? (ci < 0 ? 8 : -8) : 0) : ci * 2 * 16;
            m->coeff[psx_mdec_zigzag[m->coeff_index++]] = (int16_t)clamp_coeff(t);
        }
    }
    if (m->coeff_index < 64)
        return;
    m->coeff_index = 0;
    idct(m, m->coeff, m->block == 0 ? m->cr : m->block == 1 ? m->cb : m->y);
    if (m->block >= 2)
        encode(m, m->block - 2, m->mb);
    if (++m->block == (depth(m) & 2 ? 6u : 3u))
        m->block = depth(m) & 2 ? 0 : 2;
}

static void command(PsxMdec *m, uint32_t w) {
    m->cmd = w;
    m->table_pos = 0;
    switch (w >> 29) {
    case 1:
        m->remaining = w & 0xFFFF;
        m->coeff_index = 0;
        m->block = depth(m) & 2 ? 0 : 2;
        m->out_len = m->out_pos = 0; /* what wasn't read is lost */
        break;
    case 2:
        m->remaining = w & 1 ? 32 : 16;
        break;
    case 3:
        m->remaining = 32;
        break;
    default:
        m->remaining = 0;
        break;
    }
    if (!m->remaining)
        m->cmd = 0;
}

static void parameter(PsxMdec *m, uint32_t w) {
    switch (m->cmd >> 29) {
    case 1:
        decode_halfword(m, (uint16_t)w);
        decode_halfword(m, (uint16_t)(w >> 16));
        break;
    case 2:
        for (int i = 0; i < 4; i++, w >>= 8) {
            m->iq[(m->table_pos >> 6) & 1][m->table_pos & 63] = (uint8_t)w;
            m->table_pos = (m->table_pos + 1) & 127;
        }
        break;
    case 3:
        for (int i = 0; i < 2; i++, w >>= 16) {
            m->idct[m->table_pos] = (int16_t)((int16_t)(uint16_t)w >> 3);
            m->table_pos = (m->table_pos + 1) & 63;
        }
        break;
    }
    if (--m->remaining == 0)
        m->cmd = 0;
}

void psx_mdec_write(PsxMdec *m, const uint32_t *words, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (m->remaining)
            parameter(m, words[i]);
        else
            command(m, words[i]);
    }
}

size_t psx_mdec_read(PsxMdec *m, uint32_t *out, size_t n) {
    size_t avail = m->out_len - m->out_pos;
    if (n > avail)
        n = avail;
    memcpy(out, m->out + m->out_pos, n * 4);
    m->out_pos += n;
    if (m->out_pos == m->out_len)
        m->out_pos = m->out_len = 0;
    return n;
}

size_t psx_mdec_pending(const PsxMdec *m) {
    return m->out_len - m->out_pos;
}

uint32_t psx_mdec_status(const PsxMdec *m) {
    uint32_t s = 0;
    if (!psx_mdec_pending(m))
        s |= 1u << 31;
    if (m->remaining)
        s |= 1u << 29 | 1u << 28;
    if (psx_mdec_pending(m))
        s |= 1u << 27;
    s |= ((m->cmd >> 25) & 0xF) << 23;
    s |= (m->remaining - 1) & 0xFFFF;
    return s;
}
