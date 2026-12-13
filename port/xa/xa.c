/* FutureTankSR: XA-ADPCM and CD-DA, the CD's audio (port/xa/xa.h,
   port/xa/README.md).

   The decoding is psx-spx's ("CDROM XA Audio ADPCM Compression"), with
   the rounding the console has as Mednafen and DuckStation found it (each
   filter product shifted down on its own); reserved shift values 13-15 act
   as 9, the filter is two bits.  The resampling to 44100 Hz: for 37800 Hz,
   psx-spx's "25-point zigzag interpolation" (seven 29-point tables, seven
   outputs for every six inputs, each product shifted down on its own); for
   18900 Hz, the same tables cut to 25 points stepped at 3/7 of an input
   sample per output, as Mednafen does (psx-spx: "lower-pitch zigzag ...
   spread across about fifty 44100Hz samples").  Written from those
   descriptions; tools/src/xa_oracle.c compares it with Mednafen's. */
#include "xa.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* psx-spx's Table1-Table7, by tap 1-29 */
const int16_t psx_xa_zigzag[29][7] = {
    {0, 0, 0, 0, -0x0001, +0x0002, -0x0005},
    {0, 0, 0, -0x0001, +0x0003, -0x0008, +0x0011},
    {0, 0, -0x0001, +0x0003, -0x0008, +0x0010, -0x0023},
    {0, -0x0002, +0x0003, -0x0008, +0x0011, -0x0023, +0x0046},
    {0, 0, -0x0002, +0x0006, -0x0010, +0x002B, -0x0017},
    {-0x0002, +0x0003, -0x0005, +0x0005, +0x000A, +0x001A, -0x0044},
    {+0x000A, -0x0013, +0x001F, -0x001B, +0x006B, -0x00EB, +0x015B},
    {-0x0022, +0x003C, -0x004A, +0x00A6, -0x016D, +0x027B, -0x0347},
    {+0x0041, -0x004B, +0x00B3, -0x01A8, +0x0350, -0x0548, +0x080E},
    {-0x0054, +0x00A2, -0x0192, +0x0372, -0x0623, +0x0AFA, -0x1249},
    {+0x0034, -0x00E3, +0x02B1, -0x05BF, +0x0BCD, -0x16FA, +0x3C07},
    {+0x0009, +0x0132, -0x039E, +0x09B8, -0x1780, +0x53E0, +0x53E0},
    {-0x010A, -0x0043, +0x04F8, -0x11B4, +0x6794, +0x3C07, -0x16FA},
    {+0x0400, -0x0267, -0x05A6, +0x74BB, +0x234C, -0x1249, +0x0AFA},
    {-0x0A78, +0x0C9D, +0x7939, +0x0C9D, -0x0A78, +0x080E, -0x0548},
    {+0x234C, +0x74BB, -0x05A6, -0x0267, +0x0400, -0x0347, +0x027B},
    {+0x6794, -0x11B4, +0x04F8, -0x0043, -0x010A, +0x015B, -0x00EB},
    {-0x1780, +0x09B8, -0x039E, +0x0132, +0x0009, -0x0044, +0x001A},
    {+0x0BCD, -0x05BF, +0x02B1, -0x00E3, +0x0034, -0x0017, +0x002B},
    {-0x0623, +0x0372, -0x0192, +0x00A2, -0x0054, +0x0046, -0x0023},
    {+0x0350, -0x01A8, +0x00B3, -0x004B, +0x0041, -0x0023, +0x0010},
    {-0x016D, +0x00A6, -0x004A, +0x003C, -0x0022, +0x0011, -0x0008},
    {+0x006B, -0x001B, +0x001F, -0x0013, +0x000A, -0x0005, +0x0002},
    {+0x000A, +0x0005, -0x0005, +0x0003, -0x0001, 0, 0},
    {-0x0010, +0x0006, -0x0002, 0, 0, 0, 0},
    {+0x0011, -0x0008, +0x0003, -0x0002, +0x0001, 0, 0},
    {-0x0008, +0x0003, -0x0001, 0, 0, 0, 0},
    {+0x0003, -0x0001, 0, 0, 0, 0, 0},
    {-0x0001, 0, 0, 0, 0, 0, 0},
};

/* The 18900 Hz tables, phase k (in sevenths of an input sample): Table k's
   taps from 6 - k on (k = 1-6; phase 0 is Table7's from tap 0, a zero
   first), 25 of them.  One tap differs from psx-spx's: Table5's 24th, -1
   there, is -2 here, as Table1's 6th (its mirror image: the tables are
   symmetric pairs, 1 and 5, 2 and 4, 0 and 6) and as Mednafen's and
   DuckStation's 18900 Hz tables have it. */
void psx_xa_zigzag_18900(int16_t t[7][25]) {
    for (int k = 0; k < 7; k++)
        for (int s = 0; s < 25; s++) {
            int table = k ? k - 1 : 6, tap = k ? 6 - k + s : s; /* tap 1-29, 0: none */
            t[k][s] = tap >= 1 && tap <= 29 ? psx_xa_zigzag[tap - 1][table] : 0;
        }
    t[5][23] = -2;
}

static const int16_t *table_18900(void) {
    static int16_t t[7][25];
    static int made;
    if (!made) {
        psx_xa_zigzag_18900(t);
        made = 1;
    }
    return &t[0][0];
}

static const int filter_pos[4] = {0, 60, 115, 98};
static const int filter_neg[4] = {0, 0, -52, -55};

static int16_t clamp16(int32_t v) {
    return (int16_t)(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
}

size_t psx_xa_decode(int32_t prev[2][2], uint8_t coding, const uint8_t *data, int16_t *out) {
    const int bits8 = (coding & PSX_XA_8BIT) != 0, stereo = coding & PSX_XA_STEREO;
    const int units = bits8 ? 4 : 8;
    for (int g = 0; g < PSX_XA_GROUPS; g++) {
        const uint8_t *grp = data + g * 128;
        for (int u = 0; u < units; u++) {
            uint8_t param = grp[4 + u];
            int shift = param & 15, filter = (param >> 4) & 3;
            int32_t *p = prev[stereo ? u & 1 : 0];
            if (shift > 12)
                shift = 9;
            for (int j = 0; j < 28; j++) {
                const uint8_t *w = grp + 16 + j * 4;
                uint32_t word = w[0] | w[1] << 8 | w[2] << 16 | (uint32_t)w[3] << 24;
                int16_t s = bits8 ? (int16_t)(uint16_t)(((word >> (u * 8)) & 0xFF) << 8)
                                  : (int16_t)(uint16_t)(((word >> (u * 4)) & 0xF) << 12);
                int32_t v = (s >> shift) + ((p[0] * filter_pos[filter]) >> 6) + ((p[1] * filter_neg[filter]) >> 6);
                int16_t c = clamp16(v);
                p[1] = p[0];
                p[0] = c;
                if (stereo)
                    out[2 * (g * units / 2 * 28 + u / 2 * 28 + j) + (u & 1)] = c;
                else
                    out[g * units * 28 + u * 28 + j] = c;
            }
        }
    }
    return (size_t)(PSX_XA_GROUPS * units * 28 / (stereo ? 2 : 1));
}

void psx_cdaudio_init(PsxCdAudio *a) {
    memset(a, 0, sizeof *a);
    a->sixstep = 6;
}

void psx_cdaudio_free(PsxCdAudio *a) {
    free(a->out);
    free(a->hq_out);
    memset(a, 0, sizeof *a);
}

void psx_cdaudio_reset(PsxCdAudio *a) {
    memset(a->prev, 0, sizeof a->prev);
    memset(a->ring, 0, sizeof a->ring);
    a->pos = 0;
    a->sixstep = 6;
    a->phase = 0;
    a->out_len = a->out_pos = 0;
    memset(a->hq_ring, 0, sizeof a->hq_ring);
    a->hq_pos = a->hq_phase = 0;
}

/* room for one more frame (and its HQ frame) */
static void room(PsxCdAudio *a) {
    if (a->out_len == a->out_cap) {
        if (a->out_pos) {
            memmove(a->out, a->out + 2 * a->out_pos, (a->out_len - a->out_pos) * 4);
            if (a->hq_out)
                memmove(a->hq_out, a->hq_out + 2 * a->out_pos, (a->out_len - a->out_pos) * 2 * sizeof(float));
            a->out_len -= a->out_pos;
            a->out_pos = 0;
        }
        if (a->out_len == a->out_cap) {
            a->out_cap = a->out_cap ? a->out_cap * 2 : 8192;
            a->out = realloc(a->out, a->out_cap * 4);
            if (!a->out)
                abort();
            if (a->hq) {
                a->hq_out = realloc(a->hq_out, a->out_cap * 2 * sizeof(float));
                if (!a->hq_out)
                    abort();
            }
        }
    }
    if (a->hq && !a->hq_out) {
        a->hq_out = calloc(a->out_cap, 2 * sizeof(float));
        if (!a->hq_out)
            abort();
    }
}

static void emit(PsxCdAudio *a, int16_t l, int16_t r) {
    room(a);
    a->out[2 * a->out_len] = l;
    a->out[2 * a->out_len + 1] = r;
    a->out_len++;
}

/* ---- the high-quality resampler ----
   A windowed sinc (Kaiser, beta 8: about 80 dB down) with 32 zero crossings
   a side, cut at 0.92 of the input's Nyquist.  The outputs come every 6/7
   (37800 Hz) or 3/7 (18900 Hz) of an input sample, so only 7 fractional
   positions occur: a table of 64 taps for each, its gain the zigzag
   tables'.  The output at phase k
   (sevenths) after input P - 1 lies at P - 34 + k/7: the newest tap is
   input P - 2, the oldest P - 65. */

#define HQ_TAPS (2 * PSX_XA_HQ_ZEROS)
#define HQ_CUT  0.92
#define HQ_BETA 8.0

static float hq_tab[7][HQ_TAPS];
static int hq_tab_done;

static double i0(double x) {
    double sum = 1, term = 1;
    for (int k = 1; k < 64; k++) {
        term *= (x / (2 * k)) * (x / (2 * k));
        sum += term;
        if (term < sum * 1e-17)
            break;
    }
    return sum;
}

static void hq_tables(void) {
    const double pi = 3.14159265358979323846;
    double gain = 0;
    if (hq_tab_done)
        return;
    /* the console's level: the zigzag tables' gain, about 29,700/32,768
       (-0.85 dB), so that the CD audio keeps its balance with the voices */
    for (int k = 0; k < 7; k++)
        for (int i = 0; i < 29; i++)
            gain += psx_xa_zigzag[i][k];
    gain /= 7 * 32768.0;
    for (int k = 0; k < 7; k++) {
        double sum = 0, t[HQ_TAPS];
        for (int m = 0; m < HQ_TAPS; m++) {
            double x = m - PSX_XA_HQ_ZEROS + 1 - k / 7.0, u = x / PSX_XA_HQ_ZEROS;
            double sinc = x == 0 ? 1 : sin(pi * HQ_CUT * x) / (pi * HQ_CUT * x);
            t[m] = u * u >= 1 ? 0 : sinc * i0(HQ_BETA * sqrt(1 - u * u)) / i0(HQ_BETA);
            sum += t[m];
        }
        for (int m = 0; m < HQ_TAPS; m++)
            hq_tab[k][m] = (float)(t[m] / sum * gain);
    }
    hq_tab_done = 1;
}

void psx_cdaudio_set_hq(PsxCdAudio *a, int on) {
    if (on)
        hq_tables();
    a->hq = on != 0;
    if (!a->hq) {
        free(a->hq_out);
        a->hq_out = NULL;
    }
}

static float hq_at(const float *ring, unsigned pos, unsigned phase) {
    const float *t = hq_tab[phase];
    unsigned oldest = pos - (HQ_TAPS + 1); /* input P - 65 */
    float acc = 0;
    for (int m = 0; m < HQ_TAPS; m++)
        acc += t[m] * ring[(oldest + (unsigned)m) & (PSX_XA_HQ_RING - 1)];
    return acc;
}

/* a sector's samples at its own rate through the resampler: `step` sevenths
   of an input an output (6 or 3), into hq_out from frame `first` on (the
   hardware's frames are there already: as many) */
static void hq_sector(PsxCdAudio *a, const int16_t *pcm, size_t n, int stereo, unsigned step, size_t first) {
    size_t o = first;
    for (size_t i = 0; i < n;) {
        float l = hq_at(a->hq_ring[0], a->hq_pos, a->hq_phase);
        float r = stereo ? hq_at(a->hq_ring[1], a->hq_pos, a->hq_phase) : l;
        if (o < a->out_len) { /* (always: the counts are the same) */
            a->hq_out[2 * o] = l;
            a->hq_out[2 * o + 1] = r;
        }
        o++;
        a->hq_phase += step;
        if (a->hq_phase >= 7) {
            a->hq_phase -= 7;
            a->hq_ring[0][a->hq_pos & (PSX_XA_HQ_RING - 1)] = pcm[stereo ? 2 * i : i];
            a->hq_ring[1][a->hq_pos & (PSX_XA_HQ_RING - 1)] = pcm[stereo ? 2 * i + 1 : i];
            a->hq_pos++;
            i++;
        }
    }
}

/* 37800 Hz: psx-spx's ZigZagInterpolate, the newest sample at tap 1 */
static int16_t zigzag(const int16_t *ring, unsigned pos, int table) {
    int32_t sum = 0;
    for (int i = 1; i <= 29; i++)
        sum += (ring[(pos - (unsigned)i) & 31] * psx_xa_zigzag[i - 1][table]) >> 15;
    return clamp16(sum);
}

/* 18900 Hz: the 25 samples before pos, the oldest first */
static int16_t interp(const int16_t *ring, unsigned pos, unsigned phase) {
    const int16_t *t = table_18900() + phase * 25;
    int32_t sum = 0;
    for (int s = 0; s < 25; s++)
        sum += ring[(pos - 25 + (unsigned)s) & 31] * t[s];
    return clamp16(sum >> 15);
}

size_t psx_cdaudio_xa(PsxCdAudio *a, uint8_t coding, const uint8_t *data) {
    int16_t pcm[PSX_XA_SAMPLES_MAX];
    const int stereo = coding & PSX_XA_STEREO;
    size_t n = psx_xa_decode(a->prev, coding, data, pcm), before = a->out_len - a->out_pos;
    size_t first;

    room(a); /* (out_pos only moves back in room()) */
    first = a->out_len;
    if (!(coding & PSX_XA_18900)) {
        for (size_t i = 0; i < n; i++) {
            a->ring[0][a->pos & 31] = pcm[stereo ? 2 * i : i];
            a->ring[1][a->pos & 31] = pcm[stereo ? 2 * i + 1 : i];
            a->pos++;
            if (--a->sixstep == 0) {
                a->sixstep = 6;
                for (int j = 0; j < 7; j++) {
                    int16_t l = zigzag(a->ring[0], a->pos, j);
                    emit(a, l, stereo ? zigzag(a->ring[1], a->pos, j) : l);
                }
            }
        }
    } else {
        /* an output, then the phase on; a new input sample each time it
           passes 7, until this sector's last is in */
        for (size_t i = 0; i < n;) {
            int16_t l = interp(a->ring[0], a->pos, a->phase);
            emit(a, l, stereo ? interp(a->ring[1], a->pos, a->phase) : l);
            a->phase += 3;
            if (a->phase >= 7) {
                a->phase -= 7;
                a->ring[0][a->pos & 31] = pcm[stereo ? 2 * i : i];
                a->ring[1][a->pos & 31] = pcm[stereo ? 2 * i + 1 : i];
                a->pos++;
                i++;
            }
        }
    }
    if (a->hq) {
        /* (room() may have moved the frames back since) */
        first = a->out_len - (a->out_len - a->out_pos - before);
        hq_sector(a, pcm, n, stereo, coding & PSX_XA_18900 ? 3 : 6, first);
    }
    return a->out_len - a->out_pos - before;
}

size_t psx_cdaudio_cdda(PsxCdAudio *a, const uint8_t *sector) {
    for (int i = 0; i < PSX_CDDA_FRAMES; i++) {
        const uint8_t *s = sector + 4 * i;
        emit(a, (int16_t)(uint16_t)(s[0] | s[1] << 8), (int16_t)(uint16_t)(s[2] | s[3] << 8));
        if (a->hq) {
            a->hq_out[2 * (a->out_len - 1)] = a->out[2 * (a->out_len - 1)];
            a->hq_out[2 * (a->out_len - 1) + 1] = a->out[2 * (a->out_len - 1) + 1];
        }
    }
    return PSX_CDDA_FRAMES;
}

size_t psx_cdaudio_available(const PsxCdAudio *a) {
    return a->out_len - a->out_pos;
}

size_t psx_cdaudio_read(PsxCdAudio *a, int16_t *lr, size_t n) {
    return psx_cdaudio_read_hq(a, lr, NULL, n);
}

size_t psx_cdaudio_read_hq(PsxCdAudio *a, int16_t *lr, float *hq, size_t n) {
    size_t avail = a->out_len - a->out_pos;
    if (n > avail)
        n = avail;
    memcpy(lr, a->out + 2 * a->out_pos, n * 4);
    if (hq) {
        if (a->hq_out)
            memcpy(hq, a->hq_out + 2 * a->out_pos, n * 2 * sizeof(float));
        else
            for (size_t i = 0; i < 2 * n; i++)
                hq[i] = lr[i];
    }
    a->out_pos += n;
    if (a->out_pos == a->out_len)
        a->out_pos = a->out_len = 0;
    return n;
}
