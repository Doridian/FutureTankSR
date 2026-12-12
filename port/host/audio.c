/* FutureTankSR: the sound out.  The SPU (port/spu) runs on the game's
   thread: after each vertical blank's work, libsnd's tick (where the VSync
   interrupt would call it), then the frame's samples (735 at 60 Hz for us,
   882 at 50 Hz for eu, the fraction carried), rendered in pieces between
   the CD drive's sectors (port/psyq/libcd.c's clock, in the same samples),
   so that the CD's audio, the movies' frames and the SPU's voices keep the
   same time on every run.  The samples go to SDL's queue (SDL_QueueAudio;
   nothing renders in the device's callback) and to --wav's file.
   port/spu/README.md, "The host"; docs/PORT.md, "Sound". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "libspu_port.h"
#include "port.h"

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

        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            port_log("no sound: %s\n", SDL_GetError());
            return;
        }
        memset(&want, 0, sizeof(want));
        want.freq = RATE;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 1024;
        dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
        if (dev == 0) {
            port_log("no sound: %s\n", SDL_GetError());
            return;
        }
        SDL_PauseAudioDevice(dev, 0);
    }
#endif
}

static void output(const int16_t *buf, uint32_t frames) {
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
#ifdef PORT_HAVE_SDL
    /* without the pace (--fast), more is made than played: past a quarter
       of a second waiting, a frame's sound is left out rather than late */
    if (dev != 0 && SDL_GetQueuedAudioSize(dev) < RATE * 4 / 4) {
        SDL_QueueAudio(dev, buf, frames * 4);
    }
#endif
}

void port_vsync_hooks(void) {
    int16_t buf[FRAME_MAX * 2];
    uint32_t frames;
    uint32_t done = 0;

    libsnd_port_tick();
    frac += RATE;
    frames = frac / VBLANK_HZ;
    frac -= frames * VBLANK_HZ;
    while (done < frames) {
        uint32_t n = port_cdrom_until();

        if (n > frames - done) {
            n = frames - done;
        }
        libspu_port_render(buf + 2 * done, n);
        port_cdrom_advance(n);
        done += n;
    }
    output(buf, frames);
}
