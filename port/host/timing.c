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

/* the hooks: the port's name, the PlayStation's symbol, psx_run's flags */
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
    /* 48EB4's movie player, the port's call of which isn't seen: for the
       end of a movie the port skips (port_timing_resume_movie) */
    [PORT_T_MOVIE] = {"Movie", "func_80058ECC", "R"},
    [PORT_T_CDSEARCHFILE] = {"CdSearchFile", "CdSearchFile", "R"},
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
static int suspended;
static void (*deliver[PORT_TIMING_HOOKS])(uint32_t a0, uint32_t a1);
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

static int gpu_drawsync(uint32_t *value) {
    return port_timing_call(PORT_T_DRAWSYNC, 'R', -1, value);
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
    libgpu_port_set_timing(gpu_drawsync);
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
    if (active && !suspended) {
        callbacks(0, frame);
    }
}

int port_timing_following(void) {
    return active && !suspended;
}

void port_timing_suspend(void) {
    if (active && !suspended) {
        suspended = 1;
        libgpu_port_set_timing(NULL); /* (the port's own DrawSync callbacks meanwhile) */
        report("frame %u: a movie: the port's calls not followed until its end\n", port_vblanks + 1);
    }
}

void port_timing_resume_movie(void) {
    size_t m, i;

    if (!active || !suspended) {
        return;
    }
    for (m = cur; m < nev && !(ev[m].hook == PORT_T_MOVIE && ev[m].kind == 'R'); m++) {
    }
    if (m == nev) {
        report("frame %u: the emulator's movie doesn't end\n", port_vblanks + 1);
        suspended = 0;
        libgpu_port_set_timing(gpu_drawsync);
        return;
    }
    /* back to the CdControlB(CdlPause) before it (func_80058784's last):
       the port's frame brought to its, the emulator's callbacks before it
       passed over (the port's own were made) */
    for (i = m; i > cur && !(ev[i].hook == PORT_T_CDCONTROLB && ev[i].kind == 'R'); i--) {
    }
    report("frame %u: the movie ends at the emulator's frame %u\n", port_vblanks + 1, ev[i].frame);
    sync_to(ev[i].frame);
    if (icur < i) {
        icur = i;
    }
    cur = i;
    suspended = 0;
    libgpu_port_set_timing(gpu_drawsync);
}

int port_timing_call(int hook, char kind, long key, uint32_t *value) {
    size_t i;

    if (!active || suspended) {
        return 0;
    }
    if (port_vblanks + 1 >= log_from && port_vblanks + 1 <= log_to) {
        fprintf(stderr, "timing: frame %u: the port's %s %c (%ld); the emulator's next: frame %u %s %c %u\n",
                port_vblanks + 1, hooks[hook].name, kind, key, cur < nev ? ev[cur].frame : 0,
                cur < nev ? hooks[ev[cur].hook].name : "-", cur < nev ? ev[cur].kind : '-', cur < nev ? ev[cur].a : 0);
    }
    for (i = cur; i < nev; i++) {
        if (ev[i].hook == hook && ev[i].kind == kind && (key < 0 || ev[i].a == (uint32_t) key)) {
            break;
        }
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
            n += ev[k].kind != 'I' && ev[k].kind != 'M';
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
