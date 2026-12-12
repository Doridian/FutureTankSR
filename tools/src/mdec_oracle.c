/*
 * port/mdec's MDEC against Mednafen's (tools/src/mdec_oracle_mednafen.cpp),
 * on random input, no disc needed: random quantization tables and IDCT
 * matrices, then random run-length streams (every DC and qscale, long
 * runs, saturating coefficients, blocks ended early and late) through
 * every output depth (4, 8, 15 and 24 bits), signed and unsigned, bit 15
 * set and not.  Every word of output must be equal.
 *
 *   mdec_oracle [ITERATIONS] [SEED]
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mdec.h"

#define TOOL "mdec_oracle"

void med_mdec_reset(void);
void med_mdec_run(const uint32_t *in, size_t n, uint32_t *out, size_t cap, size_t *pos);

static uint64_t rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return (uint32_t) (rng >> 16);
}

#define MAX_IN 4096
#define MAX_OUT 8192
static uint32_t in[MAX_IN], ours[MAX_OUT], theirs[MAX_OUT];
static long failures;

static size_t run_ours(PsxMdec *m, const uint32_t *w, size_t n) {
    psx_mdec_write(m, w, n);
    return psx_mdec_read(m, ours, MAX_OUT);
}

/* a halfword stream of `blocks` blocks */
static size_t stream(uint16_t *hw, size_t cap, int blocks) {
    size_t n = 0;
    for (int b = 0; b < blocks && n + 70 < cap; b++) {
        int style = rnd() % 4;
        uint16_t dc = (uint16_t) rnd();
        hw[n++] = dc == 0xFE00 ? 0 : dc; /* qscale and DC (0xFE00 there is padding) */
        int idx = 0;
        for (;;) {
            if (style == 0 || rnd() % 16 == 0)
                break;
            int run = style == 1 ? rnd() % 4 : rnd() % 64;
            int level = style == 3 ? (int) (rnd() % 1024) - 512 : (int) (rnd() % 64) - 32;
            idx += run + 1;
            if (idx > 63 && style != 2)
                break;
            hw[n++] = (uint16_t) (run << 10 | (level & 0x3FF));
            if (idx >= 63)
                break; /* the 64th coefficient, or past it: the block ends there */
        }
        if (rnd() % 8)
            hw[n++] = 0xFE00;
        else
            hw[n++] = 0xFE00, hw[n++] = 0xFE00; /* padding between blocks */
    }
    return n;
}

int main(int argc, char **argv) {
    long iterations = argc > 1 ? strtol(argv[1], NULL, 0) : 300;
    if (argc > 2)
        rng = strtoull(argv[2], NULL, 0) | 1;
    PsxMdec m;
    psx_mdec_init(&m);
    med_mdec_reset();
    psx_mdec_reset(&m);
    long words = 0;
    for (long it = 0; it < iterations; it++) {
        size_t pos = 0, n;
        /* tables: default ones, or random */
        if (it % 10 == 0) {
            int color = rnd() & 1;
            in[0] = 0x40000000u | (uint32_t) color;
            for (int i = 0; i < (color ? 32 : 16); i++)
                in[1 + i] = it ? rnd() : 0x10101010u * (1 + i % 4);
            n = 1 + (color ? 32 : 16);
            run_ours(&m, in, n);
            med_mdec_run(in, n, NULL, 0, &pos);
            in[0] = 0x60000000u;
            for (int i = 0; i < 32; i++)
                in[1 + i] = it % 20 ? rnd() & 0xFFF8FFF8u : rnd();
            if (it < 10) {
                int16_t d[64];
                psx_mdec_default_idct(d);
                for (int i = 0; i < 32; i++)
                    in[1 + i] = (uint16_t) d[2 * i] | (uint32_t) (uint16_t) d[2 * i + 1] << 16;
            }
            run_ours(&m, in, 33);
            med_mdec_run(in, 33, NULL, 0, &pos);
        }
        /* a decode */
        int depth = rnd() % 4; /* 4, 8, 24, 15 bits */
        int blocks_per = depth < 2 ? 1 : 6;
        uint16_t hw[2 * (MAX_IN - 1)];
        size_t nhw = stream(hw, sizeof hw / 2 - 64, blocks_per * (1 + (int) (rnd() % 8)));
        while (nhw % 64)
            hw[nhw++] = 0xFE00;
        size_t nw = nhw / 2;
        in[0] = 0x20000000u | (uint32_t) depth << 27 | (rnd() & 0x06000000u) | (uint32_t) nw;
        for (size_t i = 0; i < nw; i++)
            in[1 + i] = hw[2 * i] | (uint32_t) hw[2 * i + 1] << 16;
        size_t ko = run_ours(&m, in, 1 + nw);
        memset(theirs, 0, sizeof theirs);
        pos = 0;
        med_mdec_run(in, 1 + nw, theirs, MAX_OUT, &pos);
        if (ko != pos || memcmp(ours, theirs, ko * 4)) {
            size_t i = 0;
            while (i < ko && ours[i] == theirs[i])
                i++;
            if (failures++ < 10)
                fprintf(stderr, TOOL ": iteration %ld (cmd %08X): %zu words, Mednafen %zu; first difference at %zu: "
                        "%08X, Mednafen %08X\n", it, in[0], ko, pos, i, ours[i], theirs[i]);
        }
        words += (long) ko;
    }
    psx_mdec_free(&m);
    printf(TOOL ": %ld decodes, %ld words of output: %ld differ from Mednafen's\n", iterations, words, failures);
    return failures ? 1 : 0;
}
