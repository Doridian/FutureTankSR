/* FutureTankSR: the game on a fiber of its own, and snapshots of its state
 * between frames (docs/NETPLAY.md, "Rollback"), after Fuse64's
 * port/host/rollback.c and state.c (the same author, AGPL-3.0: NOTICES.md).
 *
 * The game's loop owns the stack it runs on: its VSync() is the frame
 * (port/psyq/libetc.c), deep in its own calls, and never returns to the
 * host.  In a build with -DPORT_ROLLBACK=ON (Linux: ucontext and ELF's
 * sections) main.c runs sr_main on a fiber with a stack of its own, and
 * each vertical blank (port_host_vblank, before anything of it) switches
 * back to the host's loop here.  Between the two, the game is suspended at
 * a frame's boundary, and its whole state is:
 *
 * - the game's variables, the scratchpad and the GTE (gamevars.c's);
 * - the libraries' variables (port/psyq, port/gte, libgpu.c, port/spu,
 *   port/mdec, port/xa), in the sections sr_ldata and sr_lbss
 *   (port/include/lib_sections.h);
 * - the SPU (a struct on the heap, its pointers set once: spu.c);
 * - the host's few that the game's next frames read: the vertical blanks
 *   so far, audio.c's samples-a-frame fraction;
 * - the fiber's context and its stack from where it was suspended to its
 *   top (the game's and the libraries' locals, VSync's callers').
 *
 * Not in it: what is only drawn or heard (the renderers, VRAM, the
 * picture, the sound played), the input sources, the files written.  VRAM
 * is the GPU's: the game uploads to it and draws into it, and never reads
 * it back (StoreImage and MoveImage aren't called), so a frame played
 * again draws the same into it.
 *
 * --rollback-check D: after every frame from the D-th, the state before
 * the frame D earlier is restored and the D frames are played again (not
 * shown, not heard), each one's state compared with the first time's; the
 * first that differs is reported and the run stops.  With --state-log the
 * file is the same as without (the frames played again write nothing).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

#ifdef PORT_ROLLBACK
#include <ucontext.h>

#include "spu.h"
#include "libspu_port.h"

unsigned char *port_lib_heap(size_t *used); /* port/psyq/lib_heap.c's */

/* gamevars.c's */
size_t host_game_state_size(void);
void host_game_state_save(void *buf);
void host_game_state_restore(const void *buf);
const char *host_game_state_differs(const void *buf);
/* state.c's */
void host_state_calls_get(uint64_t v[4]);
void host_state_calls_set(const uint64_t v[4]);

extern char __start_sr_ldata[], __stop_sr_ldata[];
extern char __start_sr_lbss[], __stop_sr_lbss[];

int host_resim;         /* a frame played again: not shown, not heard */
int host_rb_check;      /* --rollback-check D */
int host_rb_fiber;      /* the game on its fiber */

#define STACK_SIZE (32u << 20)
#define HEAP_MAX (8u << 20)     /* lib_heap.c's arena */

static ucontext_t loop_uc, game_uc;
static char *stack;
static const char *game_sp;  /* where the game's stack was when it last yielded */
static void (*game_entry)(void);

typedef struct {
    uint32_t frame;          /* port_vblanks at the boundary */
    uint64_t digest;         /* of the state but the stack */
    char *game, *ldata, *lbss, *spu, *stack, *heap;
    size_t nstack, nheap;
    ucontext_t uc;
    uint32_t audio_frac;
    uint64_t calls[4];       /* state.c's digests of the frame's rand() calls */
} Snap;

static Snap *ring;
static int nring;
static size_t game_n, ldata_n, lbss_n, spu_n;

static uint64_t fnv(uint64_t h, const void *p, size_t n) {
    const unsigned char *b = p;
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        uint64_t w;
        memcpy(&w, b + i, 8);
        h = (h ^ w) * 0x100000001b3ull;
        h ^= h >> 29;
    }
    for (; i < n; i++)
        h = (h ^ b[i]) * 0x100000001b3ull;
    return h;
}

static void snap_alloc(Snap *s) {
    s->game = malloc(game_n);
    s->ldata = malloc(ldata_n);
    s->lbss = malloc(lbss_n);
    s->spu = malloc(spu_n);
    s->stack = malloc(STACK_SIZE);
    s->heap = malloc(HEAP_MAX);
    if (!s->game || !s->ldata || !s->lbss || !s->spu || !s->stack || !s->heap)
        port_fatal("rollback: out of memory for the snapshots\n");
}

/* the parts' digest: what two plays of a frame must agree on */
static uint64_t snap_digest(const Snap *s) {
    uint64_t h = 0xcbf29ce484222325ull;
    h = fnv(h, s->game, game_n);
    h = fnv(h, s->ldata, ldata_n);
    h = fnv(h, s->lbss, lbss_n);
    h = fnv(h, s->spu, spu_n);
    h = fnv(h, &s->audio_frac, sizeof s->audio_frac);
    h = fnv(h, s->heap, s->nheap);
    return h;
}

/* the libraries' heap as far as it is used (its top is in sr_lbss) */
static void heap_save(Snap *s) {
    const unsigned char *h = port_lib_heap(&s->nheap);
    if (s->nheap > HEAP_MAX)
        port_fatal("rollback: the libraries' heap is past %u bytes\n", HEAP_MAX);
    memcpy(s->heap, h, s->nheap);
}

static void save(Snap *s) {
    const char *top = stack + STACK_SIZE;
    s->frame = port_vblanks;
    host_game_state_save(s->game);
    memcpy(s->ldata, __start_sr_ldata, ldata_n);
    memcpy(s->lbss, __start_sr_lbss, lbss_n);
    memcpy(s->spu, libspu_port_spu(), spu_n);
    s->audio_frac = *host_audio_frac();
    host_state_calls_get(s->calls);
    heap_save(s);
    s->nstack = (size_t) (top - game_sp);
    memcpy(s->stack, game_sp, s->nstack);
    s->uc = game_uc;
    s->digest = snap_digest(s);
}

static void restore(const Snap *s) {
    port_vblanks = s->frame;
    host_game_state_restore(s->game);
    memcpy(__start_sr_ldata, s->ldata, ldata_n);
    memcpy(__start_sr_lbss, s->lbss, lbss_n);
    memcpy(libspu_port_spu(), s->spu, spu_n);
    *host_audio_frac() = s->audio_frac;
    host_state_calls_set(s->calls);
    {
        size_t used;
        memcpy(port_lib_heap(&used), s->heap, s->nheap);
    }
    memcpy(stack + STACK_SIZE - s->nstack, s->stack, s->nstack);
    game_uc = s->uc;
}

/* the check's frames: the one played again to, and the boundary stats */
static uint32_t resim_to;
static unsigned long checked, replays;

/* an online match's rollback (netplay.c): its boundary, the snapshots it
   keeps (frame % slots) */
void (*host_rb_hook)(void);
int host_rb_slots;

void host_rb_save(uint32_t frame) {
    save(&ring[frame % (uint32_t) nring]);
}

/* (on the host's stack: host_rb_hook's) */
void host_rb_restore(uint32_t frame) {
    if (ring[frame % (uint32_t) nring].frame != frame)
        port_fatal("rollback: no snapshot of frame %u\n", frame);
    restore(&ring[frame % (uint32_t) nring]);
}

/* each boundary, on the host's stack: the snapshot, and the check's turn */
static void boundary(void) {
    Snap *s = &ring[port_vblanks % nring];

    if (host_rb_hook) {
        host_rb_hook();
        return;
    }

    if (host_resim) {
        Snap cur;
        /* (the frame's state as played again, against the first time's) */
        cur = *s;
        cur.game = malloc(game_n), cur.ldata = malloc(ldata_n), cur.lbss = malloc(lbss_n), cur.spu = malloc(spu_n);
        cur.stack = s->stack; /* (not compared) */
        host_game_state_save(cur.game);
        memcpy(cur.ldata, __start_sr_ldata, ldata_n);
        memcpy(cur.lbss, __start_sr_lbss, lbss_n);
        memcpy(cur.spu, libspu_port_spu(), spu_n);
        cur.audio_frac = *host_audio_frac();
        cur.heap = malloc(HEAP_MAX);
        heap_save(&cur);
        if (s->frame != port_vblanks || snap_digest(&cur) != s->digest) {
            const char *what = memcmp(cur.game, s->game, game_n) ? host_game_state_differs(s->game)
                             : memcmp(cur.ldata, s->ldata, ldata_n) ? "the libraries' data"
                             : memcmp(cur.lbss, s->lbss, lbss_n) ? "the libraries' bss"
                             : memcmp(cur.spu, s->spu, spu_n) ? "the SPU"
                             : cur.nheap != s->nheap || memcmp(cur.heap, s->heap, s->nheap) ? "the libraries' heap"
                             : "audio.c's fraction";
            size_t off = 0;
            if (memcmp(cur.lbss, s->lbss, lbss_n) && !memcmp(cur.ldata, s->ldata, ldata_n)) {
                while (off < lbss_n && cur.lbss[off] == s->lbss[off])
                    off++;
            } else if (memcmp(cur.ldata, s->ldata, ldata_n)) {
                while (off < ldata_n && cur.ldata[off] == s->ldata[off])
                    off++;
            }
            port_fatal("rollback: frame %u played again differs (%s, offset 0x%zx) after %lu frames checked\n",
                       port_vblanks, what ? what : "?", off, checked);
        }
        free(cur.game), free(cur.ldata), free(cur.lbss), free(cur.spu), free(cur.heap);
        checked++;
        if (port_vblanks == resim_to) {
            host_resim = 0;
        }
        return;
    }
    save(s);
    if (host_rb_check && port_vblanks >= (uint32_t) host_rb_check + 1) {
        /* the state D frames ago, and those frames again */
        resim_to = port_vblanks;
        replays++;
        restore(&ring[(port_vblanks - (uint32_t) host_rb_check) % nring]);
        host_resim = 1;
    }
}

/* the game's side: the end of its frame (port_host_vblank's start) */
void host_rb_yield(void) {
    volatile char here = 0;
    game_sp = (const char *) &here - 256; /* (and swapcontext's own frame below) */
    swapcontext(&game_uc, &loop_uc);
}

static void trampoline(void) {
    game_entry();
    port_log("main returned at frame %u\n", port_vblanks);
    exit(0);
}

static void report(void) {
    if (host_rb_check && !host_rb_hook)
        port_log("rollback: %lu frames played again (%lu rollbacks of %d frames), each the same as the first time\n",
                 checked, replays, host_rb_check);
}

/* main.c's: the game on the fiber, the host's loop here */
void host_rb_run(void (*entry)(void)) {
    game_n = host_game_state_size();
    ldata_n = (size_t) (__stop_sr_ldata - __start_sr_ldata);
    lbss_n = (size_t) (__stop_sr_lbss - __start_sr_lbss);
    spu_n = psxspu_state_size();
    nring = host_rb_check ? host_rb_check + 2 : host_rb_slots;
    ring = calloc((size_t) nring, sizeof *ring);
    for (int i = 0; i < nring; i++)
        snap_alloc(&ring[i]);
    port_log("rollback: snapshots of %zu + %zu + %zu + %zu bytes, the libraries' heap and the stack, %d of them\n",
             game_n, ldata_n, lbss_n, spu_n, nring);
    stack = malloc(STACK_SIZE);
    if (!stack)
        port_fatal("rollback: no stack\n");
    atexit(report);
    game_entry = entry;
    getcontext(&game_uc);
    game_uc.uc_stack.ss_sp = stack;
    game_uc.uc_stack.ss_size = STACK_SIZE;
    game_uc.uc_link = NULL;
    makecontext(&game_uc, trampoline, 0);
    game_sp = stack + STACK_SIZE;
    host_rb_fiber = 1;
    for (;;) {
        swapcontext(&loop_uc, &game_uc);
        boundary();
    }
}

int host_rb_option(int argc, char **argv, int *i) {
    if (strcmp(argv[*i], "--rollback-check") == 0 && *i + 1 < argc) {
        host_rb_check = atoi(argv[++*i]);
        if (host_rb_check < 1 || host_rb_check > 64)
            port_fatal("--rollback-check: 1 to 64 frames\n");
        return 1;
    }
    return 0;
}

#else

int host_rb_option(int argc, char **argv, int *i) {
    (void) argc;
    if (strcmp(argv[*i], "--rollback-check") == 0)
        port_fatal("--rollback-check: not in this build (-DPORT_ROLLBACK=ON)\n");
    return 0;
}

#endif
