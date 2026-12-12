/* FutureTankSR: the GL renderer's check, make gl-check (port/gpu/README.md,
 * "The GL renderer").  Feeds an emulator's recording (the same log as
 * gpu_replay's, $PSX_RUN_GPULOG) to two front ends at once, one drawing with
 * the software renderer (the reference: equal to the emulator's VRAM over
 * the whole log) and one with the GL renderer, in an offscreen context
 * (SDL's offscreen video driver: EGL, no display needed), and compares their
 * VRAM after every frame, then sets both back to the emulator's.
 *
 *   gl_replay [options] LOG
 *     --scale N        the GL renderer's internal resolution (VRAM is then
 *                      compared at native: each pixel's top-left sample)
 *     --msaa N, --no-dither, --dither
 *     --es             an OpenGL ES 3.0 context (GLSL ES 3.00, as WebGL 2)
 *     --no-resync      VRAM never set back (each renderer on its own)
 *     --frames A-B     only those frames are compared and counted
 *     --shots DIR      the GL renderer's displayed picture (PPM) at frames
 *     --shot-frames F,F,...   (default none)
 *     --dump DIR       VRAM (soft, gl, difference) of the first differing frames
 *     --max-dumps N    (10)
 *     --limit N        exit 1 if more than N pixels differ in all (default: no limit)
 *     -v               every differing frame (and its first pixels)
 *   GLR_PROBE=F,X,Y    prints the pixel (X, Y) of both after every command of frame F
 *
 * Each differing pixel is put down to the kind of command that last wrote
 * it in the software renderer that frame (a polygon flat, gouraud or
 * textured, semi-transparent or not, a line, a fill, an upload...), "none"
 * when the software renderer didn't write it (the GL renderer drew a pixel
 * too many), and to how far apart the two colours are (the largest of the
 * three 5-bit components' differences).
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <SDL.h>
#include <epoxy/gl.h>

#include "../gpu.h"
#include "../gpu_gl.h"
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
            fprintf(stderr, "gl_replay: out of memory\n");
            exit(2);
        }
    }
    if (*n && fread(buf, 4, *n, in) != *n) {
        fprintf(stderr, "gl_replay: truncated log\n");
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
                fprintf(stderr, "gl_replay: bad VRAM record\n");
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
        fprintf(stderr, "gl_replay: VRAM record expected\n");
        exit(2);
    }
    apply_vram(ref, buf, n);
}

/* ------------------------------------------------------------------ */
/* who wrote each pixel in the software renderer this frame */

enum {
    K_NONE, K_FLAT, K_GOURAUD, K_TEX, K_TEX_GOURAUD, K_LINE, K_RECT, K_FILL, K_UPLOAD, K_COPY, NK
};
static const char *kind_names[NK] = {
    "none (not written by soft)", "polygon flat", "polygon gouraud", "polygon textured", "polygon textured gouraud",
    "line", "rectangle", "fill", "upload", "VRAM copy",
};

static PsxSoft soft;
static PsxRenderer soft_r;
static uint8_t owner[NPIX];         /* kind | 0x80 when semi-transparent */
static uint16_t snap[NPIX];

static void owned(int x0, int y0, int x1, int y1, int kind, int pre) {
    /* pre: snapshot the box; else mark what changed since */
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > PSXGPU_VRAM_W - 1) x1 = PSXGPU_VRAM_W - 1;
    if (y1 > PSXGPU_VRAM_H - 1) y1 = PSXGPU_VRAM_H - 1;
    for (int y = y0; y <= y1; y++) {
        uint16_t *v = &soft.vram[y * PSXGPU_VRAM_W];
        uint16_t *s = &snap[y * PSXGPU_VRAM_W];
        uint8_t *o = &owner[y * PSXGPU_VRAM_W];
        if (pre) {
            memcpy(&s[x0], &v[x0], (size_t)(x1 - x0 + 1) * 2);
        } else {
            for (int x = x0; x <= x1; x++)
                if (v[x] != s[x])
                    o[x] = (uint8_t)kind;
        }
    }
}

static void prim_box(const PsxPrim *p, int *x0, int *y0, int *x1, int *y1) {
    if (p->op >= 0x60 && p->op < 0x80) {
        *x0 = p->v[0].x, *y0 = p->v[0].y, *x1 = p->v[0].x + p->w, *y1 = p->v[0].y + p->h;
    } else {
        *x0 = *x1 = p->v[0].x, *y0 = *y1 = p->v[0].y;
        for (int i = 1; i < p->nverts; i++) {
            if (p->v[i].x < *x0) *x0 = p->v[i].x;
            if (p->v[i].x > *x1) *x1 = p->v[i].x;
            if (p->v[i].y < *y0) *y0 = p->v[i].y;
            if (p->v[i].y > *y1) *y1 = p->v[i].y;
        }
    }
    if (*x0 < p->st.clip_x0) *x0 = p->st.clip_x0;
    if (*y0 < p->st.clip_y0) *y0 = p->st.clip_y0;
    if (*x1 > p->st.clip_x1) *x1 = p->st.clip_x1;
    if (*y1 > p->st.clip_y1) *y1 = p->st.clip_y1;
}

static int prim_kind(const PsxPrim *p, int base) {
    int k = base;
    if (base == K_FLAT) {
        if (p->flags & PSXPRIM_TEXTURED)
            k = (p->flags & PSXPRIM_SHADED) ? K_TEX_GOURAUD : K_TEX;
        else if (p->flags & PSXPRIM_SHADED)
            k = K_GOURAUD;
    }
    return k | ((p->flags & PSXPRIM_SEMI) ? 0x80 : 0);
}

#define OWN_PRIM(call, base) \
    int x0, y0, x1, y1; \
    prim_box(p, &x0, &y0, &x1, &y1); \
    if (x0 > x1 || y0 > y1) { call; return; } \
    owned(x0, y0, x1, y1, 0, 1); \
    call; \
    owned(x0, y0, x1, y1, prim_kind(p, base), 0)

static void o_polygon(void *c, const PsxPrim *p) { OWN_PRIM(soft_r.polygon(c, p), K_FLAT); }
static void o_line(void *c, const PsxPrim *p) { OWN_PRIM(soft_r.line(c, p), K_LINE); }
static void o_rect(void *c, const PsxPrim *p) { OWN_PRIM(soft_r.rect(c, p), K_RECT); }
static void own_rect(int x, int y, int w, int h, int kind) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            owner[((y + j) & 511) * PSXGPU_VRAM_W + ((x + i) & 1023)] = (uint8_t)kind;
}
static void o_fill(void *c, int x, int y, int w, int h, uint16_t v) {
    soft_r.fill(c, x, y, w, h, v);
    own_rect(x, y, w, h, K_FILL);
}
static void o_write(void *c, int x, int y, int w, int h, const uint16_t *d, uint16_t ms, uint16_t mc) {
    soft_r.vram_write(c, x, y, w, h, d, ms, mc);
    own_rect(x, y, w, h, K_UPLOAD);
}
static void o_copy(void *c, int sx, int sy, int dx, int dy, int w, int h, uint16_t ms, uint16_t mc) {
    soft_r.vram_copy(c, sx, sy, dx, dy, w, h, ms, mc);
    own_rect(dx, dy, w, h, K_COPY);
}

/* ------------------------------------------------------------------ */
/* both renderers behind one front end: every command to each */

static PsxRenderer gl_r, ow_r;
static uint16_t *gl_read_buf;
/* GLR_PROBE=F,X,Y (debugging): in frame F, the pixel after each command, both renderers */
static int probe_f = -1, probe_x, probe_y, probe_on;
static void probe(const char *what) {
    if (!probe_on)
        return;
    uint16_t g;
    gl_r.vram_read(gl_r.ctx, probe_x, probe_y, 1, 1, &g);
    printf("  probe %s: soft %04X gl %04X\n", what, *psxsoft_vram_at(&soft, probe_x, probe_y), g);
}
static void t_polygon(void *c, const PsxPrim *p) {
    (void)c;
    ow_r.polygon(ow_r.ctx, p);
    gl_r.polygon(gl_r.ctx, p);
    probe("polygon");
}
static void t_line(void *c, const PsxPrim *p) { (void)c; ow_r.line(ow_r.ctx, p); gl_r.line(gl_r.ctx, p); probe("line"); }
static void t_rect(void *c, const PsxPrim *p) { (void)c; ow_r.rect(ow_r.ctx, p); gl_r.rect(gl_r.ctx, p); probe("rect"); }
static void t_fill(void *c, int x, int y, int w, int h, uint16_t v) {
    (void)c;
    ow_r.fill(ow_r.ctx, x, y, w, h, v);
    gl_r.fill(gl_r.ctx, x, y, w, h, v);
    if (probe_on)
        printf("  fill %d,%d %dx%d %04X\n", x, y, w, h, v);
    probe("fill");
}
static void t_write(void *c, int x, int y, int w, int h, const uint16_t *d, uint16_t ms, uint16_t mc) {
    (void)c;
    ow_r.vram_write(ow_r.ctx, x, y, w, h, d, ms, mc);
    gl_r.vram_write(gl_r.ctx, x, y, w, h, d, ms, mc);
    if (probe_on)
        printf("  upload %d,%d %dx%d\n", x, y, w, h);
    probe("upload");
}
static unsigned long long read_words, read_diffs;
/* GPUREAD's data from the GL renderer, checked against the software one's */
static void t_read(void *c, int x, int y, int w, int h, uint16_t *o) {
    (void)c;
    soft_r.vram_read(&soft, x, y, w, h, o);
    gl_read_buf = realloc(gl_read_buf, (size_t)w * h * 2);
    gl_r.vram_read(gl_r.ctx, x, y, w, h, gl_read_buf);
    for (int i = 0; i < w * h; i++) {
        read_words++;
        if (gl_read_buf[i] != o[i])
            read_diffs++;
    }
    memcpy(o, gl_read_buf, (size_t)w * h * 2);
}
static void t_copy(void *c, int sx, int sy, int dx, int dy, int w, int h, uint16_t ms, uint16_t mc) {
    (void)c;
    ow_r.vram_copy(ow_r.ctx, sx, sy, dx, dy, w, h, ms, mc);
    gl_r.vram_copy(gl_r.ctx, sx, sy, dx, dy, w, h, ms, mc);
    probe("copy");
}
static void t_display(void *c, const PsxDisplay *d) {
    (void)c;
    soft_r.display(&soft, d);
    gl_r.display(gl_r.ctx, d);
}

/* ------------------------------------------------------------------ */

static void write_ppm_vram(const char *dir, unsigned frame, const char *what, const uint16_t *v, const uint16_t *other) {
    char path[4096];
    snprintf(path, sizeof path, "%s/%u.%s.ppm", dir, frame, what);
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "gl_replay: %s: %s\n", path, strerror(errno));
        return;
    }
    fprintf(f, "P6\n%d %d\n255\n", PSXGPU_VRAM_W, PSXGPU_VRAM_H);
    for (int i = 0; i < NPIX; i++) {
        uint8_t px[3];
        if (other) {
            uint8_t d = v[i] != other[i] ? 255 : 0;
            px[0] = px[1] = px[2] = d;
            if (d && (v[i] & 0x7FFF) == (other[i] & 0x7FFF))
                px[1] = px[2] = 0;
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

static void write_ppm_rgba(const char *path, const uint32_t *rgba, int w, int h) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "gl_replay: %s: %s\n", path, strerror(errno));
        return;
    }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++)
        fwrite(&rgba[i], 3, 1, f);
    fclose(f);
}

static void usage(void) {
    fprintf(stderr, "usage: gl_replay [--scale N] [--msaa N] [--no-dither|--dither] [--es] [--no-resync] "
                    "[--frames A-B] [--shots DIR --shot-frames F,...] [--dump DIR] [--max-dumps N] [--limit N] "
                    "[-v] LOG\n");
    exit(2);
}

static int in_list(const char *list, unsigned f) {
    if (!list)
        return 0;
    for (const char *s = list; *s;) {
        char *e;
        unsigned long v = strtoul(s, &e, 10);
        if (e == s)
            return 0;
        if (v == f)
            return 1;
        s = *e ? e + 1 : e;
    }
    return 0;
}

int main(int argc, char **argv) {
    PsxGlOptions o = {1, 0, -1};
    int es = 0, resync = 1, verbose = 0, max_dumps = 10;
    unsigned f_lo = 0, f_hi = ~0u;
    long long limit = -1;
    const char *path = NULL, *dump = NULL, *shots = NULL, *shot_frames = NULL;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--scale") && i + 1 < argc)
            o.scale = atoi(argv[++i]);
        else if (!strcmp(a, "--msaa") && i + 1 < argc)
            o.msaa = atoi(argv[++i]);
        else if (!strcmp(a, "--no-dither"))
            o.dither = 0;
        else if (!strcmp(a, "--dither"))
            o.dither = 1;
        else if (!strcmp(a, "--es"))
            es = 1;
        else if (!strcmp(a, "--no-resync"))
            resync = 0;
        else if (!strcmp(a, "--frames") && i + 1 < argc)
            sscanf(argv[++i], "%u-%u", &f_lo, &f_hi);
        else if (!strcmp(a, "--shots") && i + 1 < argc)
            shots = argv[++i];
        else if (!strcmp(a, "--shot-frames") && i + 1 < argc)
            shot_frames = argv[++i];
        else if (!strcmp(a, "--dump") && i + 1 < argc)
            dump = argv[++i];
        else if (!strcmp(a, "--max-dumps") && i + 1 < argc)
            max_dumps = atoi(argv[++i]);
        else if (!strcmp(a, "--limit") && i + 1 < argc)
            limit = atoll(argv[++i]);
        else if (!strcmp(a, "-v"))
            verbose = 1;
        else if (!path && a[0] != '-')
            path = a;
        else
            usage();
    }
    if (!path)
        usage();
    if (getenv("GLR_PROBE"))
        sscanf(getenv("GLR_PROBE"), "%d,%d,%d", &probe_f, &probe_x, &probe_y);
    in = fopen(path, "rb");
    if (!in) {
        fprintf(stderr, "gl_replay: %s: %s\n", path, strerror(errno));
        return 2;
    }

    /* an offscreen context: SDL's offscreen driver (EGL) */
    SDL_setenv("SDL_VIDEODRIVER", "offscreen", 1);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "gl_replay: SDL: %s\n", SDL_GetError());
        return 2;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, es ? 0 : 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, es ? SDL_GL_CONTEXT_PROFILE_ES : SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_Window *win = SDL_CreateWindow("gl_replay", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    SDL_GLContext ctx = win ? SDL_GL_CreateContext(win) : NULL;
    if (!ctx) {
        fprintf(stderr, "gl_replay: no OpenGL%s context: %s\n", es ? " ES 3.0" : " 3.3", SDL_GetError());
        return 2;
    }
    SDL_GL_MakeCurrent(win, ctx);
    printf("gl_replay: %s, %s, %s\n", (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION),
           (const char *)glGetString(GL_SHADING_LANGUAGE_VERSION));
    PsxGl *gl = psxgl_create(&o);
    if (!gl)
        return 2;
    printf("gl_replay: scale %d (at most %d), msaa %d, dithering %s\n", psxgl_scale(gl), psxgl_max_scale(gl), o.msaa,
           o.dither < 0 ? "at scale 1" : o.dither ? "on" : "off");

    psxsoft_init(&soft);
    soft_r = psxsoft_renderer(&soft);
    ow_r = soft_r;
    ow_r.polygon = o_polygon, ow_r.line = o_line, ow_r.rect = o_rect, ow_r.fill = o_fill;
    ow_r.vram_write = o_write, ow_r.vram_copy = o_copy;
    gl_r = psxgl_renderer(gl);
    PsxRenderer tee = {NULL, t_polygon, t_line, t_rect, t_fill, t_write, t_read, t_copy, t_display};

    static uint16_t ref[NPIX], glv[NPIX];
    PsxGpu gpu;
    psxgpu_init(&gpu, &tee);

    unsigned frames = 0, exact = 0, dumps = 0, ranges = 0, worst_frame = 0;
    unsigned long long diff_total = 0, worst = 0, by_kind[NK][2], by_mag[32], vs_emu = 0;
    memset(by_kind, 0, sizeof by_kind);
    memset(by_mag, 0, sizeof by_mag);
    int kind, in_range = 0;
    uint32_t n;
    clock_t t0 = clock();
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
            for (uint32_t i = 0; i < n && in_range; i++)
                psxgpu_read(&gpu);
            break;
        case 3: {
            unsigned frame = buf[0];
            expect_vram(ref);
            int counted = frame >= f_lo && frame <= f_hi;
            if (counted) {
                gl_r.vram_read(gl, 0, 0, PSXGPU_VRAM_W, PSXGPU_VRAM_H, glv);
                unsigned long long diff = 0;
                for (int i = 0; i < NPIX; i++) {
                    if (glv[i] != ref[i])
                        vs_emu++;
                    if (glv[i] == soft.vram[i])
                        continue;
                    diff++;
                    if (verbose && diff <= 3)
                        printf("  frame %u (%d,%d): soft %04X gl %04X emu %04X\n", frame, i % PSXGPU_VRAM_W,
                               i / PSXGPU_VRAM_W, soft.vram[i], glv[i], ref[i]);
                    int k = owner[i] & 0x7F, semi = owner[i] >> 7;
                    by_kind[k][semi]++;
                    int m = 0;
                    for (int c = 0; c < 3; c++) {
                        int d = ((glv[i] >> (5 * c)) & 31) - ((soft.vram[i] >> (5 * c)) & 31);
                        d = d < 0 ? -d : d;
                        m = d > m ? d : m;
                    }
                    by_mag[m]++;
                }
                frames++;
                diff_total += diff;
                if (!diff)
                    exact++;
                if (diff > worst)
                    worst = diff, worst_frame = frame;
                if (diff && verbose)
                    printf("frame %u: %llu pixels differ\n", frame, diff);
                if (diff && dump && dumps < (unsigned)max_dumps) {
                    write_ppm_vram(dump, frame, "soft", soft.vram, NULL);
                    write_ppm_vram(dump, frame, "gl", glv, NULL);
                    write_ppm_vram(dump, frame, "diff", glv, soft.vram);
                    dumps++;
                }
                if (shots && in_list(shot_frames, frame)) {
                    int w, h;
                    const uint32_t *px = psxgl_display_rgba(gl, &w, &h);
                    if (px) {
                        char p[4096];
                        snprintf(p, sizeof p, "%s/%06u.gl.ppm", shots, frame);
                        write_ppm_rgba(p, px, w, h);
                        static uint32_t sp[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
                        int sw, sh;
                        if (psxsoft_display_rgba(&soft, sp, &sw, &sh)) {
                            snprintf(p, sizeof p, "%s/%06u.soft.ppm", shots, frame);
                            write_ppm_rgba(p, sp, sw, sh);
                        }
                    }
                }
            }
            memset(owner, 0, sizeof owner);
            probe_on = (int)frame + 1 == probe_f;
            if (resync) {
                memcpy(soft.vram, ref, sizeof ref);
                gl_r.vram_write(gl, 0, 0, PSXGPU_VRAM_W, PSXGPU_VRAM_H, ref, 0, 0);
            }
            break;
        }
        case 5: {
            if (n != 13) {
                fprintf(stderr, "gl_replay: bad range record\n");
                return 2;
            }
            uint32_t st[13];
            memcpy(st, buf, sizeof st);
            expect_vram(ref);
            psxgpu_free(&gpu);
            psxgpu_init(&gpu, &tee);
            memcpy(soft.vram, ref, sizeof ref);
            gl_r.vram_write(gl, 0, 0, PSXGPU_VRAM_W, PSXGPU_VRAM_H, ref, 0, 0);
            for (int i = 0; i < 6; i++)
                psxgpu_gp0(&gpu, (uint32_t)(0xE1 + i) << 24 | (st[1 + i] & 0xFFFFFF));
            for (int i = 0; i < 6; i++)
                psxgpu_gp1(&gpu, (uint32_t)(3 + i) << 24 | (st[7 + i] & 0xFFFFFF));
            in_range = 1;
            ranges++;
            break;
        }
        case 4:
            apply_vram(ref, buf, n);
            break;
        default:
            fprintf(stderr, "gl_replay: unknown record %d\n", kind);
            return 2;
        }
    }
    double secs = (double)(clock() - t0) / CLOCKS_PER_SEC;
    GLenum e = glGetError();
    const PsxGlStats *s = psxgl_stats(gl);
    printf("%u ranges, %u frames compared: %u exact, %llu pixels differ in all (%.4f%% of the frames' VRAM; "
           "the worst frame %u, %llu)\n",
           ranges, frames, exact, diff_total, frames ? 100.0 * diff_total / ((double)frames * NPIX) : 0.0,
           worst_frame, worst);
    printf("  GL's VRAM against the emulator's: %llu pixels differ; GPUREAD %llu words, %llu differ\n", vs_emu,
           read_words, read_diffs);
    if (diff_total) {
        printf("  by what wrote them in the software renderer (opaque / semi-transparent):\n");
        for (int k = 0; k < NK; k++)
            if (by_kind[k][0] || by_kind[k][1])
                printf("    %-28s %10llu %10llu\n", kind_names[k], by_kind[k][0], by_kind[k][1]);
        printf("  by the largest 5-bit component difference:");
        for (int m = 0; m < 32; m++)
            if (by_mag[m])
                printf(" %d:%llu", m, by_mag[m]);
        printf("\n");
    }
    printf("  GL: %llu primitives, %llu triangles, %llu batches, %llu draws; blocks brought down %llu (%llu times);"
           " flushes: overlap %llu, state %llu, texture %llu, VRAM %llu, full %llu; %.1f s of CPU\n",
           (unsigned long long)s->prims, (unsigned long long)s->tris, (unsigned long long)s->batches,
           (unsigned long long)s->draws, (unsigned long long)s->sync_blocks, (unsigned long long)s->sync_events,
           (unsigned long long)s->flush_overlap, (unsigned long long)s->flush_state,
           (unsigned long long)s->flush_texture, (unsigned long long)s->flush_vram, (unsigned long long)s->flush_full,
           secs);
    if (e != GL_NO_ERROR)
        printf("  GL error 0x%x\n", e);
    psxgpu_free(&gpu);
    psxgl_destroy(gl);
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    fclose(in);
    if (read_diffs || e != GL_NO_ERROR)
        return 1;
    return limit >= 0 && diff_total > (unsigned long long)limit ? 1 : 0;
}
