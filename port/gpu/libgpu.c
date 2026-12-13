/* FutureTankSR: Psy-Q's libgpu for the port (TARGET_PC), as the game uses
 * it, over the GPU front end (gpu.h).
 *
 * Each function sends the GPU what Psy-Q 3.6's sends (the words, their
 * order, the clamps; worked out from the game's own copy of the library,
 * asm/libgpu/), but at once: the GPU draws as it is fed, so nothing is ever
 * queued, DrawSync() has nothing to wait for and the DrawSyncCallback()
 * runs as each queued operation (DrawOTag, PutDrawEnv, the image
 * transfers) ends.  Ordering tables and primitives have the port's tag
 * (include/psyq/libgpu.h): a host pointer and a length, the GPU words
 * after it.
 *
 * The standard GPU only (GetGraphType() 0): Psy-Q's paths for the newer
 * 2 MB GPUs and its debug printing are left out.
 */
#include "common.h"
#include "psyq/libgpu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libgpu_port.h"
#include "prof.h"

static PsxGpu gpu;
static PsxSoft soft;
static int attached, soft_attached;
static LibgpuPrimHint prim_hint;
static LibgpuPrimWatch prim_watch;
static void (*draw_hook)(int begin);
static void (*after_otag)(void);

static DRAWENV draw_env; /* the last PutDrawEnv()'s */
static DISPENV disp_env; /* the last PutDispEnv()'s */
static void (*drawsync_cb)(void);
static s32 graph_debug, video_mode;

/* the end of every ordering table ClearOTag()/ClearOTagR() make: Psy-Q's
   is a primitive of 4 words, all GP0(00) (no-ops), whose next is the end
   (0x04FFFFFF, then zeros: libgpu's data, D_801E2528 in us).  DrawOTag
   sends its 4 words, and the game's walk of the table (259C4's
   func_800370A4) expects to end on it. */
static struct {
    OTTag tag;
    u32 nop[4];
} ot_end = {{NULL, 4}, {0, 0, 0, 0}};

void libgpu_port_init(const PsxRenderer *r) {
    PsxRenderer rr;
    if (r) {
        rr = *r;
        soft_attached = 0;
    } else {
        psxsoft_init(&soft);
        rr = psxsoft_renderer(&soft);
        soft_attached = 1;
    }
    psxgpu_free(&gpu);
    psxgpu_init(&gpu, &rr);
    attached = 1;
}

static PsxGpu *g(void) {
    if (!attached)
        libgpu_port_init(NULL);
    return &gpu;
}

PsxGpu *libgpu_port_gpu(void) { return g(); }

static void gp0_direct(const u32 *w, size_t n) { psxgpu_gp0_words(g(), w, n); }
static void prim_words(const OTTag *p, size_t len, void (*to)(const u32 *w, size_t n));

PsxSoft *libgpu_port_soft(void) {
    g();
    return soft_attached ? &soft : NULL;
}

void libgpu_port_set_prim_hint(LibgpuPrimHint hook) { prim_hint = hook; }
static LibgpuOtWalk ot_walk;
void libgpu_port_set_ot_walk(LibgpuOtWalk hook) { ot_walk = hook; }
LibgpuOtWalk libgpu_port_get_ot_walk(void) { return ot_walk; }
void libgpu_port_set_prim_watch(LibgpuPrimWatch hook) { prim_watch = hook; }
void libgpu_port_set_draw_hook(void (*fn)(int begin)) { draw_hook = fn; }
void libgpu_port_set_after_otag(void (*fn)(void)) { after_otag = fn; }

/* a primitive's words (its OTTag first) straight to the GPU: not recorded,
   without a hint (wide.c's sky, drawn only in the wide picture); the
   watcher sees it */
void libgpu_port_send_direct(const void *prim) {
    const OTTag *p = prim;
    if (prim_watch)
        prim_watch(prim);
    if (p->len)
        prim_words(p, (size_t) p->len, gp0_direct);
}

/* ------------------------------------------------------------------ */
/* the recorder (libgpu_port_log_open): tools/src/psx_run.c's format */

static FILE *glog;
static u32 *glog_gp0;      /* GP0 words not yet written: one record */
static size_t glog_n, glog_cap;
static u16 *glog_vram;     /* VRAM as the last VRAM record left it */

static void glog_put(u32 kind, const u32 *w, size_t n) {
    u32 head = kind << 24 | (u32) n;
#if PORT_BIG_ENDIAN
    /* (the file's words are little-endian, psx_run's) */
    u8 b[4];
    head = __builtin_bswap32(head);
    fwrite(&head, 4, 1, glog);
    for (size_t i = 0; i < n; i++) {
        b[0] = (u8) w[i], b[1] = (u8) (w[i] >> 8), b[2] = (u8) (w[i] >> 16), b[3] = (u8) (w[i] >> 24);
        fwrite(b, 1, 4, glog);
    }
#else
    fwrite(&head, 4, 1, glog);
    fwrite(w, 4, n, glog);
#endif
}

static void glog_flush(void) {
    if (glog_n) {
        glog_put(0, glog_gp0, glog_n);
        glog_n = 0;
    }
}

static void glog_words(const u32 *w, size_t n) {
    if (glog_n + n > glog_cap) {
        glog_flush();
        if (n > glog_cap) {
            glog_cap = n < 0x10000 ? 0x10000 : n;
            glog_gp0 = realloc(glog_gp0, glog_cap * 4);
            if (!glog_gp0)
                abort();
        }
    }
    memcpy(glog_gp0 + glog_n, w, n * 4);
    glog_n += n;
}

/* VRAM, as changes from the last record (psx_run's encoding) */
static void glog_vram_record(void) {
    enum { N = PSXGPU_VRAM_W * PSXGPU_VRAM_H };
#ifndef PORT_NOT_STATE
#define PORT_NOT_STATE
#endif
    static u16 cur[N] PORT_NOT_STATE;
    static u32 out[N + N / 2 + 4] PORT_NOT_STATE;
    size_t n = 0, i = 0;
    PsxGpu *gp = g();
    if (soft_attached)
        memcpy(cur, soft.vram, sizeof cur);
    else if (gp->r.vram_read)
        gp->r.vram_read(gp->r.ctx, 0, 0, PSXGPU_VRAM_W, PSXGPU_VRAM_H, cur);
    while (i < N) {
        size_t skip = 0;
        while (i + skip < N && cur[i + skip] == glog_vram[i + skip])
            skip++;
        if (i + skip == N)
            break;
        size_t start = i + skip, end = start, same = 0;
        while (end < N && same <= 4) {
            same = cur[end] == glog_vram[end] ? same + 1 : 0;
            end++;
        }
        end -= same;
        out[n++] = (u32) skip;
        out[n++] = (u32) (end - start);
        for (size_t k = start; k < end; k += 2)
            out[n++] = cur[k] | (k + 1 < end ? (u32) cur[k + 1] << 16 : 0);
        i = end;
    }
    glog_put(4, out, n);
    memcpy(glog_vram, cur, sizeof cur);
}

int libgpu_port_log_open(const char *path) {
    PsxGpu *gp = g();
    u32 start[13];
    glog = fopen(path, "wb");
    if (!glog)
        return 0;
    glog_vram = calloc(PSXGPU_VRAM_W * PSXGPU_VRAM_H, sizeof *glog_vram);
    if (!glog_vram)
        abort();
    /* a range from frame 1: the state as it is now */
    start[0] = 1;
    start[1] = gp->e1, start[2] = gp->e2, start[3] = gp->e3;
    start[4] = gp->e4, start[5] = gp->e5, start[6] = gp->e6;
    start[7] = 0x03000000u | (u32) gp->disp.off;
    start[8] = 0x04000000u;
    start[9] = 0x05000000u | (u32) (gp->disp.y & 0x3FF) << 10 | (u32) (gp->disp.x & 0x3FF);
    start[10] = 0x06000000u | (u32) (gp->disp.x2 & 0xFFF) << 12 | (u32) (gp->disp.x1 & 0xFFF);
    start[11] = 0x07000000u | (u32) (gp->disp.y2 & 0x3FF) << 10 | (u32) (gp->disp.y1 & 0x3FF);
    start[12] = 0x08000000u | (u32) gp->disp.mode;
    glog_put(5, start, 13);
    glog_vram_record();
    return 1;
}

void libgpu_port_log_frame(u32 frame) {
    if (!glog)
        return;
    glog_flush();
    glog_put(3, &frame, 1);
    glog_vram_record();
}

void libgpu_port_log_close(void) {
    if (!glog)
        return;
    glog_flush();
    fclose(glog);
    glog = NULL;
}

static void gp0(u32 w) {
    if (glog)
        glog_words(&w, 1);
    prof_enter(PROF_LIBGPU);
    psxgpu_gp0(g(), w);
    prof_leave();
}

static void gp1(u32 w) {
    if (glog) {
        glog_flush();
        glog_put(1, &w, 1);
    }
    prof_enter(PROF_LIBGPU);
    psxgpu_gp1(g(), w);
    prof_leave();
}

static int alt_drawing; /* in libgpu_port_draw_alt: neither recorded nor watched */

static void gp0_words(const u32 *w, size_t n) {
    if (glog && !alt_drawing)
        glog_words(w, n);
    prof_enter(PROF_LIBGPU);
    psxgpu_gp0_words(g(), w, n);
    prof_leave();
}

static u32 gpu_read(void) {
    u32 w = psxgpu_read(g());
    if (glog) {
        glog_flush();
        glog_put(2, &w, 1);
    }
    return w;
}

/* the host's timing (libgpu_port_set_timing) */
static int (*timing)(int call, uint32_t *value);

void libgpu_port_set_timing(int (*fn)(int call, uint32_t *value)) { timing = fn; }

/* a call the host's timing follows (its value unused) */
static void timing_point(int call) {
    uint32_t v;
    if (timing)
        (void) timing(call, &v);
}

void libgpu_port_drawsync_callback(void) {
    if (drawsync_cb)
        drawsync_cb();
}

/* the end of a queued operation (with the host's timing, the callback is
   the host's to make) */
static void queue_done(void) {
    if (drawsync_cb && !timing)
        drawsync_cb();
}

#if PORT_BIG_ENDIAN
/* A big-endian host (docs/PORT.md, "Big-endian and 32-bit hosts"): memory
   holds each field of a primitive in the host's order at its PlayStation
   offset, so its GPU words are put together by what each word holds, from
   the command (the first word's last byte, `code`, as on the PlayStation):
   a colour and the command (four bytes), a vertex (two halfwords, x first),
   a texture coordinate and its CLUT or page (two bytes, a halfword), a
   rectangle's size (two halfwords).  The words libgpu itself writes as
   values (SetDrawEnv's E1-E6 and its fill: env_put) it stores as the
   PlayStation's bytes, so a packet whose command isn't a polygon, a line
   or a rectangle is all such words. */
static u32 w_bytes(const u8 *b) { return b[0] | (u32) b[1] << 8 | (u32) b[2] << 16 | (u32) b[3] << 24; }
static u32 w_halves(const u8 *b) {
    u16 lo, hi;
    memcpy(&lo, b, 2);
    memcpy(&hi, b + 2, 2);
    return lo | (u32) hi << 16;
}
static u32 w_uv(const u8 *b) {
    u16 hi;
    memcpy(&hi, b + 2, 2);
    return b[0] | (u32) b[1] << 8 | (u32) hi << 16;
}

static size_t prim_words_be(const u8 *b, size_t len, u32 *out) {
    u32 cmd = b[3];
    size_t i = 0, k = 0;
    if (len == 0)
        return 0;
    if (cmd >= 0x20 && cmd < 0x40) {
        int n = cmd & 8 ? 4 : 3;
        out[k++] = w_bytes(b), i++;
        for (int v = 0; v < n && i < len; v++) {
            if (cmd & 0x10 && v > 0 && i < len)
                out[k++] = w_bytes(b + 4 * i++);
            if (i < len)
                out[k++] = w_halves(b + 4 * i++);
            if (cmd & 4 && i < len)
                out[k++] = w_uv(b + 4 * i++);
        }
    } else if (cmd >= 0x40 && cmd < 0x60) {
        out[k++] = w_bytes(b), i++;
        for (int v = 0; i < len; v++) {
            if (w_bytes(b + 4 * i) == 0x55555555u) { /* a polyline's end */
                out[k++] = 0x55555555u, i++;
                continue;
            }
            if (cmd & 0x10 && v > 0) {
                out[k++] = w_bytes(b + 4 * i++);
                if (i == len)
                    break;
            }
            out[k++] = w_halves(b + 4 * i++);
        }
    } else if (cmd >= 0x60 && cmd < 0x80) {
        out[k++] = w_bytes(b), i++;
        if (i < len)
            out[k++] = w_halves(b + 4 * i++);
        if (cmd & 4 && i < len)
            out[k++] = w_uv(b + 4 * i++);
        if (!(cmd & 0x18) && i < len)
            out[k++] = w_halves(b + 4 * i++);
    } else if (cmd == 0x02) { /* a fill (BLK_FILL): colour, x and y, w and h */
        out[k++] = w_bytes(b), i++;
        while (i < len && i < 3)
            out[k++] = w_halves(b + 4 * i++);
    }
    while (i < len)
        out[k++] = w_bytes(b + 4 * i++);
    return k;
}

/* a value word as the PlayStation's bytes (prim_words_be) */
static void env_put(u32 *dst, u32 v) {
    u8 *b = (u8 *) dst;
    b[0] = (u8) v, b[1] = (u8) (v >> 8), b[2] = (u8) (v >> 16), b[3] = (u8) (v >> 24);
}
#define ENV_PUT(dst, v) env_put(&(dst), (v))
#else
#define ENV_PUT(dst, v) ((dst) = (v))
#endif

/* a primitive's words, after its tag (on a big-endian host, put together
   first: prim_words_be) */
static void prim_words(const OTTag *p, size_t len, void (*to)(const u32 *w, size_t n)) {
    const u32 *w = (const u32 *) ((const char *) p + sizeof(OTTag));
#if PORT_BIG_ENDIAN
    u32 buf[256];
    if (len <= 256) {
        to(buf, prim_words_be((const u8 *) w, len, buf));
        return;
    }
#endif
    to(w, len);
}

/* a primitive's words, after its tag */
static void send_prim(const OTTag *p) {
    u32 len = (u32) p->len;
    if (!len)
        return;
    PsxGpu *gp = g();
    /* (the hint hook may send primitives of its own first: the watcher
       hears of this one just before its words) */
    const void *hint = NULL;
    if (prim_hint) {
        prof_enter(PROF_HINT);
        hint = prim_hint(p);
        prof_leave();
    }
    if (prim_watch && !alt_drawing) {
        prof_enter(PROF_INTERP_REC);
        prim_watch(p);
        prof_leave();
    }
    psxgpu_set_hint(gp, hint);
    prim_words(p, len, gp0_words);
    psxgpu_set_hint(gp, NULL);
}

/* ------------------------------------------------------------------ */
/* the system: SYS.OBJ */

s32 SetVideoMode(s32 mode) {
    s32 old = video_mode;
    video_mode = mode;
    return old;
}

s32 GetVideoMode(void) { return video_mode; }

/* 0: everything reset (GP1(00)); 1: the drawing cancelled, the command
   buffer flushed; 3: as 1, the display kept */
s32 ResetGraph(s32 mode) {
    switch (mode & 7) {
    case 0:
        gp1(0x00000000);
        memset(&draw_env, 0, sizeof draw_env);
        break;
    case 1:
    case 3:
        gp1(0x02000000);
        gp1(0x01000000);
        break;
    default:
        break;
    }
    return 0;
}

s32 SetGraphDebug(s32 level) {
    s32 old = graph_debug;
    graph_debug = level;
    return old;
}

s32 SetGraphQueue(s32 mode) {
    (void) mode;
    return 0;
}

s32 GetGraphType(void) { return 0; }
s32 GetGraphDebug(void) { return graph_debug; }

u32 DrawSyncCallback(void (*func)(void)) {
    void (*old)(void) = drawsync_cb;
    drawsync_cb = func;
    return (u32) (uintptr_t) old;
}

void SetDispMask(s32 mask) {
    timing_point(LIBGPU_T_SETDISPMASK);
    if (!mask) /* PutDispEnv() programs everything again */
        memset(&disp_env, 0xFF, sizeof disp_env);
    gp1(mask ? 0x03000000 : 0x03000001);
}

/* nothing is ever queued (with the host's timing: what it says, the
   emulator's GPU's answer, 1 for DrawSync(1) while it was still drawing) */
s32 DrawSync(s32 mode) {
    uint32_t v;
    (void) mode;
    if (timing && timing(LIBGPU_T_DRAWSYNC, &v))
        return (s32) v;
    return 0;
}

/* a rectangle cut to VRAM: w 0..1024, h 0..512 (written back, as Psy-Q
   does) */
static void clamp_rect(RECT *r, int wmax, int hmax) {
    r->w = r->w < 0 ? 0 : r->w > wmax ? wmax : r->w;
    r->h = r->h < 0 ? 0 : r->h > hmax ? hmax : r->h;
}

static u32 rect_xy(const RECT *r) { return (u16) r->x | (u32) (u16) r->y << 16; }
static u32 rect_wh(const RECT *r) { return (u16) r->w | (u32) (u16) r->h << 16; }

/* Filled with a colour through a fill (x and w multiples of 64) or a
   rectangle with the whole of VRAM as the drawing area, which is then
   restored; w cut to 1023 and h to 511. */
s32 ClearImage(RECT *rect, u8 r, u8 gc, u8 b) {
    u32 color = (u32) b << 16 | (u32) gc << 8 | r;
    clamp_rect(rect, 1023, 511);
    PsxGpu *gp = g();
    u32 e1 = 0xE1000000 | (psxgpu_status(gp) & 0x7FF) | (color >> 31) << 10;
    if ((rect->x & 0x3F) || (rect->w & 0x3F)) {
        u32 e3 = gp->e3, e4 = gp->e4, e5 = gp->e5;
        gp0(0xE3000000);
        gp0(0xE4FFFFFF);
        gp0(0xE5000000);
        gp0(0xE6000000);
        gp0(e1);
        gp0(0x60000000 | color);
        gp0(rect_xy(rect));
        gp0(rect_wh(rect));
        gp0(0xE3000000 | e3);
        gp0(0xE4000000 | e4);
        gp0(0xE5000000 | e5);
    } else {
        gp0(0xE6000000);
        gp0(e1);
        gp0(0x02000000 | color);
        gp0(rect_xy(rect));
        gp0(rect_wh(rect));
    }
    queue_done();
    return 0;
}

s32 LoadImage(RECT *rect, u32 *p) {
    timing_point(LIBGPU_T_LOADIMAGE);
    clamp_rect(rect, 1024, 512);
    s32 words = ((s32) rect->w * rect->h + 1) / 2;
    if (words <= 0)
        return -1;
    gp1(0x04000000);
    gp0(0x01000000);
    gp0(0xA0000000);
    gp0(rect_xy(rect));
    gp0(rect_wh(rect));
#if PORT_BIG_ENDIAN
    /* (the pixels are halfwords in the host's order, two to a GPU word) */
    {
        const u8 *b = (const u8 *) p;
        for (s32 i = 0; i < words; i++)
            gp0(w_halves(b + 4 * i));
    }
#else
    gp0_words(p, (size_t) words);
#endif
    queue_done();
    return 0;
}

s32 StoreImage(RECT *rect, u32 *p) {
    clamp_rect(rect, 1024, 512);
    s32 words = ((s32) rect->w * rect->h + 1) / 2;
    if (words <= 0)
        return -1;
    gp1(0x04000000);
    gp0(0x01000000);
    gp0(0xC0000000);
    gp0(rect_xy(rect));
    gp0(rect_wh(rect));
    for (s32 i = 0; i < words; i++) {
#if PORT_BIG_ENDIAN
        u32 w = gpu_read();
        u16 h[2] = {(u16) w, (u16) (w >> 16)};
        memcpy(&p[i], h, 4);
#else
        p[i] = gpu_read();
#endif
    }
    queue_done();
    return 0;
}

s32 MoveImage(RECT *rect, s32 x, s32 y) {
    if (rect->w == 0 || rect->h == 0)
        return -1;
    gp0(0x80000000);
    gp0(rect_xy(rect));
    gp0((u16) x | (u32) (u16) y << 16);
    gp0(rect_wh(rect));
    queue_done();
    return 0;
}

/* each entry linked to the next, the last to the end; returns the last */
OTTag *ClearOTag(OTTag *ot, s32 n) {
    for (; n > 1; n--, ot++) {
        ot->len = 0;
        ot->addr = ot + 1;
    }
    ot->len = 0;
    ot->addr = &ot_end.tag;
    return ot;
}

/* each entry linked to the one before (the order DMA channel 6 writes),
   the first to the end: drawn from ot[n-1] */
OTTag *ClearOTagR(OTTag *ot, s32 n) {
    for (s32 i = n - 1; i > 0; i--) {
        ot[i].len = 0;
        ot[i].addr = &ot[i - 1];
    }
    ot[0].len = 0;
    ot[0].addr = &ot_end.tag;
    return ot;
}

void DrawPrim(void *p) {
    if (draw_hook)
        draw_hook(1);
    send_prim(p);
    if (draw_hook)
        draw_hook(0);
}

void libgpu_port_send_prim(const void *prim) { send_prim(prim); }

/* the list from p, every primitive's words, to the one whose next is the
   end (NULL); the host's walk hook may send others between (--draw-distance) */
static void draw_otag(OTTag *p) {
    prof_enter(PROF_LIBGPU);
    const OTTag *t = ot_walk ? ot_walk(p) : p;
    for (;;) {
        send_prim(t);
        if (!t->addr)
            break;
        t = (const OTTag *) t->addr;
        if (ot_walk)
            t = ot_walk(t);
    }
    prof_leave();
    queue_done();
}

static void (*otag_hook)(const void *ot);
void libgpu_port_set_otag_hook(void (*fn)(const void *ot)) { otag_hook = fn; }

/* the list from ot drawn once more, before DrawOTag's own drawing: through
   r (NULL: the renderer attached), with walk as the walk hook, GP0's state
   given back afterwards; not recorded, not watched, no DrawSync callback */
void libgpu_port_draw_alt(const void *ot, const PsxRenderer *r, LibgpuOtWalk walk) {
    PsxGpu *gp = g();
    PsxRenderer keep_r = gp->r;
    PsxDrawState keep_st = gp->st;
    uint32_t e[6] = {gp->e1, gp->e2, gp->e3, gp->e4, gp->e5, gp->e6}, status = gp->status;
    LibgpuOtWalk keep_walk = ot_walk;

    if (r)
        gp->r = *r;
    ot_walk = walk;
    alt_drawing = 1;
    if (draw_hook)
        draw_hook(1);
    prof_enter(PROF_LIBGPU);
    const OTTag *t = ot_walk ? ot_walk(ot) : ot;
    for (;;) {
        send_prim(t);
        if (!t->addr)
            break;
        t = (const OTTag *) t->addr;
        if (ot_walk)
            t = ot_walk(t);
    }
    prof_leave();
    if (draw_hook)
        draw_hook(0);
    alt_drawing = 0;
    ot_walk = keep_walk;
    gp->r = keep_r;
    gp->st = keep_st;
    gp->e1 = e[0], gp->e2 = e[1], gp->e3 = e[2], gp->e4 = e[3], gp->e5 = e[4], gp->e6 = e[5];
    gp->status = status;
}

void DrawOTag(OTTag *p) {
    timing_point(LIBGPU_T_DRAWOTAG);
    if (otag_hook)
        otag_hook(p);
    if (draw_hook)
        draw_hook(1);
    draw_otag(p);
    if (prim_watch)
        prim_watch(NULL);
    if (draw_hook)
        draw_hook(0);
    if (after_otag)
        after_otag();
}

DRAWENV *PutDrawEnv(DRAWENV *env) {
    SetDrawEnv(&env->dr_env, env);
    setaddr(&env->dr_env, NULL);
    draw_otag(&env->dr_env.tag);
    memcpy(&draw_env, env, sizeof draw_env);
    return env;
}

void DrawOTagEnv(OTTag *p, DRAWENV *env) {
    SetDrawEnv(&env->dr_env, env);
    setaddr(&env->dr_env, p);
    if (draw_hook)
        draw_hook(1);
    draw_otag(&env->dr_env.tag);
    if (draw_hook)
        draw_hook(0);
    memcpy(&draw_env, env, sizeof draw_env);
}

DRAWENV *GetDrawEnv(DRAWENV *env) {
    memcpy(env, &draw_env, sizeof *env);
    return env;
}

/* The display: GP1(05) always; the ranges (GP1(06), GP1(07)) when the
   screen rectangle changed, from it in the GPU's units (x: 10 a pixel from
   608, y: lines from 16, 19 PAL), clamped; the mode (GP1(08)) when the
   display rectangle or the flags changed. */
DISPENV *PutDispEnv(DISPENV *env) {
    timing_point(LIBGPU_T_PUTDISPENV);
    gp1(0x05000000 | (u32) (env->disp.y & 0x3FF) << 10 | (env->disp.x & 0x3FF));
    if (disp_env.screen.x != env->screen.x || disp_env.screen.y != env->screen.y ||
        disp_env.screen.w != env->screen.w || disp_env.screen.h != env->screen.h) {
        env->pad0 = (u8) GetVideoMode();
        s32 x1 = env->screen.x * 10 + 0x260;
        s32 y1 = env->screen.y + (env->pad0 ? 0x13 : 0x10);
        s32 x2 = env->screen.w ? x1 + env->screen.w * 10 : x1 + 0xA00;
        s32 y2 = env->screen.h ? y1 + env->screen.h : y1 + 0xF0;
        x1 = x1 < 0x1F4 ? 0x1F4 : x1 > 0xCDA ? 0xCDA : x1;
        x2 = x2 < x1 + 0x50 ? x1 + 0x50 : x2 > 0xCDA ? 0xCDA : x2;
        if (y1 < 0x10)
            y1 = 0x10;
        else if (env->pad0 ? y1 > 0x136 : y1 > 0x100)
            y1 = env->pad0 ? 0x136 : 0x100;
        if (y2 < y1 + 2)
            y2 = y1 + 2;
        else if (env->pad0 ? y2 > 0x138 : y2 > 0x102)
            y2 = env->pad0 ? 0x138 : 0x102;
        gp1(0x06000000 | (u32) (x2 & 0xFFF) << 12 | (x1 & 0xFFF));
        gp1(0x07000000 | (u32) (y2 & 0x3FF) << 10 | (y1 & 0x3FF));
    }
    if (disp_env.isinter != env->isinter || disp_env.isrgb24 != env->isrgb24 || disp_env.pad0 != env->pad0 ||
        disp_env.pad1 != env->pad1 || disp_env.disp.x != env->disp.x || disp_env.disp.y != env->disp.y ||
        disp_env.disp.w != env->disp.w || disp_env.disp.h != env->disp.h) {
        env->pad0 = (u8) GetVideoMode();
        u32 m = 0x08000000;
        if (env->pad0 == 1)
            m |= 0x08;
        if (env->isrgb24)
            m |= 0x10;
        if (env->isinter)
            m |= 0x20;
        if (env->disp.w <= 280)
            ;
        else if (env->disp.w <= 352)
            m |= 0x01;
        else if (env->disp.w <= 400)
            m |= 0x40;
        else if (env->disp.w <= 560)
            m |= 0x02;
        else
            m |= 0x03;
        if (env->pad0 ? env->disp.h > 288 : env->disp.h > 256)
            m |= 0x24;
        gp1(m);
    }
    memcpy(&disp_env, env, sizeof disp_env);
    return env;
}

DISPENV *GetDispEnv(DISPENV *env) {
    memcpy(env, &disp_env, sizeof *env);
    return env;
}

/* the E1-E5 words of a drawing environment (Psy-Q's get_mode, get_cs,
   get_ce, get_ofs, get_tw) */
static u32 env_mode(s32 dfe, s32 dtd, s32 tpage) {
    return 0xE1000000 | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tpage & 0x9FF);
}

static s32 clampi(s32 v, s32 hi) { return v < 0 ? 0 : v > hi ? hi : v; }

static u32 env_area(u32 code, s32 x, s32 y) {
    x = clampi((s16) x, 1023);
    y = clampi((s16) y, 511);
    return code | (u32) (y & 0x3FF) << 10 | (x & 0x3FF);
}

static u32 env_ofs(s32 x, s32 y) { return 0xE5000000 | (u32) (y & 0x7FF) << 11 | (x & 0x7FF); }

static u32 env_tw(const RECT *tw) {
    if (!tw)
        return 0;
    return 0xE2000000 | (u32) ((u8) tw->y >> 3) << 15 | (u32) ((u8) tw->x >> 3) << 10 |
           (u32) (((-tw->h) & 0xFF) >> 3) << 5 | (((-tw->w) & 0xFF) >> 3);
}

/* the environment's packet: the drawing area, offset, mode, texture window
   and mask bit, then the background (a fill when x and w are multiples of
   64, else a rectangle) when isbg */
void SetDrawEnv(DR_ENV *dr_env, DRAWENV *env) {
    u32 *code = dr_env->code;
    ENV_PUT(code[0], env_area(0xE3000000, env->clip.x, env->clip.y));
    ENV_PUT(code[1], env_area(0xE4000000, env->clip.x + env->clip.w - 1, env->clip.y + env->clip.h - 1));
    ENV_PUT(code[2], env_ofs(env->ofs[0], env->ofs[1]));
    ENV_PUT(code[3], env_mode(env->dfe, env->dtd, env->tpage));
    ENV_PUT(code[4], env_tw(&env->tw));
    ENV_PUT(code[5], 0xE6000000);
    int n = 6;
    if (env->isbg) {
        RECT r = env->clip;
        r.w = (s16) (r.w < 0 ? 0 : r.w > 1023 ? 1023 : r.w);
        r.h = (s16) (r.h < 0 ? 0 : r.h > 511 ? 511 : r.h);
        u32 color = (u32) env->b0 << 16 | (u32) env->g0 << 8 | env->r0;
        if ((r.x & 0x3F) || (r.w & 0x3F)) {
            r.x = (s16) (r.x - env->ofs[0]);
            r.y = (s16) (r.y - env->ofs[1]);
            ENV_PUT(code[n], 0x60000000 | color);
            n++;
        } else {
            ENV_PUT(code[n], 0x02000000 | color);
            n++;
        }
        ENV_PUT(code[n], rect_xy(&r));
        n++;
        ENV_PUT(code[n], rect_wh(&r));
        n++;
    }
    setlen(dr_env, n);
}

/* ------------------------------------------------------------------ */
/* EXT.OBJ */

DRAWENV *SetDefDrawEnv(DRAWENV *env, s32 x, s32 y, s32 w, s32 h) {
    env->clip.x = (s16) x;
    env->clip.y = (s16) y;
    env->clip.w = (s16) w;
    env->clip.h = (s16) h;
    env->ofs[0] = (s16) x;
    env->ofs[1] = (s16) y;
    env->tw.x = env->tw.y = env->tw.w = env->tw.h = 0;
    env->tpage = 0x0A;
    env->dtd = 1;
    env->dfe = GetVideoMode() ? h < 0x121 : h < 0x101;
    env->isbg = 0;
    env->r0 = env->g0 = env->b0 = 0;
    return env;
}

DISPENV *SetDefDispEnv(DISPENV *env, s32 x, s32 y, s32 w, s32 h) {
    env->disp.x = (s16) x;
    env->disp.y = (s16) y;
    env->disp.w = (s16) w;
    env->disp.h = (s16) h;
    env->screen.x = env->screen.y = env->screen.w = env->screen.h = 0;
    env->isinter = env->isrgb24 = 0;
    env->pad0 = env->pad1 = 0;
    return env;
}

u16 LoadTPage(u32 *pix, s32 tp, s32 abr, s32 x, s32 y, s32 w, s32 h) {
    RECT r;
    r.x = (s16) x;
    r.y = (s16) y;
    r.h = (s16) h;
    r.w = (s16) (tp == 0 ? w / 4 : tp == 1 ? w / 2 : w);
    LoadImage(&r, pix);
    return GetTPage(tp, abr, x, y);
}

u16 LoadClut(u32 *clut, s32 x, s32 y) {
    RECT r = {(s16) x, (s16) y, 256, 1};
    LoadImage(&r, clut);
    return GetClut(x, y);
}

u16 LoadClut2(u32 *clut, s32 x, s32 y) {
    RECT r = {(s16) x, (s16) y, 16, 1};
    LoadImage(&r, clut);
    return GetClut(x, y);
}

/* ------------------------------------------------------------------ */
/* PRIM.OBJ */

u16 GetTPage(s32 tp, s32 abr, s32 x, s32 y) {
    return (u16) (((tp & 3) << 7) | ((abr & 3) << 5) | ((y & 0x100) >> 4) | ((x & 0x3FF) >> 6) | ((y & 0x200) << 2));
}

u16 GetClut(s32 x, s32 y) { return (u16) ((y << 6) | ((x >> 4) & 0x3F)); }

void *NextPrim(void *p) { return nextPrim(p); }
s32 IsEndPrim(void *p) { return isendprim(p); }

void AddPrim(void *ot, void *p) { addPrim(ot, p); }

void AddPrims(void *ot, void *p0, void *p1) {
    setaddr(p1, getaddr(ot));
    setaddr(ot, p0);
}

void CatPrim(void *p0, void *p1) { setaddr(p0, p1); }
void TermPrim(void *p) { setaddr(p, NULL); }

void SetSemiTrans(void *p, s32 abe) {
    P_TAG *t = p;
    t->code = (u8) (abe ? t->code | 2 : t->code & ~2);
}

void SetShadeTex(void *p, s32 tge) {
    P_TAG *t = p;
    t->code = (u8) (tge ? t->code | 1 : t->code & ~1);
}

#define SETPRIM(name, type, len, code) \
    void name(type *p) { \
        setlen(p, len); \
        setcode(p, code); \
    }
SETPRIM(SetPolyF3, POLY_F3, 4, 0x20)
SETPRIM(SetPolyFT3, POLY_FT3, 7, 0x24)
SETPRIM(SetPolyG3, POLY_G3, 6, 0x30)
SETPRIM(SetPolyGT3, POLY_GT3, 9, 0x34)
SETPRIM(SetPolyF4, POLY_F4, 5, 0x28)
SETPRIM(SetPolyFT4, POLY_FT4, 9, 0x2C)
SETPRIM(SetPolyG4, POLY_G4, 8, 0x38)
SETPRIM(SetPolyGT4, POLY_GT4, 12, 0x3C)
SETPRIM(SetSprt8, SPRT_8, 3, 0x74)
SETPRIM(SetSprt16, SPRT_16, 3, 0x7C)
SETPRIM(SetSprt, SPRT, 4, 0x64)
SETPRIM(SetTile1, TILE_1, 2, 0x68)
SETPRIM(SetTile8, TILE_8, 2, 0x70)
SETPRIM(SetTile16, TILE_16, 2, 0x78)
SETPRIM(SetTile, TILE, 3, 0x60)
SETPRIM(SetLineF2, LINE_F2, 3, 0x40)
SETPRIM(SetLineG2, LINE_G2, 4, 0x50)

/* the polylines end with the terminator word */
void SetLineF3(LINE_F3 *p) {
    setlen(p, 5);
    setcode(p, 0x48);
    p->pad = 0x55555555;
}

void SetLineF4(LINE_F4 *p) {
    setlen(p, 6);
    setcode(p, 0x4C);
    p->pad = 0x55555555;
}

/* ------------------------------------------------------------------ */
/* TMD.OBJ: TIM images */

static u32 *tim_next;

s32 OpenTIM(u32 *addr) {
    tim_next = addr;
    return 0;
}

/* the next TIM's header (id 0x10, flags, an optional CLUT block, the image
   block), and the pointer moved past it; NULL when it isn't one */
#if PORT_BIG_ENDIAN
/* a TIM as the disc has it (little-endian) into the host's order, in
   place: its words, each block's rectangle and its pixels (halfwords).
   Its first word tells one done (0x10) from one not (0x10000000). */
static void tim_to_host(u32 *p) {
    if (p[0] != 0x10000000u)
        return;
    p[0] = 0x10;
    p[1] = __builtin_bswap32(p[1]);
    u32 *b = p + 2;
    for (int blk = (p[1] & 8) ? 0 : 1; blk < 2; blk++) {
        u32 len = __builtin_bswap32(b[0]);
        b[0] = len;
        u16 *h = (u16 *) (b + 1);
        for (u32 i = 0; i < (len - 4) / 2; i++)
            h[i] = __builtin_bswap16(h[i]);
        b += len >> 2;
    }
}
#endif

TIM_IMAGE *ReadTIM(TIM_IMAGE *timimg) {
    u32 *p = tim_next;
#if PORT_BIG_ENDIAN
    tim_to_host(p);
#endif
    if (p[0] != 0x10)
        return NULL;
    timimg->mode = p[1];
    p += 2;
    u32 clut_words = 0;
    if (timimg->mode & 8) {
        timimg->crect = (RECT *) (p + 1);
        timimg->caddr = p + 3;
        clut_words = p[0] >> 2;
        p += clut_words;
    } else {
        timimg->crect = NULL;
        timimg->caddr = NULL;
    }
    timimg->prect = (RECT *) (p + 1);
    timimg->paddr = p + 3;
    tim_next += clut_words + (p[0] >> 2) + 2;
    return timimg;
}
