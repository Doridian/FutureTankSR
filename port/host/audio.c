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
#include <emscripten.h>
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
 * Its counts reach the page as Module.audioStats (port/tools/web_check.mjs
 * prints them).  The browser may start the context suspended until the
 * player's input: the page resumes Module.audioContext on any key, click
 * or touch.  Without AudioWorklet (no secure context: plain HTTP from
 * another host than localhost) the sound goes through SDL, as it does with
 * PORT_AUDIO_SDL=1.
 *
 * (EM_JS's code is one line after the preprocessor: every statement ends
 * in a semicolon, and no apostrophes in its comments.)
 */
EM_JS(int, web_audio_open, (int rate, double skew, double target), {
    var AC = globalThis.AudioContext || globalThis.webkitAudioContext;
    if (!AC || !globalThis.AudioWorkletNode || !globalThis.isSecureContext) return 0;
    var ctx;
    if (rate > 0) {
        try { ctx = new AC({ sampleRate: rate, latencyHint: 'interactive' }); }
        catch (e) { ctx = new AC({ latencyHint: 'interactive' }); }
    } else {
        ctx = new AC({ latencyHint: 'interactive' });
        rate = ctx.sampleRate;
    }
    if (!ctx.audioWorklet) { ctx.close(); return 0; }
    var A = Module.webAudio = { ctx: ctx, node: null };
    Module.audioContext = ctx;
    Module.audioStats = { rate: ctx.sampleRate, srcRate: rate, underruns: 0, silentFrames: 0, trimmed: 0, written: 0, queuedMs: 0, ratio: 1 };
    /* the processor, as source (the page stays one file) */
    var src = '(' + (function () {
        class Ring extends AudioWorkletProcessor {
            constructor(o) {
                super();
                var q = o.processorOptions;
                this.cap = 1 << 16;                 /* frames: 1.5 s at 44100 Hz */
                this.buf = new Float32Array(this.cap * 2);
                this.w = 0;                         /* frames written, ever */
                this.r = 0;                         /* the read position (frames, fractional) */
                this.base = q.srcRate / sampleRate * q.skew;    /* source frames an output frame */
                this.target0 = q.srcRate * q.target; /* the low point steered to (source frames) */
                this.target = this.target0;         /* raised after a long wait, back down slowly */
                this.targetMax = Math.max(this.target0, q.srcRate * 0.150);
                this.decay = q.srcRate * 0.001;     /* 1 ms a second of playing */
                this.ms = q.srcRate * 0.001;
                this.band = q.srcRate * 0.005;
                this.start = this.target + 10 * this.ms;    /* queued before playing (again) */
                this.max = Math.max(q.srcRate * 0.250, this.target + 100 * this.ms);
                this.last = [0, 0];                 /* the last frame played (a fade from it when dry) */
                this.playing = false;
                this.level = 0;                     /* the level, averaged */
                this.low = 0;                       /* its low points, averaged */
                this.wmin = 1e9; this.wn = 0;       /* the low point of the last 32 quanta */
                this.ratio = this.base;
                this.underruns = 0; this.silent = 0; this.trimmed = 0; this.n = 0;
                this.lastPut = -1; this.maxApart = 0;   /* the longest wait for a buffer (s), since the last report */
                this.dip = 1e9;                     /* the lowest level, since the last report */
                this.peak = 0;                      /* the loudest sample played, since the last report */
                this.port.onmessage = (e) => { this.put(e.data); };
            }
            put(f) {
                var n = f.length >> 1, cap = this.cap, b = this.buf;
                if (this.w + n - this.r > cap - 4) return;          /* (full: only past the trim) */
                for (var i = 0, j = (this.w % cap) * 2; i < n; i++) {
                    b[j] = f[2 * i] / 32768; b[j + 1] = f[2 * i + 1] / 32768;
                    j += 2;
                    if (j === cap * 2) j = 0;
                }
                this.w += n;
                if (this.lastPut >= 0) {
                    var apart = currentTime - this.lastPut;
                    if (apart > this.maxApart) this.maxApart = apart;
                    /* a wait longer than the queue is steered to keep: keep
                       more from now on (a load, a slow device) */
                    var need = apart * sampleRate * this.base + 10 * this.ms;
                    if (apart < 1 && need > this.target + this.band) this.raise(need);   /* (not a hidden page) */
                }
                this.lastPut = currentTime;
            }
            raise(t) {
                this.target = Math.min(t, this.targetMax);
                this.start = this.target + 10 * this.ms;
                this.max = Math.max(this.max, this.target + 100 * this.ms);
            }
            process(inputs, outputs) {
                var L = outputs[0][0], R = outputs[0][1] || L, n = L.length, cap = this.cap, b = this.buf;
                var avail = this.w - this.r, i = 0;
                if (avail > this.max) {             /* far behind: on from 40 ms back */
                    this.r = this.w - this.start;
                    avail = this.start;
                    this.playing = false;
                    this.trimmed++;
                }
                if (!this.playing && avail >= this.start) {
                    this.playing = true;
                    this.level = avail;
                    this.low = this.target;
                    this.wmin = 1e9; this.wn = 0;
                }
                if (this.playing) {
                    /* the level, and its low points (each just before the
                       next buffer came), over about a second */
                    var dt = n / sampleRate;
                    if (this.target > this.target0) {
                        this.target = Math.max(this.target0, this.target - this.decay * dt);
                        this.start = this.target + 10 * this.ms;
                    }
                    this.level += (avail - this.level) * dt;
                    if (avail < this.wmin) this.wmin = avail;
                    if (avail < this.dip) this.dip = avail;
                    if (++this.wn === 32) {
                        this.low += (this.wmin - this.low) * 32 * dt;
                        this.wmin = 1e9; this.wn = 0;
                    }
                    var off = this.low - this.target;
                    if (off > this.band || off < -this.band) {
                        var adj = off / this.target * 0.01;
                        if (adj > 0.005) adj = 0.005;
                        if (adj < -0.005) adj = -0.005;
                        this.ratio = this.base * (1 + adj);
                    } else if (this.base === 1 && this.r !== Math.floor(this.r)) {
                        /* back in the band: on to the next whole sample, a
                           ten-thousandth faster (under half a second), and
                           from there the samples as they are */
                        this.ratio = 1.0001;
                    } else {
                        this.ratio = this.base;
                    }
                    var r = this.r, ratio = this.ratio, end = this.w - 2;
                    if (ratio === 1 && r === Math.floor(r)) {
                        for (; i < n && r < end; i++, r++) {
                            var k = (r % cap) * 2;
                            L[i] = b[k]; R[i] = b[k + 1];
                        }
                    } else {
                        for (; i < n && r < end; i++, r += ratio) {
                            var i0 = Math.floor(r), t = r - i0;
                            var km = ((i0 - 1 + cap) % cap) * 2, k0 = (i0 % cap) * 2;
                            var k1 = ((i0 + 1) % cap) * 2, k2 = ((i0 + 2) % cap) * 2;
                            for (var c = 0; c < 2; c++) {
                                var p0 = b[km + c], p1 = b[k0 + c], p2 = b[k1 + c], p3 = b[k2 + c];
                                var v = p1 + 0.5 * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
                                if (c) R[i] = v; else L[i] = v;
                            }
                        }
                    }
                    for (var q = 0; q < i; q++) if (Math.abs(L[q]) > this.peak) this.peak = Math.abs(L[q]);
                    if (i > 0) { this.last[0] = L[i - 1]; this.last[1] = R[i - 1]; }
                    if (ratio === 1.0001 && r - Math.floor(r) < n * 0.0001)
                        r = Math.floor(r);          /* (a shift of a hundredth of a sample) */
                    this.r = r;
                    if (i < n) {                    /* run dry: more kept from now on */
                        this.playing = false;
                        this.underruns++;
                        this.raise(this.target + 20 * this.ms);
                    }
                }
                if (i < n) {
                    /* silence, faded to from the last frame (no click) */
                    var l = this.last[0], rr = this.last[1];
                    this.silent += n - i;
                    for (; i < n; i++) { l *= 0.97; rr *= 0.97; L[i] = l; R[i] = rr; }
                    this.last[0] = l; this.last[1] = rr;
                }
                if (++this.n % 64 === 0)            /* (5 times a second at 44.1 kHz) */
                    this.port.postMessage({ underruns: this.underruns, silentFrames: this.silent, trimmed: this.trimmed, written: this.w,
                                            queuedMs: this.level / (this.base * sampleRate) * 1000,
                                            lowMs: this.low / (this.base * sampleRate) * 1000, apartMs: this.maxApart * 1000,
                                            dipMs: this.dip / (this.base * sampleRate) * 1000,
                                            targetMs: this.target / (this.base * sampleRate) * 1000,
                                            ratio: this.ratio / this.base, peak: this.peak });
                if (this.n % 64 === 0) { this.maxApart = 0; this.dip = 1e9; this.peak = 0; }
                return true;
            }
        }
        registerProcessor('port-audio', Ring);
    }).toString() + ')();';
    var url = URL.createObjectURL(new Blob([src], { type: 'text/javascript' }));
    ctx.audioWorklet.addModule(url).then(function () {
        var node = new AudioWorkletNode(ctx, 'port-audio', { numberOfInputs: 0, outputChannelCount: [2],
                                                            processorOptions: { srcRate: rate, skew: skew, target: target } });
        node.port.onmessage = function (e) {
            var s = Module.audioStats, d = e.data;
            s.underruns = d.underruns; s.silentFrames = d.silentFrames; s.trimmed = d.trimmed;
            s.queuedMs = d.queuedMs; s.lowMs = d.lowMs; s.ratio = d.ratio; s.written = d.written;
            s.peak = Math.max(s.peak || 0, d.peak); s.played = (s.played || 0) + (d.peak > 0 ? 1 : 0);
            s.apartMs = Math.max(s.apartMs || 0, d.apartMs);
            s.dipMs = Math.min(s.dipMs === undefined ? 1e9 : s.dipMs, d.dipMs);
            s.targetMs = d.targetMs;
        };
        var gain = ctx.createGain();
        gain.gain.value = Module.audioVolume === undefined ? 1 : Module.audioVolume;
        node.connect(gain);
        gain.connect(ctx.destination);
        A.gain = gain;
        A.node = node;
    }).catch(function (e) { console.warn('audio: ' + e); });
    return rate;
});

/* a buffer (frames of host-order s16 pairs) to the worklet: none until it
   has started */
EM_JS(void, web_audio_push, (const int16_t *p, int frames), {
    var A = Module.webAudio;
    if (!A || !A.node) return;
    var s = HEAP16.slice(p >> 1, (p >> 1) + frames * 2);  /* (the worklet makes them floats) */
    A.node.port.postMessage(s, [s.buffer]);
});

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
