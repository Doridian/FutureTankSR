/* FutureTankSR, a port of Steel Reign (Chantemar Creations / Sony, 1997)
   built from its decompilation: the program.  It opens the player's disc
   image, fills the executable's data from it, and calls the game's main
   (src/3370.c's, as Psy-Q's crt0 does after InitHeap) on this thread; the
   game's VSync() is the frame (port_host_vblank).  docs/PORT.md. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "host.h"
#include "libgpu_port.h"
#include "hdhud.h"
#include "hdtext.h"
#include "precise.h"
#include "interp.h"
#include "prof.h"
#include "pack.h"

#ifdef PORT_HAVE_SDL
/* (main is ours, not SDL_main: video_gl.c and video.c call SDL_SetMainReady) */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#endif

/* the release (-DPORT_RELEASE=v1.2.3 on a tag: CI's packages), for --help
   and --version */
#ifdef PORT_RELEASE_NAME
#define RELEASE PORT_RELEASE_NAME
#else
#define RELEASE "(no release)"
#endif

int host_headless;
int host_quiet;
long host_max_frames;
int host_no_pace;
const char *host_shot_dir;
long host_shot_every = 60;
long host_shot_from;
const char *host_renderer;
int host_gl_scale;
int host_gl_msaa;
int host_gl_dither = -1;
uint32_t port_vblanks;
int host_no_sound;
int host_hq_audio = -1;
int host_audio_rate;

static int hash_frames;      /* --hash: each frame's picture hash on stdout */
static const char *gpulog_path; /* --gpulog: what the GPU is fed (libgpu_port_log_open) */
static const char *timing_path; /* --timing: the emulator's timing (timing.c) */
static long bench_from;         /* --bench-from: the report's first frame */
static const char *bench_csv;   /* --bench-csv: every frame's times */

/* the game's main (src/3370.c, as sr_main on the port) */
int sr_main(void);
#ifdef PORT_ROLLBACK
static void game_main(void) {
    sr_main();
}
#endif

void port_log(const char *fmt, ...) {
    va_list ap;

    if (host_quiet) {
        return;
    }
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

void port_fatal(const char *fmt, ...) {
    va_list ap;
    char msg[2048];

    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    fprintf(stderr, "futuretanksr: %s", msg);
    /* with a window, in a box too: a package started from its icon has no
       terminal (discfind.c) */
    if (!host_headless) {
        host_error_box(msg);
    }
    exit(1);
}

/* each stub's first call, once */
void port_stub(const char *name) {
    static const char *seen[512];
    static int n;
    int i;

    for (i = 0; i < n; i++) {
        if (seen[i] == name || strcmp(seen[i], name) == 0) {
            return;
        }
    }
    if (n < 512) {
        seen[n++] = name;
    }
    port_log("stub: %s (frame %u)\n", name, port_vblanks);
}

/* the in-between images after vertical blank port_vblanks's picture
   (--interpolate, interp.c): headless with --fps N, those of a display
   clock of N images a second on the PlayStation's (60000/1001 Hz for us,
   50 for eu), each `phase` of a vertical blank after the picture; shots
   NNNNNN_K.bmp beside the frame's NNNNNN.bmp */
static void inbetweens_headless(void) {
#if VERSION_EU
    const int64_t ra = 50, rb = 1;
#else
    const int64_t ra = 60000, rb = 1001;
#endif
    static int64_t j;
    int64_t den = rb * interp_fps, v = port_vblanks;
    int k = 0;

    if (interp_fps <= 0 || !host_interp_active())
        return;
    for (;; j++) {
        int64_t num = j * ra - v * rb * interp_fps; /* the tick's time after the picture, in 1/den vertical blanks */
        if (num >= den)
            break;
        if (num <= 0)
            continue;
        if (!host_interp_image((double) num / (double) den))
            continue;
        k++;
        host_video_inbetween();
        if (host_shot_dir && host_shot_every > 0 && port_vblanks % host_shot_every == 0 &&
            port_vblanks >= (uint32_t) host_shot_from) {
            char path[1024];

            snprintf(path, sizeof(path), "%s/%06u_%d.bmp", host_shot_dir, port_vblanks, k);
            host_frame_shot(path);
        }
        if (hash_frames) {
            printf("%u.%d %08x\n", port_vblanks, k, host_frame_hash());
        }
        host_interp_done();
    }
}

static double now_s(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

#ifdef PORT_WASM_WEB
/* The page on a display faster than 61 Hz (docs/PORT.md, "Frame rate"):
   the browser shows a picture at each of its turns, and the page has one
   thread.  When the game's own frame takes most of a vertical blank, a
   turn at the vertical blank alone leaves no room for a second picture.
   So the game's frame is shown inside the next one's: once the display
   has flipped to it (after VSync) and the display's next refresh is due,
   at one of interp.c's points in the game's work (the end of a DrawOTag,
   the GTE's projections), it is presented and the browser gets a turn;
   the in-between image goes up at the vertical blank's turn, between the
   frame shown before and that one, both still whole then.  The game sees
   none of it: the turns only wait. */
static int fp_armed;           /* this frame may be shown at a point in the game's work */
static uint32_t fp_flips;      /* the display's flips at the vertical blank (interp.c's) */
static int fp_hz;              /* the display's refresh rate then */
static int fp_shown;           /* the frame was shown at such a point */
static double real_at;         /* the turn the game's last frame was shown at (main.c's clock) */
static double ib_at;           /* and the last in-between image */

void host_frame_point(void) {
    double t;

    if (!fp_armed || host_interp_flips() == fp_flips) {
        return;
    }
#ifdef PORT_ROLLBACK
    if (host_resim) {
        return;
    }
#endif
    t = now_s();
    if (t < host_web_turn_time() + 1.0 / fp_hz - 0.001) {
        return; /* (the next refresh not yet due: later, or at the vertical blank) */
    }
    fp_armed = 0;
    prof_enter(PROF_PRESENT);
    host_gl_present();
    prof_leave();
    host_web_turn_once();
    prof_skip(); /* (the browser's turn isn't the frame's) */
    real_at = host_web_turn_time();
    fp_shown = 1;
}

/* whether the game keeps its pace with the in-between images: they are
   left out while its vertical blanks come more than 5% apart than the
   PlayStation's (an average over about 16), and tried again 2 s after it
   has kept it (a slow machine plays the game at its speed first: its
   frames are its time, the in-between images only pictures) */
static int ib_ok = 1;

static void ib_pace(double t, double period) {
    static double last, avg;
    static int wait;

    if (last > 0 && t - last < 0.25) {
        avg = avg > 0 ? avg + (t - last - avg) / 16 : t - last;
    }
    last = t;
    if (ib_ok && avg > period * 1.05) {
        ib_ok = 0;
        wait = 120;
    } else if (!ib_ok && avg < period * 1.01 && --wait <= 0) {
        ib_ok = 1;
    }
}

/* an in-between image for the browser's next turn, if one is due before
   the game's next frame is shown (after the last, shown at real_at) */
static int web_inbetween(int hz, double period, double gap) {
    double t = now_s(), at = host_web_turn_time() + 1.0 / hz, phase;

    if (!ib_ok) {
        return 0;
    }

    if (at < t) {
        at = t;
    }
    phase = (at - real_at) / period;
    if (hz <= 61 || real_at <= 0 || phase <= 0 || at > real_at + period - 0.5 / hz) {
        return 0;
    }
    if (at - (ib_at > real_at ? ib_at : real_at) < gap - 0.5 / hz) {
        return 0; /* (--fps's cap) */
    }
    if (!host_interp_image(phase)) {
        return 0;
    }
    host_gl_present();
    host_interp_done();
    host_web_inbetween_shown();
    ib_at = at;
    return 1;
}
#else
void host_frame_point(void) {}
#endif

/* the end of a vertical blank (VSync, port/psyq/libetc.c): the picture,
   the input, the pace (59.94 Hz NTSC, 50 Hz PAL), --frames' end */
void port_host_vblank(void) {
    static double next;
#if VERSION_EU
    const double period = 1.0 / 50.0;
#else
    const double period = 1.0 / 59.94;
#endif

#ifdef PORT_ROLLBACK
    /* the end of the game's frame: the host's loop (rollback.c); a frame
       played again is neither shown nor paced, only its pads read */
    if (host_rb_fiber) {
        host_rb_yield();
    }
    if (host_resim) {
        port_vblanks++;
        host_input_poll();
        if (host_rb_hook) {
            host_state_frame(port_vblanks); /* (held: the line written again) */
        } else {
            host_state_skip();
        }
        return;
    }
#endif

    port_vblanks++;
    libgpu_port_log_frame(port_vblanks);
    prof_enter(PROF_PRESENT);
#ifdef PORT_WASM_WEB
    /* (shown already in the frame: the window's events only) */
    fp_armed = 0;
    if (fp_shown) {
        host_video_events();
    } else {
        host_video_frame();
    }
#else
    host_video_frame();
#endif
    prof_leave();
    /* (the frames recorded for in-between images only when they can be
       shown: headless with --fps, else on a display faster than 61 Hz; in
       the page not while they wait for the game's pace, ib_pace: the
       recorder's time is the game's then) */
#ifdef PORT_WASM_WEB
    host_interp_vblank(host_web_display_hz() > 61 && ib_ok);
#else
    host_interp_vblank(host_headless ? interp_fps > 0 : host_gl_display_hz() > 61);
#endif
    host_input_poll();
    if (hash_frames) {
        printf("%u %08x\n", port_vblanks, host_frame_hash());
    }
    host_state_frame(port_vblanks);
    if (host_digest_on()) {
        host_digest_frame(port_vblanks, host_frame_hash());
    }
    if (host_shot_dir && host_shot_every > 0 && port_vblanks % host_shot_every == 0 &&
        port_vblanks >= (uint32_t) host_shot_from) {
        char path[1024];

        snprintf(path, sizeof(path), "%s/%06u.bmp", host_shot_dir, port_vblanks);
        host_frame_shot(path);
        if (host_windows == 2) {
            snprintf(path, sizeof(path), "%s/%06u-2.bmp", host_shot_dir, port_vblanks);
            host_frame_shot2(path);
        }
    }
    if (host_quit_requested() || (host_max_frames > 0 && port_vblanks >= (uint32_t) host_max_frames)) {
        port_log("stopped at frame %u (picture %08x)\n", port_vblanks, host_frame_hash());
        host_interp_report();
        host_distance_report();
        host_heap_report();
#ifdef PORT_ROLLBACK
        host_rb_report();
#endif
        prof_frame(host_gl_bench());
        prof_report(bench_from, bench_csv);
        host_views_report();
        host_net_finish();
        exit(0);
    }
    if (host_headless) {
        inbetweens_headless();
    }
    if (prof_on) {
        prof_frame(host_gl_bench());
    }
    if (!host_no_pace) {
        int hz = host_interp_active() && !host_headless ? host_gl_display_hz() : 0;
        /* --fps N with a window: at most N pictures a second, the game's
           own and the in-between ones together (each refresh's otherwise);
           a picture may come half a refresh early */
        double gap = interp_fps > 0 ? 1.0 / interp_fps : 0;
        double t = now_s(), shown = t;

        if (next == 0 || t > next + 0.25) {
            next = t;
        }
        next += period;
#ifdef PORT_WASM_WEB
        /* the browser's turns (web.c: animation frames) until the next
           vertical blank; with --interpolate an in-between image after each,
           as below (shown at the next refresh).  The picture just made goes
           up at the refresh after the turn it was made in: --fps's cap
           counts from that turn */
        (void) shown;
        hz = host_interp_active() ? host_web_display_hz() : 0;
        ib_pace(t, period);
        {
            /* the frame shown just now (not in the game's work, above):
               its turn first, then the in-between images (each shown at
               the turn after it) */
            int first = !fp_shown && hz > 61, turns = 0;

            for (;;) {
                int drew = !(first && turns == 0) && web_inbetween(hz, period, gap);
                int turned = host_web_turn(next);

                if (!turned && (drew || (first && turns == 0))) {
                    host_web_turn_once();
                    turned = 1;
                }
                if (!turned) {
                    break;
                }
                prof_skip(); /* (the browser's turn) */
                if (first && turns == 0) {
                    real_at = host_web_turn_time();
                }
                turns++;
            }
        }
        fp_shown = 0;
        fp_hz = hz;
        fp_flips = host_interp_flips();
        fp_armed = hz > 61 && host_interp_recording();
#else
        while ((t = now_s()) < next) {
            struct timespec ts = { 0, (long) ((next - t) * 1e9) };

            /* --interpolate with a window: in-between images while there
               is a display refresh's time to the next vertical blank, each
               at the time it will be shown (the next refresh: the swap
               waits for it) */
            if (hz > 61 && next - t > 0.5 / hz) {
                double phase = 1.0 - (next - t - 1.0 / hz) / period;
                double wait = shown + gap - 0.5 / hz - t; /* (--fps's cap) */

                if (wait > 0) {
                    if (wait < next - t) {
                        ts.tv_nsec = (long) (wait * 1e9);
                    }
                } else if (phase > 0.0 && phase < 1.0 && host_interp_image(phase)) {
                    host_gl_present();
                    host_interp_done();
                    shown = now_s();
                    continue;
                }
            }
            nanosleep(&ts, NULL);
            prof_skip();
        }
#endif
        prof_skip(); /* (the wait isn't the frame's) */
    }
}

static void usage(void) {
    fprintf(stderr,
            "FutureTankSR " RELEASE " (" PORT_VERSION_NAME "), a port of Steel Reign\n"
            "usage: futuretanksr [options] [DISC.cue]\n"
            "  (with a window and no DISC: the disc picked before, or a file dialog asks)\n"
            "  --version         the release and the version, and exit\n"
            "  --headless        no window (the default without SDL)\n"
            "  --frames N        stop after N frames (vertical blanks)\n"
            "  --fast            don't keep the PlayStation's pace (headless's default)\n"
            "  --pace            keep it\n"
            "  --hash            each frame's picture hash on stdout\n"
            "  --shots DIR       a BMP of the picture every --shot-every frames (60)\n"
            "  --shot-every N\n"
            "  --shot-from N     no shots before frame N\n"
            "  --input SCRIPT    controller 1 from a script (tools/inputs/*.txt's format)\n"
            "  --input2 SCRIPT   controller 2 from a script\n"
            "  --pads FILE       both controllers as an online match played them (its --net-log)\n"
            "  --key BUTTON=KEY  a key for a button of pad 1 (CROSS=Space, L1=Left Shift: SDL's\n"
            "                    key names, none); the first for a button replaces its keys\n"
            "  --analog MODE     auto (the default: a game controller's pad is a DualShock in\n"
            "                    its analog mode, its guide button the ANALOG button), joystick\n"
            "                    (the same as the analog joystick, its own control schemes), on\n"
            "                    (always analog), off (the digital pad's)\n"
            "  --gpulog FILE     record what the GPU is fed (psx_run's format, port_check)\n"
            "  --timing TRACE    the emulator's timing (psx_run's $PSX_RUN_TRACE: docs/PORT.md)\n"
            "  --timing-hooks    list the calls --timing follows, for psx_run, and exit\n"
            "  --renderer R      soft (port/gpu's software renderer, headless's default) or gl\n"
            "                    (OpenGL 3.3, the default with a window)\n"
            "  --scale N         gl: the internal resolution, N times the PlayStation's\n"
            "  --scale window    gl: the window's (the default)\n"
            "  --msaa N          gl: N-sample multisampling\n"
            "  --no-dither       gl: no dithering (the default above scale 1)\n"
            "  --dither          gl: the GPU's dithering at any scale\n"
            "  --hd-text [FONT]  gl above scale 1: the game's text from an outline font (the\n"
            "                    default; FONT: a TrueType/OpenType file, else Rajdhani Bold)\n"
            "  --no-hd-text      gl: the game's text as its bitmap fonts draw it\n"
            "  --hd-hud          gl above scale 1: the HUD's line art as vectors (the default:\n"
            "                    its images traced, its lines and shapes anti-aliased)\n"
            "  --no-hd-hud       gl: the HUD as the GPU draws it, its pixels scaled up\n"
            "  --no-subpixel     gl above scale 1: the 3D world's vertices on whole pixels, as the\n"
            "                    GPU draws them (the default: sub-pixel, from the GTE's precise path)\n"
            "  --no-perspective  gl above scale 1: the GPU's affine texturing (the default:\n"
            "                    perspective-correct, the 3D world's)\n"
            "  --filter F        gl above scale 1: the 3D world's texels nearest (the default) or\n"
            "                    bilinear (after the CLUT)\n"
            "  --2d-filter F     gl above scale 1: the 2D art (HUD, menus, pictures, movies) scaled\n"
            "                    sharp (the default: sharp bilinear), nearest or xbr\n"
            "  --pack PATH       a resource pack's textures (a .zip or a directory with a pack.yaml);\n"
            "                    again for more, the later ones first (at scale 1 and in the soft\n"
            "                    renderer each texel the average of its replacement's pixels)\n"
            "  --mod PATH        a mod: the disc's files replaced by those in PATH (a .zip or a\n"
            "                    directory with a mod.yaml, by their paths on the disc); again\n"
            "                    for more, the later ones first\n"
            "  --no-user-packs   not the packs in the user's data directory's packs/ (a window's\n"
            "                    run takes them; a headless one never does)\n"
            "  --dump-textures DIR  every texture the game is seen to use, as DIR/NAME.png at exit\n"
            "  --no-true-color   gl above scale 1: shading cut to 5 bits a component, as the GPU\n"
            "                    does (the default: in full precision, no banding)\n"
            "  --precise-stats   the precise path's counts at the end\n"
            "  --interpolate     gl: in-between images between the game's frames, up to the\n"
            "                    display's refresh (the default with a window)\n"
            "  --no-interpolate  gl: only the game's frames\n"
            "  --fps N           headless --interpolate: N images a second (shots, --hash);\n"
            "                    with a window: at most N a second (the display's refresh)\n"
            "  --interp-replay   the in-between images drawn by replaying the frame's primitives\n"
            "                    through the renderer (the reference), not from its kept batches\n"
            "  --aspect A        gl: the picture's shape, window (the default with a window), 4:3\n"
            "                    (headless's), 16:9, 21:9, W:H: wider shows more of the world\n"
            "  --no-widescreen   gl: 4:3 (as --aspect 4:3)\n"
            "  --hud edges       the HUD at the wide picture's sides (the default); centre: where\n"
            "                    the game puts it\n"
            "  --draw-distance N the world drawn N times as far (1: the game's, the default; up\n"
            "                    to max, 2.5), the fog pushed out with it\n"
            "  --netplay host [CODE]  an online match of two players, as player 1 (CODE: the room's,\n"
            "                    made up if left out); join CODE: as player 2 (docs/NETPLAY.md)\n"
            "  --net-server URL  the signaling server (matchbox's protocol; netplay.doridian.net's)\n"
            "  --net-delay N     the input delay in frames (3); both players' must be the same\n"
            "  --net-ice URL     a STUN or TURN server (stun:netplay.doridian.net:3478; none: none)\n"
            "  --net-ice turn:USER:PASS@HOST:PORT  a TURN server (repeatable, with STUN's)\n"
            "  --net-relay       only through the TURN server (neither address told the other)\n"
            "  --net-rollback W  rollback, up to W frames predicted (a -DPORT_ROLLBACK=ON build; 0: lockstep)\n"
            "  --rollback-check D  every frame, the state D frames back restored and played again,\n"
            "                    each frame compared (a -DPORT_ROLLBACK=ON build)\n"
            "  --rollback-selftest  rollback's switch and snapshot of a stack, without the disc,\n"
            "                    and exit (0: they work; a -DPORT_ROLLBACK=ON build)\n"
            "  --net-log FILE    each frame's pads and digest\n"
            "  --net-selftest    a data channel between two peers in this process, and exit\n"
            "                    (0: the build's transport works)\n"
            "  --windows 2       two players at one machine: each player's own view in a\n"
            "                    window of its own (shots: NNNNNN-2.bmp the second's)\n"
            "  --view N          two players: player N's own view, the whole window as one\n"
            "                    player's (1 or 2; split: the game's split screen, the default)\n"
            "  --skip-intro      straight to the main menu: no anti-piracy screen (eu), intro\n"
            "                    movie or logos (the default with a window, without --input)\n"
            "  --no-skip-intro   show them\n"
            "  --debug-menu      the game's debug menu in place of the main menu, once\n"
            "  --hq-audio        better sound: the voices resampled by a band-limited sinc, the\n"
            "                    reverb at full precision, XA by a sinc too (the default with a\n"
            "                    window; the game and the CD drive are the same either way)\n"
            "  --no-hq-audio     the SPU's own sound: Gaussian, the reverb's 16 bits, XA's zigzag\n"
            "                    (headless's default)\n"
            "  --audio-rate N    the sound device's rate with --hq-audio (default: the device's\n"
            "                    own; 44100 is the SPU's)\n"
            "  --wav FILE        the sound to a WAV file (44100 Hz stereo; --hq-audio's if on)\n"
            "  --state-log FILE  a digest of the game's variables each frame (state.c)\n"
            "  --digest-log FILE each frame's picture hash and a digest of the game's variables\n"
            "                    as the PlayStation lays them out, the same on every host (digest.c)\n"
            "  --digest-at N,... and at those frames, the variables: FILE.N.ram, FILE.mask\n"
            "  --state-dump N    and frame N's variables beside it\n"
            "  --no-sound        no audio device\n"
            "  --drive-timing    the CD drive's seeks, spin-up and reads take the console's time\n"
            "                    (the default: loads as fast as they can; movies and music keep\n"
            "                    their pace either way)\n"
            "  --card1 FILE      slot 1's memory card: a 128 KiB image (or none, blank)\n"
            "  --card2 FILE      slot 2's (none by default)\n"
            "  --card-timing     the cards' own time: a frame a vertical blank (the default:\n"
            "                    the host file's speed; the game shows nothing while it waits)\n"
            "  --card-event N,SLOT,SPEC  at frame N, slot 1's or 2's card taken out (out, none),\n"
            "                    put back (in) or replaced (blank, FILE); N,swap: the two swapped\n"
            "                    (with a window: F9, F10 a slot's card out and in, F11 swap,\n"
            "                    a card file dropped on the window to slot 1, Shift: slot 2;\n"
            "                    F8 a menu for them, a gamepad's touchpad button or both sticks)\n"
            "  --bench           each frame's CPU time by part, the GPU's, draw calls, at the end\n"
            "  --bench-from N    the report from frame N on (--bench)\n"
            "  --bench-csv FILE  and every frame's to FILE\n"
            "  -q                no log\n");
    exit(2);
}

int main(int argc, char **argv) {
    const char *disc = NULL;
    const char *wav = NULL;
    int pace = -1;
    int scripted = 0;
    int view_given = 0;
    int i;

#ifndef PORT_HAVE_SDL
    host_headless = 1;
#endif
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (strcmp(a, "--headless") == 0) {
            host_headless = 1;
        } else if (strcmp(a, "--version") == 0) {
            printf("FutureTankSR %s (%s), a port of Steel Reign\n", RELEASE, PORT_VERSION_NAME);
            printf("online matches (--netplay): %s\n", host_net_transport());
            return 0;
        } else if (strcmp(a, "--frames") == 0 && i + 1 < argc) {
            host_max_frames = atol(argv[++i]);
        } else if (strcmp(a, "--fast") == 0) {
            pace = 0;
        } else if (strcmp(a, "--pace") == 0) {
            pace = 1;
        } else if (strcmp(a, "--hash") == 0) {
            hash_frames = 1;
        } else if (strcmp(a, "--shots") == 0 && i + 1 < argc) {
            host_shot_dir = argv[++i];
        } else if (strcmp(a, "--input") == 0 && i + 1 < argc) {
            host_input_script(argv[++i]);
            scripted = 1;
        } else if (strcmp(a, "--pads") == 0 && i + 1 < argc) {
            host_input_pads(argv[++i]);
            scripted = 1;
        } else if (strcmp(a, "--input2") == 0 && i + 1 < argc) {
            host_input_script_pad(argv[++i], 1);
            scripted = 1;
        } else if (strcmp(a, "--key") == 0 && i + 1 < argc) {
            host_input_key(argv[++i]);
        } else if (strcmp(a, "--analog") == 0 && i + 1 < argc) {
            host_input_analog(argv[++i]);
        } else if (strcmp(a, "--shot-from") == 0 && i + 1 < argc) {
            host_shot_from = atol(argv[++i]);
        } else if (strcmp(a, "--interpolate") == 0) {
            interp_on = 1;
        } else if (strcmp(a, "--no-interpolate") == 0) {
            interp_on = 0;
        } else if (strcmp(a, "--fps") == 0 && i + 1 < argc) {
            interp_fps = atoi(argv[++i]);
        } else if (strcmp(a, "--interp-replay") == 0) {
            interp_replay = 1;
        } else if (strcmp(a, "--shot-every") == 0 && i + 1 < argc) {
            host_shot_every = atol(argv[++i]);
        } else if (strcmp(a, "--timing") == 0 && i + 1 < argc) {
            timing_path = argv[++i];
        } else if (strcmp(a, "--timing-hooks") == 0) {
            port_timing_list(stdout);
            return 0;
        } else if (strcmp(a, "--gpulog") == 0 && i + 1 < argc) {
            gpulog_path = argv[++i];
        } else if (strcmp(a, "--renderer") == 0 && i + 1 < argc) {
            host_renderer = argv[++i];
            if (strcmp(host_renderer, "soft") != 0 && strcmp(host_renderer, "gl") != 0) {
                port_fatal("--renderer %s: soft or gl\n", host_renderer);
            }
        } else if (strcmp(a, "--scale") == 0 && i + 1 < argc) {
            i++;
            host_gl_scale = strcmp(argv[i], "window") == 0 ? 0 : atoi(argv[i]);
            if (strcmp(argv[i], "window") != 0 && host_gl_scale < 1) {
                port_fatal("--scale %s: a number from 1 or window\n", argv[i]);
            }
        } else if (strcmp(a, "--msaa") == 0 && i + 1 < argc) {
            host_gl_msaa = atoi(argv[++i]);
        } else if (strcmp(a, "--no-dither") == 0) {
            host_gl_dither = 0;
        } else if (strcmp(a, "--dither") == 0) {
            host_gl_dither = 1;
        } else if (strcmp(a, "--hd-text") == 0) {
            hdtext_on = 1;
            /* (a font file, not the disc: the cue sheet comes last) */
            if (i + 2 < argc && argv[i + 1][0] != '-' && !strstr(argv[i + 1], ".cue")) {
                hdtext_font_path = argv[++i];
            }
        } else if (strcmp(a, "--no-hd-text") == 0) {
            hdtext_on = 0;
        } else if (strcmp(a, "--hd-hud") == 0 || strcmp(a, "--no-hd-hud") == 0) {
            hdhud_on = a[2] != 'n';
        } else if (strcmp(a, "--subpixel") == 0 || strcmp(a, "--no-subpixel") == 0) {
            precise_subpixel = a[2] != 'n';
        } else if (strcmp(a, "--perspective") == 0 || strcmp(a, "--no-perspective") == 0) {
            precise_perspective = a[2] != 'n';
        } else if (strcmp(a, "--true-color") == 0 || strcmp(a, "--no-true-color") == 0) {
            precise_true_color = a[2] != 'n';
        } else if (strcmp(a, "--precise-stats") == 0) {
            precise_stats = 1;
        } else if (strcmp(a, "--filter") == 0 && i + 1 < argc) {
            i++;
            if (strcmp(argv[i], "nearest") == 0) {
                precise_filter = 0;
            } else if (strcmp(argv[i], "bilinear") == 0) {
                precise_filter = 1;
            } else {
                port_fatal("--filter %s: nearest or bilinear\n", argv[i]);
            }
        } else if (strcmp(a, "--no-filter") == 0) {
            precise_filter = 0;
        } else if (strcmp(a, "--aspect") == 0 && i + 1 < argc) {
            host_aspect = argv[++i];
            (void) host_aspect_parse(host_aspect);
        } else if (strcmp(a, "--state-log") == 0 && i + 1 < argc) {
            host_state_open(argv[++i]);
        } else if (strcmp(a, "--digest-log") == 0 && i + 1 < argc) {
            host_digest_open(argv[++i]);
        } else if (strcmp(a, "--digest-at") == 0 && i + 1 < argc) {
            host_digest_at(argv[++i]);
        } else if (strcmp(a, "--state-dump") == 0 && i + 1 < argc) {
            host_state_dump_at(atol(argv[++i]));
        } else if (strcmp(a, "--no-widescreen") == 0) {
            host_aspect = "4:3";
        } else if (strcmp(a, "--hud") == 0 && i + 1 < argc) {
            i++;
            if (strcmp(argv[i], "centre") == 0 || strcmp(argv[i], "center") == 0) {
                host_hud_centre = 1;
            } else if (strcmp(argv[i], "edges") == 0) {
                host_hud_centre = 0;
            } else {
                port_fatal("--hud %s: edges or centre\n", argv[i]);
            }
        } else if (strcmp(a, "--wav") == 0 && i + 1 < argc) {
            wav = argv[++i];
        } else if (strcmp(a, "--no-sound") == 0) {
            host_no_sound = 1;
        } else if (strcmp(a, "--drive-timing") == 0) {
            port_drive_timing = 1;
        } else if (strcmp(a, "--no-drive-timing") == 0) {
            port_drive_timing = 0;
        } else if (strcmp(a, "--hq-audio") == 0) {
            host_hq_audio = 1;
        } else if (strcmp(a, "--no-hq-audio") == 0) {
            host_hq_audio = 0;
        } else if (strcmp(a, "--audio-rate") == 0 && i + 1 < argc) {
            host_audio_rate = atoi(argv[++i]);
            if (host_audio_rate < 8000 || host_audio_rate > 384000) {
                port_fatal("--audio-rate %s: a rate in Hz (8000 to 384000)\n", argv[i]);
            }
        } else if (strcmp(a, "--draw-distance") == 0 && i + 1 < argc) {
            i++;
            host_draw_distance = strcmp(argv[i], "max") == 0 ? 0 : atof(argv[i]);
            if (strcmp(argv[i], "max") != 0 && host_draw_distance < 1) {
                port_fatal("--draw-distance %s: a number from 1 (the game's) or max\n", argv[i]);
            }
        } else if (strcmp(a, "--view") == 0 && i + 1 < argc) {
            i++;
            if (strcmp(argv[i], "split") == 0) {
                host_view_player = -1;
            } else if (strcmp(argv[i], "1") == 0 || strcmp(argv[i], "2") == 0) {
                host_view_player = argv[i][0] - '1';
            } else {
                port_fatal("--view %s: 1, 2 or split\n", argv[i]);
            }
            view_given = 1;
        } else if (strcmp(a, "--windows") == 0 && i + 1 < argc) {
            host_windows = atoi(argv[++i]);
            if (host_windows != 1 && host_windows != 2) {
                port_fatal("--windows %s: 1 or 2\n", argv[i]);
            }
        } else if (strcmp(a, "--skip-intro") == 0) {
            host_skip_intro = 1;
        } else if (strcmp(a, "--no-skip-intro") == 0) {
            host_skip_intro = 0;
        } else if (strcmp(a, "--debug-menu") == 0) {
            host_debug_menu = 1;
        } else if (host_rb_option(argc, argv, &i)) {
        } else if (host_net_option(argc, argv, &i)) {
            /* --netplay, --net-server, --net-delay, --net-ice, --net-log (netplay.c) */
        } else if (host_cards_option(argc, argv, &i)) {
            /* --card1, --card2 (cards.c) */
        } else if (strcmp(a, "--bench") == 0) {
            prof_on = 1;
        } else if (strcmp(a, "--bench-from") == 0 && i + 1 < argc) {
            prof_on = 1;
            bench_from = atol(argv[++i]);
        } else if (strcmp(a, "--bench-csv") == 0 && i + 1 < argc) {
            prof_on = 1;
            bench_csv = argv[++i];
        } else if (host_mods_option(argc, argv, &i)) {
            /* --mod (mods.c) */
        } else if (host_pack_option(argc, argv, &i)) {
            /* --pack, --no-user-packs, --dump-textures, --2d-filter (pack.c) */
        } else if (strcmp(a, "-q") == 0) {
            host_quiet = 1;
#ifdef __APPLE__
        } else if (strncmp(a, "-psn_", 5) == 0) {
            /* (Finder's process serial number, given to an app the first
               time it is opened after a download) */
#endif
        } else if (a[0] == '-') {
            usage();
        } else if (!disc) {
            disc = a;
        } else {
            usage();
        }
    }
#ifdef _WIN32
    host_win32_console();
#endif
    if (!disc) {
        /* a package started from its icon (discfind.c) */
        disc = host_find_disc();
    }
    if (!disc) {
        usage();
    }
    host_net_preinit();
    if (host_net_on && !view_given) {
        host_view_player = host_net_local; /* (an online match: one's own player's view) */
    }
    host_no_pace = pace >= 0 ? !pace : host_headless;
    if (host_windows == 2) {
        if (host_net_on || (view_given && host_view_player < 0)) {
            port_fatal("--windows 2: two players at one machine (not with --netplay or --view split)\n");
        }
        if (interp_on > 0) {
            port_log("--windows 2: no in-between images (the GL renderer's twin draws the second window)\n");
        }
        interp_on = 0;
    }
    if (interp_on < 0) {
        interp_on = !host_headless || interp_fps > 0;
    }
    if (host_skip_intro < 0) {
        host_skip_intro = !host_headless && !scripted; /* (intro.c) */
    }
    if (host_hq_audio < 0) {
        host_hq_audio = !host_headless; /* (headless: the --wav references stay the hardware's) */
    }

    host_disc_open(disc);
    if (strcmp(port_disc_version(), PORT_VERSION_NAME) != 0) {
        port_fatal("%s is %s's disc (%s); this is a build of %s\n", disc, port_disc_version(), port_disc_exe_name(),
                   PORT_VERSION_NAME);
    }
    port_log("FutureTankSR: %s, %s's disc (%s)\n", disc, port_disc_version(), port_disc_exe_name());
    host_mods_open();
    host_exe_fill();
    host_video_init(); /* (and the renderer) */
    hdtext_attach();
    host_audio_init(wav); /* the SPU, before the game's first sound call */
    host_cards_init();
    host_distance_init();
    host_views_init();
    host_net_init(); /* (an online match: the other player found) */
    if (timing_path) {
        port_timing_load(timing_path);
    }
    if (gpulog_path) {
        if (!libgpu_port_log_open(gpulog_path)) {
            port_fatal("%s: can't write it\n", gpulog_path);
        }
        atexit(libgpu_port_log_close);
    }
    /* crt0: InitHeap (the game's own arena is its .data: port/psyq/libapi.c
       does nothing), then main; main's return is the end */
#ifdef PORT_ROLLBACK
    if (host_rb_check || host_rb_hook) {
        host_rb_run(game_main); /* (never returns) */
    }
#endif
    sr_main();
    port_log("main returned at frame %u\n", port_vblanks);
    return 0;
}
