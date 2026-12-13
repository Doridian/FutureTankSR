/* FutureTankSR: port/spu's disc-free tests: the Gaussian table's
   properties, ADPCM decoding of a block made by hand, key-on's delay, the
   loop and ENDX, an envelope's step, register readback, and libspu's
   initialisation against what the emulator recorded of the game's. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libspu_int.h"
#include "libspu_port.h"
#include "resample.h"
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

/* ---- the high-quality path against the hardware's: a sine through the SPU
   core (ADPCM-encoded, played at a pitch), both outputs at once ---- */

#define Q_PI 3.14159265358979323846

/* the best of every filter and shift for each block of 28 (an encoder
   that tries them all), one-shot: the last block ends the voice */
static size_t adpcm_encode(const double *x, size_t n, uint16_t *out) {
    static const int w[5][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};
    int32_t m1 = 0, m2 = 0;
    size_t blocks = (n + 27) / 28, o = 0;
    for (size_t b = 0; b < blocks; b++) {
        double best = 1e300;
        int bf = 0, bs = 0;
        uint8_t bn[28] = {0};
        int32_t bm1 = 0, bm2 = 0;
        for (int f = 0; f < 5; f++)
            for (int sh = 0; sh <= 12; sh++) {
                int32_t a1 = m1, a2 = m2;
                double err = 0;
                uint8_t nib[28];
                for (int i = 0; i < 28; i++) {
                    double t = b * 28 + i < n ? x[b * 28 + i] : 0;
                    int32_t pred = ((a2 * w[f][1]) >> 6) + ((a1 * w[f][0]) >> 6);
                    double q = (t - pred) * (double)(1 << sh) / 4096.0;
                    int k = (int)floor(q + 0.5), s;
                    if (k < -8)
                        k = -8;
                    if (k > 7)
                        k = 7;
                    s = ((int16_t)(uint16_t)((unsigned)k << 12) >> sh) + pred;
                    s = s < -32768 ? -32768 : s > 32767 ? 32767 : s;
                    err += (t - s) * (t - s);
                    nib[i] = (uint8_t)(k & 0xF);
                    a2 = a1;
                    a1 = s;
                }
                if (err < best) {
                    best = err, bf = f, bs = sh, bm1 = a1, bm2 = a2;
                    memcpy(bn, nib, sizeof bn);
                }
            }
        m1 = bm1, m2 = bm2;
        out[o] = (uint16_t)(bs | bf << 4 | (b == blocks - 1 ? 0x01 : 0) << 8);
        for (int i = 0; i < 7; i++)
            out[o + 1 + i] = (uint16_t)(bn[4 * i] | bn[4 * i + 1] << 4 | bn[4 * i + 2] << 8 | bn[4 * i + 3] << 12);
        o += 8;
    }
    return o;
}

#define Q_N 16384 /* the samples measured */

/* the amplitude of frequency f (Hz) in x, Blackman-Harris windowed (its
   sidelobes 92 dB down), relative to a full-scale sine's */
static double q_level(const double *x, double f) {
    double re = 0, im = 0, wsum = 0;
    for (int i = 0; i < Q_N; i++) {
        double a = 2 * Q_PI * i / (Q_N - 1);
        double win = 0.35875 - 0.48829 * cos(a) + 0.14128 * cos(2 * a) - 0.01168 * cos(3 * a);
        re += win * x[i] * cos(2 * Q_PI * f * i / PSXSPU_RATE);
        im += win * x[i] * sin(2 * Q_PI * f * i / PSXSPU_RATE);
        wsum += win;
    }
    return 2 * sqrt(re * re + im * im) / wsum / 32768.0;
}

static double q_db(double r) {
    return 20 * log10(r > 1e-12 ? r : 1e-12);
}

/* a sine of f Hz at the source's rate (44100 * pitch / 0x1000), amplitude
   0.5, ADPCM-encoded, played by voice 0 at `pitch`; Q_N samples of each
   output once it has settled (exact: the hardware's, hq: the HQ path's) */
static void q_play(uint16_t pitch, double f, double *exact, double *hq) {
    double src_rate = PSXSPU_RATE * pitch / 4096.0;
    size_t n = (size_t)(src_rate * (Q_N + 8192) / PSXSPU_RATE) + 256;
    double *x = malloc(n * sizeof *x);
    uint16_t *adpcm = malloc(((n + 27) / 28) * 16);
    PsxSpu *spu = psxspu_create();
    size_t hw;
    int16_t o[2];
    float h[2];
    for (size_t i = 0; i < n; i++)
        x[i] = 16384.0 * sin(2 * Q_PI * f * (double)i / src_rate);
    hw = adpcm_encode(x, n, adpcm);
    CHECK(0x800 + hw <= 0x40000);
    CHECK(psxspu_set_hq(spu, 1));
    psxspu_write(spu, 0x1AA, 0xC000);
    psxspu_write(spu, 0x180, 0x3FFF);
    psxspu_write(spu, 0x182, 0x3FFF);
    psxspu_write(spu, 0x1A6, 0x1000 >> 3);
    psxspu_dma_write(spu, adpcm, hw);
    voice_setup(spu, 0, 0x000F, 0x0000); /* attack at once, sustain held at the top */
    psxspu_write(spu, SPU_VOICE(0, 0x4), pitch);
    psxspu_write(spu, 0x188, 1);
    for (int i = 0; i < 4096; i++)
        psxspu_tick_hq(spu, o, h);
    for (int i = 0; i < Q_N; i++) {
        psxspu_tick_hq(spu, o, h);
        exact[i] = o[0];
        hq[i] = h[0];
    }
    psxspu_destroy(spu);
    free(adpcm);
    free(x);
}

/* the residual after the best sine at f (whole cycles in Q_N), to the
   sine's level: THD+N */
static double q_thdn(const double *x, double f) {
    double c = 0, s = 0, res = 0, sig;
    for (int i = 0; i < Q_N; i++) {
        c += x[i] * cos(2 * Q_PI * f * i / PSXSPU_RATE);
        s += x[i] * sin(2 * Q_PI * f * i / PSXSPU_RATE);
    }
    c *= 2.0 / Q_N, s *= 2.0 / Q_N;
    for (int i = 0; i < Q_N; i++) {
        double e = x[i] - c * cos(2 * Q_PI * f * i / PSXSPU_RATE) - s * sin(2 * Q_PI * f * i / PSXSPU_RATE);
        res += e * e;
    }
    sig = (c * c + s * s) / 2 * Q_N;
    return sqrt(res / sig);
}

static void test_hq(void) {
    double *ex = malloc(Q_N * sizeof *ex), *hq = malloc(Q_N * sizeof *hq);
    double g, h;

    /* imaging: pitch 0x800 (22050 Hz), a tone at 0.3 of it, whose image
       lies at 22050 - 6615 = 15435 Hz */
    q_play(0x800, 6615, ex, hq);
    g = q_db(q_level(ex, 15435) / q_level(ex, 6615));
    h = q_db(q_level(hq, 15435) / q_level(hq, 6615));
    printf("test_spu: image of 6615 Hz at pitch 0x800: Gaussian %.1f dB, HQ %.1f dB\n", g, h);
    CHECK(h < -60 && h < g - 30);

    /* passband: at 0.4 of 22050 Hz (8820 Hz) against 1 kHz */
    q_play(0x800, 1000, ex, hq);
    {
        double ge = q_level(ex, 1000), he = q_level(hq, 1000);
        q_play(0x800, 8820, ex, hq);
        g = q_db(q_level(ex, 8820) / ge);
        h = q_db(q_level(hq, 8820) / he);
    }
    printf("test_spu: 8820 Hz against 1 kHz at pitch 0x800: Gaussian %.1f dB, HQ %.2f dB\n", g, h);
    CHECK(h > -0.5 && h < 0.5 && g < -3);

    /* aliasing: pitch 0x2000 (88200 Hz) halves its source down: a tone at
       30000 Hz has no place in the output, and comes back at 14100 Hz */
    q_play(0x2000, 30000, ex, hq);
    {
        double ref_g, ref_h;
        double ag = q_level(ex, 14100), ah = q_level(hq, 14100);
        q_play(0x2000, 5000, ex, hq);
        ref_g = q_level(ex, 5000), ref_h = q_level(hq, 5000);
        g = q_db(ag / ref_g);
        h = q_db(ah / ref_h);
    }
    printf("test_spu: 30 kHz at pitch 0x2000, aliased to 14.1 kHz: Gaussian %.1f dB, HQ %.1f dB\n", g, h);
    CHECK(h < -50 && h < g - 20);

    /* THD+N of 1 kHz at pitch 0x1000 and of 5.5 kHz at 0x800 (whole cycles
       in Q_N): at 0x1000 the ADPCM's noise is most of it, and the HQ path
       keeps more of it (the Gaussian dulls everything above a few kHz); at
       0x800 the Gaussian's images are most of it */
    {
        double f = 372 * (double)PSXSPU_RATE / Q_N; /* ~1001 Hz */
        q_play(0x1000, f, ex, hq);
        g = q_db(q_thdn(ex, f));
        h = q_db(q_thdn(hq, f));
        printf("test_spu: THD+N of %.0f Hz at pitch 0x1000: Gaussian %.1f dB, HQ %.1f dB\n", f, g, h);
        CHECK(h < -40 && h <= g + 3); /* (the Gaussian dulls the ADPCM noise too) */
        f = 2048 * (double)PSXSPU_RATE / Q_N; /* ~5513 Hz */
        q_play(0x800, f, ex, hq);
        g = q_db(q_thdn(ex, f));
        h = q_db(q_thdn(hq, f));
        printf("test_spu: THD+N of %.0f Hz at pitch 0x800: Gaussian %.1f dB, HQ %.1f dB\n", f, g, h);
        CHECK(h < -40 && h < g);
    }
    free(ex);
    free(hq);
}

/* the high-quality path changes nothing the hardware's output or the game
   can see: the same output, registers and RAM with it on or off */
static void test_hq_invisible(void) {
    PsxSpu *a = psxspu_create(), *b = psxspu_create();
    uint16_t blocks[8 * 64];
    uint32_t seed = 1;
    int16_t oa[2], ob[2];
    float h[2];
    for (size_t i = 0; i < sizeof blocks / 2; i++) {
        seed = seed * 1103515245u + 12345u;
        blocks[i] = (uint16_t)(seed >> 16);
        if (i % 8 == 0)
            blocks[i] = (uint16_t)((blocks[i] & 0x3F) | (i == 8 * 63 ? 0x0300 : i == 0 ? 0x0400 : 0));
    }
    CHECK(psxspu_set_hq(b, 1));
    for (int k = 0; k < 2; k++) {
        PsxSpu *s = k ? b : a;
        psxspu_write(s, 0x1AA, 0xC0C0 | 0x84); /* reverb on, the CD's into it */
        psxspu_write(s, 0x180, 0x3FFF);
        psxspu_write(s, 0x182, 0x3FFF);
        psxspu_write(s, 0x184, 0x3000);
        psxspu_write(s, 0x186, 0x3000);
        psxspu_write(s, 0x1A2, 0xE000);
        psxspu_write(s, 0x1A6, 0x1000 >> 3);
        psxspu_dma_write(s, blocks, sizeof blocks / 2);
        for (int v = 0; v < 4; v++) {
            voice_setup(s, v, 0x00FF, 0x0000);
            psxspu_write(s, SPU_VOICE(v, 0x4), (uint16_t)(0x0600 + 0x900 * v));
        }
        for (unsigned r = 0x1C0; r < 0x200; r += 2)
            psxspu_write(s, r, (uint16_t)(0x1000 + r * 7));
        psxspu_write(s, 0x190, 0x4); /* voice 2 modulated by voice 1 */
        psxspu_write(s, 0x198, 0xF);
        psxspu_write(s, 0x188, 0xF);
    }
    for (int i = 0; i < 20000; i++) {
        psxspu_tick(a, oa);
        psxspu_tick_hq(b, ob, h);
        CHECK(oa[0] == ob[0] && oa[1] == ob[1]);
        if (i % 997 == 0)
            for (unsigned r = 0; r < 0x260; r += 2)
                CHECK(psxspu_read(a, r) == psxspu_read(b, r));
    }
    CHECK(memcmp(psxspu_ram(a), psxspu_ram(b), PSXSPU_RAM_SIZE) == 0);
    psxspu_destroy(a);
    psxspu_destroy(b);
}

/* the way out: 44100 Hz to 48000 (resample.c), a 10 kHz tone */
static void test_resampler(void) {
    const int in_n = 44100, max = 48100;
    float *in = malloc(2 * in_n * sizeof *in), *out = malloc(2 * max * sizeof *out);
    double *x = malloc(Q_N * sizeof *x), re = 0, im = 0, re2 = 0, im2 = 0, ws = 0;
    PsxResampler *r = psx_resampler_create(44100, 48000);
    size_t got = 0;
    for (int i = 0; i < in_n; i++)
        in[2 * i] = in[2 * i + 1] = (float)(16384 * sin(2 * Q_PI * 10000 * i / 44100.0));
    for (int i = 0; i < in_n; i += 735) /* (a frame's worth at a time) */
        got += psx_resampler_run(r, in + 2 * i, (size_t)(in_n - i < 735 ? in_n - i : 735), out + 2 * got, (size_t)max - got);
    CHECK(got == 47948); /* (48000, less the 2 x 24 input frames the last outputs would need beyond) */
    for (int i = 0; i < Q_N; i++) {
        double a = 2 * Q_PI * i / (Q_N - 1);
        double w = 0.35875 - 0.48829 * cos(a) + 0.14128 * cos(2 * a) - 0.01168 * cos(3 * a);
        x[i] = out[2 * (8192 + i)];
        re += w * x[i] * cos(2 * Q_PI * 10000 * i / 48000), im += w * x[i] * sin(2 * Q_PI * 10000 * i / 48000);
        re2 += w * x[i] * cos(2 * Q_PI * 13900 * i / 48000), im2 += w * x[i] * sin(2 * Q_PI * 13900 * i / 48000);
        ws += w;
    }
    {
        double lev = q_db(2 * sqrt(re * re + im * im) / ws / 16384), img = q_db(sqrt(re2 * re2 + im2 * im2) / sqrt(re * re + im * im));
        printf("test_spu: 44100 to 48000 Hz: %zu frames from a second, 10 kHz at %.2f dB, its image %.1f dB\n", got, lev, img);
        CHECK(lev > -0.1 && lev < 0.1 && img < -75);
    }
    psx_resampler_destroy(r);
    free(in);
    free(out);
    free(x);
}

int main(void) {
    test_resampler();
    test_gauss();
    test_voice();
    test_regs();
    test_libspu_init();
    test_hq();
    test_hq_invisible();
    if (failures) {
        fprintf(stderr, "test_spu: %d failures\n", failures);
        return 1;
    }
    printf("test_spu: ok\n");
    return 0;
}
