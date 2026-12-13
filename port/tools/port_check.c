/* FutureTankSR: the port's run against an emulator's, frame by frame.
 *
 *   port_check [options] EMU.log PORT.log
 *
 * Both logs are recordings of what the GPU was fed, in the format of
 * tools/src/psx_run.c's $PSX_RUN_GPULOG: the emulator's (psx_run running
 * the original disc in PCSX-ReARMed) and the port's (futuretanksr
 * --gpulog, port/gpu/libgpu.c's recorder).  Each frame ends with VRAM, so
 * each frame's picture is known: the display area (GP1(05)) at the size
 * GP1(06)-(08) give it, 15-bit or 24-bit, read from that VRAM.
 *
 * For each frame, in step: the picture (its hash, 0 when the display is
 * off), then all of VRAM.  The first frame whose picture differs is
 * reported with what differs: the pixels (count, bounding box) of the
 * picture and of VRAM, and the frame's GPU input on each side (commands
 * by kind).  The report goes on to say how many frames matched in all.
 *
 *   --frames A-B     compare frames A to B only (default: all both have)
 *   --dump DIR       at the first differing frame (or --at F): the two
 *                    pictures and VRAMs as PPM, and each side's GP0
 *                    commands, one a line (DIR/<frame>.{emu,port}.gp0,
 *                    without the bits the GPU doesn't read),
 *                    to diff; the frame before's too
 *   --at F           dump frame F instead of the first that differs
 *   --offset K       the port's frame F against the emulator's F + K (frame
 *                    numbers are the port's)
 *   --align          the frames' pictures matched across the two runs
 *                    instead: for each stretch of the port's frames, the
 *                    emulator's frame showing the same picture (the
 *                    offset between the two runs), and the stretches
 *                    that match nowhere
 *   --vram           a frame differs when VRAM does, not only the picture
 *   --list N         list the first N differing frames, not only the first
 *   --exceptions F   the pixels the emulator is known to draw wrong (a file
 *                    of lines "FRAME X,Y HASH": the VRAM pixel X,Y drawn in
 *                    FRAME, the hash of the emulator's and the port's value
 *                    there, pixel_pair_hash; # starts a comment).  Each
 *                    holds from its frame for as long as both sides keep
 *                    those values; a frame whose only differences are such
 *                    pixels counts as the same (reported apart).  Written
 *                    by tools/src/gpu_oracle.c --exceptions where Mednafen's
 *                    GPU draws the pixel as the port (docs/PORT.md); may be
 *                    given more than once (a script's timing exceptions,
 *                    port/tools/emu_exceptions/<script>.timing.txt)
 *   --emit-exceptions
 *                    print, for the frames compared, an exception line for
 *                    each VRAM pixel that differs and isn't excused yet,
 *                    instead of comparing (for a .timing.txt, by hand)
 *   -q               only the summary
 *
 * Exit status: 0 when every compared frame matched, 1 otherwise, 2 on a
 * bad log.  docs/PORT.md, "Checking the port against the emulator".
 */
#include <errno.h>
#include <sys/stat.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir(path, mode) _mkdir(path)
#endif

#include "../gpu/gpu.h"

#define NPIX (PSXGPU_VRAM_W * PSXGPU_VRAM_H)

typedef struct Frame {
    uint32_t number;
    uint64_t picture;      /* hash of the displayed picture, 0 if the display is off */
    uint64_t vram_hash;
    int w, h, rgb24, x, y; /* the picture */
    uint32_t *gp0;         /* the frame's GP0 words */
    size_t gp0_n, gp0_cap;
    uint32_t gp1_n, reads;
} Frame;

typedef struct Log {
    const char *path;
    FILE *f;
    uint32_t *buf;
    size_t cap;
    uint16_t vram[NPIX];
    uint16_t prev_vram[NPIX]; /* the frame before's */
    PsxGpu gpu;               /* the display registers (GP1) */
    int started;
    Frame fr;
} Log;

static void die(const char *fmt, const char *arg) {
    fprintf(stderr, "port_check: ");
    fprintf(stderr, fmt, arg);
    fputc('\n', stderr);
    exit(2);
}

static int next_record(Log *l, int *kind, uint32_t *n) {
    uint32_t head;
    if (fread(&head, 4, 1, l->f) != 1)
        return 0;
    *kind = (int) (head >> 24);
    *n = head & 0xFFFFFF;
    if (*n > l->cap) {
        l->cap = *n;
        l->buf = realloc(l->buf, l->cap * 4);
        if (!l->buf)
            die("out of memory%s", "");
    }
    if (*n && fread(l->buf, 4, *n, l->f) != *n)
        die("%s: truncated", l->path);
    return 1;
}

static void apply_vram(Log *l, uint32_t n) {
    const uint32_t *w = l->buf;
    size_t pos = 0;
    for (uint32_t i = 0; i + 2 <= n;) {
        pos += w[i];
        uint32_t count = w[i + 1];
        i += 2;
        for (uint32_t k = 0; k < count; k++) {
            if (pos >= NPIX)
                die("%s: bad VRAM record", l->path);
            l->vram[pos++] = (uint16_t) (w[i + k / 2] >> (16 * (k & 1)));
        }
        i += (count + 1) / 2;
    }
}

static void expect_vram(Log *l) {
    int kind;
    uint32_t n;
    if (!next_record(l, &kind, &n) || kind != 4)
        die("%s: VRAM record expected", l->path);
    apply_vram(l, n);
}

static uint64_t fnv(uint64_t h, const void *p, size_t n) {
    const uint8_t *b = p;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 0x100000001B3ull;
    return h;
}

/* the displayed picture: its geometry and hash */
static void picture(Log *l, Frame *f) {
    const PsxDisplay *d = &l->gpu.disp;
    psxgpu_display_size(d, &f->w, &f->h);
    f->rgb24 = (d->mode & 0x10) != 0;
    f->x = d->x, f->y = d->y;
    if (d->off || f->w <= 0 || f->h <= 0) {
        f->picture = 0;
        return;
    }
    uint64_t h = 0xCBF29CE484222325ull;
    int words = f->rgb24 ? (f->w * 3 + 1) / 2 : f->w;
    for (int y = 0; y < f->h; y++)
        for (int x = 0; x < words; x++) {
            uint16_t px = l->vram[((d->y + y) & 511) * PSXGPU_VRAM_W + ((d->x + x) & 1023)];
            if (!f->rgb24)
                px &= 0x7FFF;
            h = fnv(h, &px, 2);
        }
    h = fnv(h, &f->w, sizeof f->w);
    f->picture = h ? h : 1;
}

/* the next frame of a log: 1, or 0 at its end */
static int next_frame(Log *l) {
    int kind;
    uint32_t n;
    Frame *f = &l->fr;
    f->gp0_n = 0;
    f->gp1_n = f->reads = 0;
    while (next_record(l, &kind, &n)) {
        switch (kind) {
        case 0:
            if (f->gp0_n + n > f->gp0_cap) {
                f->gp0_cap = (f->gp0_n + n) * 2;
                f->gp0 = realloc(f->gp0, f->gp0_cap * 4);
                if (!f->gp0)
                    die("out of memory%s", "");
            }
            memcpy(f->gp0 + f->gp0_n, l->buf, n * 4);
            f->gp0_n += n;
            break;
        case 1:
            psxgpu_gp1(&l->gpu, l->buf[0]);
            f->gp1_n++;
            break;
        case 2:
            f->reads += n;
            break;
        case 3:
            f->number = l->buf[0];
            memcpy(l->prev_vram, l->vram, sizeof l->vram);
            expect_vram(l);
            picture(l, f);
            f->vram_hash = fnv(0xCBF29CE484222325ull, l->vram, sizeof l->vram);
            return 1;
        case 4:
            apply_vram(l, n);
            break;
        case 5: {
            if (n != 13)
                die("%s: bad range record", l->path);
            uint32_t st[13];
            memcpy(st, l->buf, sizeof st);
            if (l->started)
                die("%s: more than one range (record the whole run)", l->path);
            l->started = 1;
            expect_vram(l);
            for (int i = 0; i < 6; i++)
                psxgpu_gp1(&l->gpu, (uint32_t) (3 + i) << 24 | (st[7 + i] & 0xFFFFFF));
            break;
        }
        default:
            die("%s: unknown record", l->path);
        }
    }
    return 0;
}

static void open_log(Log *l, const char *path) {
    static const PsxRenderer none;
    l->path = path;
    l->f = fopen(path, "rb");
    if (!l->f)
        die("%s: can't open it", path);
    psxgpu_init(&l->gpu, &none);
}

/* ---- --exceptions ---- */

typedef struct Exception {
    uint32_t frame, hash;
    int x, y;
    size_t seq; /* (the order read: a stable sort of several files) */
} Exception;

static Exception *exc;
static size_t exc_n, exc_next, exc_used;
static uint32_t excused[NPIX]; /* the hash a pixel's difference is excused for, 0 none */
static uint8_t exc_hit[NPIX];  /* (an entry's pixel matched since it was set) */

/* FNV-1a (32 bits) of the emulator's and the port's pixel (tools/src/gpu_oracle.c's) */
static uint32_t pixel_pair_hash(uint16_t emu, uint16_t port) {
    uint8_t b[4] = {(uint8_t) emu, (uint8_t) (emu >> 8), (uint8_t) port, (uint8_t) (port >> 8)};
    uint32_t h = 0x811C9DC5u;
    for (int i = 0; i < 4; i++)
        h = (h ^ b[i]) * 0x01000193u;
    return h ? h : 1;
}

static void load_exceptions(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f)
        die("%s: can't open it", path);
    char line[256];
    size_t cap = 0;
    while (fgets(line, sizeof line, f)) {
        Exception e;
        char *hash = strchr(line, '#');
        if (hash)
            *hash = 0;
        if (strspn(line, " \t\r\n") == strlen(line))
            continue;
        if (sscanf(line, "%u %d,%d %x", &e.frame, &e.x, &e.y, &e.hash) != 4 || e.x < 0 ||
            e.x >= PSXGPU_VRAM_W || e.y < 0 || e.y >= PSXGPU_VRAM_H)
            die("%s: a bad line", path);
        if (exc_n == cap) {
            cap = cap ? cap * 2 : 256;
            exc = realloc(exc, cap * sizeof *exc);
            if (!exc)
                die("out of memory%s", "");
        }
        e.seq = exc_n;
        exc[exc_n++] = e;
    }
    fclose(f);
}

static int exc_cmp(const void *a, const void *b) {
    const Exception *x = a, *y = b;
    return x->frame < y->frame ? -1 : x->frame > y->frame ? 1 : x->seq < y->seq ? -1 : x->seq > y->seq;
}

/* the entries of frames up to fn take effect */
static void exceptions_to(uint32_t fn) {
    for (; exc_next < exc_n && exc[exc_next].frame <= fn; exc_next++) {
        size_t i = (size_t) exc[exc_next].y * PSXGPU_VRAM_W + exc[exc_next].x;
        excused[i] = exc[exc_next].hash;
        exc_hit[i] = 0;
    }
}

/* whether every pixel of the rectangle that differs is excused; *n counts them */
static int all_excused(const Log *a, const Log *b, int x0, int y0, int w, int h, unsigned long *n) {
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            size_t i = (size_t) ((y0 + y) & 511) * PSXGPU_VRAM_W + ((x0 + x) & 1023);
            if (a->vram[i] == b->vram[i])
                continue;
            if (!excused[i] || excused[i] != pixel_pair_hash(a->vram[i], b->vram[i]))
                return 0;
            if (!exc_hit[i])
                exc_hit[i] = 1, exc_used++;
            (*n)++;
        }
    return 1;
}

/* ---- GP0 commands, one a line ---- */

/* the words of the command starting with w, 0 for a polyline (to its
   terminator), -1 for a CPU-to-VRAM transfer (3 + its data) */
static int cmd_len(uint32_t w) {
    uint32_t op = w >> 24;
    if (op >= 0x20 && op < 0x40) {
        int verts = (op & 8) ? 4 : 3;
        int per = 1 + ((op & 4) ? 1 : 0) + ((op & 0x10) ? 1 : 0);
        return 1 + verts * per - ((op & 0x10) ? 1 : 0);
    }
    if (op >= 0x40 && op < 0x60)
        return (op & 8) ? 0 : ((op & 0x10) ? 4 : 3);
    if (op >= 0x60 && op < 0x80)
        return 2 + (((op >> 3) & 3) == 0) + ((op & 4) ? 1 : 0);
    if (op >= 0x80 && op < 0xA0)
        return 4;
    if (op >= 0xA0 && op < 0xC0)
        return -1;
    if (op >= 0xC0 && op < 0xE0)
        return 3;
    if (op == 0x02)
        return 3;
    return 1;
}

/* the bits of word k of a command (op its first word's top byte) the GPU
   reads: the top byte of a gouraud polygon's or line's later colours, and
   the top half of a textured polygon's third and fourth texture coordinates,
   aren't (the game leaves what was there before in them) */
static uint32_t cmd_mask(uint32_t op, int k) {
    if (op >= 0x20 && op < 0x40 && k > 0) {
        int per = 1 + ((op & 4) ? 1 : 0) + ((op & 0x10) ? 1 : 0);
        int g = (op & 0x10) != 0; /* gouraud: each vertex its colour first, the first's in word 0 */
        int v = (k - !g) / per, part = (k - !g) % per;
        if ((op & 0x10) && part == 0)
            return 0x00FFFFFF;
        if ((op & 4) && part == per - 1 && v >= 2)
            return 0x0000FFFF;
    }
    if (op >= 0x40 && op < 0x60 && (op & 0x10) && k > 0 && k % 2 == 0)
        return 0x00FFFFFF;
    return 0xFFFFFFFF;
}

static void write_cmds(const char *path, const Frame *f) {
    FILE *o = fopen(path, "w");
    if (!o) {
        fprintf(stderr, "port_check: %s: %s\n", path, strerror(errno));
        return;
    }
    for (size_t i = 0; i < f->gp0_n;) {
        uint32_t w = f->gp0[i];
        int n = cmd_len(w);
        if (n == -1) {
            uint32_t wh = i + 2 < f->gp0_n ? f->gp0[i + 2] : 0;
            size_t data = ((size_t) (wh & 0xFFFF) * (wh >> 16) + 1) / 2;
            uint64_t h = 0xCBF29CE484222325ull;
            size_t avail = f->gp0_n - (i + 3 < f->gp0_n ? i + 3 : f->gp0_n);
            if (data > avail)
                data = avail;
            if (i + 3 <= f->gp0_n)
                h = fnv(h, f->gp0 + i + 3, data * 4);
            fprintf(o, "%08X %08X %08X  data %zu words %016llx\n", w, i + 1 < f->gp0_n ? f->gp0[i + 1] : 0, wh,
                    data, (unsigned long long) h);
            i += 3 + data;
            continue;
        }
        if (n == 0) { /* a polyline: to the 0x5xxx5xxx terminator */
            size_t j = i + 1;
            while (j < f->gp0_n && (f->gp0[j] & 0xF000F000) != 0x50005000)
                j++;
            n = (int) (j + 1 - i);
        }
        for (int k = 0; k < n && i + k < f->gp0_n; k++)
            fprintf(o, "%s%08X", k ? " " : "", f->gp0[i + k] & cmd_mask(w >> 24, k));
        fputc('\n', o);
        i += (size_t) n;
    }
    fclose(o);
}

static void write_ppm(const char *path, const uint16_t *vram, int x0, int y0, int w, int h, int rgb24) {
    FILE *o = fopen(path, "wb");
    if (!o) {
        fprintf(stderr, "port_check: %s: %s\n", path, strerror(errno));
        return;
    }
    fprintf(o, "P6\n%d %d\n255\n", w, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint8_t px[3];
            const uint16_t *row = vram + ((y0 + y) & 511) * PSXGPU_VRAM_W;
            if (rgb24) {
                const uint8_t *b = (const uint8_t *) row;
                int bx = (x0 * 2 + x * 3);
                for (int k = 0; k < 3; k++)
                    px[k] = b[(bx + k) % (PSXGPU_VRAM_W * 2)];
            } else {
                uint16_t v = row[(x0 + x) & 1023];
                for (int k = 0; k < 3; k++) {
                    int c = (v >> (5 * k)) & 31;
                    px[k] = (uint8_t) (c << 3 | c >> 2);
                }
            }
            fwrite(px, 3, 1, o);
        }
    fclose(o);
}

static void dump(const char *dir, Log *l, const char *who) {
    char path[4096];
    const Frame *f = &l->fr;
    snprintf(path, sizeof path, "%s/%u.%s.gp0", dir, f->number, who);
    write_cmds(path, f);
    snprintf(path, sizeof path, "%s/%u.%s.ppm", dir, f->number, who);
    write_ppm(path, l->vram, f->x, f->y, f->w > 0 ? f->w : 1, f->h > 0 ? f->h : 1, f->rgb24);
    snprintf(path, sizeof path, "%s/%u.%s.vram.ppm", dir, f->number, who);
    write_ppm(path, l->vram, 0, 0, PSXGPU_VRAM_W, PSXGPU_VRAM_H, 0);
}

/* what the frame's GP0 words are: commands by kind */
static void census(const Frame *f, const char *who) {
    unsigned long polys = 0, lines = 0, rects = 0, fills = 0, uploads = 0, env = 0, other = 0;
    for (size_t i = 0; i < f->gp0_n;) {
        uint32_t w = f->gp0[i], op = w >> 24;
        int n = cmd_len(w);
        if (n == -1) {
            uint32_t wh = i + 2 < f->gp0_n ? f->gp0[i + 2] : 0;
            n = 3 + (int) (((size_t) (wh & 0xFFFF) * (wh >> 16) + 1) / 2);
            uploads++;
        } else if (n == 0) {
            size_t j = i + 1;
            while (j < f->gp0_n && (f->gp0[j] & 0xF000F000) != 0x50005000)
                j++;
            n = (int) (j + 1 - i);
            lines++;
        } else if (op >= 0x20 && op < 0x40)
            polys++;
        else if (op >= 0x40 && op < 0x60)
            lines++;
        else if (op >= 0x60 && op < 0x80)
            rects++;
        else if (op == 0x02)
            fills++;
        else if (op >= 0xE1 && op <= 0xE6)
            env++;
        else
            other++;
        i += (size_t) n;
    }
    printf("    %-4s %zu GP0 words: %lu polygons, %lu lines, %lu rectangles, %lu fills, %lu uploads, %lu E1-E6, "
           "%lu other; %u GP1 words, %u read; picture %dx%d at %d,%d%s\n",
           who, f->gp0_n, polys, lines, rects, fills, uploads, env, other, f->gp1_n, f->reads, f->w, f->h, f->x, f->y,
           f->picture ? (f->rgb24 ? " 24-bit" : "") : " (display off)");
}

static void vram_diff(const Log *a, const Log *b, int x0, int y0, int w, int h, const char *what) {
    unsigned long n = 0;
    int bx0 = 1 << 20, by0 = 1 << 20, bx1 = -1, by1 = -1;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            size_t i = (size_t) ((y0 + y) & 511) * PSXGPU_VRAM_W + ((x0 + x) & 1023);
            if (a->vram[i] != b->vram[i]) {
                n++;
                bx0 = x < bx0 ? x : bx0, bx1 = x > bx1 ? x : bx1;
                by0 = y < by0 ? y : by0, by1 = y > by1 ? y : by1;
            }
        }
    if (n)
        printf("    %s: %lu pixels differ, in %d,%d-%d,%d\n", what, n, bx0, by0, bx1, by1);
    else
        printf("    %s: the same\n", what);
}

/* ---- --align ---- */

typedef struct Pic {
    uint64_t hash;
    uint32_t frame;
} Pic;

static int cmp_pic(const void *x, const void *y) {
    const Pic *a = x, *b = y;
    if (a->hash != b->hash)
        return a->hash < b->hash ? -1 : 1;
    return (a->frame > b->frame) - (a->frame < b->frame);
}

/* a stretch of the port's frames: the emulator's frames advancing with
   them (kind 1: an offset), held on one (2), or none showing the same (0) */
static void stretch(int kind, uint32_t a, uint32_t b, long ea, long eb) {
    if (kind == 1)
        printf("port %u-%u = emulator %ld-%ld (offset %+ld)\n", a, b, ea, eb, ea - (long) a);
    else if (kind == 2)
        printf("port %u-%u = emulator %ld, held\n", a, b, ea);
    else
        printf("port %u-%u: no emulator frame shows the same\n", a, b);
}

static int align(Log *emu, Log *port) {
    Pic *pics = NULL;
    size_t n = 0, cap = 0;
    while (next_frame(emu)) {
        if (n == cap) {
            cap = cap ? cap * 2 : 8192;
            pics = realloc(pics, cap * sizeof *pics);
        }
        pics[n].hash = emu->fr.picture;
        pics[n].frame = emu->fr.number;
        n++;
    }
    qsort(pics, n, sizeof *pics, cmp_pic);
    int kind = -1;
    uint32_t start = 0, last = 0, matched = 0, total = 0;
    long e_start = 0, e_last = 0, e_prev = 0;
    while (next_frame(port)) {
        uint64_t h = port->fr.picture;
        uint32_t pf = port->fr.number;
        total++;
        Pic key = {h, 0};
        size_t lo = 0, hi = n;
        while (lo < hi) {
            size_t mid = (lo + hi) / 2;
            if (cmp_pic(&pics[mid], &key) < 0)
                lo = mid + 1;
            else
                hi = mid;
        }
        /* the emulator's frame with this picture nearest the one after the
           last frame's match (a blank display matches nothing) */
        long e = -1;
        for (size_t i = lo; h && i < n && pics[i].hash == h; i++) {
            long c = pics[i].frame;
            if (e < 0 || labs(c - (e_prev + 1)) < labs(e - (e_prev + 1)))
                e = c;
        }
        if (e >= 0)
            matched++;
        if ((kind == 0 && e < 0) || (kind == 1 && e >= 0 && e == e_last + 1) || (kind == 2 && e >= 0 && e == e_last)) {
            last = pf;
            e_last = e;
        } else if (kind == 1 && start == last && e >= 0 && e == e_last) {
            kind = 2;
            last = pf;
        } else {
            if (kind >= 0)
                stretch(kind, start, last, e_start, e_last);
            kind = e < 0 ? 0 : 1;
            start = last = pf;
            e_start = e_last = e;
        }
        if (e >= 0)
            e_prev = e;
    }
    if (kind >= 0)
        stretch(kind, start, last, e_start, e_last);
    printf("%u of the port's %u frames show a picture the emulator showed\n", matched, total);
    return matched == total ? 0 : 1;
}

int main(int argc, char **argv) {
    const char *paths[2] = {NULL, NULL}, *dump_dir = NULL;
    unsigned from = 0, to = ~0u, at = 0, list = 1;
    long offset = 0;
    int do_align = 0, by_vram = 0, quiet = 0, np = 0, emit = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--frames") && i + 1 < argc) {
            if (sscanf(argv[++i], "%u-%u", &from, &to) == 1)
                to = from;
        } else if (!strcmp(argv[i], "--dump") && i + 1 < argc) {
            dump_dir = argv[++i];
            mkdir(dump_dir, 0777);
        } else if (!strcmp(argv[i], "--at") && i + 1 < argc)
            at = (unsigned) atoi(argv[++i]);
        else if (!strcmp(argv[i], "--list") && i + 1 < argc)
            list = (unsigned) atoi(argv[++i]);
        else if (!strcmp(argv[i], "--offset") && i + 1 < argc)
            offset = atol(argv[++i]);
        else if (!strcmp(argv[i], "--align"))
            do_align = 1;
        else if (!strcmp(argv[i], "--vram"))
            by_vram = 1;
        else if (!strcmp(argv[i], "--exceptions") && i + 1 < argc)
            load_exceptions(argv[++i]);
        else if (!strcmp(argv[i], "--emit-exceptions"))
            emit = 1;
        else if (!strcmp(argv[i], "-q"))
            quiet = 1;
        else if (argv[i][0] != '-' && np < 2)
            paths[np++] = argv[i];
        else {
            fprintf(stderr, "usage: port_check [--frames A-B] [--dump DIR] [--at F] [--align] [--vram] [--list N] "
                            "[--exceptions FILE]... [--emit-exceptions] [-q] EMU.log PORT.log\n");
            return 2;
        }
    }
    if (np != 2) {
        fprintf(stderr, "usage: port_check [options] EMU.log PORT.log\n");
        return 2;
    }
    if (exc_n)
        qsort(exc, exc_n, sizeof *exc, exc_cmp);
    static Log emu, port;
    open_log(&emu, paths[0]);
    open_log(&port, paths[1]);
    if (do_align)
        return align(&emu, &port);

    unsigned frames = 0, same_pic = 0, same_vram = 0, listed = 0, first = 0, exc_pic = 0, exc_vram = 0;
    unsigned long exc_pixels = 0;
    int run = 1;
    for (long k = 0; k < labs(offset); k++)
        if (!next_frame(offset > 0 ? &emu : &port))
            break;
    for (;;) {
        int ea = next_frame(&emu), pa = next_frame(&port);
        if (!ea || !pa)
            break;
        if ((long) emu.fr.number != (long) port.fr.number + offset)
            die("the logs' frames are out of step (%s)", "a range that doesn't start at frame 1?");
        unsigned fn = port.fr.number;
        if (fn < from)
            continue;
        if (fn > to)
            break;
        frames++;
        exceptions_to(fn);
        if (emit) {
            for (size_t i = 0; i < NPIX; i++) {
                uint32_t h;
                if (emu.vram[i] == port.vram[i] || excused[i] == (h = pixel_pair_hash(emu.vram[i], port.vram[i])))
                    continue;
                excused[i] = h;
                printf("%u %zu,%zu %08X\n", fn, i % PSXGPU_VRAM_W, i / PSXGPU_VRAM_W, h);
            }
            continue;
        }
        int pic_ok = emu.fr.picture == port.fr.picture;
        int vram_ok = emu.fr.vram_hash == port.fr.vram_hash && !memcmp(emu.vram, port.vram, sizeof emu.vram);
        if (exc_n) { /* differences the emulator is known for */
            unsigned long n = 0;
            if (!pic_ok && emu.fr.picture && port.fr.picture && emu.fr.w == port.fr.w && emu.fr.h == port.fr.h &&
                emu.fr.x == port.fr.x && emu.fr.y == port.fr.y && !emu.fr.rgb24 && !port.fr.rgb24 &&
                all_excused(&emu, &port, emu.fr.x, emu.fr.y, emu.fr.w, emu.fr.h, &n))
                pic_ok = 1, exc_pic++, exc_pixels += n;
            n = 0;
            if (!vram_ok && all_excused(&emu, &port, 0, 0, PSXGPU_VRAM_W, PSXGPU_VRAM_H, &n))
                vram_ok = 1, exc_vram++;
        }
        same_pic += pic_ok;
        same_vram += vram_ok;
        int ok = by_vram ? vram_ok : pic_ok;
        if (!ok)
            run = 0;
        if ((!ok && !first) || (at && fn == at)) {
            if (!first && !ok)
                first = fn;
            if (dump_dir && (!at || fn == at)) {
                dump(dump_dir, &emu, "emu");
                dump(dump_dir, &port, "port");
            }
        }
        if (!ok && listed < list && !quiet) {
            listed++;
            printf("frame %u: the %s differs\n", fn, pic_ok ? "VRAM" : "picture");
            census(&emu.fr, "emu");
            census(&port.fr, "port");
            if (emu.fr.w == port.fr.w && emu.fr.h == port.fr.h && emu.fr.x == port.fr.x && emu.fr.y == port.fr.y)
                vram_diff(&emu, &port, emu.fr.x, emu.fr.y, emu.fr.w, emu.fr.h, "picture");
            vram_diff(&emu, &port, 0, 0, PSXGPU_VRAM_W, PSXGPU_VRAM_H, "VRAM");
        }
    }
    if (emit)
        return 0;
    printf("%u frames%s: %u with the same picture, %u with the same VRAM; ", frames, by_vram ? " (by VRAM)" : "",
           same_pic, same_vram);
    if (exc_n)
        printf("(of those, %u pictures and %u VRAMs the same but for %lu of the emulator's known pixels, %zu of "
               "the %zu exceptions seen) ",
               exc_pic, exc_vram, exc_pixels, exc_used, exc_n);
    if (first)
        if (first > (from ? from : 1))
            printf("the first to differ is %u (frames %u-%u the same)\n", first, from ? from : 1, first - 1);
        else
            printf("the first to differ is %u, the first compared\n", first);
    else
        printf("none differ\n");
    return first ? 1 : 0;
}
