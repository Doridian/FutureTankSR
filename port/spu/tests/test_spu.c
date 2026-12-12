/* FutureTankSR: port/spu's disc-free tests: the Gaussian table's
   properties, ADPCM decoding of a block made by hand, key-on's delay, the
   loop and ENDX, an envelope's step, register readback, and libspu's
   initialisation against what the emulator recorded of the game's. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libspu_int.h"
#include "libspu_port.h"
#include "spu.h"

static int failures;
#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #cond); \
            if (++failures > 20) \
                exit(1); \
        } \
    } while (0)

static uint32_t fnv1a(uint32_t h, const void *p, size_t n) {
    const uint8_t *b = p;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}

/* the table psx-spx lists: each phase's four taps add up to 0x7F80 within
   rounding, and the whole of it hashes to what the 512 entries give */
static void test_gauss(void) {
    const int16_t *g = psxspu_gauss_table();
    int16_t le[512];
    for (int i = 0; i < 256; i++) {
        int sum = g[0xFF - i] + g[0x1FF - i] + g[0x100 + i] + g[i];
        CHECK(sum >= 0x7F7F && sum <= 0x7F81);
    }
    for (int i = 1; i < 512; i++)
        CHECK(g[i] >= g[i - 1] || i < 64); /* rises from its small negative start */
    for (int i = 0; i < 512; i++)
        le[i] = g[i];
    CHECK(fnv1a(2166136261u, le, sizeof le) == 0x637BADA7u);
}

/* the newest tap as it is: the decoder's samples unfiltered */
static int32_t interp_newest(void *ctx, const int16_t s[4], unsigned phase) {
    (void)ctx;
    (void)phase;
    return s[3];
}

static void voice_setup(PsxSpu *spu, int v, uint16_t adsr1, uint16_t adsr2) {
    psxspu_write(spu, SPU_VOICE(v, 0x0), 0x3FFF);
    psxspu_write(spu, SPU_VOICE(v, 0x2), 0x3FFF);
    psxspu_write(spu, SPU_VOICE(v, 0x4), 0x1000);
    psxspu_write(spu, SPU_VOICE(v, 0x6), 0x1000 >> 3);
    psxspu_write(spu, SPU_VOICE(v, 0x8), adsr1);
    psxspu_write(spu, SPU_VOICE(v, 0xA), adsr2);
}

/* one block at 0x1000, shift 0, filter 0, flagged loop start, end and
   repeat: it plays its 28 samples over and over */
static void test_voice(void) {
    PsxSpu *spu = psxspu_create();
    uint16_t block[8] = {0};
    int16_t want[28];
    int16_t out[2];
    uint16_t *ram = psxspu_ram(spu);
    unsigned pos = 0;

    block[0] = 0x0000 | (0x07 << 8);
    for (int i = 0; i < 28; i++) {
        unsigned nib = (unsigned)(i * 5 + 3) & 0xF;
        int16_t s = (int16_t)(nib << 12);
        want[i] = s;
        block[1 + i / 4] = (uint16_t)((block[1 + i / 4] & ~(0xF << (4 * (i & 3)))) | (nib << (4 * (i & 3))));
    }
    psxspu_set_interpolator(spu, interp_newest, NULL);
    psxspu_write(spu, 0x1AA, 0xC000);
    psxspu_write(spu, 0x180, 0x3FFF);
    psxspu_write(spu, 0x182, 0x3FFF);
    psxspu_write(spu, 0x1A6, 0x1000 >> 3);
    psxspu_dma_write(spu, block, 8);
    CHECK(ram[0x800] == block[0] && ram[0x807] == block[7]);

    /* voice 1 (its output lands in the capture buffer at 0x800 bytes):
       attack linear at rate 0x30 (7 every second sample), sustain held */
    voice_setup(spu, 1, 0x300F, 0x1FC0);
    psxspu_write(spu, 0x188, 1 << 1);
    psxspu_tick(spu, out); /* key-on takes effect at the sample's end */
    pos++;
    CHECK((psxspu_read(spu, 0x19C) & 2) == 0);

    int steps = 0, last = 0;
    for (int t = 1; t <= 400; t++) {
        int phase;
        int env = psxspu_voice_env(spu, 1, &phase);
        int idx = t <= 5 ? 0 : (t - 5) % 28;
        psxspu_tick(spu, out);
        int16_t cap = (int16_t)ram[0x400 + ((pos++) & 0x1FF)];
        CHECK(cap == (int16_t)((want[idx] * env) >> 15));
        if (t <= 5)
            CHECK(env == 0); /* the four samples' delay, then the attack */
        CHECK(env == last || env == last + 7);
        steps += env != last;
        last = env;
        if (t == 5)
            CHECK((psxspu_read(spu, 0x19C) & 2) == 0);
        if (t == 5 + 28)
            CHECK((psxspu_read(spu, 0x19C) & 2) != 0);
    }
    CHECK(steps >= 196 && steps <= 198);
    psxspu_destroy(spu);
}

static void test_regs(void) {
    PsxSpu *spu = psxspu_create();
    psxspu_write(spu, 0x1A6, 0x1234);
    CHECK(psxspu_read(spu, 0x1A6) == 0x1234);
    psxspu_write(spu, 0x1AA, 0xC025);
    CHECK(psxspu_read(spu, 0x1AA) == 0xC025);
    CHECK((psxspu_read(spu, 0x1AE) & 0x3F) == 0x25);
    CHECK(psxspu_read(spu, 0x1AE) & 0x80);
    psxspu_write(spu, SPU_VOICE(5, 0x6), 0x0300);
    CHECK(psxspu_read(spu, SPU_VOICE(5, 0x6)) == 0x0300);
    psxspu_destroy(spu);
}

/* libspu's SpuInit, register by register: the hash of the 181 writes
   PCSX-ReARMed recorded of the game's (tools/src/psx_run.c,
   $PSX_RUN_SPULOG) */
static uint32_t init_hash;
static int init_writes;
static void init_trace(void *ctx, int kind, unsigned reg, uint16_t value, const uint16_t *data, size_t n) {
    (void)ctx;
    (void)data;
    (void)n;
    if (kind == 0) {
        uint16_t w[2] = {(uint16_t)reg, value};
        init_hash = fnv1a(init_hash, w, sizeof w);
        init_writes++;
    }
}

static void test_libspu_init(void) {
    PsxSpu *spu = psxspu_create();
    libspu_port_init(spu);
    init_hash = 2166136261u;
    libspu_port_set_trace(init_trace, NULL);
    _SpuInit(0); /* SpuInit, and the game's func_80071CF8 */
    libspu_port_set_trace(NULL, NULL);
    CHECK(init_writes == 181);
    CHECK(init_hash == 0x25CC3019u);
    CHECK(psxspu_read(spu, 0x1AA) == 0xC000);
    CHECK(psxspu_read(spu, 0x1A2) == 0xFFFE);
    CHECK(psxspu_ram(spu)[0x800] == 0x0707 && psxspu_ram(spu)[0x807] == 0x0707);
    libspu_port_init(NULL);
    psxspu_destroy(spu);
}

int main(void) {
    test_gauss();
    test_voice();
    test_regs();
    test_libspu_init();
    if (failures) {
        fprintf(stderr, "test_spu: %d failures\n", failures);
        return 1;
    }
    printf("test_spu: ok\n");
    return 0;
}
