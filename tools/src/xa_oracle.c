/*
 * port/xa against Mednafen's XA-ADPCM decoder and resampler
 * (tools/src/xa_oracle_mednafen.cpp).
 *
 *   xa_oracle [-n SECTORS] [FILE...]
 *
 * First random sectors, no disc needed: every coding (4 and 8 bits, mono
 * and stereo, 37800 and 18900 Hz), every shift 0-12 and filter 0-3 (the
 * values a sector may hold; Mednafen differs from psx-spx and DuckStation
 * on the reserved ones, port/xa/README.md), random sample bytes.  Then the
 * XA-ADPCM sectors of each FILE (raw 2336-byte Form 2 sectors, as
 * tools/disc.py extracts STR and XA files), one channel at a time, as the
 * drive with the filter on would play them.
 *
 * The decoded samples must be equal, sector by sector, and so must the
 * 44100 Hz output of a stream at 18900 Hz, where both resample the same
 * way.  At 37800 Hz port/xa uses psx-spx's 29-point tables, Mednafen the
 * 25-point 18900 Hz ones stepped twice as fast, and the two start their
 * outputs at different points: the stream's output is compared at the
 * best of a few offsets and the differences reported, not failed.
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xa.h"

#define TOOL "xa_oracle"

void med_xa_reset(void);
size_t med_xa_sector(const uint8_t *raw, int16_t *l, int16_t *r);
size_t med_xa_output(int16_t *lr, size_t cap);
const int16_t *med_xa_impulse(void);

static long failures;
static uint64_t rng = 0x2545F4914F6CDD1Dull;
static uint32_t rnd(void) {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return (uint32_t) (rng >> 16);
}

/* a stream's 44100 Hz output, ours and Mednafen's */
typedef struct {
    int16_t *v;
    size_t n, cap; /* in frames */
} Pcm;

static void pcm_add(Pcm *p, const int16_t *lr, size_t n) {
    if (p->n + n > p->cap) {
        p->cap = (p->n + n) * 2;
        p->v = realloc(p->v, p->cap * 4);
        if (!p->v)
            abort();
    }
    memcpy(p->v + 2 * p->n, lr, n * 4);
    p->n += n;
}

typedef struct {
    long sectors, samples, sectors_18900;
    int mixed;
    Pcm ours, med;
} Stream;

#define MAX_FRAMES (PSX_XA_SAMPLES_MAX * 7 / 3)
static PsxCdAudio ours;

/* one sector: 2336 bytes from the subheader on */
static void sector(const uint8_t *xa, Stream *st) {
    static uint8_t raw[2352];
    static int16_t l[4096], r[4096], pcm[2 * 4096], lr[2 * MAX_FRAMES];
    uint8_t coding = xa[3];
    int stereo = coding & PSX_XA_STEREO;
    memcpy(raw + 16, xa, 2336);

    /* the decoder */
    int32_t prev[2][2];
    memcpy(prev, ours.prev, sizeof prev);
    size_t n = psx_xa_decode(prev, coding, xa + 8, pcm);
    size_t nm = med_xa_sector(raw, l, r);
    if (n != nm && failures++ < 10)
        fprintf(stderr, TOOL ": sector %ld (coding %02X): %zu samples, Mednafen %zu\n", st->sectors, coding, n, nm);
    for (size_t i = 0; i < n && i < nm; i++) {
        int16_t a = stereo ? pcm[2 * i] : pcm[i], b = stereo ? pcm[2 * i + 1] : pcm[i];
        if (a != l[i] || b != r[i]) {
            if (failures++ < 10)
                fprintf(stderr, TOOL ": sector %ld (coding %02X), sample %zu: %d %d, Mednafen %d %d\n", st->sectors,
                        coding, i, a, b, l[i], r[i]);
            break;
        }
    }

    /* the resampler */
    size_t fo = psx_cdaudio_xa(&ours, coding, xa + 8);
    psx_cdaudio_read(&ours, lr, fo);
    pcm_add(&st->ours, lr, fo);
    size_t fm = med_xa_output(lr, MAX_FRAMES);
    pcm_add(&st->med, lr, fm);

    if (st->sectors && (st->sectors_18900 == st->sectors) != !!(coding & PSX_XA_18900))
        st->mixed = 1;
    st->sectors_18900 += !!(coding & PSX_XA_18900);
    st->sectors++;
    st->samples += (long) n;
}

/* the stream's end: its output compared */
static void finish(const char *what, Stream *st) {
    printf(TOOL ": %s: %ld sectors, %ld samples decoded, %zu frames at 44100 Hz", what, st->sectors, st->samples,
           st->ours.n);
    if (st->sectors_18900 == st->sectors) {
        if (st->ours.n != st->med.n || memcmp(st->ours.v, st->med.v, st->ours.n * 4)) {
            size_t i = 0;
            while (i < st->ours.n && i < st->med.n && st->ours.v[i] == st->med.v[i])
                i++;
            printf(": DIFFERS from Mednafen's (%zu frames; first at frame %zu)\n", st->med.n, i / 2);
            failures++;
        } else
            printf(", equal to Mednafen's\n");
    } else {
        /* ours[i + lag] against Mednafen's [i], the lag with the fewest
           differences */
        int best = 0;
        long best_diff = -1;
        for (int lag = -8; lag <= 8; lag++) {
            long diff = 0;
            for (size_t i = 16; i + 16 < st->med.n && i + 16 < st->ours.n; i++)
                diff += abs(st->ours.v[2 * (i + lag)] - st->med.v[2 * i]) > 64;
            if (best_diff < 0 || diff < best_diff)
                best = lag, best_diff = diff;
        }
        long differ = 0, count = 0;
        int max = 0;
        double sq = 0, sig = 0;
        for (size_t i = 16; i + 16 < st->med.n && i + 16 < st->ours.n; i++)
            for (int c = 0; c < 2; c++) {
                int m = st->med.v[2 * i + c], d = abs(st->ours.v[2 * (i + best) + c] - m);
                differ += d != 0;
                max = d > max ? d : max;
                sq += (double) d * d;
                sig += (double) m * m;
                count++;
            }
        printf("%s; against Mednafen's at an offset of %d frames: %ld of %ld samples differ, by up to %d (rms %.1f, "
               "%.1f dB under the signal)\n", st->mixed ? " (37800 and 18900 Hz)" : " (37800 Hz)", best,
               differ, count, max, sqrt(sq / (double) (count ? count : 1)),
               sq > 0 ? 10 * log10(sig / sq) : INFINITY);
    }
    free(st->ours.v);
    free(st->med.v);
}

static void random_sectors(long count) {
    static const uint8_t codings[] = {0x00, 0x01, 0x04, 0x05, 0x10, 0x11, 0x14, 0x15};
    for (int c = 0; c < 8; c++) {
        Stream st = {0};
        uint8_t xa[2336] = {0};
        med_xa_reset();
        psx_cdaudio_reset(&ours);
        for (long s = 0; s < count; s++) {
            xa[0] = 1, xa[1] = 0, xa[2] = 0x64, xa[3] = codings[c];
            memcpy(xa + 4, xa, 4);
            for (int g = 0; g < 18; g++) {
                uint8_t *grp = xa + 8 + g * 128;
                for (int u = 0; u < 8; u++)
                    grp[4 + u] = (uint8_t) ((rnd() % 4) << 4 | rnd() % 13);
                memcpy(grp, grp + 4, 4);
                memcpy(grp + 12, grp + 8, 4);
                for (int i = 16; i < 128; i++)
                    grp[i] = (uint8_t) rnd();
            }
            sector(xa, &st);
        }
        char what[64];
        snprintf(what, sizeof what, "random, coding %02X", codings[c]);
        finish(what, &st);
    }
}

static void file_sectors(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        printf(TOOL ": no %s: skipped\n", path);
        return;
    }
    static uint8_t xa[2336];
    static unsigned char seen[256][256];
    memset(seen, 0, sizeof seen);
    while (fread(xa, 1, sizeof xa, f) == sizeof xa)
        if ((xa[2] & 0x24) == 0x24) /* Form 2, audio */
            seen[xa[0]][xa[1]] = 1;
    for (int file = 0; file < 256; file++)
        for (int chan = 0; chan < 256; chan++) {
            if (!seen[file][chan])
                continue;
            Stream st = {0};
            med_xa_reset();
            psx_cdaudio_reset(&ours);
            rewind(f);
            while (fread(xa, 1, sizeof xa, f) == sizeof xa)
                if ((xa[2] & 0x24) == 0x24 && xa[0] == file && xa[1] == chan)
                    sector(xa, &st);
            char what[512];
            snprintf(what, sizeof what, "%s, file %d channel %d", path, file, chan);
            finish(what, &st);
        }
    fclose(f);
}

int main(int argc, char **argv) {
    long count = 64;
    psx_cdaudio_init(&ours);

    /* the 18900 Hz tables, cut from psx-spx's, against Mednafen's */
    int16_t t[7][25];
    psx_xa_zigzag_18900(t);
    if (memcmp(t, med_xa_impulse(), sizeof t)) {
        fprintf(stderr, TOOL ": the 18900 Hz tables differ from Mednafen's\n");
        failures++;
    } else
        printf(TOOL ": the 18900 Hz tables: equal to Mednafen's\n");

    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "-n") && i + 1 < argc)
            count = strtol(argv[i + 1], NULL, 0);
    random_sectors(count);
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-n")) {
            i++;
            continue;
        }
        file_sectors(argv[i]);
    }
    psx_cdaudio_free(&ours);
    printf(TOOL ": %ld differences\n", failures);
    return failures ? 1 : 0;
}
