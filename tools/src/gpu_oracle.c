/*
 * FutureTankSR: who draws an emulator's recorded GPU input right, where
 * port/gpu's software renderer and the emulator's GPU plugin (PCSX-ReARMed's)
 * draw it differently: Mednafen's GPU, the third opinion (its rasterizer
 * follows the hardware's tests; fetched by tools/get_av_oracles.sh,
 * test-only, tools/src/gpu_oracle_mednafen.cpp).
 *
 *   gpu_oracle [--frames A-B] [--pixels] [--exceptions] EMU.log
 *
 * EMU.log is a recording of psx_run's $PSX_RUN_GPULOG (the format is in
 * tools/src/psx_run.c).  Each frame is drawn from the emulator's VRAM at
 * the end of the frame before, by both the software renderer and Mednafen
 * (as port/gpu/tools/gpu_replay.c does with the first alone), and every
 * pixel of VRAM where the software renderer's differs from the emulator's
 * after the frame is classed: Mednafen's is the software renderer's (the
 * port is right), the emulator's (the port is wrong), or neither.  Pixels
 * where the software renderer is the emulator's and Mednafen differs are
 * counted too (where Mednafen alone differs from both).
 *
 *   --pixels      each differing pixel: frame x,y emulator port mednafen
 *   --exceptions  the pixels where the port is Mednafen's and the emulator
 *                 differs, as port_check --exceptions reads them: frame
 *                 x,y and a hash of the two values (port_check.c's
 *                 pixel_pair_hash), no colours
 *
 * Exit status 0 when the port agrees with Mednafen at every pixel where it
 * differs from the emulator, 1 otherwise, 2 on a bad log.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../port/gpu/gpu.h"
#include "../../port/gpu/gpu_soft.h"

void med_gpu_init(int pal);
void med_gpu_gp0(uint32_t w);
void med_gpu_gp1(uint32_t w);
uint32_t med_gpu_read(void);
uint16_t *med_gpu_vram(void);
void med_gpu_vram_changed(void);

#define NPIX (PSXGPU_VRAM_W * PSXGPU_VRAM_H)

/* port_check.c's: FNV-1a (32 bits) of the emulator's and the port's pixel */
static uint32_t pixel_pair_hash(uint16_t emu, uint16_t port) {
    uint8_t b[4] = {(uint8_t) emu, (uint8_t) (emu >> 8), (uint8_t) port, (uint8_t) (port >> 8)};
    uint32_t h = 0x811C9DC5u;
    for (int i = 0; i < 4; i++)
        h = (h ^ b[i]) * 0x01000193u;
    return h ? h : 1;
}

static FILE *in;
static uint32_t *buf;
static size_t buf_cap;

static int next_record(int *kind, uint32_t *n) {
    uint32_t head;
    if (fread(&head, 4, 1, in) != 1)
        return 0;
    *kind = (int) (head >> 24);
    *n = head & 0xFFFFFF;
    if (*n > buf_cap) {
        buf_cap = *n;
        buf = realloc(buf, buf_cap * 4);
        if (!buf) {
            fprintf(stderr, "gpu_oracle: out of memory\n");
            exit(2);
        }
    }
    if (*n && fread(buf, 4, *n, in) != *n) {
        fprintf(stderr, "gpu_oracle: truncated log\n");
        exit(2);
    }
    return 1;
}

static void apply_vram(uint16_t *ref, const uint32_t *w, uint32_t n) {
    size_t pos = 0;
    for (uint32_t i = 0; i + 2 <= n;) {
        pos += w[i];
        uint32_t count = w[i + 1];
        i += 2;
        for (uint32_t k = 0; k < count; k++) {
            if (pos >= NPIX) {
                fprintf(stderr, "gpu_oracle: bad VRAM record\n");
                exit(2);
            }
            ref[pos++] = (uint16_t) (w[i + k / 2] >> (16 * (k & 1)));
        }
        i += (count + 1) / 2;
    }
}

static void expect_vram(uint16_t *ref) {
    int kind;
    uint32_t n;
    if (!next_record(&kind, &n) || kind != 4) {
        fprintf(stderr, "gpu_oracle: VRAM record expected\n");
        exit(2);
    }
    apply_vram(ref, buf, n);
}

int main(int argc, char **argv) {
    unsigned from = 0, to = ~0u;
    int pixels = 0, exceptions = 0;
    const char *path = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--frames") && i + 1 < argc) {
            if (sscanf(argv[++i], "%u-%u", &from, &to) == 1)
                to = from;
        } else if (!strcmp(argv[i], "--pixels"))
            pixels = 1;
        else if (!strcmp(argv[i], "--exceptions"))
            exceptions = 1;
        else if (!path && argv[i][0] != '-')
            path = argv[i];
        else
            path = NULL, i = argc;
    }
    if (!path) {
        fprintf(stderr, "usage: gpu_oracle [--frames A-B] [--pixels] [--exceptions] EMU.log\n");
        return 2;
    }
    in = fopen(path, "rb");
    if (!in) {
        perror(path);
        return 2;
    }

    static PsxSoft soft;
    static uint16_t ref[NPIX];
    PsxGpu gpu;
    psxsoft_init(&soft);
    PsxRenderer r = psxsoft_renderer(&soft);
    psxgpu_init(&gpu, &r);
    med_gpu_init(0);
    uint16_t *med = med_gpu_vram();

    unsigned long long frames = 0, frames_diff = 0, diff = 0, med_soft = 0, med_emu = 0, neither = 0, med_only = 0;
    unsigned long long frames_port_wrong = 0;
    int kind, in_range = 0;
    uint32_t n;
    while (next_record(&kind, &n)) {
        switch (kind) {
        case 0:
            if (in_range) {
                psxgpu_gp0_words(&gpu, buf, n);
                for (uint32_t i = 0; i < n; i++)
                    med_gpu_gp0(buf[i]);
            }
            break;
        case 1:
            if (in_range) {
                psxgpu_gp1(&gpu, buf[0]);
                med_gpu_gp1(buf[0]);
            }
            break;
        case 2:
            for (uint32_t i = 0; i < n && in_range; i++) {
                psxgpu_read(&gpu);
                med_gpu_read();
            }
            break;
        case 3: {
            unsigned frame = buf[0];
            expect_vram(ref);
            if (frame >= from && frame <= to) {
                unsigned long long fd = 0, fwrong = 0;
                for (size_t i = 0; i < NPIX; i++) {
                    uint16_t e = ref[i], s = soft.vram[i], md = med[i];
                    int x = (int) (i % PSXGPU_VRAM_W), y = (int) (i / PSXGPU_VRAM_W);
                    if (s == e) {
                        if (md != e)
                            med_only++;
                        continue;
                    }
                    fd++;
                    if (md == s)
                        med_soft++;
                    else if (md == e)
                        med_emu++, fwrong++;
                    else
                        neither++, fwrong++;
                    if (pixels)
                        printf("%u %d,%d %04X %04X %04X%s\n", frame, x, y, e, s, md,
                               md == s ? "" : md == e ? " port-wrong" : " neither");
                    if (exceptions && md == s)
                        printf("%u %d,%d %08X\n", frame, x, y, pixel_pair_hash(e, s));
                }
                frames++;
                diff += fd;
                frames_diff += fd != 0;
                frames_port_wrong += fwrong != 0;
            }
            memcpy(soft.vram, ref, sizeof ref);
            memcpy(med, ref, sizeof ref);
            med_gpu_vram_changed();
            break;
        }
        case 5: {
            if (n != 13) {
                fprintf(stderr, "gpu_oracle: bad range record\n");
                return 2;
            }
            uint32_t st[13];
            memcpy(st, buf, sizeof st);
            expect_vram(ref);
            psxgpu_free(&gpu);
            psxgpu_init(&gpu, &r);
            med_gpu_init(0);
            memcpy(soft.vram, ref, sizeof ref);
            memcpy(med, ref, sizeof ref);
            med_gpu_vram_changed();
            for (int i = 0; i < 6; i++) {
                uint32_t w = (uint32_t) (0xE1 + i) << 24 | (st[1 + i] & 0xFFFFFF);
                psxgpu_gp0(&gpu, w);
                med_gpu_gp0(w);
            }
            for (int i = 0; i < 6; i++) {
                uint32_t w = (uint32_t) (3 + i) << 24 | (st[7 + i] & 0xFFFFFF);
                psxgpu_gp1(&gpu, w);
                med_gpu_gp1(w);
            }
            in_range = 1;
            break;
        }
        case 4:
            apply_vram(ref, buf, n);
            break;
        default:
            fprintf(stderr, "gpu_oracle: unknown record %d\n", kind);
            return 2;
        }
    }
    if (!pixels && !exceptions)
        printf("%llu frames, %llu where the port's picture differs from the emulator's (%llu pixels): Mednafen draws "
               "%llu as the port, %llu as the emulator, %llu as neither (%llu frames); where the port is the "
               "emulator's, Mednafen differs at %llu\n",
               frames, frames_diff, diff, med_soft, med_emu, neither, frames_port_wrong, med_only);
    psxgpu_free(&gpu);
    fclose(in);
    return med_emu || neither ? 1 : 0;
}
