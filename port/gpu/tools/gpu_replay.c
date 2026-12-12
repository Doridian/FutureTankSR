/* FutureTankSR: port/gpu's replay test.  Feeds what an emulator's GPU was
 * fed (a recording by tools/src/psx_run.c with $PSX_RUN_GPULOG; its format
 * is described there) to the front end and the software renderer, starting
 * each recorded range from the emulator's VRAM and drawing state, and
 * compares VRAM with the emulator's after every frame.
 *
 *   gpu_replay [-v] [--census] [--no-resync] [--dump DIR] [--max-dumps N] LOG
 *
 * After each frame VRAM is set back to the emulator's (unless --no-resync),
 * so every frame is judged on its own.  --dump writes, for mismatching
 * frames, the emulator's and our VRAM and their difference as PPM images.
 * --who F,X,Y prints, in frame F, every primitive that changes the pixel
 * at (X, Y), what it writes there and what the emulator had after the frame.
 * --census counts the primitives by GP0 command and by the state they
 * were drawn with (what the recording exercises).  GPUREAD data is
 * compared word for word.  Exit status 0 when every frame
 * matched, 1 otherwise, 2 on a bad log.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../gpu.h"
#include "../gpu_soft.h"

#define NPIX (PSXGPU_VRAM_W * PSXGPU_VRAM_H)

static FILE *in;
static uint32_t *buf;
static size_t buf_cap;

static int next_record(int *kind, uint32_t *n) {
    uint32_t head;
    if (fread(&head, 4, 1, in) != 1)
        return 0;
    *kind = (int)(head >> 24);
    *n = head & 0xFFFFFF;
    if (*n > buf_cap) {
        buf_cap = *n;
        buf = realloc(buf, buf_cap * 4);
        if (!buf) {
            fprintf(stderr, "gpu_replay: out of memory\n");
            exit(2);
        }
    }
    if (*n && fread(buf, 4, *n, in) != *n) {
        fprintf(stderr, "gpu_replay: truncated log\n");
        exit(2);
    }
    return 1;
}

/* applies a VRAM record (changes) to ref */
static void apply_vram(uint16_t *ref, const uint32_t *w, uint32_t n) {
    size_t pos = 0;
    for (uint32_t i = 0; i + 2 <= n;) {
        pos += w[i];
        uint32_t count = w[i + 1];
        i += 2;
        for (uint32_t k = 0; k < count; k++) {
            if (pos >= NPIX) {
                fprintf(stderr, "gpu_replay: bad VRAM record\n");
                exit(2);
            }
            ref[pos++] = (uint16_t)(w[i + k / 2] >> (16 * (k & 1)));
        }
        i += (count + 1) / 2;
    }
}

static void expect_vram(uint16_t *ref) {
    int kind;
    uint32_t n;
    if (!next_record(&kind, &n) || kind != 4) {
        fprintf(stderr, "gpu_replay: VRAM record expected\n");
        exit(2);
    }
    apply_vram(ref, buf, n);
}

/* --census: a renderer in front of the software one, counting */
static PsxRenderer inner;
static unsigned long long by_op[256], by_depth[3], by_abr[4], semi_prims, dithered, masked, by_kind[8];

static void count(const PsxPrim *p) {
    by_op[p->op]++;
    if (p->flags & PSXPRIM_TEXTURED)
        by_depth[p->st.tex_depth > 2 ? 2 : p->st.tex_depth]++;
    if (p->flags & PSXPRIM_SEMI)
        semi_prims++, by_abr[p->st.abr]++;
    if (p->st.dither)
        dithered++;
    if (p->st.mask_set || p->st.mask_check)
        masked++;
}
static void c_polygon(void *c, const PsxPrim *p) { count(p); inner.polygon(c, p); }
static void c_line(void *c, const PsxPrim *p) { count(p); inner.line(c, p); }
static void c_rect(void *c, const PsxPrim *p) { count(p); inner.rect(c, p); }
static void c_fill(void *c, int x, int y, int w, int h, uint16_t v) { by_kind[0]++; inner.fill(c, x, y, w, h, v); }
static void c_write(void *c, int x, int y, int w, int h, const uint16_t *d, uint16_t ms, uint16_t mc) {
    by_kind[1]++;
    inner.vram_write(c, x, y, w, h, d, ms, mc);
}
static void c_read(void *c, int x, int y, int w, int h, uint16_t *o) { by_kind[2]++; inner.vram_read(c, x, y, w, h, o); }
static void c_copy(void *c, int sx, int sy, int dx, int dy, int w, int h, uint16_t ms, uint16_t mc) {
    by_kind[3]++;
    inner.vram_copy(c, sx, sy, dx, dy, w, h, ms, mc);
}

/* --who */
static PsxRenderer who_inner;
static PsxSoft *who_soft;
static int who_frame = -1, who_x, who_y, who_active;

static void who_print(const char *kind, const PsxPrim *p, uint16_t before) {
    uint16_t after = *psxsoft_vram_at(who_soft, who_x, who_y);
    if (after == before)
        return;
    printf("  %s op %02X flags %x: %04X -> %04X  abr %d dither %d tpage %d,%d/%d clut %d,%d clip %d,%d-%d,%d\n",
           kind, p ? p->op : 0, p ? p->flags : 0, before, after, p ? p->st.abr : 0, p ? p->st.dither : 0,
           p ? p->st.tpage_x : 0, p ? p->st.tpage_y : 0, p ? p->st.tex_depth : 0, p ? p->st.clut_x : 0,
           p ? p->st.clut_y : 0, p ? p->st.clip_x0 : 0, p ? p->st.clip_y0 : 0, p ? p->st.clip_x1 : 0,
           p ? p->st.clip_y1 : 0);
    for (int i = 0; p && i < p->nverts; i++)
        printf("    v%d %d,%d rgb %d,%d,%d uv %d,%d\n", i, p->v[i].x, p->v[i].y, p->v[i].r, p->v[i].g, p->v[i].b,
               p->v[i].u, p->v[i].v);
    if (p && p->op >= 0x60 && p->op < 0x80)
        printf("    w %d h %d\n", p->w, p->h);
}
#define WHO(name, call) \
    uint16_t before = *psxsoft_vram_at(who_soft, who_x, who_y); \
    call; \
    if (who_active) \
        who_print(name, p, before)
static void w_polygon(void *c, const PsxPrim *p) { WHO("polygon", who_inner.polygon(c, p)); }
static void w_line(void *c, const PsxPrim *p) { WHO("line", who_inner.line(c, p)); }
static void w_rect(void *c, const PsxPrim *p) { WHO("rect", who_inner.rect(c, p)); }
static void w_fill(void *c, int x, int y, int w, int h, uint16_t v) {
    const PsxPrim *p = NULL;
    WHO("fill", who_inner.fill(c, x, y, w, h, v));
}
static void w_write(void *c, int x, int y, int w, int h, const uint16_t *d, uint16_t ms, uint16_t mc) {
    const PsxPrim *p = NULL;
    WHO("CPU-to-VRAM", who_inner.vram_write(c, x, y, w, h, d, ms, mc));
}
static void w_copy(void *c, int sx, int sy, int dx, int dy, int w, int h, uint16_t ms, uint16_t mc) {
    const PsxPrim *p = NULL;
    WHO("VRAM-to-VRAM", who_inner.vram_copy(c, sx, sy, dx, dy, w, h, ms, mc));
}

static void print_census(void) {
    static const char *names[8] = {"fills", "CPU-to-VRAM", "VRAM-to-CPU", "VRAM-to-VRAM"};
    printf("census:");
    for (int op = 0; op < 256; op++)
        if (by_op[op])
            printf(" %02X:%llu", op, by_op[op]);
    printf("\n  textured 4-bit %llu, 8-bit %llu, 15-bit %llu; semi-transparent %llu (modes %llu %llu %llu %llu);"
           " dithering on %llu; mask bit on %llu\n  ",
           by_depth[0], by_depth[1], by_depth[2], semi_prims, by_abr[0], by_abr[1], by_abr[2], by_abr[3], dithered,
           masked);
    for (int i = 0; i < 4; i++)
        printf("%s%s %llu", i ? ", " : "", names[i], by_kind[i]);
    printf("\n");
}

static void write_ppm(const char *dir, unsigned frame, const char *what, const uint16_t *v, const uint16_t *other) {
    char path[4096];
    snprintf(path, sizeof path, "%s/%u.%s.ppm", dir, frame, what);
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "gpu_replay: %s: %s\n", path, strerror(errno));
        return;
    }
    fprintf(f, "P6\n%d %d\n255\n", PSXGPU_VRAM_W, PSXGPU_VRAM_H);
    for (int i = 0; i < NPIX; i++) {
        uint8_t px[3];
        if (other) { /* the difference: white where any bit differs */
            uint8_t d = v[i] != other[i] ? 255 : 0;
            px[0] = px[1] = px[2] = d;
            if (d && (v[i] & 0x7FFF) == (other[i] & 0x7FFF))
                px[1] = px[2] = 0; /* only the mask bit: red */
        } else {
            for (int k = 0; k < 3; k++) {
                int c = (v[i] >> (5 * k)) & 31;
                px[k] = (uint8_t)(c << 3 | c >> 2);
            }
        }
        fwrite(px, 3, 1, f);
    }
    fclose(f);
}

int main(int argc, char **argv) {
    int verbose = 0, resync = 1, max_dumps = 10, census = 0;
    const char *dump = NULL, *path = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v"))
            verbose = 1;
        else if (!strcmp(argv[i], "--census"))
            census = 1;
        else if (!strcmp(argv[i], "--who") && i + 1 < argc)
            sscanf(argv[++i], "%d,%d,%d", &who_frame, &who_x, &who_y);
        else if (!strcmp(argv[i], "--no-resync"))
            resync = 0;
        else if (!strcmp(argv[i], "--dump") && i + 1 < argc)
            dump = argv[++i];
        else if (!strcmp(argv[i], "--max-dumps") && i + 1 < argc)
            max_dumps = atoi(argv[++i]);
        else if (!path && argv[i][0] != '-')
            path = argv[i];
        else {
            fprintf(stderr, "usage: gpu_replay [-v] [--census] [--no-resync] [--dump DIR] [--max-dumps N] LOG\n");
            return 2;
        }
    }
    if (!path) {
        fprintf(stderr, "usage: gpu_replay [-v] [--census] [--no-resync] [--dump DIR] [--max-dumps N] LOG\n");
        return 2;
    }
    in = fopen(path, "rb");
    if (!in) {
        fprintf(stderr, "gpu_replay: %s: %s\n", path, strerror(errno));
        return 2;
    }

    static PsxSoft soft;
    static uint16_t ref[NPIX];
    PsxGpu gpu;
    psxsoft_init(&soft);
    PsxRenderer r = psxsoft_renderer(&soft);
    if (who_frame >= 0) {
        who_inner = r;
        who_soft = &soft;
        r.polygon = w_polygon, r.line = w_line, r.rect = w_rect, r.fill = w_fill;
        r.vram_write = w_write, r.vram_copy = w_copy;
    }
    if (census) {
        inner = r;
        r.polygon = c_polygon, r.line = c_line, r.rect = c_rect, r.fill = c_fill;
        r.vram_write = c_write, r.vram_read = c_read, r.vram_copy = c_copy;
    }
    psxgpu_init(&gpu, &r);

    unsigned frames = 0, exact = 0, dumps = 0, ranges = 0;
    unsigned long long diff_total = 0, reads = 0, read_diffs = 0;
    uint64_t prims_before = 0;
    int kind, in_range = 0;
    uint32_t n;
    while (next_record(&kind, &n)) {
        switch (kind) {
        case 0:
            if (in_range)
                psxgpu_gp0_words(&gpu, buf, n);
            break;
        case 1:
            if (in_range)
                psxgpu_gp1(&gpu, buf[0]);
            break;
        case 2:
            for (uint32_t i = 0; i < n && in_range; i++) {
                uint32_t w = psxgpu_read(&gpu);
                reads++;
                if (w != buf[i])
                    read_diffs++;
            }
            break;
        case 3: {
            unsigned frame = buf[0];
            expect_vram(ref);
            if (who_active)
                printf("  frame %u ends: ours %04X, the emulator's %04X\n", frame,
                       *psxsoft_vram_at(&soft, who_x, who_y), ref[(who_y & 511) * PSXGPU_VRAM_W + (who_x & 1023)]);
            who_active = (int)frame + 1 == who_frame;
            unsigned long diff = 0;
            int x0 = PSXGPU_VRAM_W, y0 = PSXGPU_VRAM_H, x1 = -1, y1 = -1;
            unsigned long mask_only = 0;
            for (int i = 0; i < NPIX; i++)
                if (soft.vram[i] != ref[i]) {
                    diff++;
                    if ((soft.vram[i] & 0x7FFF) == (ref[i] & 0x7FFF))
                        mask_only++;
                    int x = i % PSXGPU_VRAM_W, y = i / PSXGPU_VRAM_W;
                    x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1;
                    y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
                }
            frames++;
            diff_total += diff;
            if (!diff)
                exact++;
            if (verbose || diff)
                printf("frame %u: %llu primitives, %lu pixels differ%s", frame,
                       (unsigned long long)(gpu.prims - prims_before), diff, diff ? "" : "\n");
            if (diff)
                printf(" (%lu only in bit 15), in %d,%d-%d,%d\n", mask_only, x0, y0, x1, y1);
            if (diff && dump && dumps < (unsigned)max_dumps) {
                write_ppm(dump, frame, "emu", ref, NULL);
                write_ppm(dump, frame, "ours", soft.vram, NULL);
                write_ppm(dump, frame, "diff", soft.vram, ref);
                dumps++;
            }
            prims_before = gpu.prims;
            if (resync)
                memcpy(soft.vram, ref, sizeof ref);
            break;
        }
        case 5: {
            if (n != 13) {
                fprintf(stderr, "gpu_replay: bad range record\n");
                return 2;
            }
            uint32_t st[13];
            memcpy(st, buf, sizeof st);
            expect_vram(ref);
            psxgpu_free(&gpu);
            psxgpu_init(&gpu, &r);
            memcpy(soft.vram, ref, sizeof ref);
            for (int i = 0; i < 6; i++)
                psxgpu_gp0(&gpu, (uint32_t)(0xE1 + i) << 24 | (st[1 + i] & 0xFFFFFF));
            for (int i = 0; i < 6; i++)
                psxgpu_gp1(&gpu, (uint32_t)(3 + i) << 24 | (st[7 + i] & 0xFFFFFF));
            prims_before = gpu.prims;
            in_range = 1;
            ranges++;
            if (verbose)
                printf("range from frame %u\n", st[0]);
            break;
        }
        case 4:
            apply_vram(ref, buf, n);
            break;
        default:
            fprintf(stderr, "gpu_replay: unknown record %d\n", kind);
            return 2;
        }
    }
    printf("%u ranges, %u frames: %u exact, %llu pixels differ in all; GPUREAD %llu words, %llu differ\n", ranges,
           frames, exact, diff_total, reads, read_diffs);
    if (census)
        print_census();
    psxgpu_free(&gpu);
    fclose(in);
    return exact == frames && !read_diffs ? 0 : 1;
}
