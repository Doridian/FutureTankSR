/* FutureTankSR: the port's own profiler (prof.h, docs/PORT.md
 * "Performance"). */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L /* clock_gettime under -std=c11 */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "prof.h"

int prof_on;

static const char *names[PROF_N] = {
    "game C", "libgpu walk", "soft renderer", "gl: prims", "gl: draws", "gl: vram", "gl: wide",
    "hints", "interp: record", "interp: images", "far: pass", "far: state", "audio", "present",
};
static const char *cnames[PROF_C_N] = {"draws", "batches", "prims", "in-betweens", "end: overlap",
                                       "end: state", "end: texture", "end: vram", "end: full"};

#define DEPTH 32
static int stack[DEPTH];
static int depth;
static double last;           /* the time of the last change of section */
static double cur[PROF_N];    /* this frame's, ms */
static double cnt[PROF_C_N];

/* a frame's record */
#define REC (PROF_N + PROF_C_N + 2)
static float *recs;
static long nrec, caprec;

double prof_now_ms(void) {
#ifdef __EMSCRIPTEN__
    return emscripten_get_now();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
#endif
}

const char *prof_name(int id) { return id >= 0 && id < PROF_N ? names[id] : "?"; }

static void account(double t) {
    cur[depth ? stack[depth - 1] : PROF_GAME] += t - last;
    last = t;
}

void prof_enter_(int id) {
    double t = prof_now_ms();
    account(t);
    if (depth < DEPTH)
        stack[depth] = id;
    depth++;
}

void prof_leave_(void) {
    double t = prof_now_ms();
    account(t);
    if (depth > 0)
        depth--;
}

void prof_skip(void) {
    if (prof_on)
        last = prof_now_ms();
}

void prof_count(int which, double n) {
    if (prof_on && which >= 0 && which < PROF_C_N)
        cnt[which] += n;
}

void prof_frame(double gpu_ms) {
    if (!prof_on)
        return;
    double t = prof_now_ms(), total = 0;
    if (last == 0)
        last = t;
    account(t);
    if (nrec == caprec) {
        caprec = caprec ? caprec * 2 : 8192;
        recs = realloc(recs, (size_t) caprec * REC * sizeof *recs);
        if (!recs) {
            prof_on = 0;
            return;
        }
    }
    float *r = &recs[nrec++ * REC];
    for (int i = 0; i < PROF_N; i++) {
        r[i] = (float) cur[i];
        total += cur[i];
    }
    for (int i = 0; i < PROF_C_N; i++)
        r[PROF_N + i] = (float) cnt[i];
    r[PROF_N + PROF_C_N] = (float) total;
    r[PROF_N + PROF_C_N + 1] = (float) gpu_ms;
    memset(cur, 0, sizeof cur);
    memset(cnt, 0, sizeof cnt);
}

static int cmpf(const void *a, const void *b) {
    float x = *(const float *) a, y = *(const float *) b;
    return x < y ? -1 : x > y;
}

void prof_report(long from, const char *csv) {
    if (!prof_on || nrec <= from)
        return;
    long n = nrec - from;
    double sum[REC] = {0};
    long gpu_n = 0;
    double gpu_sum = 0;
    float *tot = malloc((size_t) n * sizeof *tot);
    for (long f = from; f < nrec; f++) {
        const float *r = &recs[f * REC];
        for (int i = 0; i < REC - 1; i++)
            sum[i] += r[i];
        if (r[REC - 1] >= 0)
            gpu_sum += r[REC - 1], gpu_n++;
        if (tot)
            tot[f - from] = r[PROF_N + PROF_C_N];
    }
    fprintf(stderr, "bench: frames %ld-%ld (%ld), CPU ms a frame:\n", from + 1, nrec, n);
    for (int i = 0; i < PROF_N; i++)
        if (sum[i] > 0)
            fprintf(stderr, "bench:   %-15s %8.4f\n", names[i], sum[i] / n);
    if (tot) {
        qsort(tot, (size_t) n, sizeof *tot, cmpf);
        fprintf(stderr, "bench:   %-15s %8.4f  (median %.3f, 95%% %.3f, 99%% %.3f, max %.3f)\n", "total",
                sum[PROF_N + PROF_C_N] / n, tot[n / 2], tot[n * 95 / 100], tot[n * 99 / 100], tot[n - 1]);
        free(tot);
    }
    if (gpu_n)
        fprintf(stderr, "bench:   %-15s %8.4f  (%ld frames measured)\n", "GPU", gpu_sum / gpu_n, gpu_n);
    for (int i = 0; i < PROF_C_N; i++)
        if (sum[PROF_N + i] > 0)
            fprintf(stderr, "bench:   %-15s %8.2f a frame\n", cnames[i], sum[PROF_N + i] / n);
    if (csv) {
        FILE *f = fopen(csv, "w");
        if (f) {
            fprintf(f, "frame");
            for (int i = 0; i < PROF_N; i++)
                fprintf(f, ",%s", names[i]);
            for (int i = 0; i < PROF_C_N; i++)
                fprintf(f, ",%s", cnames[i]);
            fprintf(f, ",total,gpu\n");
            for (long k = 0; k < nrec; k++) {
                fprintf(f, "%ld", k + 1);
                for (int i = 0; i < REC; i++)
                    fprintf(f, ",%.4f", recs[k * REC + i]);
                fprintf(f, "\n");
            }
            fclose(f);
        }
    }
}
