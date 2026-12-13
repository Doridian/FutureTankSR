/* FutureTankSR: the game's state, digested each frame (--state-log FILE).
 *
 * In a build with -DPORT_STATE_SECTIONS=ON every variable of the game's C
 * is in the sections sr_data and sr_bss (port/include/game_sections.h);
 * with the port's GTE's registers, that is all the state the game's code
 * reads and writes but for the scratchpad (its stack, rebuilt every
 * frame), what the libraries keep, and VRAM.  At the end of each vertical
 * blank a line "frame data bss gte n calls" goes to the file: 64-bit
 * digests of each, and of the frame's n calls to rand() and srand() (their
 * results and seeds: port_timing_check).  Two runs whose lines are the
 * same played the same game, frame by frame, whatever they drew: the
 * widescreen proof (docs/PORT.md, "Widescreen").  Pointers are among the
 * bytes, so the runs compared must have the same addresses (setarch -R: no
 * ASLR; the same binary).  --state-dump N writes frame N's sections to
 * FILE.N.data, FILE.N.bss, for finding the variable that differs (nm). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "gte.h"
#include "gte_macros.h"

/* (in a build with -DPORT_STATE_SECTIONS=ON; Mach-O has no weak undefined
   symbols, nor these names: none on macOS) */
#ifdef __APPLE__
static char *no_sections;
#define __start_sr_data no_sections
#define __stop_sr_data no_sections
#define __start_sr_bss no_sections
#define __stop_sr_bss no_sections
#else
extern char __start_sr_data[] __attribute__((weak)), __stop_sr_data[] __attribute__((weak));
extern char __start_sr_bss[] __attribute__((weak)), __stop_sr_bss[] __attribute__((weak));
#endif

static FILE *state_log;
static const char *state_path;
static long state_dump_frame = -1;
static uint64_t calls_digest;  /* rand()'s results and srand()'s seeds, the frame's */
static uint32_t ncalls;

/* a 64-bit digest of n bytes (words multiplied in, FNV-1a's prime) */
static uint64_t digest(const void *p, size_t n) {
    const unsigned char *b = p;
    uint64_t h = 0xcbf29ce484222325ull;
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

void host_state_open(const char *path) {
    if (!__start_sr_bss)
        port_fatal("--state-log: this build has the game's variables among the host's (cmake -DPORT_STATE_SECTIONS=ON)\n");
    state_path = path;
    state_log = fopen(path, "w");
    if (!state_log)
        port_fatal("can't write %s\n", path);
    port_log("state: sr_data %zu bytes, sr_bss %zu bytes\n", (size_t) (__stop_sr_data - __start_sr_data),
             (size_t) (__stop_sr_bss - __start_sr_bss));
}

void host_state_dump_at(long frame) { state_dump_frame = frame; }

static void dump(const char *ext, const char *a, const char *b) {
    char path[1100];
    snprintf(path, sizeof path, "%s.%ld.%s", state_path, state_dump_frame, ext);
    FILE *f = fopen(path, "wb");
    if (!f)
        port_fatal("can't write %s\n", path);
    fwrite(a, 1, (size_t) (b - a), f);
    fclose(f);
}

static uint64_t net_calls;    /* the same, since the last host_state_net_digest */
static uint32_t net_ncalls;

void host_state_call(int hook, uint32_t value) {
    uint32_t w[2] = {(uint32_t) hook, value};
    calls_digest = (calls_digest ^ digest(w, sizeof w)) * 0x100000001b3ull + ++ncalls;
    net_calls = (net_calls ^ ((uint64_t) value << 8 | (uint32_t) hook)) * 0x100000001b3ull + ++net_ncalls;
}

/* the frame's calls so far, both digests' (a snapshot's: rollback.c, so a
   frame played again counts its calls as the first time) */
void host_state_calls_get(uint64_t v[4]) {
    v[0] = calls_digest, v[1] = ncalls, v[2] = net_calls, v[3] = net_ncalls;
}

void host_state_calls_set(const uint64_t v[4]) {
    calls_digest = v[0], ncalls = (uint32_t) v[1], net_calls = v[2], net_ncalls = (uint32_t) v[3];
}

/* An online match's digest of a frame (netplay.c), in any build and the
   same on every host: no pointers, so not the variables' bytes, but the
   frame's rand() and srand() calls, the GTE's registers and the caller's
   bytes (the players' tanks, little-endian), all as little-endian bytes
   (FNV-1a, byte by byte: big-endian hosts give the same) */
static uint64_t fnv_bytes(uint64_t h, const unsigned char *b, size_t n) {
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 0x100000001b3ull;
    return h;
}

uint64_t host_state_net_digest(const void *extra, size_t n) {
    PsxGte *g = port_gte();
    unsigned char b[66 * 4];
    uint32_t v;
    uint64_t h;
    for (unsigned i = 0; i < 66; i++) {
        v = i < 32 ? psx_gte_read_data(g, i) : i < 64 ? psx_gte_read_ctrl(g, i - 32)
            : i == 64 ? net_ncalls : (uint32_t) (net_calls ^ (net_calls >> 32));
        b[i * 4] = (unsigned char) v;
        b[i * 4 + 1] = (unsigned char) (v >> 8);
        b[i * 4 + 2] = (unsigned char) (v >> 16);
        b[i * 4 + 3] = (unsigned char) (v >> 24);
    }
    h = fnv_bytes(0xcbf29ce484222325ull, b, sizeof b);
    h = fnv_bytes(h, extra, n);
    net_calls = 0;
    net_ncalls = 0;
    return h;
}

/* An online match's rollback (netplay.c) holds the lines back until their
   frames are confirmed: a frame played with a predicted pad may be played
   again, and its line written again over the first (host_state_hold, then
   host_state_release as frames are confirmed, and every line at the end) */
#define HOLD 64
static int hold;
static uint32_t held_from, held_to;     /* the lines held: frames [from, to) */
static char held[HOLD][128];

/* a frame played again without its line (--rollback-check): its calls
   counted afresh, as host_state_frame would */
void host_state_skip(void) {
    calls_digest = 0;
    ncalls = 0;
}

int host_state_on(void) {
    return state_log != NULL;
}

void host_state_hold(void) {
    hold = 1;
}

void host_state_release(uint32_t upto) {
    if (!state_log)
        return;
    if (upto > held_to)
        upto = held_to;
    for (; held_from < upto; held_from++)
        fputs(held[held_from % HOLD], state_log);
}

void host_state_frame(uint32_t frame) {
    if (!state_log)
        return;
    PsxGte *g = port_gte();
    uint32_t regs[64];
    for (unsigned i = 0; i < 32; i++) {
        regs[i] = psx_gte_read_data(g, i);
        regs[32 + i] = psx_gte_read_ctrl(g, i);
    }
    if (hold) {
        if (held_to == 0)
            held_from = frame;
        if (frame + 1 > held_to)
            held_to = frame + 1;
        if (held_to - held_from > HOLD)
            port_fatal("--state-log: more than %d frames unconfirmed\n", HOLD);
    }
    snprintf(hold ? held[frame % HOLD] : held[0], sizeof held[0], "%u %016llx %016llx %016llx %u %016llx\n", frame,
            (unsigned long long) digest(__start_sr_data, (size_t) (__stop_sr_data - __start_sr_data)),
            (unsigned long long) digest(__start_sr_bss, (size_t) (__stop_sr_bss - __start_sr_bss)),
            (unsigned long long) digest(regs, sizeof regs), ncalls, (unsigned long long) calls_digest);
    if (!hold)
        fputs(held[0], state_log);
    calls_digest = 0;
    ncalls = 0;
    if ((long) frame == state_dump_frame) {
        dump("data", __start_sr_data, __stop_sr_data);
        dump("bss", __start_sr_bss, __stop_sr_bss);
    }
}
