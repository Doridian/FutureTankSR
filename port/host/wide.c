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
 * picture's sides.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "libgpu_port.h"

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
}

void port_wide_hud(const void *pools, int side) {
    void *const *p = (void *const *) pools;
    int i;

    if (ranges_used) {
        ranges_clear();
    }
    range_close(p);
    if (side != 0 && !host_hud_centre) {
        open_side = side;
        for (i = 0; i < POOLS; i++) {
            open_lo[i] = (uintptr_t) p[i];
        }
    }
}

#ifdef PORT_HAVE_GL
static PsxGl *wide_gl;
static const PsxGlWideHint hint_left = {{PSXGL_WIDE_MAGIC, NULL}, -1};
static const PsxGlWideHint hint_right = {{PSXGL_WIDE_MAGIC, NULL}, 1};

static const void *prim_hint(const void *prim) {
    uintptr_t a = (uintptr_t) prim;
    int i, k;

    if (!drawing_world || a < all_lo || a >= all_hi) {
        return NULL;
    }
    for (i = 0; i < nranges; i++) {
        for (k = 0; k < POOLS; k++) {
            if (a >= ranges[i].lo[k] && a < ranges[i].hi[k]) {
                return ranges[i].side < 0 ? &hint_left : &hint_right;
            }
        }
    }
    return NULL;
}

static void draw_hook(int begin) {
    if (begin) {
        drawing_world = world_pending;
        world_pending = 0;
        if (drawing_world) {
            ranges_used = 1;
        }
        psxgl_wide_begin(wide_gl, drawing_world);
    } else {
        psxgl_wide_end(wide_gl);
        drawing_world = 0;
    }
}

/* the GL renderer's wide picture on (video_gl.c, when it has made the
   renderer): the hooks attached */
void host_wide_attach(PsxGl *gl) {
    wide_gl = gl;
    libgpu_port_set_prim_hint(prim_hint);
    libgpu_port_set_draw_hook(draw_hook);
}
#endif
