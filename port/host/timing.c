/* FutureTankSR: the emulator's timing, for checking the port against it
   (--timing, docs/PORT.md "Checking the port against the emulator").

   The port has no clock but the vertical blank: everything between two
   VSync()s takes no time, a CD read is done when CdRead() returns, the GPU
   is never busy.  On the PlayStation the game's work takes time, and the
   game sees it: how many vertical blanks a frame of the mission took (3370's
   step), whether the GPU is still drawing (DrawSync(1): 259C4 loads images
   only when it isn't), how many times a CD read was polled before it was
   done (each poll draws the CD-wait squares and flips the screen: 3370's
   func_800144E8), when a callback came.  So a run of the port can't be
   frame for frame the emulator's on its own.

   With --timing TRACE, it is: TRACE is psx_run's $PSX_RUN_TRACE of the
   emulator's run (the calls the game made of the hooks below, each with
   the frame it was in and what it returned).  Each time the port's
   library is called where a hook is, it finds the emulator's call (the
   next one of the same function, in order), runs vertical blanks until
   its frame is the emulator's, and returns what the emulator's returned.
   The callbacks the emulator's interrupts made (I) are made at the same
   point.  The rest (the game's C, the port's libraries, the GPU) is the
   port's own: whatever then differs from the emulator is a bug.

   The frames are psx_run's: the port's frame n ends where the emulator's
   n-th retro_run() does, at the vertical blank (port_vblanks == n then).
   An event in the emulator's frame F happened after the blank that ended
   frame F - 1: the port gets to port_vblanks == F - 1 for it. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "libgpu_port.h"
#include "port.h"

/* the hooks: the port's name, the PlayStation's symbol, psx_run's flags
   (and S, which psx_run doesn't read: a point to bring the frame to, if
   the emulator's next call of it comes before any other's, but no answer
   the port needs: the port's call is let go if it doesn't come) */
static const struct {
    const char *name;
    const char *psx;
    const char *flags;
} hooks[PORT_TIMING_HOOKS] = {
    [PORT_T_VSYNC] = {"VSync", "VSync", "ER"},
    [PORT_T_DRAWSYNC] = {"DrawSync", "DrawSync", "R"},
    /* (with the result bytes they give, @RxW: 2 words at $a1 or $a2) */
    [PORT_T_CDREADSYNC] = {"CdReadSync", "CdReadSync", "R@5x2"},
    [PORT_T_CDSYNC] = {"CdSync", "CdSync", "R@5x2"},
    [PORT_T_CDREADY] = {"CdReady", "CdReady", "R@5x2"},
    [PORT_T_CDREAD] = {"CdRead", "CdRead", "R"},
    [PORT_T_CDCONTROL] = {"CdControl", "CdControl", "R@6x2"},
    [PORT_T_CDCONTROLF] = {"CdControlF", "CdControlF", "R"},
    [PORT_T_CDCONTROLB] = {"CdControlB", "CdControlB", "R@6x2"},
    [PORT_T_CDGETSECTOR] = {"CdGetSector", "CdGetSector", "M"},
    [PORT_T_GETRCNT] = {"GetRCnt", "GetRCnt", "R"},
    [PORT_T_TESTEVENT] = {"TestEvent", "TestEvent", "R"},
    /* the callbacks the game sets (3370's DrawSyncCallback, 46130's
       CdReadyCallback): made by the emulator's interrupts */
    [PORT_T_DRAWSYNC_CB] = {"DrawSyncCallback", "func_800141C8", "I"},
    [PORT_T_CDREADY_CB] = {"CdReadyCallback", "func_8005666C", "I"},
    /* (3370's VSyncCallback function: the emulator can lose a vertical
       blank's interrupt, as in us's frame 6943, where 28D28's LoadImages
       keep the GPU's DMA interrupt busy; the port runs it after the blanks
       the emulator did, port_timing_vsync_callback) */
    [PORT_T_VSYNC_CB] = {"VSyncCallback", "func_800141DC", "I"},
    /* libcd's StCdInterrupt: a movie's sector into the ring (the port's
       drive delivers a stream's sectors no sooner, libcd.c) */
    [PORT_T_STREAM] = {"StCdInterrupt", "StCdInterrupt", "I"},
    [PORT_T_CDSEARCHFILE] = {"CdSearchFile", "CdSearchFile", "R"},
    [PORT_T_CDINIT] = {"CdInit", "CdInit", "R"},
    /* the frame only: when the game's CPU time shows (the screen changing
       when a load is done) */
    [PORT_T_SETDISPMASK] = {"SetDispMask", "SetDispMask", "RS"},
    [PORT_T_PUTDISPENV] = {"PutDispEnv", "PutDispEnv", "RS"},
    [PORT_T_LOADIMAGE] = {"LoadImage", "LoadImage", "RS"},
    [PORT_T_DRAWOTAG] = {"DrawOTag", "DrawOTag", "RS"},
    /* game functions whose entry is where the game reads its counter of
       vertical blanks mid-frame (port_timing_mark): 34B68's radar, which
       blinks by it; D924's func_8002A4A8, which empties the pools at a
       level's start and stamps every object in them with it (the load's
       work before it takes the emulator's CPU vertical blanks); 2E710's
       func_800426F0, which stamps the shots that hit with it; D924's
       func_80029944, a unit hit (when, and its shields' times); D924's
       func_800219C4, each unit the pools' reset makes ready (a blank can
       come inside that loop: eu's saveload, at 6800); 49BA0's
       func_8005A14C, a sound effect not played again before a time.
       And returns (port_timing_return), where the read follows a game
       function's work: 2E710's func_8003FCDC, a shot against the map,
       whose hit sets up the smoke (rand()s) before func_800426F0 stamps
       the shot (a blank can come between: eu's missions at 17014); and
       D924's func_80029944's, the same for a shot that hit a unit */
    [PORT_T_RADAR] = {"func_80055514", "func_80055514", "ES"},
    [PORT_T_POOLS] = {"func_8002A4A8", "func_8002A4A8", "ES"},
    [PORT_T_SHOTS] = {"func_800426F0", "func_800426F0", "ES"},
    [PORT_T_HIT] = {"func_80029944", "func_80029944", "ERS"},
    [PORT_T_UNIT] = {"func_800219C4", "func_800219C4", "ES"},
    [PORT_T_SFX] = {"func_8005A14C", "func_8005A14C", "ES"},
    [PORT_T_SHOT_GROUND] = {"func_8003FCDC", "func_8003FCDC", "RS"},
    /* checked, not replayed (port_timing_check) */
    [PORT_T_RAND] = {"rand", "rand", "R"},
    [PORT_T_SRAND] = {"srand", "srand", "E"},
};

typedef struct Event {
    uint32_t frame;
    uint32_t a, b;   /* E: $a0 $a1; R: $v0; I: $a0 $a1; M: where its words are */
    uint8_t hook;
    char kind;       /* E R I M */
} Event;

static Event *ev;
static size_t nev, cur, icur;
static uint32_t *words; /* M's */
static size_t nwords;
static int active;
static uint32_t log_from = 1, log_to; /* $PORT_TIMING_LOG=A-B: each call in frames A-B */
static void (*deliver[PORT_TIMING_HOOKS])(uint32_t a0, uint32_t a1);
static uint8_t *vsync_cb_frames; /* a bit a frame: the VSyncCallback function ran in it */
static uint32_t vsync_cb_n;
static const uint32_t *mem_last[PORT_TIMING_HOOKS];
static uint32_t mem_last_n[PORT_TIMING_HOOKS];

/* what happened, for the summary */
static unsigned long matched, skipped, extra, late, delivered;
static unsigned reports;

int port_timing_active(void) {
    return active;
}

void port_timing_list(FILE *o) {
    for (int i = 0; i < PORT_TIMING_HOOKS; i++) {
        fprintf(o, "%s %s %s\n", hooks[i].psx, hooks[i].name, hooks[i].flags);
    }
}

static void summary(void) {
    port_log("timing: %lu calls followed, %lu of the emulator's not made, %lu made that it didn't, "
             "%lu late, %lu callbacks made; trace at %zu of %zu\n",
             matched, skipped, extra, late, delivered, cur, nev);
}

static int gpu_call(int call, uint32_t *value) {
    static const int hook[] = {
        [LIBGPU_T_DRAWSYNC] = PORT_T_DRAWSYNC,     [LIBGPU_T_SETDISPMASK] = PORT_T_SETDISPMASK,
        [LIBGPU_T_PUTDISPENV] = PORT_T_PUTDISPENV, [LIBGPU_T_LOADIMAGE] = PORT_T_LOADIMAGE,
        [LIBGPU_T_DRAWOTAG] = PORT_T_DRAWOTAG,
    };
    return port_timing_call(hook[call], 'R', -1, value);
}

static void gpu_drawsync_cb(uint32_t a0, uint32_t a1) {
    (void) a0;
    (void) a1;
    libgpu_port_drawsync_callback();
}

void port_timing_load(const char *path) {
    FILE *f = fopen(path, "r");
    char line[65536];
    size_t cap = 0, wcap = 0;

    if (!f) {
        port_fatal("%s: can't read it\n", path);
    }
    while (fgets(line, sizeof line, f)) {
        char name[64], kind;
        unsigned long frame, a = 0, b = 0;
        int n, h, used;

        if (sscanf(line, "%lu %c %63s %n", &frame, &kind, name, &used) < 3) {
            continue;
        }
        for (h = 0; h < PORT_TIMING_HOOKS; h++) {
            if (strcmp(hooks[h].name, name) == 0) {
                break;
            }
        }
        if (h == PORT_TIMING_HOOKS) {
            continue;
        }
        if (nev == cap) {
            cap = cap ? cap * 2 : 1 << 16;
            ev = realloc(ev, cap * sizeof *ev);
            if (!ev) {
                port_fatal("out of memory\n");
            }
        }
        if (kind == 'M') {
            char *p = line + used, *end;
            unsigned long count = strtoul(p, &end, 10);

            a = nwords;
            b = count;
            p = end;
            for (unsigned long k = 0; k < count; k++) {
                if (nwords == wcap) {
                    wcap = wcap ? wcap * 2 : 4096;
                    words = realloc(words, wcap * sizeof *words);
                    if (!words) {
                        port_fatal("out of memory\n");
                    }
                }
                words[nwords++] = (uint32_t) strtoul(p, &end, 10);
                p = end;
            }
        } else {
            n = sscanf(line + used, "%lu %lu", &a, &b);
            (void) n;
        }
        if (h == PORT_T_VSYNC_CB) {
            if (frame >= vsync_cb_n) {
                uint32_t n = ((uint32_t) frame + 4096) & ~7u;

                vsync_cb_frames = realloc(vsync_cb_frames, n / 8 + 1);
                if (!vsync_cb_frames) {
                    port_fatal("out of memory\n");
                }
                memset(vsync_cb_frames + vsync_cb_n / 8, 0, n / 8 + 1 - vsync_cb_n / 8);
                vsync_cb_n = n;
            }
            vsync_cb_frames[frame / 8] |= 1 << (frame % 8);
            continue;
        }
        ev[nev].frame = (uint32_t) frame;
        ev[nev].a = (uint32_t) a;
        ev[nev].b = (uint32_t) b;
        ev[nev].hook = (uint8_t) h;
        ev[nev].kind = kind;
        nev++;
    }
    fclose(f);
    active = 1;
    if (getenv("PORT_TIMING_LOG")) {
        sscanf(getenv("PORT_TIMING_LOG"), "%u-%u", &log_from, &log_to);
    }
    libgpu_port_set_timing(gpu_call);
    port_timing_set_callback(PORT_T_DRAWSYNC_CB, gpu_drawsync_cb);
    atexit(summary);
    port_log("timing: %zu events from %s\n", nev, path);
}

void port_timing_set_callback(int hook, void (*fn)(uint32_t a0, uint32_t a1)) {
    deliver[hook] = fn;
}

static void report(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void report(const char *fmt, ...) {
    va_list ap;

    if (reports++ < 60 && !host_quiet) {
        fputs("timing: ", stderr);
        va_start(ap, fmt);
        vfprintf(stderr, fmt, ap);
        va_end(ap);
    }
}

/* the vertical blanks to the emulator's frame (port_vblanks == frame - 1) */
static void sync_to(uint32_t frame) {
    if (frame == 0) {
        return;
    }
    while (port_vblanks + 1 < frame) {
        port_vblank();
    }
    if (port_vblanks + 1 > frame) {
        late++;
        report("frame %u: the port is at %u (late)\n", frame, port_vblanks + 1);
    }
}

/* the emulator's callbacks before event `upto` (index), or in frames up
   to `frame` */
static void callbacks(size_t upto, uint32_t frame) {
    while (icur < nev && (icur < upto || ev[icur].frame <= frame)) {
        Event *e = &ev[icur++];

        if (e->kind != 'I') {
            continue;
        }
        if (icur - 1 >= upto) {
            /* (in a vertical blank: due by its frame's end) */
        } else {
            sync_to(e->frame);
        }
        if (deliver[e->hook]) {
            delivered++;
            deliver[e->hook](e->a, e->b);
        }
    }
}

void port_timing_vblank(uint32_t frame) {
    if (active) {
        callbacks(0, frame);
    }
}

/* --draw-distance's pass (distance.c): the library calls it makes aren't
   the game's, so they don't follow the emulator's nor count in the state's
   digest; counted, by hook */
int host_timing_quiet;
unsigned long host_timing_quiet_calls[PORT_TIMING_HOOKS];

void port_timing_check(int hook, uint32_t value) {
    static int differ;
    uint32_t v;
    char kind = strchr(hooks[hook].flags, 'R') ? 'R' : 'E';

    if (host_timing_quiet) {
        host_timing_quiet_calls[hook]++;
        return;
    }
    host_state_call(hook, value);
    if (port_timing_call(hook, kind, -1, &v) && v != value && differ++ < 10) {
        fprintf(stderr, "timing: frame %u: %s gives 0x%X on the port, 0x%X in the emulator%s\n", port_vblanks + 1,
                hooks[hook].name, value, v, differ == 1 ? " (the first to differ)" : "");
    }
}

const char *host_timing_name(int hook) { return hooks[hook].name; }

/* (common.h) the frame of the emulator's next call, which comes right
   after: what the game's counter of vertical blanks says there */
/* (common.h) the frame of the emulator's entry into fn, a hook's symbol */
void port_timing_mark(const char *fn) {
    int h;

    if (!active) {
        return;
    }
    for (h = 0; h < PORT_TIMING_HOOKS; h++) {
        if (strcmp(hooks[h].psx, fn) == 0 && hooks[h].flags[0] == 'E') {
            port_timing_call(h, 'E', -1, NULL);
            return;
        }
    }
    port_fatal("port_timing_mark: no hook for %s\n", fn);
}

/* (common.h) the frame of the emulator's return from fn, a hook's symbol */
void port_timing_return(const char *fn) {
    int h;

    if (!active) {
        return;
    }
    for (h = 0; h < PORT_TIMING_HOOKS; h++) {
        if (strcmp(hooks[h].psx, fn) == 0 && strchr(hooks[h].flags, 'R')) {
            port_timing_call(h, 'R', -1, NULL);
            return;
        }
    }
    port_fatal("port_timing_return: no hook for %s\n", fn);
}

void port_timing_now(void) {
    size_t i;

    if (!active) {
        return;
    }
    for (i = cur; i < nev; i++) {
        if (ev[i].kind != 'I' && ev[i].kind != 'M') {
            sync_to(ev[i].frame);
            return;
        }
    }
}

int port_timing_vsync_callback(uint32_t frame) {
    uint32_t f = frame + 1;

    if (!active || !vsync_cb_frames) {
        return -1;
    }
    if (f >= vsync_cb_n) {
        return 1; /* (past the trace's end: as the port would) */
    }
    return vsync_cb_frames[f / 8] >> (f % 8) & 1;
}

int port_timing_following(void) {
    return active;
}

int port_timing_call(int hook, char kind, long key, uint32_t *value) {
    size_t i;
    int sync_only;

    if (host_timing_quiet) {
        host_timing_quiet_calls[hook]++;
        return 0;
    }
    if (!active) {
        return 0;
    }
    if (port_vblanks + 1 >= log_from && port_vblanks + 1 <= log_to) {
        fprintf(stderr, "timing: frame %u: the port's %s %c (%ld); the emulator's next: frame %u %s %c %u\n",
                port_vblanks + 1, hooks[hook].name, kind, key, cur < nev ? ev[cur].frame : 0,
                cur < nev ? hooks[ev[cur].hook].name : "-", cur < nev ? ev[cur].kind : '-', cur < nev ? ev[cur].a : 0);
    }
    sync_only = strchr(hooks[hook].flags, 'S') != NULL;
    for (i = cur; i < nev; i++) {
        if (ev[i].hook == hook && ev[i].kind == kind && (key < 0 || ev[i].a == (uint32_t) key)) {
            break;
        }
        if (sync_only && ev[i].kind != 'I' && ev[i].kind != 'M' && !strchr(hooks[ev[i].hook].flags, 'S')) {
            return 0;
        }
    }
    if (i == nev && sync_only) {
        return 0;
    }
    if (i == nev) {
        extra++;
        if (extra <= 5) {
            report("%s %c (%ld): no such call left in the emulator's run (frame %u)\n", hooks[hook].name, kind,
                   key, port_vblanks + 1);
        }
        return 0;
    }
    if (i > cur) {
        size_t k, n = 0;

        for (k = cur; k < i; k++) {
            n += ev[k].kind != 'I' && ev[k].kind != 'M' && !strchr(hooks[ev[k].hook].flags, 'S');
        }
        if (n && reports < 60) {
            report("frame %u: %zu of the emulator's calls passed over, to its frame %u (%s %c)\n", port_vblanks + 1,
                   n, ev[i].frame, hooks[hook].name, kind);
        }
        skipped += n;
    }
    callbacks(i, 0);
    cur = i + 1;
    sync_to(ev[i].frame);
    matched++;
    if (hook == PORT_T_VSYNC && kind == 'E') {
        host_digest_point(ev[i].frame); /* (--digest-at's dumps: psx_run's $PSX_RUN_RAM_AT) */
    }
    if (value) {
        *value = ev[i].a;
    }
    /* what the call wrote (M), right after its return */
    if (cur < nev && ev[cur].kind == 'M' && ev[cur].hook == hook) {
        mem_last[hook] = &words[ev[cur].a];
        mem_last_n[hook] = ev[cur].b;
        cur++;
    } else {
        mem_last[hook] = NULL;
        mem_last_n[hook] = 0;
    }
    return 1;
}

const uint32_t *port_timing_words(int hook, uint32_t *n) {
    *n = mem_last_n[hook];
    return mem_last[hook];
}
