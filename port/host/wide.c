/* FutureTankSR: widescreen, the host's side (docs/PORT.md, "Widescreen").
 *
 * --aspect window|4:3|16:9|W:H (--no-widescreen: 4:3) gives the GL
 * renderer's wide picture (port/gpu/gl_wide.c) its shape.  The game tells
 * the host two things, through two calls its C makes under TARGET_PC and
 * that change nothing of the game's:
 *  - port_wide_world(): the frame being built has the 3D view (259C4's
 *    func_80037164), so the draw call that draws it (the next DrawOTag) is
 *    a "world" one, whose primitives may go past the 4:3 edges;
 *  - port_wide_hud(pools, side): the primitives the game takes from its
 *    pools (D_8008E5C0.unkA4's cursors, read, never written) from now on
 *    are the HUD's at the left (-1) or right (1) side, until the next call
 *    (0: the end): 34B68's func_80055514 (the gauges, the radar, the
 *    compass) and func_80053FF4 (the messages at the top corners).
 * The primitives in those ranges carry a PsxGlWideHint (libgpu's hint
 * hook) when they are drawn, and the renderer moves them to the wide
 * picture's sides (not with --hud centre).  --hd-hud (hdhud.c) takes the
 * flat polygons and lines in them for the HUD's shapes, at any aspect.
 *
 * The sky's ring of columns (34B68's func_800467B8) is drawn a quarter at a
 * time, 45 degrees on each side of the way the camera looks: enough for
 * 4:3 (33.7 degrees), not for wider pictures, nor for their corners once
 * the camera looks down.  The game's C makes the next port_wide_sky_columns
 * on each side as it makes its own, but into primitives of its stack that
 * it hands here (port_wide_sky_prim) with the GTE's registers given back
 * after (port_wide_gte), and they are drawn into the wide picture alone
 * (psxgl_wide_only) just before the first of the game's own columns in the
 * frame's world draw call (the pools' next primitives when it starts making
 * them, port_wide_sky_first): after the dome, which covers everything,
 * before the land.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "hdhud.h"
#include "hdtext.h"
#include "precise.h"
#include "libgpu_port.h"
#include "gte.h"
#include "gte_macros.h"
#include "psyq/libgpu.h"

#ifdef PORT_HAVE_GL
#include "gpu_gl.h"
#endif

const char *host_aspect;         /* --aspect (NULL: window with a window, 4:3 headless) */
int host_hud_centre;             /* --hud centre: the HUD left where the game puts it */

/* the aspect an --aspect value names (0: 4:3, the wide picture off; -1:
   the window's) */
double host_aspect_parse(const char *s) {
    double w, h;
    char c;

    if (s == NULL || strcmp(s, "4:3") == 0) {
        return 0;
    }
    if (strcmp(s, "window") == 0) {
        return -1;
    }
    if (sscanf(s, "%lf:%lf%c", &w, &h, &c) == 2 && w > 0 && h > 0) {
        return w / h > 4.0 / 3.0 + 1e-6 ? w / h : 0;
    }
    if (sscanf(s, "%lf%c", &w, &c) == 1 && w > 0) {
        return w > 4.0 / 3.0 + 1e-6 ? w : 0;
    }
    port_fatal("--aspect %s: window, 4:3, 16:9, 21:9, W:H or a number\n", s);
}

/* ---- the HUD's ranges in the game's pools ---- */

#define POOLS 9   /* game/display.h's UnkStruct_8001C088: a cursor for each kind */
#define RANGES 8

typedef struct {
    int side;
    uintptr_t lo[POOLS], hi[POOLS];
} HudRange;

static HudRange ranges[RANGES];
static int nranges;
static int open_side;              /* the range being made (0: none) */
static uintptr_t open_lo[POOLS];
static uintptr_t all_lo = UINTPTR_MAX, all_hi;
static int world_pending;          /* port_wide_world() since the last draw call */
static int drawing_world;          /* in a world draw call */
static int ranges_used;            /* a draw call has used the ranges */
static int wide_on;                /* the wide picture is on (host_wide_attach) */

/* the sky's columns past the game's, for the next world draw call: each a
   POLY_F4 or POLY_FT4, its OTTag first */
#define SKY_PRIMS 128
#define SKY_WORDS 16
static uint64_t sky[SKY_PRIMS][(sizeof(OTTag) + SKY_WORDS * 4 + 7) / 8];
static int nsky;
static uintptr_t sky_first[2];     /* the game's first column's POLY_F4, POLY_FT4 */
static PsxGte gte_saved;

int port_wide_sky_columns(int n) {
    /* 22.5 degrees more on each side: 67.5 in all, past 21:9's 49.4 with
       room for the corners, short of the sides where the columns' near
       corners come close to the eye */
    return wide_on && n >= 16 ? n / 16 : 0;
}

void port_wide_sky_first(const void *f4, const void *ft4) {
    sky_first[0] = (uintptr_t) f4;
    sky_first[1] = (uintptr_t) ft4;
}

void port_wide_sky_prim(const void *prim) {
    const OTTag *t = prim;
    if (nsky < SKY_PRIMS && t->len <= SKY_WORDS)
        memcpy(sky[nsky++], prim, sizeof(OTTag) + t->len * 4);
}

void port_wide_gte(int save) {
    if (save)
        gte_saved = *port_gte();
    else
        *port_gte() = gte_saved;
}

static void range_close(void *const *pools) {
    int i;

    if (open_side == 0) {
        return;
    }
    if (nranges < RANGES) {
        HudRange *r = &ranges[nranges++];

        r->side = open_side;
        for (i = 0; i < POOLS; i++) {
            r->lo[i] = open_lo[i];
            r->hi[i] = (uintptr_t) pools[i];
            if (r->hi[i] > r->lo[i]) {
                if (r->lo[i] < all_lo) {
                    all_lo = r->lo[i];
                }
                if (r->hi[i] > all_hi) {
                    all_hi = r->hi[i];
                }
            }
        }
    }
    open_side = 0;
}

static void ranges_clear(void) {
    nranges = 0;
    open_side = 0;
    all_lo = UINTPTR_MAX;
    all_hi = 0;
    ranges_used = 0;
}

void port_wide_world(void) {
    if (ranges_used) {
        ranges_clear();
    }
    world_pending = 1;
    nsky = 0;
    sky_first[0] = sky_first[1] = 0;
}

void port_wide_hud(const void *pools, int side) {
    void *const *p = (void *const *) pools;
    int i;

    if (ranges_used) {
        ranges_clear();
    }
    range_close(p);
    if (side != 0) {
        open_side = side;
        for (i = 0; i < POOLS; i++) {
            open_lo[i] = (uintptr_t) p[i];
        }
    }
}

/* two windows (views.c): what each player's view's pass made for the
   wide picture (the HUD's ranges, the sky's columns, the world's draw call)
   kept apart, slot 0's and slot 1's, and each window's drawing given its
   own slot's */
static struct {
    HudRange ranges[RANGES];
    int nranges, open_side, ranges_used, world_pending, nsky;
    uintptr_t open_lo[POOLS], all_lo, all_hi, sky_first[2];
    uint64_t sky[SKY_PRIMS][(sizeof(OTTag) + SKY_WORDS * 4 + 7) / 8];
} wide_slot[2];

#define SLOT_FIELDS(X) X(nranges) X(open_side) X(ranges_used) X(world_pending) X(nsky) X(all_lo) X(all_hi)
#define SAVE(f) w->f = f;
#define LOAD(f) f = w->f;

void host_wide_slot_save(int slot) {
    __typeof__(&wide_slot[0]) w = &wide_slot[slot];
    SLOT_FIELDS(SAVE)
    memcpy(w->ranges, ranges, sizeof ranges);
    memcpy(w->open_lo, open_lo, sizeof open_lo);
    memcpy(w->sky_first, sky_first, sizeof sky_first);
    memcpy(w->sky, sky, sizeof(sky[0]) * (size_t) nsky);
}

void host_wide_slot_load(int slot) {
    __typeof__(&wide_slot[0]) w = &wide_slot[slot];
    SLOT_FIELDS(LOAD)
    memcpy(ranges, w->ranges, sizeof ranges);
    memcpy(open_lo, w->open_lo, sizeof open_lo);
    memcpy(sky_first, w->sky_first, sizeof sky_first);
    memcpy(sky, w->sky, sizeof(sky[0]) * (size_t) nsky);
}

/* (before the second view's pass: none of the first's) */
void host_wide_slot_clear(void) {
    ranges_clear();
    world_pending = 0;
    nsky = 0;
    sky_first[0] = sky_first[1] = 0;
}

#ifdef PORT_HAVE_GL
static PsxGl *wide_gl;
static int hud_hints;              /* --hd-hud's hints (hdhud.c) */
static const PsxGlWideHint hint_left = {{PSXGL_WIDE_MAGIC, NULL}, -1};
static const PsxGlWideHint hint_right = {{PSXGL_WIDE_MAGIC, NULL}, 1};
/* a side's hint ahead of --hd-text's glyph (the renderer reads hints as it
   decodes the primitive: a ring is enough) */
#define HINT_RING 256
static PsxGlWideHint hint_ring[HINT_RING];
static unsigned hint_next;

/* the sky's columns past the game's, drawn now; the texture page a
   textured one leaves is given back */
static void sky_draw(void) {
    PsxGpu *g = libgpu_port_gpu();
    uint32_t e1 = g->e1;
    psxgl_wide_only(wide_gl, 1);
    for (int i = 0; i < nsky; i++)
        libgpu_port_send_direct(sky[i]);
    psxgpu_gp0(g, e1);
    psxgl_wide_only(wide_gl, 0);
    nsky = 0;
}

/* the HUD side the primitive is at (0: none, not the HUD's) */
static int prim_side(const void *prim) {
    uintptr_t a = (uintptr_t) prim;
    int i, k;

    if (drawing_world && nsky && (a == sky_first[0] || a == sky_first[1])) {
        sky_draw();
    }
    if (!drawing_world || a < all_lo || a >= all_hi) {
        return 0;
    }
    for (i = 0; i < nranges; i++) {
        for (k = 0; k < POOLS; k++) {
            if (a >= ranges[i].lo[k] && a < ranges[i].hi[k]) {
                return ranges[i].side;
            }
        }
    }
    return 0;
}

static const void *hint_chain(const void *prim) {
    const void *glyph = hdtext_on == 1 ? hdtext_hint(prim) : NULL;
    int range = wide_gl || hud_hints ? prim_side(prim) : 0;
    int side = wide_gl && !host_hud_centre ? range : 0;
    PsxGlWideHint *h;

    /* (a glyph or a HUD image or shape: never two of them) */
    if (glyph == NULL && hud_hints) {
        glyph = hdhud_hint(prim, range != 0);
    }
    if (side == 0) {
        return glyph;
    }
    if (glyph == NULL) {
        return side < 0 ? &hint_left : &hint_right;
    }
    h = &hint_ring[hint_next++ % HINT_RING];
    h->h.magic = PSXGL_WIDE_MAGIC;
    h->h.next = glyph;
    h->side = side;
    return h;
}

/* the chain, with the precise path's hint (precise.c) first */
static const void *prim_hint(const void *prim) {
    return host_precise_hint(prim, hint_chain(prim));
}

static void draw_hook(int begin);

void host_hints_attach(void) {
    hud_hints = hdhud_on == 1;
    libgpu_port_set_prim_hint(wide_gl || hdtext_on == 1 || hud_hints || host_precise_active() ? prim_hint : NULL);
    libgpu_port_set_draw_hook(wide_gl || hud_hints ? draw_hook : NULL);
}

static void draw_hook(int begin) {
    if (begin) {
        drawing_world = world_pending;
        world_pending = 0;
        if (drawing_world) {
            ranges_used = 1;
        }
        if (wide_gl) {
            psxgl_wide_begin(wide_gl, drawing_world);
        }

    } else {
        if (drawing_world && nsky) {
            sky_draw(); /* (none of the game's columns was drawn) */
        }
        if (wide_gl) {
            psxgl_wide_end(wide_gl);
        }
        drawing_world = 0;
    }
}

/* the GL renderer's wide picture on (video_gl.c, when it has made the
   renderer): the hooks attached */
void host_wide_attach(PsxGl *gl) {
    wide_gl = gl;
    wide_on = 1;
    host_hints_attach();
}

double host_wide_aspect(void) { return wide_on && wide_gl ? psxgl_aspect(wide_gl) : 4.0 / 3.0; }
#else
void host_hints_attach(void) {}
double host_wide_aspect(void) { return 4.0 / 3.0; }
#endif
