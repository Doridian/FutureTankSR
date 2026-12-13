/* FutureTankSR: --draw-distance N, the world drawn N times as far, the fog
 * pushed out with it, and nothing of the simulation changed (docs/PORT.md,
 * "Draw distance").
 *
 * What the game draws of the world is decided by distances: 259C4's land,
 * the cells in a fan out to 0xC00 from the camera (func_80035BA8), each
 * cell's fog from its distance with all of it at 0xC00 (func_800352C0:
 * the cells' unkE and unkF, a later CLUT and a fade, cell by cell), and
 * 34B68's models, culled at 0xC00 and faded the same way.  None of that
 * can simply be widened: the 3D view's code keeps state the simulation
 * reads.  A unit within 0xC00 gets its wheels and points from its model
 * (34B68's func_8004B3CC), one farther away an estimate (func_8004B018);
 * the projected position the lock-on reads (unk538); the cells' flags and
 * fog; 5DD08's lines draw random numbers; the pools' cursors (the radar
 * returns early when one is full); the heap, from which the land takes
 * its patches when its free lists are empty.
 *
 * So the view is drawn twice, the game's way both times.  259C4's
 * func_80037164 asks port_far_view() first; it runs func_80037164 as the
 * game does (the game's state after it is the game's), then takes the
 * game's whole state (gamevars.c: every variable, the scratchpad, the
 * GTE, and rand()'s seed) and runs a pass of the same drawing code with
 * the distances N times 0xC00 (the land's rows from the host, the
 * models' through port_far_dist), into the host's own ordering table, the
 * host's own primitive pools, and the host's own free lists of the land's
 * blocks (the heap made full for it, so nothing is taken from the game's
 * memory), then gives the state back as it was.  When DrawOTag sends that
 * table, the walk (libgpu's ot walk hook) sends, in each of its 0x800
 * places, the pass's primitives in place of those the game's run put
 * there; what was put there before the view and after it (the HUD) is
 * sent as before.  A primitive of the pass outside the host's memory (in
 * a game object) is copied out before the state is given back.
 *
 * The limit is the ordering table: the game sorts by a quarter of the
 * depth into 0x800 places (an OTZ under 0x800, tested throughout), so
 * nothing past a depth of 0x2000 can be sorted; --draw-distance max is 2.5
 * (0x1E00).  Two players' split screen (D_801F8578 2, its own 0x733) is
 * left as the game draws it.
 *
 * The same pass, at the game's own 0xC00, widens the land for a wide
 * picture whose sides are past func_80035BA8's 45 degrees (21:9's 49.4,
 * fan_short): the pass's rows are at least the picture's half and some,
 * their cells' fog and light computed by its func_800352C0 and given back.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "psyq/gte.h"
#include "game/level.h"
#include "game/display.h"
#include "game/heap.h"
#include "game/globals.h"
#include "game/camera.h"
#include "1F950.h"
#include "53F38.h"
#include "34B68.h"
#include "5DD08.h"
#include "259C4.h"

#include "host.h"
#include "port.h"
#include "libgpu_port.h"
#include "prof.h"

#define OT_LEN 0x800
#define FAR_MAX 0x1E00   /* 2.5 times 0xC00: a quarter of the depth under 0x800 */
#define POOL_MULT 8      /* the host's pools, so many times the game's */
#define BLOCKS_MAX 4096  /* the most of each of the land's blocks */
#if VERSION_EU
#define SCREEN_H_FAR 0x100 /* (259C4's SCREEN_H) */
#else
#define SCREEN_H_FAR 0xF0
#endif

double host_draw_distance = 1.0; /* --draw-distance (0: max) */

extern int host_timing_quiet;
extern unsigned long host_timing_quiet_calls[PORT_TIMING_HOOKS];
const char *host_timing_name(int hook);
u32 port_rand_seed(void);
void port_rand_set_seed(u32 seed);
size_t host_game_state_size(void);
void host_game_state_save(void *buf);
void host_game_state_restore(const void *buf);
const char *host_game_state_differs(const void *buf);

static int far;          /* the pass's 0xC00 (this frame's) */
static int far_opt;      /* --draw-distance's (-1: the game's; 0: not yet read) */
static int wide_logged;

/* half the angle across the wide picture's 3D view, in the game's units
   (0x1000 a turn): the GTE's 4:3 projection is 33.7 degrees each side
   (tan 2/3), widened in proportion to the aspect */
static double wide_half(void) {
    return atan(host_wide_aspect() / 2.0) * 4096.0 / (2 * M_PI);
}

/* whether the land's fan (func_80035BA8: 45 degrees each side, 0x200)
   falls short of the picture's sides: wider than about 2:1 (21:9's 49.4
   degrees; 16:9's 41.6 are inside it) */
static int fan_short(void) {
    return wide_half() > 0x200 - 8;
}
static int busy;         /* 1: the game's run of the view inside port_far_view, 2: the pass */
static void *state;      /* the game's state while the pass runs */
static int check_state = -1; /* PORT_FAR_CHECK=1: the state given back compared, each frame */

/* ---- the game's ordering table, as the game's run left it: one for
   each slot (0; two windows' second player's view, views.c, 1) ---- */
typedef struct {
    OTTag *rec_ot;            /* the table (NULL: none to change) */
    void *start_head[OT_LEN]; /* each place's first primitive before the view */
    void *end_head[OT_LEN];   /* and after it */
    int walking, walk_k;
} FarWalk;

static FarWalk fw[2];
extern int host_views_busy, host_view_slot; /* (views.c) */

/* ---- the host's pools (game/display.h's nine kinds) ---- */
typedef struct {
    size_t elem;
    void (*init)(void *);
    char *base;
    size_t n, want;
} Pool;

static void set_gt3(void *p) { SetPolyGT3((POLY_GT3 *) p); }
static void set_gt4(void *p) { SetPolyGT4((POLY_GT4 *) p); }
static void set_ft3(void *p) { SetPolyFT3((POLY_FT3 *) p); }
static void set_ft4(void *p) { SetPolyFT4((POLY_FT4 *) p); }
static void set_g3(void *p) { SetPolyG3((POLY_G3 *) p); }
static void set_g4(void *p) { SetPolyG4((POLY_G4 *) p); }
static void set_f3(void *p) { SetPolyF3((POLY_F3 *) p); }
static void set_f4(void *p) { SetPolyF4((POLY_F4 *) p); }
static void set_g2(void *p) { SetLineG2((LINE_G2 *) p); }

#define POOL(t, f) {.elem = sizeof(t), .init = f}
static const Pool pools_new[9] = {
    POOL(POLY_GT3, set_gt3), POOL(POLY_GT4, set_gt4), POOL(POLY_FT3, set_ft3),
    POOL(POLY_FT4, set_ft4), POOL(POLY_G3, set_g3),   POOL(POLY_G4, set_g4),
    POOL(POLY_F3, set_f3),   POOL(POLY_F4, set_f4),   POOL(LINE_G2, set_g2),
};

/* ---- the host's blocks for the land's free lists (53F38's
   UnkStruct_80063C64: each a list of blocks whose first word is the next) ---- */
static void init_63738(void *p) { func_80063738(p); }
static void init_63790(void *p) { func_80063790(p); }
static void init_63808(void *p) { func_80063808(p); }
static void init_63880(void *p) { func_80063880(p); }
static void init_638DC(void *p) { func_800638DC(p); }
static void init_63938(void *p) { func_80063938(p); }
static void init_639DC(void *p) { func_800639DC(p); }

typedef struct {
    size_t off;           /* the free list's head in UnkStruct_80063C64 */
    Pool p;
} Blocks;

#define BLOCKS(field, type, fn) {offsetof(UnkStruct_80063C64, field), {.elem = sizeof(type), .init = fn, .want = 256}}
static const Blocks blocks_new[10] = {
    BLOCKS(unk0, UnkStruct_80063738, init_63738), BLOCKS(unk4, UnkStruct_80063790, init_63790),
    BLOCKS(unk8, UnkStruct_80063808, init_63808), BLOCKS(unkC, UnkStruct_80063F9C, NULL),
    BLOCKS(unk10, UnkStruct_80063E60, NULL),      BLOCKS(unk14, UnkStruct_80063D24, NULL),
    BLOCKS(unk18, UnkStruct_80063880, init_63880), BLOCKS(unk1C, UnkStruct_800638DC, init_638DC),
    BLOCKS(unk20, UnkStruct_80063938, init_63938), BLOCKS(unk24, UnkStruct_800639DC, init_639DC),
};

/* primitives of the pass outside the host's pools and blocks, copied */
#define STRAY_WORDS (1 << 18)

/* ---- a pass's memory: its table and its places' lists, its pools, its
   blocks and its copies.  Two: the draw distance's pass (far), and
   views.c's (a player's own view), inside which the draw distance's runs
   too, each on its own. ---- */
typedef struct {
    OTTag ot[OT_LEN];
    void *first[OT_LEN], *stop[OT_LEN];
    void *term;          /* the table's end (ClearOTagR's) */
    Pool pools[9];
    Blocks blocks[10];
    uint64_t *stray;
    size_t stray_used;
    int ready;
} Pass;

static Pass far_mem[2], view_mem[2]; /* (each slot's) */

static struct {
    unsigned long frames, prims, strays, lost, grown;
} stats;

/* a pool with room for n (made again, set up, when it has less) */
static void pool_fit(Pool *p, size_t n) {
    size_t i;

    if (n == 0) {
        n = 1;
    }
    if (p->base && p->n >= n) {
        return;
    }
    free(p->base);
    p->base = calloc(n, p->elem);
    if (!p->base) {
        port_fatal("--draw-distance: out of memory\n");
    }
    p->n = n;
    for (i = 0; i < n; i++) {
        if (p->init) {
            p->init(p->base + i * p->elem);
        }
    }
}

static int in_host(const Pass *P, const void *a) {
    const char *c = a;
    int i;

    for (i = 0; i < 9; i++) {
        if (c >= P->pools[i].base && c < P->pools[i].base + P->pools[i].n * P->pools[i].elem) {
            return 1;
        }
    }
    for (i = 0; i < 10; i++) {
        if (c >= P->blocks[i].p.base && c < P->blocks[i].p.base + P->blocks[i].p.n * P->blocks[i].p.elem) {
            return 1;
        }
    }
    return (const OTTag *) a >= P->ot && (const OTTag *) a < P->ot + OT_LEN;
}

/* ---- the land's rows for the pass: every cell (of 256) a fan out to r
   touches, as func_80035BA8's (from 0x40 behind the camera, 45 degrees on
   each side, 75 and three quarters as far when the camera looks down) but
   at least 60 degrees on each side, for wide pictures, the arc in 32
   pieces, and up to the level's 64 rows ---- */
static UnkStruct_80036344 far_rows;

static void rows_make(UnkStruct_800D8DE8 *map, UnkStruct_80043310 *cam, int r) {
    double px[40], pz[40];
    int n = 0, i, x, x0, x1, maxx = map->unk5F0 - 2, maxz = map->unk5F4 - 2;
    double half = 0x200, yaw = cam->unk0.vy, ex, ez, lo_x = 1e9, hi_x = -1e9;
    const double k = 2 * M_PI / 4096;

    if (cam->unk0.vx >= 0x156) {
        half = 0x355;
        r = r * 3 / 4;
    }
    if (half < 0x2AB) {
        half = 0x2AB;
    }
    if (half < wide_half() + 0x30) {
        half = wide_half() + 0x30; /* (32:9's 60.6 degrees, and some) */
    }
    ex = cam->unk8.vx - 0x40 * sin((yaw + 0x800) * k);
    ez = cam->unk8.vz + 0x40 * cos((yaw + 0x800) * k);
    px[n] = ex;
    pz[n++] = ez;
    for (i = 0; i <= 32; i++) {
        double a = (yaw + half - 2 * half * i / 32) * k;
        px[n] = ex - r * sin(a);
        pz[n++] = ez + r * cos(a);
    }
    for (i = 0; i < n; i++) {
        lo_x = px[i] < lo_x ? px[i] : lo_x;
        hi_x = px[i] > hi_x ? px[i] : hi_x;
    }
    x0 = (int) floor(lo_x / 256);
    x1 = (int) floor(hi_x / 256);
    if (x0 < 0) {
        x0 = 0;
    }
    if (x1 > maxx) {
        x1 = maxx;
    }
    if (x1 - x0 + 1 > 64) {
        x1 = x0 + 63;
    }
    far_rows.unk0 = 0;
    far_rows.unk1 = x0;
    far_rows.unk2 = x0;
    if (x1 < x0) {
        return;
    }
    far_rows.unk0 = x1 - x0 + 1;
    far_rows.unk2 = x1;
    for (x = x0; x <= x1; x++) {
        /* the polygon's extent in z within the strip x*256 .. x*256+256 */
        double sa = x * 256.0, sb = sa + 256.0, zlo = 1e9, zhi = -1e9;
        int zl, zh;

        for (i = 0; i < n; i++) {
            double ax = px[i], az = pz[i], bx = px[(i + 1) % n], bz = pz[(i + 1) % n];
            double t0 = 0, t1 = 1, dx = bx - ax;

            if (dx == 0) {
                if (ax < sa || ax > sb) {
                    continue;
                }
            } else {
                double ta = (sa - ax) / dx, tb = (sb - ax) / dx;
                if (ta > tb) {
                    double t = ta;
                    ta = tb;
                    tb = t;
                }
                t0 = ta > 0 ? ta : 0;
                t1 = tb < 1 ? tb : 1;
                if (t0 > t1) {
                    continue;
                }
            }
            double z0 = az + (bz - az) * t0, z1 = az + (bz - az) * t1;
            zlo = z0 < zlo ? z0 : zlo;
            zlo = z1 < zlo ? z1 : zlo;
            zhi = z0 > zhi ? z0 : zhi;
            zhi = z1 > zhi ? z1 : zhi;
        }
        zl = (int) floor(zlo / 256);
        zh = (int) floor(zhi / 256);
        if (zl < 0) {
            zl = 0;
        }
        if (zh > maxz) {
            zh = maxz;
        }
        if (zlo > zhi || zl > zh) {
            zl = 1; /* none */
            zh = 0;
        }
        far_rows.unk4[x - x0][0] = zl;
        far_rows.unk4[x - x0][1] = zh;
    }
}

/* ---- the pass: func_80037164's drawing, as it is, after its view's
   matrix (the game's run made it), without the timing meter (53738) and
   the image loads between (DrawSync, LoadImage: the libraries'), the rows
   from rows_make ---- */
static void far_body(UnkStruct_800D8DE8 *map, s32 player, UnkStruct_80043310 *cam) {
    UnkStruct_800219C4 *me;
    UnkStruct_800219C4 *unit;
    UnkStruct_8001FADC *p;
    SVECTOR a;
    s32 x, z;
    s16 h;

    port_wide_world(); /* (the wide sky's columns: this pass's) */
    D_801F857C = player;
    me = map->unk2869C.unk0[player];
    gte_SetRotMatrix(&cam->unk18);
    gte_SetTransMatrix(&cam->unk18);
    x = cam->unk8.vx >> 8;
    z = cam->unk8.vz >> 8;
    rows_make(map, cam, far);
    map->unk28698 = &far_rows;
    func_800352C0(map, cam, far);

    func_800645F0(map, x, z, cam->unk8.vy);
    func_80066134(map, cam->unk8.vy);
    func_800662BC(map, cam->unk8.vy);
    func_80065FA0(map, cam->unk8.vy);
    func_80066444(map, cam->unk8.vy);
    func_800665E8(map, cam->unk8.vy);
    func_8006678C(map, cam->unk8.vy);
    func_80064D30(map);
    func_80064924(map);
    func_800649EC(map);
    func_8006691C(map);
    func_80066D30(map, cam->unk8.vy);
    func_80067708(map, cam->unk8.vy);
    func_80067C84(map, cam->unk8.vy);
    func_80067F48(map);
    func_800688C8(map);
    func_80069248(map);
    func_80064BF4(map);
    func_80069730(map);
    func_80064558(map, map->unk28698);
    for (unit = D_800B77AC; unit != NULL; unit = unit->next) {
        if (me == unit && unit->unkC == 0) {
            func_80047FA0(map, unit, &cam->unk18);
            func_8004B3CC(map, unit, &cam->unk18);
        } else {
            func_80049128(map, unit, cam, &cam->unk18);
        }
    }
    func_800470DC(map, &cam->unk18, cam);
    func_8004F540(map, cam, &cam->unk18);
    func_8004EAAC(map, cam, &cam->unk18);
    for (p = D_800B8C3C; p != NULL; p = p->next) {
        func_8004CD4C(map, p, cam, &cam->unk18);
    }
    func_80071150(map, cam);
    func_8004D5AC(map, cam, &cam->unk18);
    func_80044F7C(map, x, z, cam->unk8.vy);

    func_80050B00(map, cam);

    func_8005120C(map, cam, &cam->unk18);
    func_8004E47C(map);
    h = SCREEN_H_FAR;
    if ((u16) cam->unk0.vx > 0x200 && (u16) cam->unk0.vx < 0xE00) {
    } else {
        a.vx = cam->unk0.vx & 0xFFF;
        if (a.vx > 0x800) {
            a.vx -= 0x1000;
        }
        a.vx += 0x155;
        h = SCREEN_H_FAR - a.vx * SCREEN_H_FAR / 682;
    }
    if (h < 0) {
        h = 0;
    }
    if (h > SCREEN_H_FAR) {
        h = SCREEN_H_FAR;
    }
    func_800467B8(map, h, cam);
    func_80045D74(map, h, cam);
}

/* the pass's set-up: the host's table, pools and blocks in the game's
   place, the heap full; what it replaces is in the state taken before */
static void far_setup(Pass *P, UnkStruct_800D8DE8 *map, s32 player) {
    UnkStruct_8008E5C0 *ds = &D_80085CE8.unk88D8;
    const s32 *sizes = &ds->unk5C.unk0;
    void **cur = (void **) &ds->unkA4;
    void **end = (void **) &ds->unkC8;
    UnkStruct_80063C64 *lists = &map->unk285F8;
    int i;
    size_t j;

    if (!P->ready) {
        memcpy(P->pools, pools_new, sizeof pools_new);
        memcpy(P->blocks, blocks_new, sizeof blocks_new);
        P->stray = malloc(STRAY_WORDS * sizeof *P->stray);
        if (!P->stray) {
            port_fatal("--draw-distance: out of memory\n");
        }
        P->ready = 1;
    }
    ClearOTagR(P->ot, OT_LEN);
    P->term = P->ot[0].addr;
    ds->unk0 = P->ot;
    ds->unk4 = &P->ot[OT_LEN - 1];
    for (i = 0; i < 9; i++) {
        size_t n = (size_t) (sizes[i] > 0 ? sizes[i] : 0) * POOL_MULT;
        Pool *p = &P->pools[i];

        pool_fit(p, n);
        cur[i] = p->base;
        end[i] = p->base + (n ? n - 1 : 0) * p->elem;
        if (n == 0) {
            end[i] = p->base - p->elem; /* none: the game's tests fail */
        }
    }
    for (i = 0; i < 10; i++) {
        Pool *p = &P->blocks[i].p;

        pool_fit(p, p->want);
        /* each block as new (a patch's two frames' sub-patches, 53F38's
           func_800640D8, would otherwise point at blocks of the last
           pass's that are free again: given back twice, drawn twice) */
        memset(p->base, 0, p->n * p->elem);
        for (j = 0; j < p->n; j++) {
            if (p->init) {
                p->init(p->base + j * p->elem);
            }
            *(void **) (p->base + j * p->elem) = j + 1 < p->n ? p->base + (j + 1) * p->elem : NULL;
        }
        *(void **) ((char *) lists + P->blocks[i].off) = p->base;
    }
    lists->unk28 = NULL;
    lists->unk2C = NULL;
    lists->unk30 = NULL;
    lists->unk34 = NULL;
    lists->unk38 = NULL;
    lists->unk3C = NULL;
    lists->unk40 = NULL;
    map->unk2863C[player] = NULL;
    map->unk28644[player] = NULL;
    map->unk2864C[player] = NULL;
    map->unk28654[player] = NULL;
    map->unk2865C[player] = NULL;
    map->unk28664[player] = NULL;
    map->unk2866C[player] = NULL;
    map->unk28674[player] = NULL;
    D_8010304C.unk4 = D_8010304C.unk0; /* no room: the land's blocks are the host's */
}

/* after the pass: each place's list, kept; a primitive not in the host's
   memory copied; the free lists that ran dry grown for the next frame */
static void far_collect(Pass *P, UnkStruct_800D8DE8 *map) {
    UnkStruct_80063C64 *lists = &map->unk285F8;
    int k, i;

    P->stray_used = 0;
    for (k = 0; k < OT_LEN; k++) {
        /* (place 0's list ends at the table's end, ClearOTagR's) */
        void *stop = k > 0 ? (void *) &P->ot[k - 1] : P->term;
        OTTag *prev = &P->ot[k];

        for (;;) {
            OTTag *t = prev->addr;

            if (t == stop || t == NULL) {
                P->stop[k] = t;
                break;
            }
            stats.prims++;
            if (!in_host(P, t)) {
                size_t words = (sizeof(OTTag) + t->len * 4 + 7) / 8;

                if (P->stray_used + words > STRAY_WORDS) {
                    prev->addr = t->addr; /* no room: left out */
                    stats.lost++;
                    continue;
                }
                memcpy(&P->stray[P->stray_used], t, sizeof(OTTag) + t->len * 4);
                prev->addr = &P->stray[P->stray_used];
                P->stray_used += words;
                stats.strays++;
                t = prev->addr;
            }
            prev = t;
        }
        P->first[k] = P->ot[k].addr;
    }
    for (i = 0; i < 10; i++) {
        if (*(void **) ((char *) lists + P->blocks[i].off) == NULL && P->blocks[i].p.want < BLOCKS_MAX) {
            P->blocks[i].p.want *= 2;
            stats.grown++;
        }
    }
}

/* a pass's set-up and its primitives, for views.c's pass (a player's own
   view), in memory of its own: the draw distance's pass runs inside it
   (port_far_view, called by the view's func_80037164) with its own */
static s32 view_heap_low[2]; /* (the heap made full for the pass: not the game's room) */
void host_pass_setup(int slot, void *map, int player) {
    view_heap_low[slot] = port_heap_low;
    far_setup(&view_mem[slot], map, player);
}
void host_pass_collect(int slot, void *map) {
    far_collect(&view_mem[slot], map);
    port_heap_low = view_heap_low[slot];
}
const void *host_pass_list(int slot) { return &view_mem[slot].ot[OT_LEN - 1]; }

int port_far_dist(int d) {
    return busy == 2 ? d * far / 0xC00 : d;
}

int port_far_view(void *vmap, int player, void *vcam) {
    UnkStruct_800D8DE8 *map = vmap;
    UnkStruct_80043310 *cam = vcam;
    UnkStruct_8008E5C0 *ds = &D_80085CE8.unk88D8;
    OTTag *ot = ds->unk0;
    u32 seed;
    int k, quiet, slot = host_views_busy ? host_view_slot : 0;
    s32 heap_low;
    FarWalk *w = &fw[slot];

    /* (not two players' split screen, but a player's own view's pass, which
       is one player's: views.c; nor the debugging walk, D_801F8880, which
       may clear the table) */
    if (busy || D_801F8578 >= 2 || D_801F8880 != 0 || ds->unk4 != &ot[OT_LEN - 1]) {
        return 0;
    }
    if (far_opt == 0) {
        double f = host_draw_distance;

        far_opt = f <= 0 ? FAR_MAX : (int) lround(0xC00 * f);
        if (far_opt > FAR_MAX) {
            far_opt = FAR_MAX;
        }
        if (far_opt <= 0xC00) {
            far_opt = -1;
        }
        if (far_opt > 0) {
            port_log("draw distance: 0x%X (%.2f times the game's 0xC00)\n", far_opt, far_opt / (double) 0xC00);
        }
        if (check_state < 0) {
            const char *e = getenv("PORT_FAR_CHECK");
            check_state = e && *e == '1';
        }
    }
    far = far_opt;
    if (far < 0 && fan_short()) {
        /* the game's distance, the land's fan widened for the picture's sides */
        far = 0xC00;
        if (!wide_logged) {
            port_log("draw distance: the land's fan widened for a picture wider than its 45 degrees\n");
            wide_logged = 1;
        }
    }
    if (far < 0) {
        return 0;
    }
    if (!state) {
        state = malloc(host_game_state_size() * (check_state ? 2 : 1));
        if (!state) {
            port_fatal("--draw-distance: out of memory\n");
        }
    }

    /* the game's run */
    for (k = 0; k < OT_LEN; k++) {
        w->start_head[k] = ot[k].addr;
    }
    busy = 1;
    func_80037164(map, player, cam);
    for (k = 0; k < OT_LEN; k++) {
        w->end_head[k] = ot[k].addr;
    }
    w->rec_ot = ot;
    w->walking = 0;

    /* the pass, on the state taken */
    prof_enter(PROF_FAR_STATE);
    host_game_state_save(state);
    prof_leave();
    seed = port_rand_seed();
    prof_enter(PROF_FAR_PASS);
    far_setup(&far_mem[slot], map, player);
    busy = 2;
    quiet = host_timing_quiet; /* (1 already in a player's own view's pass) */
    host_timing_quiet = 1;
    heap_low = port_heap_low; /* (the heap made full for the pass: not the game's room) */
    far_body(map, player, cam);
    port_heap_low = heap_low;
    host_timing_quiet = quiet;
    busy = 1;
    far_collect(&far_mem[slot], map);
    prof_leave();
    prof_enter(PROF_FAR_STATE);
    host_game_state_restore(state);
    prof_leave();
    port_rand_set_seed(seed);
    if (check_state) {
        const char *v;
        host_game_state_save((char *) state + host_game_state_size());
        v = host_game_state_differs(state);
        if (v) {
            port_fatal("--draw-distance: %s not given back (frame %u)\n", v, port_vblanks);
        }
    }
    stats.frames++;
    busy = 0;
    return 1;
}

/* ---- DrawOTag's walk of the game's table: in each place, the pass's
   primitives where the game's run put its own ---- */
static void send_far(const Pass *P, int k) {
    OTTag *t = P->first[k];

    while (t != NULL && t != (OTTag *) P->stop[k]) {
        libgpu_port_send_prim(t);
        t = t->addr;
    }
}

/* slot's walk (views.c's second window calls slot 1's from its own) */
const void *host_far_walk(int slot, const void *prim) {
    const OTTag *t = prim;
    FarWalk *w = &fw[slot];

    if (w->rec_ot == NULL) {
        return t;
    }
    if (!w->walking) {
        if (t != &w->rec_ot[OT_LEN - 1]) {
            return t;
        }
        w->walking = 1;
        w->walk_k = -1;
    }
    if (w->walk_k >= 0 && (const void *) t == w->end_head[w->walk_k]) {
        send_far(&far_mem[slot], w->walk_k);
        t = w->start_head[w->walk_k];
    }
    if (t >= w->rec_ot && t < w->rec_ot + OT_LEN) {
        w->walk_k = (int) (t - w->rec_ot);
    }
    if (t->addr == NULL) {
        w->walking = 0;
        w->rec_ot = NULL; /* (drawn: once) */
    }
    return t;
}

static const void *walk(const void *prim) { return host_far_walk(0, prim); }

void host_distance_init(void) {
    /* (at the game's distance too: a picture wider than the land's fan,
       port_far_view) */
    libgpu_port_set_ot_walk(walk);
}

void host_distance_report(void) {
    if (stats.frames) {
        port_log("draw distance: %lu frames drawn further, %lu primitives (%lu copied, %lu left out), "
                 "%lu free lists grown\n", stats.frames, stats.prims, stats.strays, stats.lost, stats.grown);
        for (int h = 0; h < PORT_TIMING_HOOKS; h++) {
            if (host_timing_quiet_calls[h]) {
                port_log("draw distance: the pass called %s %lu times (not the game's calls)\n",
                         host_timing_name(h), host_timing_quiet_calls[h]);
            }
        }
    }
}

/* ---- the game's heap (game/heap.h): the fewest words it has had left,
   an allocation's taken out, reported at the end (below 0: one didn't
   fit) ---- */
s32 port_heap_low = HEAP_WORDS; /* (set back after the pass, port_far_view) */

void host_heap_report(void) {
    port_log("heap: at most %d of its %d words used, %d left at the least%s\n",
             (int) (HEAP_WORDS - port_heap_low), (int) HEAP_WORDS, (int) port_heap_low,
             port_heap_low < 0 ? " (an allocation didn't fit)" : "");
}
