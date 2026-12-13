/* FutureTankSR: each player's own full view of the two-player game
   (docs/PORT.md, "Multiplayer"; --view N).

   The game's two-player mode is split screen (3370's mission loop, its
   D_801F8578 == 2 branch): for each player, B9E8 sets a part of the screen
   up (func_8001B468 to func_8001B804: a drawing environment, the GTE's
   offset, D_801F85D8/D_801F85DC the part's size and D_8008EE2C's scale),
   259C4's func_80037164 draws that player's view into its own ordering
   table, and 34B68 its HUD (func_800547B8, func_80055514) into the part
   beside it; B9E8's func_8001B888/func_8001B930 link the tables behind
   the parts' DR_ENVs.  The cameras (33060's func_80043310) follow each
   tank lower and flatter than one player's.

   Drawing keeps state the simulation reads (docs/PORT.md, "Draw
   distance": the projected positions the lock-on takes, the models'
   points, 5DD08's random numbers, the pools' cursors, the land's blocks),
   so the split screen's drawing is left as the game does it, and the
   simulation goes on from it.  After it, port_own_view() takes the game's
   whole state (gamevars.c, as distance.c does), and draws the local
   player's view again as one player's game would: D_801F8578 1, the
   whole screen's size, scale and GTE offset, the camera made again by
   func_80043310 with one player's height and pitch, func_80037164 and the
   HUD as the one-player branch calls them; into the host's ordering table,
   pools and land blocks (distance.c's pass set-up).  Then every variable
   is given back.  DrawOTag's walk sends the pass's table in place of the
   game's linked tables, so the picture is the full view, and the state
   the simulation goes on with is the split screen's, the same on every
   instance whichever view it shows.

   Only the radar's contents keep the two-player game's: the other
   player's tank where one player's game marks its targets (34B68's
   func_8005292C asks port_game_players()).

   Two windows (--windows 2): the pass runs twice, player 1's view in
   slot 0 and player 2's in slot 1, each into its own memory (distance.c's
   Pass) and each given the state back, so the simulation is still the
   split screen's.  At the start of the frame's DrawOTag (libgpu's otag
   hook), slot 1's table is drawn first into another target (video.c: a
   copy of VRAM for the software renderer, the GL renderer's twin), from
   which the second window's picture is taken; then DrawOTag draws slot
   0's as with --view 1, into VRAM. */
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "game/level.h"
#include "game/display.h"
#include "game/globals.h"
#include "game/camera.h"
#include "259C4.h"
#include "33060.h"
#include "34B68.h"

#include "host.h"
#include "port.h"
#include "libgpu_port.h"

#if VERSION_EU
#define SCREEN_H 0x100
#else
#define SCREEN_H 0xF0
#endif

int host_view_player = -1;  /* --view N: player N-1's own view (-1: the game's split screen) */
int host_windows = 1;       /* --windows 2: each player's view in a window of its own */
int host_views_busy;        /* the pass is running (the radar asks: port_game_players) */
int host_view_slot;         /* the pass's slot (0; the second window's 1) */

extern int host_timing_quiet;
u32 port_rand_seed(void);
void port_rand_set_seed(u32 seed);
size_t host_game_state_size(void);
void host_game_state_save(void *buf);
void host_game_state_restore(const void *buf);
const char *host_game_state_differs(const void *buf);
/* distance.c's pass set-up: the host's ordering table, pools and land
   blocks in the game's place; after the pass, its primitives kept */
void host_pass_setup(int slot, void *map, int player);
void host_pass_collect(int slot, void *map);
const void *host_pass_list(int slot);
const void *host_far_walk(int slot, const void *prim);
void host_wide_slot_save(int slot);
void host_wide_slot_load(int slot);
void host_wide_slot_clear(void);
void host_precise_sets(int write_mask, int read);

static void *state;
static int check_state = -1;          /* PORT_VIEW_CHECK=1: the state given back compared, each frame */
static const void *game_list;         /* the game's tables' start this frame (NULL: none to replace) */
static const void *game_list2;        /* the same, for the second window's drawing */
static LibgpuOtWalk prev_walk;
static unsigned long frames, frames2;

int port_game_players(void) {
    return host_views_busy ? 2 : D_801F8578;
}

/* player p's own view, into slot's memory, the state given back */
static void own_view(UnkStruct_800D8DE8 *map, UnkStruct_800219C4 *me, UnkStruct_80043310 *cams, int p, int slot) {
    u32 seed;

    if (!state) {
        const char *e = getenv("PORT_VIEW_CHECK");

        check_state = e && *e == '1';
        state = malloc(host_game_state_size() * (check_state ? 2 : 1));
        if (!state) {
            port_fatal("--view: out of memory\n");
        }
    }
    host_game_state_save(state);
    seed = port_rand_seed();
    host_timing_quiet = 1;
    host_views_busy = 1;
    host_view_slot = slot;
    host_pass_setup(slot, map, p);

    /* one player's screen (3370's one-player branch, B9E8's func_8001B424,
       1CCE8's GTE offset) */
    D_801F8578 = 1;
    D_801F85D8 = SCREEN_H;
    D_801F85DC = 0x200;
    D_8008EE2C.m[0][0] = 0x6000;
    D_8008EE2C.m[1][1] = 0x3000;
    D_8008EE2C.m[2][2] = 0x1000;
    SetGeomOffset(0x100, SCREEN_H / 2);
    D_80102C98 = D_80102C94; /* (no image loads between: the game's own made them) */
    /* one player's camera (the mission loop's call, unkC 4's being
       func_80042DC8's, which knows no players) */
    if (me->unkC != 4) {
        func_80043310(map, me, &cams[p]);
    }
    func_80037164(map, p, &cams[p]);
    func_800547B8(map, me);
    func_80055514(map, me, 1);

    host_pass_collect(slot, map);
    host_views_busy = 0;
    host_view_slot = 0;
    host_timing_quiet = 0;
    host_game_state_restore(state);
    port_rand_set_seed(seed);
    if (check_state) {
        const char *v;

        host_game_state_save((char *) state + host_game_state_size());
        v = host_game_state_differs(state);
        if (v) {
            port_fatal("--view: %s not given back (frame %u)\n", v, port_vblanks);
        }
    }
}

void port_own_view(void *vmap, void *vunits, void *vcams) {
    UnkStruct_800D8DE8 *map = vmap;
    UnkStruct_800219C4 **units = vunits;
    UnkStruct_80043310 *cams = vcams;
    int p = host_view_player;

    game_list = NULL;
    game_list2 = NULL;
    if (p < 0 || p > 1 || units[p] == NULL || D_801F8880 != 0) {
        return;
    }
    /* (two windows: the precise path's projections of each view into that
       window's tables, the rest into both) */
    if (host_windows == 2) {
        host_precise_sets(1, 0);
    }
    /* (the wide picture's HUD ranges are the view's own: the split
       screen's, which the view's table replaces, would leave no room for
       them) */
    host_wide_slot_clear();
    own_view(map, units[p], cams, p, 0);
    game_list = D_8008E5C0.unk4;
    frames++;
    if (host_windows == 2 && units[1 - p] != NULL) {
        host_wide_slot_save(0);
        host_wide_slot_clear();
        host_precise_sets(2, 1);
        own_view(map, units[1 - p], cams, 1 - p, 1);
        host_wide_slot_save(1);
        host_wide_slot_load(0);
        game_list2 = D_8008E5C0.unk4;
    }
    if (host_windows == 2) {
        host_precise_sets(3, 0);
    }
}

/* DrawOTag's walk: the pass's table where the game's linked tables start */
static const void *walk(const void *prim) {
    if (game_list != NULL && prim == game_list) {
        game_list = NULL;
        prim = host_pass_list(0);
    }
    return prev_walk ? prev_walk(prim) : prim;
}

/* the second window's walk: slot 1's table where the game's linked tables
   start, under it slot 1's draw distance */
static const void *walk2(const void *prim) {
    if (game_list2 != NULL && prim == game_list2) {
        game_list2 = NULL;
        prim = host_pass_list(1);
    }
    return host_far_walk(1, prim);
}

/* whether the list from ot reaches t (the frame's DrawOTag, not another) */
static int reaches(const OTTag *ot, const void *t) {
    long n;

    for (n = 0; ot != NULL && n < (1L << 22); n++, ot = ot->addr) {
        if ((const void *) ot == t) {
            return 1;
        }
    }
    return 0;
}

/* each DrawOTag, before it draws: the frame's, slot 1's view first, into
   the second window's target */
static void otag_hook(const void *ot) {
    const PsxRenderer *r;

    if (game_list2 == NULL || !reaches(ot, game_list2)) {
        return;
    }
    if (!host_video_alt_begin(&r)) {
        game_list2 = NULL;
        return;
    }
    /* (the wide picture's sky columns and world draw call: slot 1's, then
       slot 0's again for DrawOTag's own drawing) */
    host_wide_slot_save(0);
    host_wide_slot_load(1);
    host_precise_sets(3, 1);
    libgpu_port_draw_alt(ot, r, walk2);
    host_precise_sets(3, 0);
    host_wide_slot_load(0);
    host_video_alt_end();
    game_list2 = NULL;
    frames2++;
}

void host_views_init(void) {
    if (host_windows == 2 && host_view_player < 0) {
        host_view_player = 0;
    }
    if (host_view_player < 0) {
        return;
    }
    prev_walk = libgpu_port_get_ot_walk();
    libgpu_port_set_ot_walk(walk);
    if (host_windows == 2) {
        libgpu_port_set_otag_hook(otag_hook);
        port_log("two players: each player's own view in a window of its own\n");
    } else {
        port_log("two players: player %d's own view\n", host_view_player + 1);
    }
}

void host_views_report(void) {
    if (frames) {
        port_log("two players: %lu frames drawn as player %d's own view\n", frames, host_view_player + 1);
    }
    if (frames2) {
        port_log("two players: %lu frames drawn as player %d's in the second window\n", frames2,
                 2 - host_view_player);
    }
}
