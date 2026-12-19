/* FutureTankSR: the sound out.  The SPU (port/spu) runs on the game's
   thread: after each vertical blank's work, libsnd's tick (where the VSync
   interrupt would call it), then the frame's samples (735 at 60 Hz for us,
   882 at 50 Hz for eu, the fraction carried), rendered in pieces between
   the CD drive's sectors (port/psyq/libcd.c's clock, in the same samples),
   so that the CD's audio, the movies' frames and the SPU's voices keep the
   same time on every run.  The samples go to SDL's queue (SDL_QueueAudio;
   nothing renders in the device's callback), in the page to an AudioWorklet
   of the port's own (below), and to --wav's file.

   --hq-audio (the default with a window): the SPU's high-quality output
   (port/spu, "Better sound": the voices through a band-limited sinc, the
   reverb at full precision, XA through port/xa's sinc) is what is heard
   and what --wav writes, at 44100 Hz; the device may run at its own rate
   (48000 Hz, often), and the sound is resampled to it here, after
   everything else.  The SPU's own output is made all the same, sample for
   sample, and the SPU's clock that drives the CD drive and libsnd stays
   44100 samples a second: the game and the drive can't tell.
   port/spu/README.md, "The host"; docs/PORT.md, "Sound". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "libspu_port.h"
#include "resample.h"
#include "port.h"
#include "prof.h"

#ifdef PORT_HAVE_SDL
#include <SDL.h>
#endif

#define RATE 44100
#if VERSION_EU
#define VBLANK_HZ 50
#else
#define VBLANK_HZ 60
#endif
#define FRAME_MAX (RATE / VBLANK_HZ + 1)

static PsxSpu *spu;
static uint32_t frac;
static FILE *wav;
static uint32_t wav_frames;
#ifdef PORT_HAVE_SDL
static SDL_AudioDeviceID dev;
#endif
static int hq;                 /* --hq-audio */
static int out_rate = RATE;    /* the device's */
static PsxResampler *rs;       /* 44100 Hz to out_rate (port/spu/resample.c), when they differ */

static int16_t to16(float v) {
    v = v < 0 ? v - 0.5f : v + 0.5f; /* (rounded to the nearest) */
    return (int16_t) (v < -32768.0f ? -32768 : v > 32767.0f ? 32767 : (int) v);
}

/* ---- the page's sound: an AudioWorklet (Fuse64's, the same author's) ---- */

#ifdef PORT_WASM_WEB
/*
 * In the page the sound doesn't go through SDL, whose WebAudio driver is a
 * ScriptProcessorNode (deprecated): its callback runs on the page's one
 * thread, which the game holds between its turns (web.c), and it resamples
 * there too.  As in Fuse64's and DozerEncore's pages (their audio.c, whose
 * worklet this is), each vertical blank's samples (port_vsync_hooks: the
 * same deterministic ones --wav writes) are posted to an AudioWorklet (the
 * browser's audio thread; the buffer transferred, not shared: no
 * SharedArrayBuffer, so no COOP/COEP headers, which GitHub Pages can't
 * send), which plays them from a ring of its own:
 *
 * - The AudioContext runs at 44100 Hz where the browser allows it (the
 *   browser resamples to the device), else the worklet interpolates; with
 *   --hq-audio it runs at the device's own rate, and audio.c resamples to
 *   it (port/spu/resample.c) before the samples are posted.
 * - The game makes sound at the vertical blanks' rate on the page's clock
 *   and the device plays on its own, which drifts from it: the worklet
 *   steers the queue's low points (the lowest level in each 32 quanta,
 *   averaged over about a second) to 30 ms, up to 0.5% faster or slower
 *   (Catmull-Rom) while they are more than 5 ms off, the samples as they
 *   are while they aren't.
 * - The target rises when the game holds the page up about as long as
 *   the queue would last (a buffer that comes more than the target less
 *   5 ms after the last one, within a second: to that wait plus 10 ms;
 *   run dry: 20 ms more), up to 150 ms, and falls back by 1 ms a second
 *   of playing: a slow device or a load keeps more queued, a fast one
 *   keeps the latency low.
 * - Run dry, it fades to silence from the last sample (no click) until the
 *   target and 10 ms more are queued again; with more than 250 ms queued
 *   (a page that was hidden) it drops all but that.
 * - A GainNode after it is the page's volume (Module.audioVolume; the
 *   settings change Module.webAudio.gain as the slider moves).
 *
 * Its counts reach the page as Module.audioStats (port/tools/web_check.mts
 * prints them).  The browser may start the context suspended until the
 * player's input: the page resumes Module.audioContext on any key, click
 * or touch.  Without AudioWorklet (no secure context: plain HTTP from
 * another host than localhost) the sound goes through SDL, as it does with
 * PORT_AUDIO_SDL=1.
 *
 * The context and the worklet are TypeScript (port/host/audio_lib.ts, an
 * emcc --js-library): web_audio_open starts them at `rate` (<= 0: the
 * device's), steering to `target` (s) with the clock's `skew`, and gives
 * the context's rate, or 0 without AudioWorklet.
 */
int web_audio_open(int rate, double skew, double target);

/* a buffer (frames of host-order s16 pairs) to the worklet: none until it
   has started */
void web_audio_push(const int16_t *p, int frames);

static int web_audio; /* the sound goes to the worklet */
#endif

static void le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t) v;
    p[1] = (uint8_t) (v >> 8);
    p[2] = (uint8_t) (v >> 16);
    p[3] = (uint8_t) (v >> 24);
}

/* a RIFF header for 44100 Hz 16-bit stereo, `frames` long */
static void wav_header(uint8_t h[44], uint32_t frames) {
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0\0\0\0\0\0\0\0\0\x04\0\x10\0data\0\0\0\0", 44);
    le32(h + 4, 36 + frames * 4);
    le32(h + 24, RATE);
    le32(h + 28, RATE * 4);
    le32(h + 40, frames * 4);
}

static void wav_close(void) {
    uint8_t h[44];

    if (!wav) {
        return;
    }
    wav_header(h, wav_frames);
    fseek(wav, 0, SEEK_SET);
    fwrite(h, 1, sizeof(h), wav);
    fclose(wav);
    wav = NULL;
}

void host_audio_init(const char *wav_path) {
    spu = psxspu_create();
    if (!spu) {
        port_fatal("out of memory for the SPU\n");
    }
    /* before the game's first sound call: libspu and libsnd drive this SPU */
    libspu_port_init(spu);
    psxspu_set_cd_input(spu, port_cdrom_audio, NULL);
    hq = host_hq_audio > 0;
    if (hq) {
        if (!psxspu_set_hq(spu, 1)) {
            port_fatal("out of memory for the SPU's high-quality output\n");
        }
        psxspu_set_cd_input_hq(spu, port_cdrom_audio_hq, NULL);
        port_cdrom_set_hq(1);
    }
    if (wav_path) {
        uint8_t h[44];

        wav = fopen(wav_path, "wb");
        if (!wav) {
            port_fatal("can't write %s\n", wav_path);
        }
        wav_header(h, 0);
        fwrite(h, 1, sizeof(h), wav);
        atexit(wav_close);
    }
#ifdef PORT_HAVE_SDL
    if (!host_headless && !host_no_sound) {
        SDL_AudioSpec want, have;
#ifdef PORT_WASM_WEB
        /* the page: the worklet (above); PORT_AUDIO_SKEW=X plays X times as
           fast as the game makes sound, PORT_AUDIO_TARGET=MS the worklet's
           target (tests), PORT_AUDIO_SDL=1 SDL's ScriptProcessorNode */
        const char *e = getenv("PORT_AUDIO_SKEW");
        double skew = e && atof(e) > 0 ? atof(e) : 1.0;
        double target;

        e = getenv("PORT_AUDIO_TARGET");
        target = e && atof(e) > 0 ? atof(e) / 1000 : 0.030;
        e = getenv("PORT_AUDIO_SDL");
        if ((!e || *e == '0') &&
            (web_audio = web_audio_open(hq ? (host_audio_rate ? host_audio_rate : -1) : RATE, skew, target)) > 0) {
            out_rate = hq ? web_audio : RATE;
            if (out_rate != RATE) {
                rs = psx_resampler_create(RATE, out_rate);
            }
            port_log("sound: %d Hz, an AudioWorklet%s\n", out_rate, hq ? ", high quality" : "");
            return;
        }
        web_audio = 0;
#endif

        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            port_log("no sound: %s\n", SDL_GetError());
            return;
        }
        memset(&want, 0, sizeof(want));
        want.freq = RATE;
        if (hq) {
            /* the device's own rate (SDL then has nothing to resample) */
            want.freq = host_audio_rate;
#if SDL_VERSION_ATLEAST(2, 24, 0)
            if (want.freq == 0) {
                SDL_AudioSpec pref;
                char *name = NULL;

                if (SDL_GetDefaultAudioInfo(&name, &pref, 0) == 0 && pref.freq >= 8000) {
                    want.freq = pref.freq;
                }
                SDL_free(name);
            }
#endif
            if (want.freq == 0) {
                want.freq = RATE;
            }
        }
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = want.freq > 64000 ? 2048 : 1024;
        dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, hq ? SDL_AUDIO_ALLOW_FREQUENCY_CHANGE : 0);
        if (dev == 0) {
            port_log("no sound: %s\n", SDL_GetError());
            return;
        }
        out_rate = hq ? have.freq : RATE;
        if (out_rate != RATE) {
            rs = psx_resampler_create(RATE, out_rate);
        }
        port_log("sound: %d Hz%s\n", out_rate, hq ? ", high quality" : "");
        SDL_PauseAudioDevice(dev, 0);
    }
#endif
}

/* (the device's frames for one vertical blank at up to 384 kHz) */
#define OUT_MAX (FRAME_MAX * 9 + 64)

/* the fraction of a sample the vertical blanks have carried (a snapshot's:
   rollback.c) */
uint32_t *host_audio_frac(void) {
    return &frac;
}

static void output(const int16_t *exact, const float *hqbuf, uint32_t frames) {
    static int16_t conv[FRAME_MAX * 2], dev_buf[OUT_MAX * 2];
    static float rs_out[OUT_MAX * 2];
    const int16_t *buf = exact;
    const int16_t *dbuf;
    uint32_t dframes = frames;

    if (host_resim) {
        return; /* (a frame played again: heard the first time) */
    }

    if (hq) {
        for (uint32_t i = 0; i < frames * 2; i++) {
            conv[i] = to16(hqbuf[i]);
        }
        buf = conv;
    }
    if (wav) {
        uint8_t b[FRAME_MAX * 4];
        uint32_t i;

        for (i = 0; i < frames * 2; i++) {
            b[2 * i] = (uint8_t) buf[i];
            b[2 * i + 1] = (uint8_t) ((uint16_t) buf[i] >> 8);
        }
        fwrite(b, 4, frames, wav);
        wav_frames += frames;
    }
    dbuf = buf;
    if (rs) {
        dframes = (uint32_t) psx_resampler_run(rs, hqbuf, frames, rs_out, OUT_MAX);
        for (uint32_t i = 0; i < dframes * 2; i++) {
            dev_buf[i] = to16(rs_out[i]);
        }
        dbuf = dev_buf;
    }
#ifdef PORT_WASM_WEB
    if (web_audio) {
        web_audio_push(dbuf, (int) dframes);
        return;
    }
#endif
#ifdef PORT_HAVE_SDL
    /* without the pace (--fast), more is made than played: past a quarter
       of a second waiting, a frame's sound is left out rather than late */
    if (dev != 0 && SDL_GetQueuedAudioSize(dev) < (Uint32) out_rate * 4 / 4) {
        SDL_QueueAudio(dev, dbuf, dframes * 4);
    }
#else
    (void) dbuf;
    (void) dframes;
#endif
}

void port_vsync_hooks(void) {
    int16_t buf[FRAME_MAX * 2];
    static float hqbuf[FRAME_MAX * 2];
    uint32_t frames;
    uint32_t done = 0;

    prof_enter(PROF_AUDIO);
    libsnd_port_tick();
    frac += RATE;
    frames = frac / VBLANK_HZ;
    frac -= frames * VBLANK_HZ;
    while (done < frames) {
        uint32_t n = port_cdrom_until();

        if (n > frames - done) {
            n = frames - done;
        }
        port_cdrom_feed(n); /* (the CD audio on the drive's clock, before its samples) */
        libspu_port_render_hq(buf + 2 * done, hq ? hqbuf + 2 * done : NULL, n);
        port_cdrom_advance(n);
        done += n;
    }
    output(buf, hqbuf, frames);
    prof_leave();
}
