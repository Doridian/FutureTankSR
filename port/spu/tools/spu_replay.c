/*
 * spu_replay: port/spu's replay test.  Feeds what an emulator's SPU was fed
 * (psx_run's $PSX_RUN_SPULOG recording, tools/src/psx_run.c) into the
 * software SPU, at the same sample times, and compares:
 *
 *   - sound RAM at the recording's checkpoints: the sample area (0x1000 up
 *     to the reverb work area) must be equal; the capture buffers
 *     (0x0000-0x0FFF) and the reverb work area are counted apart, as the
 *     emulator writes them on its own schedule;
 *   - the output, sample by sample: per window the signal's RMS, the
 *     difference's RMS and peak, the equal samples, and over the run the
 *     signal-to-difference ratio.
 *
 *   spu_replay [-v] [--window N] [--wav PREFIX] [--from F] [--to F] LOG
 *
 * --window: frames per line of the report (default 60, 0 for none);
 * --wav: writes PREFIX.emu.wav, PREFIX.ours.wav (the compared range);
 * --from/--to: the frames whose output is compared (default all).
 *
 * The emulator (PCSX-ReARMed's dfsound) is not the hardware; port/spu/README.md
 * says where and how much the two differ.  Exit status: 1 if sound RAM's
 * sample area ever differs, else 0.
 */
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "spu.h"

#define CYCLES_PER_SAMPLE 768

static void die(const char *msg) {
    fprintf(stderr, "spu_replay: %s\n", msg);
    exit(2);
}

/* ---- the CD audio input: a FIFO, the CD-ROM's volumes applied on the way out */
#define CD_FIFO (1 << 20)
static int16_t cd_fifo[CD_FIFO][2];
static size_t cd_r, cd_w;
static unsigned cd_ll = 0x80, cd_lr = 0, cd_rl = 0, cd_rr = 0x80;
static uint64_t cd_underruns;

static void cd_push(int16_t l, int16_t r) {
    if (cd_w - cd_r >= CD_FIFO)
        cd_r++;
    cd_fifo[cd_w % CD_FIFO][0] = l;
    cd_fifo[cd_w % CD_FIFO][1] = r;
    cd_w++;
}

static int32_t clamp16(int32_t v) {
    return v < -0x8000 ? -0x8000 : v > 0x7FFF ? 0x7FFF : v;
}

static int cd_active;
static void cd_input(void *ctx, int16_t out[2]) {
    (void)ctx;
    if (cd_r == cd_w) {
        out[0] = out[1] = 0;
        if (cd_active)
            cd_underruns++;
        return;
    }
    int32_t l = cd_fifo[cd_r % CD_FIFO][0], r = cd_fifo[cd_r % CD_FIFO][1];
    cd_r++;
    out[0] = (int16_t)clamp16((l * (int32_t)cd_ll + r * (int32_t)cd_rl) >> 7);
    out[1] = (int16_t)clamp16((r * (int32_t)cd_rr + l * (int32_t)cd_lr) >> 7);
}

/* XA: resampled to 44100 Hz linearly (the CD-ROM's own XA resampler is not
   the SPU's business: port/spu/README.md) */
static double xa_phase;
static int16_t xa_last[2];
static void xa_push(const int16_t *pcm, unsigned n, int stereo, unsigned freq) {
    double step = (double)freq / PSXSPU_RATE;
    for (unsigned i = 0; i < n; i++) {
        int16_t cur[2] = {pcm[stereo ? 2 * i : i], pcm[stereo ? 2 * i + 1 : i]};
        while (xa_phase < 1.0) {
            cd_push((int16_t)(xa_last[0] + (cur[0] - xa_last[0]) * xa_phase),
                    (int16_t)(xa_last[1] + (cur[1] - xa_last[1]) * xa_phase));
            xa_phase += step;
        }
        xa_phase -= 1.0;
        xa_last[0] = cur[0], xa_last[1] = cur[1];
    }
}

/* ---- the emulator's output, waiting for ours */
static int16_t *emu;
static size_t emu_n, emu_cap;
static uint32_t *emu_frame; /* the frame each emulator sample belongs to */

/* ---- our output and the comparison */
static PsxSpu *spu;
static uint64_t ours_n; /* samples rendered */
static int16_t *ours;
static size_t ours_cap;

static void render_to(uint64_t k) {
    while (ours_n < k) {
        if (ours_n >= ours_cap) {
            ours_cap = ours_cap ? ours_cap * 2 : 1 << 20;
            ours = realloc(ours, ours_cap * 4);
            if (!ours)
                die("out of memory");
        }
        psxspu_tick(spu, ours + 2 * ours_n);
        ours_n++;
    }
}

static void write_wav(const char *path, const int16_t *s, size_t frames) {
    FILE *f = fopen(path, "wb");
    if (!f)
        die("can't write the WAV");
    uint32_t data = (uint32_t)(frames * 4);
    uint8_t h[44];
    memcpy(h, "RIFF", 4);
    uint32_t v = 36 + data;
    memcpy(h + 4, &v, 4);
    memcpy(h + 8, "WAVEfmt ", 8);
    v = 16, memcpy(h + 16, &v, 4);
    uint16_t w = 1;
    memcpy(h + 20, &w, 2);
    w = 2, memcpy(h + 22, &w, 2);
    v = PSXSPU_RATE, memcpy(h + 24, &v, 4);
    v = PSXSPU_RATE * 4, memcpy(h + 28, &v, 4);
    w = 4, memcpy(h + 32, &w, 2);
    w = 16, memcpy(h + 34, &w, 2);
    memcpy(h + 36, "data", 4);
    memcpy(h + 40, &data, 4);
    fwrite(h, 1, 44, f);
    fwrite(s, 4, frames, f);
    fclose(f);
}

int main(int argc, char **argv) {
    const char *path = NULL, *wav = NULL;
    int verbose = 0;
    unsigned window = 60, from = 0, to = ~0u;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v"))
            verbose = 1;
        else if (!strcmp(argv[i], "--window") && i + 1 < argc)
            window = (unsigned)strtoul(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc)
            wav = argv[++i];
        else if (!strcmp(argv[i], "--from") && i + 1 < argc)
            from = (unsigned)strtoul(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--to") && i + 1 < argc)
            to = (unsigned)strtoul(argv[++i], NULL, 0);
        else if (argv[i][0] != '-' && !path)
            path = argv[i];
        else
            die("usage: spu_replay [-v] [--window N] [--wav PREFIX] [--from F] [--to F] LOG");
    }
    if (!path)
        die("usage: spu_replay [-v] [--window N] [--wav PREFIX] [--from F] [--to F] LOG");
    FILE *f = fopen(path, "rb");
    if (!f)
        die("can't open the recording");

    spu = psxspu_create();
    psxspu_set_cd_input(spu, cd_input, NULL);

    uint64_t base = 0, last_cycle = 0;
    uint32_t last32 = 0;
    int started = 0, ram_bad = 0;
    unsigned ram_checks = 0;
    uint64_t counts[32] = {0};
    uint32_t *buf = NULL;
    size_t buf_cap = 0;
    uint32_t last_frame = 0;
    uint16_t *dma_tmp = NULL;
    size_t dma_cap = 0;

    for (;;) {
        uint32_t h;
        if (fread(&h, 4, 1, f) != 1)
            break;
        unsigned kind = h >> 24, n = h & 0xFFFFFF;
        if (n > buf_cap) {
            buf_cap = n * 2;
            buf = realloc(buf, buf_cap * 4);
            if (!buf)
                die("out of memory");
        }
        if (fread(buf, 4, n, f) != n)
            die("truncated recording");
        if (kind < 32)
            counts[kind]++;
        if (kind == 24) {
            /* the emulator's sample clock: its first frame's clock less the
               samples it had output by then (the clock before the first frame
               isn't where its samples start) */
            long here = ftell(f);
            uint32_t hh, w[3];
            base = buf[0];
            while (fread(&hh, 4, 1, f) == 1) {
                if (hh >> 24 == 22 && fread(w, 4, 3, f) == 3) {
                    base = w[1] - (uint64_t)w[2] * CYCLES_PER_SAMPLE;
                    break;
                }
                fseek(f, (long)(hh & 0xFFFFFF) * 4, SEEK_CUR);
            }
            fseek(f, here, SEEK_SET);
            last_cycle = last32 = (uint32_t)base;
            started = 1;
            continue;
        }
        if (!started)
            die("no start record");
        if (kind >= 16 && kind <= 21) {
            /* a timed event: catch up to its sample, then apply it */
            uint32_t c32 = buf[0];
            last_cycle += (uint32_t)(c32 - last32);
            last32 = c32;
            if (last_cycle > base)
                render_to((last_cycle - base) / CYCLES_PER_SAMPLE);
        }
        switch (kind) {
        case 16:
            psxspu_write(spu, buf[1] >> 16, (uint16_t)buf[1]);
            break;
        case 17: {
            size_t hw = buf[1];
            psxspu_dma_write(spu, (const uint16_t *)(buf + 2), hw);
            break;
        }
        case 18: {
            size_t hw = buf[1];
            if (hw > dma_cap) {
                dma_cap = hw;
                dma_tmp = realloc(dma_tmp, hw * 2);
            }
            psxspu_dma_read(spu, dma_tmp, hw);
            break;
        }
        case 19: {
            const int16_t *s = (const int16_t *)(buf + 2);
            cd_active = 1;
            for (uint32_t i = 0; i < buf[1] / 4; i++)
                cd_push(s[2 * i], s[2 * i + 1]);
            break;
        }
        case 20:
            cd_ll = buf[1] & 0xFF, cd_lr = (buf[1] >> 8) & 0xFF;
            cd_rl = (buf[1] >> 16) & 0xFF, cd_rr = buf[1] >> 24;
            break;
        case 21:
            cd_active = 1;
            xa_push((const int16_t *)(buf + 2), buf[1] & 0xFFFF, (buf[1] >> 16) & 1, (buf[1] >> 20) * 100);
            break;
        case 22: {
            uint32_t frame = buf[0], ns = buf[2];
            if (emu_n + ns > emu_cap) {
                emu_cap = (emu_n + ns) * 2;
                emu = realloc(emu, emu_cap * 4);
                emu_frame = realloc(emu_frame, emu_cap * 4);
                if (!emu || !emu_frame)
                    die("out of memory");
            }
            memcpy(emu + 2 * emu_n, buf + 3, ns * 4);
            for (uint32_t i = 0; i < ns; i++)
                emu_frame[emu_n + i] = frame;
            emu_n += ns;
            uint64_t clock = base + (uint64_t)emu_n * CYCLES_PER_SAMPLE;
            if (verbose && (uint32_t)clock != buf[1])
                fprintf(stderr, "frame %u: the emulator's clock %08x, its samples say %08x\n", frame, buf[1],
                        (uint32_t)clock);
            last_frame = frame;
            break;
        }
        case 23: {
            /* sound RAM: ours brought to the emulator's output first */
            uint32_t frame = buf[0];
            render_to(emu_n);
            const uint16_t *theirs = (const uint16_t *)(buf + 1), *mine = psxspu_ram(spu);
            uint32_t rvb = (uint32_t)psxspu_read(spu, 0x1A2) << 3;
            if (!rvb || rvb > PSXSPU_RAM_SIZE)
                rvb = PSXSPU_RAM_SIZE;
            size_t cap = 0, data = 0, rv = 0, first = 0;
            for (size_t i = 0; i < PSXSPU_RAM_SIZE / 2; i++) {
                if (mine[i] == theirs[i])
                    continue;
                if (i * 2 < 0x1000)
                    cap++;
                else if (i * 2 < rvb) {
                    if (!data)
                        first = i * 2;
                    data++;
                } else
                    rv++;
            }
            ram_checks++;
            if (data)
                ram_bad = 1;
            if (data || verbose)
                printf("frame %5u sound RAM: sample area (0x1000-0x%05x) %s%zu halfwords differ"
                       " (first 0x%05zx); capture buffers %zu, reverb area %zu\n",
                       frame, rvb, data ? "" : "equal, ", data, first, cap, rv);
            break;
        }
        default:
            break;
        }
    }
    fclose(f);
    render_to(emu_n);

    /* the output */
    double sig = 0, dif = 0, wsig = 0, wdif = 0;
    uint64_t eq = 0, total = 0, weq = 0, wn = 0;
    int wpeak = 0, peak = 0;
    uint32_t wstart = 0;
    size_t first = (size_t)-1, last = 0;
    for (size_t i = 0; i < emu_n; i++) {
        uint32_t fr = emu_frame[i];
        if (fr < from || fr > to)
            continue;
        if (first == (size_t)-1)
            first = i, wstart = fr;
        last = i;
        for (int c = 0; c < 2; c++) {
            int e = emu[2 * i + c], o = ours[2 * i + c], d = o - e;
            sig += (double)e * e, wsig += (double)e * e;
            dif += (double)d * d, wdif += (double)d * d;
            if (!d)
                eq++, weq++;
            if (abs(d) > wpeak)
                wpeak = abs(d);
            if (abs(d) > peak)
                peak = abs(d);
            total++, wn++;
        }
        if (window && (i + 1 == emu_n || emu_frame[i + 1] >= wstart + window || emu_frame[i + 1] > to)) {
            double rs = sqrt(wsig / wn), rd = sqrt(wdif / wn);
            printf("frames %5u-%5u  rms %7.1f  diff rms %7.1f peak %5d  %s%5.1f dB  equal %5.1f%%\n", wstart, fr,
                   rs, rd, wpeak, rd > 0 && rs > 0 ? "" : " ",
                   rd > 0 && rs > 0 ? 20 * log10(rs / rd) : (rs > 0 ? INFINITY : 0.0), 100.0 * weq / wn);
            wsig = wdif = 0, weq = wn = 0, wpeak = 0, wstart = fr + 1;
        }
    }
    printf("records: %" PRIu64 " register writes, %" PRIu64 " DMA writes, %" PRIu64 " DMA reads, %" PRIu64
           " CD-DA, %" PRIu64 " XA, %" PRIu64 " frames (last %u)\n",
           counts[16], counts[17], counts[18], counts[19], counts[21], counts[22], last_frame);
    printf("sound RAM: %u checkpoints, the sample area %s\n", ram_checks, ram_bad ? "DIFFERS" : "equal at every one");
    if (total) {
        double rs = sqrt(sig / total), rd = sqrt(dif / total);
        printf("output: %" PRIu64 " samples, %.2f%% equal, signal rms %.1f, difference rms %.1f (%.1f dB below), "
               "peak %d\n",
               total / 2, 100.0 * eq / total, rs, rd, rd > 0 ? 20 * log10(rs / rd) : INFINITY, peak);
    }
    if (cd_underruns)
        printf("CD input: %" PRIu64 " samples without data\n", cd_underruns);
    if (wav && first != (size_t)-1) {
        char p[4096];
        snprintf(p, sizeof p, "%s.emu.wav", wav);
        write_wav(p, emu + 2 * first, last - first + 1);
        snprintf(p, sizeof p, "%s.ours.wav", wav);
        write_wav(p, ours + 2 * first, last - first + 1);
    }
    psxspu_destroy(spu);
    return ram_bad;
}
