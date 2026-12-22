/* FutureTankSR: an online match of the two-player game (docs/NETPLAY.md;
 * --netplay host|join CODE).
 *
 * Each player runs the whole game, both players' tanks, and only the pads
 * cross the network: delay-based lockstep.  At each vertical blank (the
 * end of a frame, input.c's poll) the local pad goes into the session for
 * the frame `delay` frames on, and the frame doesn't start until both
 * players' pads for it are in; then both pads are put in the game's place
 * (pad 1 the host's, pad 2 the other's), the same on both instances.  The
 * game is deterministic given its pads (docs/PORT.md, "Determinism": the
 * CD drive's timing on the emulated clock too), so both play the same
 * frames; each shows its own player's full view (views.c, --view).
 *
 * The session (port/net/session.c), the transport (port/net/rtc.c: WebRTC
 * data channels through libdatachannel natively, the browser's on the
 * page) and the signaling (a matchbox server, or port/tools/
 * signal_server.py) are Fuse64's (NOTICES.md).  A room is the code's:
 * ws://SERVER/futuretanksr-<version>-<code>.
 *
 * The handshake (hello): the version, the protocol, a digest of the disc's
 * executable, of both memory cards, of the mods (--mod: mods.c, 0 without)
 * and of the options that change the game (--skip-intro, --drive-timing), the input delay
 * and the player; any difference
 * refuses the match, as does a second host.  Each frame's digest (state.c's
 * host_state_net_digest: the frame's rand() calls, the GTE's registers and
 * both tanks: pointer-free, the same on every host) goes into the session,
 * which compares them as the peer's arrive: the first frame that differs
 * is a desync, reported (and the end of a headless run).
 *
 * Rollback (--net-rollback W, in a -DPORT_ROLLBACK=ON build: rollback.c
 * runs the game on a fiber and keeps snapshots at the frames' boundaries):
 * a frame whose other player's pad hasn't come is played at once with it
 * predicted (ns_predict: the last one known), up to W frames past the last
 * confirmed one; past that the frame waits for it (lockstep's wait).  At
 * each boundary (net_boundary, on the host's stack) the pads that came are
 * checked against those the frames were played with; at the first that
 * differs the state before that frame is restored and the frames to the
 * present are played again with the pads now known, not shown and not
 * heard.  Only confirmed frames (every pad real and checked) are digested
 * into the session and written to --net-log, so the log and the digests
 * compared are lockstep's, whichever way either peer plays.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"
#include "game/level.h"
#include "game/unit.h"
#include "game/globals.h"
#include "1C4B8.h" /* (D_801F8544) */

#include "host.h"
#include "../net/rtc.h"
#include "../net/session.h"

#define NET_PROTOCOL 2 /* (2: the pads' analog kind and sticks) */
#define HELLO_SIZE 40
/* FoxDen's, which the author's other ports use too: docs/NETPLAY.md */
#define DEFAULT_SERVER "wss://netplay.doridian.net/futuretanksr"
#define DEFAULT_ICE "stun:netplay.doridian.net:3478"
#define DEFAULT_DELAY 3
#define MAX_ICE 8

int host_net_on;             /* --netplay given */
int host_net_local = -1;     /* this instance's player (0 the host, 1 the other) */

static struct {
    int host;                /* 1: host, 0: join */
    char code[64];
    const char *server;
    int delay;
    const char *ice[MAX_ICE];
    int nice;
    const char *log_path;
    int rtc_log;
} opt = {.delay = DEFAULT_DELAY};

static NetTransport *nt;
static NetSession *ns;
static int peer_link = -1;        /* the other player's link */
static int peer_gone;
static FILE *net_log;
static uint8_t hello[HELLO_SIZE];
static uint32_t frames_waited, waits_total;
static double wait_time, last_send;
static int desync_told;

/* rollback (--net-rollback W) */
#define RB_RING 64
static int rb_window;
static unsigned long rb_rollbacks, rb_replayed, rb_predicted, rb_deepest;
#ifdef PORT_ROLLBACK
static struct {
    NsPad used[2];      /* the pads the frame was (last) played with */
    int predicted;      /* the players predicted then (a mask) */
    uint64_t digest;    /* the state's at the frame's boundary (after the frame before) */
} rbf[RB_RING];
static uint32_t rb_verified; /* every frame below: played with the real pads */
static uint32_t rb_logged;   /* every frame below: digested into the session, logged */
static uint32_t rb_present;  /* the frame played again to */
static int rb_replaying;
static void net_boundary(void);
static void rb_pads(uint16_t down[2]);
#endif
static long test_desync;
static int finished;

uint64_t host_state_net_digest(const void *extra, size_t n);
uint8_t *port_card_image(int slot);
extern int host_skip_intro;
extern int host_cards_blank;

static double now_s(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* a short wait for the network: natively a sleep, on the page a turn of
   the browser's (the WebRTC events come in it) */
static void net_wait(void) {
#ifdef PORT_WASM_WEB
    host_web_turn(now_s() + 0.006);
#else
    struct timespec ts = {0, 500000};

    nanosleep(&ts, NULL);
#endif
}

static uint64_t fnv(uint64_t h, const void *p, size_t n) {
    const uint8_t *b = p;

    for (size_t i = 0; i < n; i++) {
        h = (h ^ b[i]) * 0x100000001b3ull;
    }
    return h;
}

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t) v;
    p[1] = (uint8_t) (v >> 8);
    p[2] = (uint8_t) (v >> 16);
    p[3] = (uint8_t) (v >> 24);
}

int host_net_option(int argc, char **argv, int *i) {
    const char *a = argv[*i];

    if (strcmp(a, "--netplay") == 0 && *i + 1 < argc) {
        const char *role = argv[++*i];

        host_net_on = 1;
        if (strcmp(role, "host") == 0) {
            opt.host = 1;
            /* (a code after it, not the disc) */
            if (*i + 1 < argc && argv[*i + 1][0] != '-' && !strstr(argv[*i + 1], ".cue")) {
                snprintf(opt.code, sizeof opt.code, "%s", argv[++*i]);
            }
        } else if (strcmp(role, "join") == 0 && *i + 1 < argc) {
            opt.host = 0;
            snprintf(opt.code, sizeof opt.code, "%s", argv[++*i]);
        } else {
            port_fatal("--netplay host [CODE] | join CODE\n");
        }
        return 1;
    }
    if (strcmp(a, "--net-selftest") == 0) {
        exit(nt_selftest(20.0) == 0 ? 0 : 1);
    }
    if (strcmp(a, "--net-server") == 0 && *i + 1 < argc) {
        opt.server = argv[++*i];
        return 1;
    }
    if (strcmp(a, "--net-delay") == 0 && *i + 1 < argc) {
        opt.delay = atoi(argv[++*i]);
        if (opt.delay < 0 || opt.delay > 60) {
            port_fatal("--net-delay %s: 0 to 60 frames\n", argv[*i]);
        }
        return 1;
    }
    if (strcmp(a, "--net-ice") == 0 && *i + 1 < argc) {
        if (opt.nice == MAX_ICE) {
            port_fatal("--net-ice: %d servers at most\n", MAX_ICE);
        }
        opt.ice[opt.nice++] = argv[++*i];
        return 1;
    }
    if (strcmp(a, "--net-relay") == 0) {
        nt_relay_only = 1;
        return 1;
    }
    if (strcmp(a, "--net-rollback") == 0 && *i + 1 < argc) {
        rb_window = atoi(argv[++*i]);
        if (rb_window < 0 || rb_window > 16) {
            port_fatal("--net-rollback %s: 0 (lockstep) to 16 frames\n", argv[*i]);
        }
        return 1;
    }
    if (strcmp(a, "--net-log") == 0 && *i + 1 < argc) {
        opt.log_path = argv[++*i];
        return 1;
    }
    if (strcmp(a, "--net-rtc-log") == 0 && *i + 1 < argc) {
        opt.rtc_log = atoi(argv[++*i]);
        return 1;
    }
    return 0;
}

const char *host_net_transport(void) {
#if !defined(PORT_HAVE_RTC)
    return "none in this build";
#elif defined(__EMSCRIPTEN__)
    return "the browser's WebRTC";
#else
    return "WebRTC data channels (libdatachannel)";
#endif
}

/* before the cards and the intro's choice are made (main.c): a match's
   cards are blank and not kept, unless --card1/--card2 say otherwise (and
   then both peers' must be the same: the hello) */
void host_net_preinit(void) {
    if (!host_net_on) {
        return;
    }
    host_net_local = opt.host ? 0 : 1;
    host_cards_blank = 1;
}

/* the hello: what has to be the same on both peers, and the player */
static void hello_make(void) {
    uint32_t exe_size = 0;
    uint8_t *exe = host_disc_load(port_disc_exe_name(), &exe_size);
    uint64_t d = 0xcbf29ce484222325ull;
    int slot;

    memset(hello, 0, sizeof hello);
    memcpy(hello, "FTSH", 4);
    hello[4] = NET_PROTOCOL;
    hello[5] = (uint8_t) host_net_local;
    hello[6] = (uint8_t) opt.delay;
    hello[7] = (uint8_t) (host_skip_intro > 0);
    memcpy(hello + 8, port_disc_version(), 2);
    hello[10] = (uint8_t) (port_drive_timing != 0); /* (the drive's timing changes when the game's reads end) */
    if (exe) {
        d = fnv(d, exe, exe_size);
        free(exe);
    }
    put32(hello + 12, (uint32_t) d);
    put32(hello + 16, (uint32_t) (d >> 32));
    d = 0xcbf29ce484222325ull;
    for (slot = 0; slot < 2; slot++) {
        uint8_t *c = port_card_image(slot);

        d = c ? fnv(d, c, 128 * 1024) : fnv(d, "none", 4);
    }
    put32(hello + 20, (uint32_t) d);
    put32(hello + 24, (uint32_t) (d >> 32));
    d = host_mods_digest(); /* (0 without mods: an older release's zeros) */
    put32(hello + 28, (uint32_t) d);
    put32(hello + 32, (uint32_t) (d >> 32));
}

/* the peer's hello: NULL if it may play with this one, else why not */
static const char *hello_check(const uint8_t *h) {
    if (h[4] != NET_PROTOCOL) {
        return "another release of the port (its protocol)";
    }
    if (memcmp(h + 8, hello + 8, 2) != 0) {
        return "another version of the game (us, eu)";
    }
    if (memcmp(h + 12, hello + 12, 8) != 0) {
        return "another executable on its disc";
    }
    if (memcmp(h + 20, hello + 20, 8) != 0) {
        return "other memory cards (--card1, --card2)";
    }
    if (memcmp(h + 28, hello + 28, 8) != 0) {
        return "other mods (--mod)";
    }
    if (h[6] != hello[6]) {
        return "another input delay (--net-delay)";
    }
    if (h[7] != hello[7]) {
        return "another choice of --skip-intro";
    }
    if (h[10] != hello[10]) {
        return "another choice of --drive-timing";
    }
    if (h[5] == hello[5]) {
        return h[5] == 0 ? "a host too: one of the two joins" : "a guest too: one of the two hosts";
    }
    return NULL;
}

/* the match given up: the transport closed first (its threads, left
   running into exit(), crashed it), after a moment for what was just sent */
static void net_fatal(const char *msg) {
    char m[256];
    double t0 = now_s();

    snprintf(m, sizeof m, "%s", msg);
    while (now_s() - t0 < 0.2) {
        net_wait();
    }
    if (nt) {
        nt_close(nt);
        nt = NULL;
    }
    port_fatal("netplay: %s\n", m);
}

static void send_packet(void) {
    uint8_t buf[NS_PACKET_MAX];
    size_t n;

    if (peer_link < 0 || peer_gone) {
        return;
    }
    n = ns_packet(ns, 1 - host_net_local, buf);
    nt_send(nt, peer_link, buf, n);
    last_send = now_s();
}

/* the transport's events: the hello (answered), the session's packets, the
   peer gone */
static int got_hello;

static void pump(void) {
    NtEvent ev;

    while (nt_poll(nt, &ev) != NT_EV_NONE) {
        switch (ev.type) {
        case NT_EV_ID:
            port_log("netplay: in the room as %s\n", nt_self_id(nt));
            break;
        case NT_EV_OPEN:
            if (peer_link < 0) {
                peer_link = ev.link;
                port_log("netplay: connected to %s\n", nt_link_id(nt, peer_link));
                nt_send(nt, peer_link, hello, sizeof hello);
            }
            break;
        case NT_EV_MESSAGE:
            if (ev.link != peer_link) {
                break;
            }
            if (ev.size == HELLO_SIZE && memcmp(ev.data, "FTSH", 4) == 0) {
                const char *why = hello_check((const uint8_t *) ev.data);

                if (why) {
                    char m[128];

                    nt_send(nt, peer_link, "FTSN", 4);
                    snprintf(m, sizeof m, "the other player has %s", why);
                    net_fatal(m);
                }
                if (!got_hello) {
                    nt_send(nt, peer_link, hello, sizeof hello);
                }
                got_hello = 1;
            } else if (ev.size == 4 && memcmp(ev.data, "FTSN", 4) == 0) {
                net_fatal("the other player refused the match (see its log)");
            } else if (ns) {
                ns_receive(ns, 1 - host_net_local, (const uint8_t *) ev.data, ev.size);
            }
            break;
        case NT_EV_CLOSED:
            if (ev.link == peer_link && !peer_gone) {
                peer_gone = 1;
                port_log("netplay: the other player left (frame %u)%s\n", port_vblanks,
                         finished ? "" : ": its pad is blank from now on");
            }
            break;
        case NT_EV_ERROR:
            if (peer_link < 0 || !got_hello) {
                char m[192];

                snprintf(m, sizeof m, "the signaling server: %s", ev.data ? (const char *) ev.data : "failed");
                net_fatal(m);
            }
            break;
        }
    }
}

static char *room_url(void) {
    static char url[512];
    const char *server = opt.server ? opt.server : DEFAULT_SERVER;
    size_t n = strlen(server);

    while (n > 0 && server[n - 1] == '/') {
        n--;
    }
    snprintf(url, sizeof url, "%.*s/futuretanksr-%s-%s", (int) n, server, port_disc_version(), opt.code);
    return url;
}

/* after the disc and the cards (main.c, before the game's main): the room
   joined, the other player found, the hellos agreed */
void host_net_init(void) {
    const char *ice[MAX_ICE + 1];
    int nice = opt.nice;
    double t0, last_hello = 0;

    if (!host_net_on) {
        return;
    }
#ifndef PORT_HAVE_RTC
    port_fatal("--netplay: this build has no network transport (cmake -DPORT_NETPLAY=ON or FETCH: "
               "libdatachannel; docs/NETPLAY.md)\n");
#endif
    if (opt.host && !opt.code[0]) {
        /* a code of six letters from the clock (only names the room) */
        static const char letters[] = "ABCDEFGHJKLMNPQRSTUVWXYZ";
        uint64_t x = (uint64_t) (now_s() * 1e6) * 0x9E3779B97F4A7C15ull;

        for (int k = 0; k < 6; k++) {
            opt.code[k] = letters[(x >> (k * 7 + 3)) % 24];
        }
        opt.code[6] = 0;
    }
    if (nice == 0) {
        ice[nice++] = DEFAULT_ICE;
        if (nt_relay_only) {
            port_fatal("--net-relay: a TURN server (--net-ice turn:USER:PASS@HOST:PORT)\n");
        }
    } else {
        /* (none: no server; with others, they alone) */
        nice = 0;
        for (int k = 0; k < opt.nice; k++) {
            if (strcmp(opt.ice[k], "none") != 0) {
                ice[nice++] = opt.ice[k];
            }
        }
        if (nt_relay_only && nice == 0) {
            port_fatal("--net-relay: a TURN server (--net-ice turn:USER:PASS@HOST:PORT)\n");
        }
    }
    hello_make();
    ns = ns_new(2, host_net_local, opt.delay);
    if (!ns) {
        port_fatal("netplay: no session\n");
    }
    port_log("netplay: %s room %s (%s), player %d, input delay %d\n", opt.host ? "hosting" : "joining", opt.code,
             room_url(), host_net_local + 1, opt.delay);
    for (int k = 0; k < nice; k++) {
        /* (a TURN server's password left out) */
        const char *at = strchr(ice[k], '@');
        port_log("netplay: ICE server %s%s%s\n", strncmp(ice[k], "turn", 4) == 0 && at ? "turn(s):...@" : "",
                 strncmp(ice[k], "turn", 4) == 0 && at ? at + 1 : ice[k], nt_relay_only ? " (relayed only)" : "");
    }
    printf("netplay: room %s\n", opt.code);
    fflush(stdout);
    test_desync = getenv("PORT_NET_TEST_DESYNC") ? atol(getenv("PORT_NET_TEST_DESYNC")) : 0;
    nt = nt_open(room_url(), ice, nice, opt.rtc_log);
    if (!nt) {
        port_fatal("netplay: can't open %s\n", room_url());
    }
    if (opt.log_path) {
        net_log = fopen(opt.log_path, "w");
        if (!net_log) {
            port_fatal("can't write %s\n", opt.log_path);
        }
    }
    t0 = now_s();
    while (!got_hello) {
        pump();
        if (peer_link >= 0 && now_s() - last_hello > 0.1) {
            nt_send(nt, peer_link, hello, sizeof hello);
            last_hello = now_s();
        }
        if (peer_gone) {
            net_fatal("the other player left before the match");
        }
        if (host_quit_requested()) {
            exit(0);
        }
        net_wait();
    }
    port_log("netplay: the match begins (%.2f s to connect)\n", now_s() - t0);
    if (rb_window) {
#ifdef PORT_ROLLBACK
        host_rb_hook = net_boundary;
        host_rb_slots = rb_window + 2;
        host_state_hold();
        port_log("netplay: rollback, up to %d frames ahead of the other player's pads\n", rb_window);
#else
        port_fatal("--net-rollback: not in this build (-DPORT_ROLLBACK=ON)\n");
#endif
    }
}

/* the match's pads' analog kinds and sticks, for the game (input.c) */
static void give_analog(const NsPad *out) {
    for (int i = 0; i < 2; i++) {
        static const uint8_t centre[4] = { 0x80, 0x80, 0x80, 0x80 };
        host_input_analog_set(i, out[i].kind, out[i].kind ? out[i].sticks : centre);
    }
}

/* a --net-log line: the frame, both pads' buttons, the digest of the state
   before it, then each pad's analog kind and sticks (KKRRYYLLYY: --pads) */
static void log_line(uint32_t f, const NsPad *p, uint64_t h) {
    fprintf(net_log, "%u %04x %04x %016llx", f, p[0].buttons, p[1].buttons, (unsigned long long) h);
    for (int i = 0; i < 2; i++) {
        const uint8_t *s = p[i].kind ? p[i].sticks : (const uint8_t[4]) {0x80, 0x80, 0x80, 0x80};
        fprintf(net_log, " %02x%02x%02x%02x%02x", p[i].kind, s[0], s[1], s[2], s[3]);
    }
    fputc('\n', net_log);
}

/* the frame's digest: state.c's, with both tanks (little-endian) */
static uint64_t frame_digest(void) {
    uint8_t b[2 * 32 + 16], *p = b;
    int i, k;

    memset(b, 0, sizeof b);
    for (i = 0; i < 2; i++) {
        const UnkStruct_800219C4 *u = D_80101484.unk0[i];
        int16_t v[16];

        memset(v, 0, sizeof v);
        if (u && D_801F8578 == 2) {
            v[0] = u->unk6C.unkBC.vx;
            v[1] = u->unk6C.unkBC.vy;
            v[2] = u->unk6C.unkBC.vz;
            v[3] = u->unk6C.unkB4.vx;
            v[4] = u->unk6C.unkB4.vy;
            v[5] = u->unk6C.unkB4.vz;
            for (k = 0; k < 4; k++) {
                v[6 + k] = u->unk6B4.unk0[k];
                v[10 + k] = u->unk6C4.unk0[k];
            }
            v[14] = (int16_t) u->unkC;
            v[15] = (int16_t) u->unk568;
        }
        for (k = 0; k < 16; k++) {
            *p++ = (uint8_t) v[k];
            *p++ = (uint8_t) ((uint16_t) v[k] >> 8);
        }
    }
    put32(p, D_801F8538);
    put32(p + 4, (uint32_t) D_801F8544);
    put32(p + 8, (uint32_t) D_801F8578);
    return host_state_net_digest(b, sizeof b);
}

void host_net_pads(uint16_t down[2]) {
    uint32_t f;
    NsPad pad, out[NS_MAXP];
    uint64_t h;
    double t0 = 0;
    int waited = 0;

    if (!ns) {
        return;
    }
#ifdef PORT_ROLLBACK
    if (rb_window) {
        rb_pads(down);
        return;
    }
#endif
    /* the poll at the end of vertical blank n gives frame n's pads (the
       session's frame n - 1); the frame before's digest first */
    f = port_vblanks - 1;
    h = frame_digest();
    if (test_desync && f - 1 == (uint32_t) test_desync) {
        h ^= 1; /* (PORT_NET_TEST_DESYNC=N: this peer's digest of frame N wrong, for net_check.py) */
    }
    if (f > 0) {
        ns_hash(ns, f - 1, h);
    }
    memset(&pad, 0, sizeof pad);
    pad.buttons = down[0]; /* (the local sources: pad 1's keys, controller and script) */
    pad.kind = (uint8_t) host_input_analog_local(0, pad.sticks);
    while (ns_next_local(ns) <= f + (uint32_t) opt.delay) {
        ns_local(ns, ns_next_local(ns), pad);
    }
    ns_set_frame(ns, f);
    send_packet();
    pump();
    while (!peer_gone && !ns_ready(ns, f)) {
        if (!waited) {
            waited = 1;
            t0 = now_s();
        }
        net_wait();
        pump();
        if (now_s() - last_send > 0.016) {
            send_packet();
        }
        if (host_quit_requested()) {
            exit(0);
        }
    }
    if (waited) {
        frames_waited++;
        wait_time += now_s() - t0;
    }
    if (peer_gone && !ns_ready(ns, f)) {
        /* the other player left: from here its pad is blank (and the
           session isn't asked again) */
        ns_drop(ns, 1 - host_net_local, f);
    }
    ns_pads(ns, f, out);
    down[0] = out[0].buttons;
    down[1] = out[1].buttons;
    give_analog(out);
    ns_played(ns, f);
    if (net_log) {
        log_line(f, out, h);
    }
    {
        uint32_t df;
        int dp;

        if (!desync_told && ns_desync(ns, &df, &dp)) {
            desync_told = 1;
            port_log("netplay: DESYNC: frame %u's digest differs from the other player's\n", df);
            if (host_headless) {
                if (nt) {
                    nt_close(nt);
                    nt = NULL;
                }
                exit(4);
            }
        }
    }
}

#ifdef PORT_ROLLBACK
/* a confirmed frame's line in --net-log and its digest in the session: as
   lockstep's (frame f's pads, the digest of the state before it) */
static void rb_confirm(uint32_t f) {
    const NsPad *u = rbf[f % RB_RING].used;
    uint64_t h = rbf[f % RB_RING].digest;
    if (f > 0) {
        ns_hash(ns, f - 1, h);
    }
    if (net_log) {
        log_line(f, u, h);
    }
    ns_played(ns, f);
    /* (--state-log's line of vertical blank v is the state after frame v - 2) */
    host_state_release(f + 3);
}

static int same_pads(const NsPad *a, const NsPad *b) {
    for (int i = 0; i < 2; i++) {
        if (a[i].buttons != b[i].buttons || a[i].kind != b[i].kind ||
            (a[i].kind && memcmp(a[i].sticks, b[i].sticks, 4) != 0)) {
            return 0;
        }
    }
    return 1;
}

/* each frame's boundary (rollback.c, on the host's stack), before frame b's
   pads: the state's digest; the pads that came checked against those the
   frames were played with, and at the first that differs the state before
   it restored and the frames from there played again; the frames now
   confirmed digested and logged; the state before frame b kept */
static void net_boundary(void) {
    uint32_t b = port_vblanks, conf, g;
    uint64_t h = frame_digest();

    if (test_desync && b >= 1 && b - 1 == (uint32_t) test_desync) {
        h ^= 1; /* (as lockstep's: the digest of frame N wrong) */
    }
    rbf[b % RB_RING].digest = h;
    if (rb_replaying) {
        if (b < rb_present) {
            host_rb_save(b);
            return;
        }
        rb_replaying = 0;
        host_resim = 0;
    }
    pump();
    /* the last frame of the run: every pad real before it */
    if (host_max_frames > 0 && b + 1 >= (uint32_t) host_max_frames) {
        while (!peer_gone && ns_confirmed(ns) < b) {
            net_wait();
            pump();
            if (now_s() - last_send > 0.016) {
                send_packet();
            }
        }
    }
    conf = ns_confirmed(ns);
    for (g = rb_verified; g < conf && g < b; g++) {
        NsPad real[NS_MAXP];
        ns_pads(ns, g, real);
        if (rbf[g % RB_RING].predicted && !same_pads(real, rbf[g % RB_RING].used)) {
            rb_rollbacks++;
            rb_replayed += b - g;
            if (b - g > rb_deepest) {
                rb_deepest = b - g;
            }
            rb_verified = g;
            rb_present = b;
            rb_replaying = 1;
            host_resim = 1;
            host_rb_restore(g);
            return;
        }
        rb_verified = g + 1;
    }
    while (rb_logged < rb_verified && rb_logged <= b) {
        rb_confirm(rb_logged++);
    }
    host_rb_save(b);
}

/* frame f's pads (host_input_poll's, at the end of vertical blank f + 1):
   the real ones if they're here, else predicted while the frame is less
   than the window past the confirmed ones, else waited for */
static void rb_pads(uint16_t down[2]) {
    uint32_t f = port_vblanks - 1;
    NsPad pad, out[NS_MAXP];
    int mask;
    double t0 = 0;
    int waited = 0;

    if (!host_resim) {
        memset(&pad, 0, sizeof pad);
        pad.buttons = down[0];
        pad.kind = (uint8_t) host_input_analog_local(0, pad.sticks);
        while (ns_next_local(ns) <= f + (uint32_t) opt.delay) {
            ns_local(ns, ns_next_local(ns), pad);
        }
        ns_set_frame(ns, f);
        send_packet();
        pump();
        /* the window full (or the run's last frame): lockstep's wait */
        while (!peer_gone && !ns_ready(ns, f) &&
               (f >= ns_confirmed(ns) + (uint32_t) rb_window ||
                (host_max_frames > 0 && f + 1 >= (uint32_t) host_max_frames))) {
            if (!waited) {
                waited = 1;
                t0 = now_s();
            }
            net_wait();
            pump();
            if (now_s() - last_send > 0.016) {
                send_packet();
            }
            if (host_quit_requested()) {
                exit(0);
            }
        }
        if (waited) {
            frames_waited++;
            wait_time += now_s() - t0;
        }
        if (peer_gone && !ns_dropped(ns, 1 - host_net_local)) {
            /* the other player left: its pads blank from the first it
               didn't send (frames played with others are played again) */
            ns_drop(ns, 1 - host_net_local, ns_have(ns, 1 - host_net_local));
        }
    }
    if (ns_ready(ns, f)) {
        ns_pads(ns, f, out);
        mask = 0;
    } else {
        mask = ns_predict(ns, f, out);
        if (!host_resim) {
            rb_predicted++;
        }
    }
    rbf[f % RB_RING].used[0] = out[0];
    rbf[f % RB_RING].used[1] = out[1];
    rbf[f % RB_RING].predicted = mask;
    down[0] = out[0].buttons;
    down[1] = out[1].buttons;
    give_analog(out);
    if (host_max_frames > 0 && f + 1 >= (uint32_t) host_max_frames && !host_resim) {
        /* (the run ends after this frame: its line now, every pad real) */
        while (rb_logged <= f && rb_logged < rb_verified + 1) {
            rb_confirm(rb_logged++);
        }
    }
    {
        uint32_t df;
        int dp;

        if (!desync_told && ns_desync(ns, &df, &dp)) {
            desync_told = 1;
            port_log("netplay: DESYNC: frame %u's digest differs from the other player's\n", df);
            if (host_headless) {
                if (nt) {
                    nt_close(nt);
                    nt = NULL;
                }
                exit(4);
            }
        }
    }
}
#endif

/* at the end of a run (main.c): the other player given every pad of
   ours before leaving (it would wait for them), then the transport closed */
void host_net_finish(void) {
    double t0 = now_s();
    uint32_t df;
    int dp;

    if (!ns || finished) {
        return;
    }
    finished = 1;
    host_state_release(UINT32_MAX); /* (rollback: every frame confirmed by now) */
    while (!peer_gone && ns_acked(ns, 1 - host_net_local) < ns_next_local(ns) && now_s() - t0 < 3) {
        pump();
        if (now_s() - last_send > 0.016) {
            send_packet();
        }
        net_wait();
    }
    /* the last digests compared */
    t0 = now_s();
    while (!peer_gone && now_s() - t0 < 0.3) {
        pump();
        if (now_s() - last_send > 0.03) {
            send_packet();
        }
        net_wait();
    }
    port_log("netplay: %lu digests compared, %u frames waited for (%.2f s)%s\n", ns_compared(ns), frames_waited,
             wait_time, ns_desync(ns, &df, &dp) ? ", DESYNC" : "");
    if (rb_window) {
        port_log("netplay: rollback: %lu frames played with a predicted pad, %lu rollbacks, %lu frames played again "
                 "(the deepest %lu)\n", rb_predicted, rb_rollbacks, rb_replayed, rb_deepest);
    }
    if (net_log) {
        fclose(net_log);
        net_log = NULL;
    }
    nt_close(nt);
    nt = NULL;
    (void) waits_total;
}

int host_net_desynced(void) {
    uint32_t df;
    int dp;

    return ns && ns_desync(ns, &df, &dp);
}
