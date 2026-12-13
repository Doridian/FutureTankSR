/* FutureTankSR (a port of Steel Reign): a stereo resampler between two
   fixed rates (resample.h).  A windowed sinc (Kaiser, beta 8: about 80 dB
   down) with 24 zero crossings a side, cut at 0.92 of the lower Nyquist,
   tabulated at 512 phases a sample and the taps interpolated between them.
   The position is kept as a fraction of whole numbers, so it never drifts:
   exactly out_rate outputs for every in_rate inputs. */
#include "resample.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/* (the host's: its output to the device, not the game's state, so not
   from rollback's arena, port/include/lib_sections.h: a frame played
   again isn't heard, and the resampler's history isn't put back) */
#ifdef PORT_ROLLBACK
#undef calloc
#undef free
#endif

#define TAPS   (2 * PSX_RESAMPLER_ZEROS)
#define PHASES 512
#define HIST   128 /* (a power of two above TAPS + 1) */

struct PsxResampler {
    uint64_t in_rate, out_rate;
    float tab[PHASES + 1][TAPS];
    float hist[HIST][2];
    uint64_t in;  /* frames in, ever */
    uint64_t pos; /* the next output's position, in 1/out_rate of an input frame */
};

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

PsxResampler *psx_resampler_create(int in_rate, int out_rate) {
    const double pi = 3.14159265358979323846, beta = 8.0;
    double cut = 0.92 * (out_rate < in_rate ? (double)out_rate / in_rate : 1.0);
    PsxResampler *r;
    if (in_rate <= 0 || out_rate <= 0 || !(r = calloc(1, sizeof *r)))
        return NULL;
    r->in_rate = (uint64_t)in_rate;
    r->out_rate = (uint64_t)out_rate;
    for (int p = 0; p <= PHASES; p++) {
        double t[TAPS], sum = 0;
        for (int m = 0; m < TAPS; m++) {
            double x = m - PSX_RESAMPLER_ZEROS + 1 - (double)p / PHASES, u = x / PSX_RESAMPLER_ZEROS;
            double sinc = x == 0 ? 1 : sin(pi * cut * x) / (pi * cut * x);
            t[m] = u * u >= 1 ? 0 : sinc * i0(beta * sqrt(1 - u * u)) / i0(beta);
            sum += t[m];
        }
        for (int m = 0; m < TAPS; m++)
            r->tab[p][m] = (float)(t[m] / sum);
    }
    /* the first output at input PSX_RESAMPLER_ZEROS: the sinc's latency */
    r->pos = (uint64_t)PSX_RESAMPLER_ZEROS * r->out_rate;
    return r;
}

void psx_resampler_destroy(PsxResampler *r) {
    free(r);
}

size_t psx_resampler_run(PsxResampler *r, const float *in, size_t n, float *out, size_t max) {
    size_t o = 0;
    for (size_t i = 0; i < n; i++) {
        r->hist[r->in % HIST][0] = in[2 * i];
        r->hist[r->in % HIST][1] = in[2 * i + 1];
        r->in++;
        /* an output at position P needs the inputs up to floor(P) + ZEROS */
        while (o < max && r->pos / r->out_rate + PSX_RESAMPLER_ZEROS < r->in) {
            uint64_t base = r->pos / r->out_rate;
            double f = (double)(r->pos % r->out_rate) / (double)r->out_rate * PHASES;
            int ph = (int)f;
            float w = (float)(f - ph), lsum = 0, rsum = 0;
            const float *t0 = r->tab[ph], *t1 = r->tab[ph + 1];
            for (int m = 0; m < TAPS; m++) {
                const float *h = r->hist[(base - PSX_RESAMPLER_ZEROS + 1 + (uint64_t)m) % HIST];
                float c = t0[m] + (t1[m] - t0[m]) * w;
                lsum += c * h[0];
                rsum += c * h[1];
            }
            out[2 * o] = lsum;
            out[2 * o + 1] = rsum;
            o++;
            r->pos += r->in_rate;
        }
    }
    return o;
}
