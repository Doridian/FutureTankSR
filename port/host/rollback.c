/* FutureTankSR: the game on a fiber of its own, and snapshots of its state
 * between frames (docs/NETPLAY.md, "Rollback"), after Fuse64's
 * port/host/rollback.c and state.c (the same author, AGPL-3.0: NOTICES.md).
 *
 * The game's loop owns the stack it runs on: its VSync() is the frame
 * (port/psyq/libetc.c), deep in its own calls, and never returns to the
 * host.  In a build with -DPORT_ROLLBACK=ON main.c runs sr_main on a
 * fiber with a stack of its own (the switch: ucontext on Linux, rb_ctx.c's
 * on Windows and macOS, Emscripten's fibers on WebAssembly), and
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
 *   top (the game's and the libraries' locals, VSync's callers'); on
 *   WebAssembly also its Asyncify buffer as far as it is filled (the wasm
 *   frames' locals, which aren't in linear memory's stack).
 *
 * On the page a wait for the browser (an animation frame, a piece of the
 * disc's file) unwinds the stack to the browser's event loop and rewinds
 * it after, which Emscripten does only from the loop's own context, not a
 * fiber's: the game's waits run on the loop (host_rb_on_loop, web.c).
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
#include "rb_ctx.h"
#if defined(__EMSCRIPTEN__)
#define RB_EM 1
#include <emscripten/fiber.h>
#elif defined(PORT_RB_HAVE_CTX) && (defined(PORT_RB_CTX) || !defined(__linux__))
#define RB_CTX 1
#else
#define RB_UC 1
#include <ucontext.h>
#endif

#include "spu.h"
#include "libspu_port.h"

unsigned char *port_lib_heap(size_t *used); /* port/psyq/lib_heap.c's */
const char *port_lib_heap_var(void);

/* gamevars.c's */
size_t host_game_state_size(void);
void host_game_state_save(void *buf);
void host_game_state_restore(const void *buf);
const char *host_game_state_differs(const void *buf);
/* state.c's */
void host_state_calls_get(uint64_t v[4]);
void host_state_calls_set(const uint64_t v[4]);

/* the libraries' sections (port/include/lib_sections.h) */
#if defined(__APPLE__)
extern char __start_sr_ldata[] __asm("section$start$__DATA$sr_ldata");
extern char __stop_sr_ldata[] __asm("section$end$__DATA$sr_ldata");
extern char __start_sr_lbss[] __asm("section$start$__DATA$sr_lbss");
extern char __stop_sr_lbss[] __asm("section$end$__DATA$sr_lbss");
#elif defined(_WIN32)
/* (the markers, by the pragma as the variables: a section attribute would
   make the bss's markers initialized data, a section apart) */
#pragma clang section data = "sr_ldata$a" bss = "sr_lbss$a"
char __start_sr_ldata[1] = { 1 };
char __start_sr_lbss[1];
#pragma clang section data = "sr_ldata$z" bss = "sr_lbss$z"
char __stop_sr_ldata[1] = { 1 };
char __stop_sr_lbss[1];
#pragma clang section data = "" bss = ""
#else
extern char __start_sr_ldata[], __stop_sr_ldata[];
extern char __start_sr_lbss[], __stop_sr_lbss[];
#endif

int host_resim;         /* a frame played again: not shown, not heard */
int host_rb_check;      /* --rollback-check D */
int host_rb_fiber;      /* the game on its fiber */

#ifdef RB_EM
#define STACK_SIZE (8u << 20)
#define ABUF_SIZE (1u << 20)   /* a context's Asyncify buffer */
#else
#define STACK_SIZE (32u << 20)
#endif
#define HEAP_MAX (8u << 20)     /* lib_heap.c's arena */

/* the two contexts: the host's loop and the game's fiber */
#if defined(RB_UC)
#define SWITCH_NAME "ucontext"
typedef ucontext_t RbCtx;
#elif defined(RB_CTX)
#define SWITCH_NAME "its own switch"
typedef void *RbCtx;            /* the stack pointer it was switched away at */
#else
#define SWITCH_NAME "Emscripten's fibers"
typedef emscripten_fiber_t RbCtx;
static char loop_abuf[ABUF_SIZE] __attribute__((aligned(16)));
static char game_abuf[ABUF_SIZE] __attribute__((aligned(16)));
#endif
static RbCtx loop_uc, game_uc;
static char *stack;
#ifdef RB_UC
static const char *game_sp;  /* where the game's stack was when it last yielded */
#endif
static void (*game_entry)(void);
static int in_game;          /* the game's fiber is running */
static void (*loop_fn)(void *); /* host_rb_on_loop's call */
static void *loop_arg;
static void ctx_init(void);

typedef struct {
    uint32_t frame;          /* port_vblanks at the boundary */
    uint64_t digest;         /* of the state but the stack */
    char *game, *ldata, *lbss, *spu, *stack, *heap, *abuf;
    size_t nstack, nheap, nabuf;
    size_t cstack, cheap, cabuf; /* (their buffers' sizes, grown as needed) */
    RbCtx uc;
    uint32_t audio_frac;
    uint64_t calls[4];       /* state.c's digests of the frame's rand() calls */
} Snap;

static void to_game(void) {
    in_game = 1;
#if defined(RB_UC)
    swapcontext(&loop_uc, &game_uc);
#elif defined(RB_CTX)
    port_ctx_swap(&loop_uc, &game_uc);
#else
    emscripten_fiber_swap(&loop_uc, &game_uc);
#endif
    in_game = 0;
}

static void to_loop(void) {
#if defined(RB_UC)
    swapcontext(&game_uc, &loop_uc);
#elif defined(RB_CTX)
    port_ctx_swap(&game_uc, &loop_uc);
#else
    emscripten_fiber_swap(&game_uc, &loop_uc);
#endif
}

/* the lowest byte of the game's stack in use while it is suspended */
static const char *game_low(void) {
#if defined(RB_UC)
    return game_sp;
#elif defined(RB_CTX)
    return game_uc;
#else
    return game_uc.stack_ptr;
#endif
}

/* *p at least n bytes */
static void grow(char **p, size_t *cap, size_t n) {
    if (n > *cap) {
        free(*p);
        *cap = n + n / 4;
        *p = malloc(*cap);
        if (!*p)
            port_fatal("rollback: out of memory for the snapshots\n");
    }
}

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
    if (!s->game || !s->ldata || !s->lbss || !s->spu)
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
    grow(&s->heap, &s->cheap, s->nheap);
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
    s->nstack = (size_t) (top - game_low());
    grow(&s->stack, &s->cstack, s->nstack);
    memcpy(s->stack, game_low(), s->nstack);
    s->uc = game_uc;
#ifdef RB_EM
    s->nabuf = (size_t) ((char *) game_uc.asyncify_data.stack_ptr - game_abuf);
    grow(&s->abuf, &s->cabuf, s->nabuf);
    memcpy(s->abuf, game_abuf, s->nabuf);
#endif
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
#ifdef RB_EM
    memcpy(game_abuf, s->abuf, s->nabuf);
#endif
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
        cur.heap = NULL, cur.cheap = 0;
        host_game_state_save(cur.game);
        memcpy(cur.ldata, __start_sr_ldata, ldata_n);
        memcpy(cur.lbss, __start_sr_lbss, lbss_n);
        memcpy(cur.spu, libspu_port_spu(), spu_n);
        cur.audio_frac = *host_audio_frac();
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
__attribute__((noinline)) void host_rb_yield(void) {
#ifdef RB_UC
    volatile char here = 0;
    game_sp = (const char *) &here - 256; /* (and swapcontext's own frame below) */
#endif
    to_loop();
}

/* fn(arg) on the host's loop: from the game's fiber, a switch to the loop,
   which calls it and switches back (the page's waits: a fiber can't) */
void host_rb_on_loop(void (*fn)(void *), void *arg) {
    if (!in_game) {
        fn(arg);
        return;
    }
    loop_fn = fn;
    loop_arg = arg;
    to_loop();
}

static void trampoline(void) {
    game_entry();
    port_log("main returned at frame %u\n", port_vblanks);
    exit(0);
}
#if !defined(RB_UC)
static void trampoline_arg(void *arg) {
    (void) arg;
    trampoline();
}
#endif

/* at the end (main.c's, and atexit: Emscripten's exit from a fiber runs no
   atexit functions) */
void host_rb_report(void) {
    static int done;

    if (done++) {
        return;
    }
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
    atexit(host_rb_report);
    game_entry = entry;
    ctx_init();
    host_rb_fiber = 1;
    for (;;) {
        to_game();
        if (loop_fn) {
            void (*fn)(void *) = loop_fn;

            loop_fn = NULL;
            fn(loop_arg);
            continue;
        }
        boundary();
    }
}

/* the game's fiber, to run game_entry from its first to_game() */
static void ctx_init(void) {
#if defined(RB_UC)
    getcontext(&game_uc);
    game_uc.uc_stack.ss_sp = stack;
    game_uc.uc_stack.ss_size = STACK_SIZE;
    game_uc.uc_link = NULL;
    makecontext(&game_uc, trampoline, 0);
#elif defined(RB_CTX)
    game_uc = port_ctx_make(stack, STACK_SIZE, trampoline_arg, NULL);
#else
    emscripten_fiber_init_from_current_context(&loop_uc, loop_abuf, ABUF_SIZE);
    emscripten_fiber_init(&game_uc, trampoline_arg, NULL, stack, STACK_SIZE, game_abuf, ABUF_SIZE);
#endif
#ifdef RB_UC
    game_sp = stack + STACK_SIZE;
#endif
}

/* --rollback-selftest: without the disc, so that CI runs it on every
   package (the Windows, macOS and WebAssembly switches and the sections'
   bounds there run nowhere else).  The libraries' sections hold one of
   their variables; a "game" with ten doubles and a hash live across its
   yields (the callee-saved registers, the wasm locals) runs on the fiber;
   after 40 steps its stack and context are taken as a snapshot takes them,
   40 more steps run, the stack below the snapshot is scribbled over, the
   snapshot put back and the 40 steps played again: the same values. */
static volatile uint64_t st_out;

static uint64_t st_bits(double d) {
    uint64_t u;

    memcpy(&u, &d, sizeof u);
    return u;
}

static void st_game(void) {
    double s0 = 1, s1 = 2, s2 = 3, s3 = 4, s4 = 5, s5 = 6, s6 = 7, s7 = 8, s8 = 9, s9 = 10;
    uint64_t h = 1469598103934665603ull;

    for (unsigned i = 0;; i++) {
        volatile char frame[3000]; /* (a frame of some size on the stack) */

        s0 = s0 * 1.0000001 + i;
        s1 = s1 * 0.9999999 + s0;
        s2 = s2 + s1 / 3.0;
        s3 = s3 * 1.5 - s2 / 7.0;
        s4 = s4 + s3 * 0.25;
        s5 = s5 - s4 / 11.0;
        s6 = s6 * 0.5 + s5;
        s7 = s7 + s6 / 13.0;
        s8 = s8 * 1.25 - s7 / 17.0;
        s9 = s9 + s8 * 0.125;
        frame[i % sizeof frame] = (char) i;
        h = (h ^ i ^ (uint64_t) frame[(i * 7) % sizeof frame]) * 1099511628211ull;
        st_out = h ^ st_bits(s0) ^ st_bits(s1) ^ st_bits(s2) ^ st_bits(s3) ^ st_bits(s4) ^ st_bits(s5) ^
                 st_bits(s6) ^ st_bits(s7) ^ st_bits(s8) ^ st_bits(s9);
        host_rb_yield();
    }
}

static int selftest(void) {
    enum { N = 40 };
    static uint64_t first[2 * N], again[N];
    const char *why = NULL;
    const char *v = port_lib_heap_var();
    /* (through variables: the compiler takes two arrays' order for known) */
    const char *volatile d0 = __start_sr_ldata, *volatile d1 = __stop_sr_ldata;
    const char *volatile b0 = __start_sr_lbss, *volatile b1 = __stop_sr_lbss;
    Snap s;
    size_t below;
    int i;

    memset(&s, 0, sizeof s);
    if (!(d0 < d1 && b0 < b1))
        why = "the libraries' sections are empty";
    else if (!(v >= b0 && v < b1))
        why = "a variable of the libraries' isn't in their section";
    stack = malloc(STACK_SIZE);
    if (!stack)
        port_fatal("rollback: no stack\n");
    game_entry = st_game;
    ctx_init();
    for (i = 0; i < N; i++) {
        to_game();
        first[i] = st_out;
    }
    s.nstack = (size_t) (stack + STACK_SIZE - game_low());
    grow(&s.stack, &s.cstack, s.nstack);
    memcpy(s.stack, game_low(), s.nstack);
    s.uc = game_uc;
#ifdef RB_EM
    s.nabuf = (size_t) ((char *) game_uc.asyncify_data.stack_ptr - game_abuf);
    grow(&s.abuf, &s.cabuf, s.nabuf);
    memcpy(s.abuf, game_abuf, s.nabuf);
#endif
    for (i = 0; i < N; i++) {
        to_game();
        first[N + i] = st_out;
    }
    below = STACK_SIZE - s.nstack;
    memset(stack, 0xA5, below);
    memcpy(stack + below, s.stack, s.nstack);
    game_uc = s.uc;
#ifdef RB_EM
    memset(game_abuf, 0xA5, sizeof game_abuf);
    memcpy(game_abuf, s.abuf, s.nabuf);
#endif
    st_out = first[N - 1];
    for (i = 0; i < N; i++) {
        to_game();
        again[i] = st_out;
    }
    if (!why && memcmp(again, first + N, sizeof again))
        why = "the steps after a restore differ from the first time";
    if (!why && (first[0] == first[1] || first[1] == first[2]))
        why = "the steps give nothing";
    if (why) {
        fprintf(stderr, "rollback self-test: FAILED (%s): %s\n", SWITCH_NAME, why);
        return 1;
    }
    printf("rollback self-test: ok (%s; the libraries' sections %zu + %zu bytes; %d steps, a restore after "
           "the %d-th: %zu bytes of stack, the same steps again)\n",
           SWITCH_NAME, (size_t) (d1 - d0), (size_t) (b1 - b0),
           2 * N, N, s.nstack);
    return 0;
}

int host_rb_option(int argc, char **argv, int *i) {
    if (strcmp(argv[*i], "--rollback-check") == 0 && *i + 1 < argc) {
        host_rb_check = atoi(argv[++*i]);
        if (host_rb_check < 1 || host_rb_check > 64)
            port_fatal("--rollback-check: 1 to 64 frames\n");
        return 1;
    }
    if (strcmp(argv[*i], "--rollback-selftest") == 0) {
        exit(selftest());
    }
    return 0;
}

#else

void host_rb_on_loop(void (*fn)(void *), void *arg) {
    fn(arg);
}

int host_rb_option(int argc, char **argv, int *i) {
    (void) argc;
    if (strcmp(argv[*i], "--rollback-check") == 0 || strcmp(argv[*i], "--rollback-selftest") == 0)
        port_fatal("%s: not in this build (-DPORT_ROLLBACK=ON)\n", argv[*i]);
    return 0;
}

#endif
