/* port/xa's disc-free tests: the ADPCM decoder on hand-made sound groups,
   the resampler's tables and rates, CD-DA's passthrough.  Mednafen's
   decoder is the independent check (tools/src/xa_oracle.c, make
   xa-oracle-check); these hold the rules themselves. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xa.h"

static int failures;
#define CHECK(c, ...)                                                    \
    do {                                                                 \
        if (!(c)) {                                                      \
            fprintf(stderr, "test_xa:%d: ", __LINE__);                   \
            fprintf(stderr, __VA_ARGS__);                                \
            fprintf(stderr, "\n");                                       \
            failures++;                                                  \
        }                                                                \
    } while (0)

static uint8_t data[2324];

/* every unit of every group: this parameter, this nibble (or byte) */
static void fill(uint8_t param, uint8_t sample_byte) {
    memset(data, 0, sizeof data);
    for (int g = 0; g < PSX_XA_GROUPS; g++) {
        uint8_t *grp = data + g * 128;
        memset(grp, param, 16);
        memset(grp + 16, sample_byte, 112);
    }
}

static void test_decode(void) {
    static int16_t out[PSX_XA_SAMPLES_MAX * 2];
    int32_t prev[2][2] = {{0}};

    /* 4-bit mono, filter 0, shift 12: the nibble itself (0x7 -> 7, 0x9 -> -7) */
    fill(0x0C, 0x97);
    CHECK(psx_xa_decode(prev, 0x00, data, out) == 4032, "4-bit mono: 4032 samples");
    CHECK(out[0] == 7 && out[28] == -7 && out[4031] == -7, "4-bit nibbles: %d %d %d", out[0], out[28], out[4031]);

    /* shift 0: nibble << 12 */
    fill(0x00, 0x11);
    psx_xa_decode(prev, 0x00, data, out);
    CHECK(out[0] == 0x1000, "shift 0: %d", out[0]);

    /* the reserved shifts 13-15 act as 9 */
    fill(0x0D, 0x77);
    psx_xa_decode(prev, 0x00, data, out);
    CHECK(out[0] == (0x7000 >> 9), "shift 13 as 9: %d", out[0]);

    /* filter 1 (60/64): a running sum of the input, kept in the history
       across units and sectors; it saturates at 32767 */
    memset(prev, 0, sizeof prev);
    fill(0x18, 0x11); /* filter 1, shift 8: input 16 */
    psx_xa_decode(prev, 0x00, data, out);
    CHECK(out[0] == 16 && out[1] == 16 + (16 * 60 >> 6), "filter 1: %d %d", out[0], out[1]);
    fill(0x10, 0x77); /* filter 1, shift 0: 0x7000 a sample */
    psx_xa_decode(prev, 0x00, data, out);
    CHECK(out[1] == 32767 && prev[0][0] == 32767, "clamped: %d", out[1]);
    /* and the low end, with filter 3's negative second term */
    fill(0x30, 0x88);
    memset(prev, 0, sizeof prev);
    psx_xa_decode(prev, 0x00, data, out);
    CHECK(out[0] == -0x8000 && out[1] == -32768, "clamped low: %d %d", out[0], out[1]);

    /* filters 2 and 3 with both terms: prev 1000, 2000 */
    fill(0x2C, 0x00);
    prev[0][0] = 1000, prev[0][1] = 2000;
    psx_xa_decode(prev, 0x00, data, out);
    CHECK(out[0] == (1000 * 115 >> 6) + (2000 * -52 >> 6), "filter 2: %d", out[0]);
    fill(0x3C, 0x00);
    prev[0][0] = -1000, prev[0][1] = 3;
    psx_xa_decode(prev, 0x00, data, out);
    CHECK(out[0] == (-1000 * 98 >> 6) + (3 * -55 >> 6), "filter 3: %d", out[0]);

    /* stereo: even units left, odd right, each with its own history */
    memset(prev, 0, sizeof prev);
    fill(0x0C, 0x31); /* unit 0 (low nibble) 1, unit 1 3, ... */
    CHECK(psx_xa_decode(prev, PSX_XA_STEREO, data, out) == 2016, "4-bit stereo: 2016 frames");
    CHECK(out[0] == 1 && out[1] == 3, "stereo order: %d %d", out[0], out[1]);

    /* 8-bit: the byte << 8, four units a group */
    fill(0x08, 0x40); /* shift 8 */
    CHECK(psx_xa_decode(prev, PSX_XA_8BIT, data, out) == 2016, "8-bit mono: 2016 samples");
    CHECK(out[0] == 0x40 && out[2015] == 0x40, "8-bit: %d", out[0]);
    CHECK(psx_xa_decode(prev, PSX_XA_8BIT | PSX_XA_STEREO, data, out) == 1008, "8-bit stereo: 1008 frames");
}

static void test_tables(void) {
    int16_t t[7][25];
    psx_xa_zigzag_18900(t);
    /* phase k and 6 - k are each other's mirror images, and each sums to
       a gain of about 0.906 (29700 / 0x8000), as psx-spx's tables do */
    for (int k = 0; k < 7; k++) {
        long sum = 0;
        for (int s = 0; s < 25; s++) {
            CHECK(t[k][24 - s] == t[6 - k][s], "18900 Hz table %d, tap %d: not mirrored", k, s);
            sum += t[k][s];
        }
        CHECK(labs(sum - 29700) < 64, "18900 Hz table %d: sum %ld", k, sum);
    }
    for (int j = 0; j < 7; j++) {
        long sum = 0;
        for (int i = 0; i < 29; i++)
            sum += psx_xa_zigzag[i][j];
        CHECK(labs(sum - 29700) < 64, "37800 Hz table %d: sum %ld", j, sum);
    }
}

/* a steady input x through the 37800 Hz table j (each product shifted
   down on its own) and the 18900 Hz table k (the sum shifted down) */
static int steady_37800(int x, int j) {
    int sum = 0;
    for (int i = 0; i < 29; i++)
        sum += (x * psx_xa_zigzag[i][j]) >> 15;
    return sum;
}
static int steady_18900(int x, int k) {
    int16_t t[7][25];
    int sum = 0;
    psx_xa_zigzag_18900(t);
    for (int s = 0; s < 25; s++)
        sum += x * t[k][s];
    return sum >> 15;
}

static void test_resample(void) {
    PsxCdAudio a;
    static int16_t lr[2 * 16384];
    psx_cdaudio_init(&a);

    /* 37800 Hz: 7 frames for every 6 samples, 4704 a 4-bit mono sector,
       the 7 tables in turn; a steady input comes out steady once the
       history is full */
    fill(0x00, 0x55); /* 0x5000 */
    for (int s = 0; s < 3; s++)
        CHECK(psx_cdaudio_xa(&a, 0x00, data) == 4704, "37800 Hz: 4704 frames a sector");
    CHECK(psx_cdaudio_available(&a) == 3 * 4704, "frames waiting");
    CHECK(psx_cdaudio_read(&a, lr, 16384) == 3 * 4704, "read them");
    for (int i = 7000; i < 7007; i++)
        CHECK(lr[2 * i] == steady_37800(0x5000, i % 7) && lr[2 * i + 1] == lr[2 * i], "steady 37800 Hz, frame %d: %d",
              i, lr[2 * i]);
    CHECK(psx_cdaudio_available(&a) == 0, "nothing left");

    /* 18900 Hz: 7 frames for every 3 samples, 9408 a 4-bit mono sector,
       the phase 3/7 of a sample on each time */
    psx_cdaudio_reset(&a);
    fill(0x00, 0x33); /* 0x3000 */
    CHECK(psx_cdaudio_xa(&a, PSX_XA_18900, data) == 9408, "18900 Hz: 9408 frames a sector");
    psx_cdaudio_read(&a, lr, 16384);
    for (int i = 7000; i < 7007; i++)
        CHECK(lr[2 * i] == steady_18900(0x3000, i * 3 % 7), "steady 18900 Hz, frame %d: %d", i, lr[2 * i]);

    /* stereo stays apart */
    psx_cdaudio_reset(&a);
    fill(0x00, 0x71); /* left 0x1000, right 0x7000 */
    CHECK(psx_cdaudio_xa(&a, PSX_XA_STEREO, data) == 2352, "stereo 37800 Hz: 2352 frames");
    psx_cdaudio_read(&a, lr, 16384);
    CHECK(lr[2 * 2002] == steady_37800(0x1000, 0) && lr[2 * 2002 + 1] == steady_37800(0x7000, 0), "stereo: %d %d",
          lr[2 * 2002], lr[2 * 2002 + 1]);

    /* CD-DA passes through: 588 frames a sector */
    uint8_t sector[2352];
    for (int i = 0; i < 2352; i++)
        sector[i] = (uint8_t) i;
    CHECK(psx_cdaudio_cdda(&a, sector) == 588, "CD-DA: 588 frames");
    CHECK(psx_cdaudio_read(&a, lr, 2) == 2, "read 2");
    CHECK(lr[0] == 0x0100 && lr[1] == 0x0302 && lr[2] == 0x0504, "CD-DA samples: %04X %04X", lr[0], lr[1]);
    psx_cdaudio_free(&a);
}

/* ---- the high-quality resampler ---- */

#define HQ_N 16384

/* a tone's amplitude at f Hz in 44100 Hz samples, Blackman-Harris windowed */
static double level(const double *x, double f) {
    const double pi = 3.14159265358979323846;
    double re = 0, im = 0, ws = 0;
    for (int i = 0; i < HQ_N; i++) {
        double a = 2 * pi * i / (HQ_N - 1);
        double w = 0.35875 - 0.48829 * cos(a) + 0.14128 * cos(2 * a) - 0.01168 * cos(3 * a);
        re += w * x[i] * cos(2 * pi * f * i / 44100);
        im += w * x[i] * sin(2 * pi * f * i / 44100);
        ws += w;
    }
    return 2 * sqrt(re * re + im * im) / ws;
}

/* 8-bit mono sectors (filter 0, shift 0: the bytes are the samples) of a
   sine at f Hz, 37800 Hz or 18900 Hz, through both resamplers; the image's
   level against the tone's, for each (dB) */
static void hq_tone(int rate18900, double f, double fimg, double *zig, double *hq, double *zlev, double *hlev) {
    const double pi = 3.14159265358979323846, rate = rate18900 ? 18900 : 37800;
    PsxCdAudio a, b;
    static int16_t lr[2 * 65536], lr2[2 * 65536];
    static float h[2 * 65536];
    static double xz[HQ_N], xh[HQ_N];
    size_t got = 0, got2 = 0;
    long n = 0;
    psx_cdaudio_init(&a);
    psx_cdaudio_init(&b);
    psx_cdaudio_set_hq(&b, 1);
    for (int s = 0; s < (rate18900 ? 5 : 10); s++) {
        memset(data, 0, sizeof data);
        for (int g = 0; g < PSX_XA_GROUPS; g++)
            for (int u = 0; u < 4; u++)
                for (int j = 0; j < 28; j++, n++)
                    data[g * 128 + 16 + j * 4 + u] = (uint8_t)(int8_t)lrint(100 * sin(2 * pi * f * (double)n / rate));
        /* (n counts in the decoder's order: group, unit, sample) */
        CHECK(psx_cdaudio_xa(&a, PSX_XA_8BIT | (rate18900 ? PSX_XA_18900 : 0), data) ==
                  psx_cdaudio_xa(&b, PSX_XA_8BIT | (rate18900 ? PSX_XA_18900 : 0), data),
              "HQ: as many frames as the hardware's");
    }
    got = psx_cdaudio_read(&a, lr, 65536);
    got2 = psx_cdaudio_read_hq(&b, lr2, h, 65536);
    CHECK(got == got2 && got >= 4096 + HQ_N, "HQ: %zu frames, %zu", got, got2);
    CHECK(memcmp(lr, lr2, got * 4) == 0, "HQ: the hardware's frames unchanged");
    for (int i = 0; i < HQ_N; i++) {
        xz[i] = lr[2 * (4096 + i)];
        xh[i] = h[2 * (4096 + i)];
    }
    *zig = 20 * log10(level(xz, fimg) / level(xz, f));
    *hq = 20 * log10(level(xh, fimg) / level(xh, f));
    /* the tone's level against the samples' (100 * 256) */
    *zlev = 20 * log10(level(xz, f) / 25600);
    *hlev = 20 * log10(level(xh, f) / 25600);
    psx_cdaudio_free(&a);
    psx_cdaudio_free(&b);
}

static void test_hq(void) {
    double z, h, zl, hl, z1, h1;
    /* the level of 1 kHz: the tables' gain (about -0.85 dB: README.md), and
       the HQ resampler's, the same */
    hq_tone(0, 1000, 5000, &z, &h, &z1, &h1);
    printf("test_xa: 37800 Hz, 1 kHz: zigzag %.2f dB, HQ %.2f dB\n", z1, h1);
    CHECK(h1 - z1 > -0.05 && h1 - z1 < 0.05, "HQ's gain at 1 kHz: %.2f dB", h1);
    /* 12 kHz at 37800 Hz: its image at 37800 - 12000 = 25800 Hz, which 44100
       Hz folds to 18300; and its level against 1 kHz's */
    hq_tone(0, 12000, 18300, &z, &h, &zl, &hl);
    printf("test_xa: 37800 Hz, 12 kHz: zigzag %.2f dB against 1 kHz, its image %.1f dB; HQ %.2f dB, %.1f dB\n",
           zl - z1, z, hl - h1, h);
    CHECK(h < -90 && h < z - 10, "37800 Hz image: %.1f dB", h);
    CHECK(hl - h1 > -0.2 && hl - h1 < 0.2, "HQ's 12 kHz: %.2f dB", hl - h1);
    /* 7 kHz at 18900 Hz: its image at 11900 Hz */
    hq_tone(1, 7000, 11900, &z, &h, &zl, &hl);
    printf("test_xa: 18900 Hz, 7 kHz: zigzag %.2f dB, its image %.1f dB; HQ %.2f dB, %.1f dB\n", zl - z1, z,
           hl - h1, h);
    CHECK(h < -90 && h < z - 30, "18900 Hz image: %.1f dB", h);
}

int main(void) {
    test_decode();
    test_tables();
    test_resample();
    test_hq();
    if (failures) {
        fprintf(stderr, "test_xa: %d failures\n", failures);
        return 1;
    }
    printf("test_xa: ok\n");
    return 0;
}
