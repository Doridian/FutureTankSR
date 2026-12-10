/*
 * psx_run: run a PlayStation disc headless in a libretro core and save its
 * state at given frames, for tools/shift_check.py.
 *
 *   psx_run CORE.so GAME.cue OUTDIR FRAME[,FRAME...] [SCRIPT]
 *
 * CORE is PCSX-ReARMed as tools/get_psx_core.sh builds it.  The core runs
 * one frame per retro_run() (a frame is a vblank: 60 per second on NTSC,
 * 50 on PAL), with no pacing against the host's clock, no video or audio
 * output, and its options set for a run that is the same every time (see
 * options[] below).  Without $PSX_BIOS the core's HLE BIOS boots the disc;
 * with it, that file (a real BIOS dump: never committed) is put in the
 * core's system directory and used.
 *
 * SCRIPT drives controller 1, a digital pad: lines of
 *   FRAME BUTTON... [every N BUTTON...]
 * from FRAME on until the next line: the first buttons held (`-` for
 * none), and the ones after `every N` tapped, pressed for the last 4 of
 * every N frames (# comments).  BUTTON is one of CROSS CIRCLE SQUARE
 * TRIANGLE START SELECT UP DOWN LEFT RIGHT L1 R1 L2 R2.
 *
 * At each FRAME (after that many retro_run()s) it writes to OUTDIR:
 *   <frame>.ram   main RAM, 2 MiB
 *   <frame>.vram  the GPU's VRAM, 1 MiB (1024x512, 16 bits a pixel)
 *   <frame>.spu   the SPU's RAM, 512 KiB
 *   <frame>.img   the frame the core output last: "w h pitch fmt\n", then
 *                 its rows
 * and, after the last, OUTDIR/frames.txt: one line per frame run,
 *   frame width height video-hash audio-hash
 * the FNV-1a hashes of that frame's image (its visible pixels; 0 when the
 * core repeated the frame before) and of the audio it output during it.
 */
#include <dlfcn.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "libretro.h"

#define SPU_RAM_ID 0x5350 /* tools/get_psx_core.sh's addition */
#define TAP_FRAMES 4      /* how long a tap of a button lasts */

static const char *options[][2] = {
    {"pcsx_rearmed_bios", "auto"},          /* HLE unless $PSX_BIOS */
    {"pcsx_rearmed_region", "auto"},
    {"pcsx_rearmed_drc", "disabled"},       /* the interpreter */
    {"pcsx_rearmed_cd_readahead", "0"},     /* CD reads on the emulation's thread */
    {"pcsx_rearmed_gpu_thread_rendering", "disabled"},
    {"pcsx_rearmed_spu_thread", "disabled"},
    {"pcsx_rearmed_frameskip_type", "disabled"},
    {"pcsx_rearmed_show_bios_bootlogo", "disabled"},
    {"pcsx_rearmed_memcard2", "disabled"},
    {"pcsx_rearmed_multitap", "disabled"},
    {"pcsx_rearmed_vibration", "disabled"},
    {"pcsx_rearmed_display_fps_v2", "disabled"},
    {NULL, NULL},
};

static const char *button_names[] = {
    [RETRO_DEVICE_ID_JOYPAD_B] = "CROSS",      [RETRO_DEVICE_ID_JOYPAD_Y] = "SQUARE",
    [RETRO_DEVICE_ID_JOYPAD_SELECT] = "SELECT", [RETRO_DEVICE_ID_JOYPAD_START] = "START",
    [RETRO_DEVICE_ID_JOYPAD_UP] = "UP",         [RETRO_DEVICE_ID_JOYPAD_DOWN] = "DOWN",
    [RETRO_DEVICE_ID_JOYPAD_LEFT] = "LEFT",     [RETRO_DEVICE_ID_JOYPAD_RIGHT] = "RIGHT",
    [RETRO_DEVICE_ID_JOYPAD_A] = "CIRCLE",      [RETRO_DEVICE_ID_JOYPAD_X] = "TRIANGLE",
    [RETRO_DEVICE_ID_JOYPAD_L] = "L1",          [RETRO_DEVICE_ID_JOYPAD_R] = "R1",
    [RETRO_DEVICE_ID_JOYPAD_L2] = "L2",         [RETRO_DEVICE_ID_JOYPAD_R2] = "R2",
};
#define NBUTTONS (int)(sizeof(button_names) / sizeof(button_names[0]))

struct step {
    unsigned frame;
    unsigned held, tap, every;
};

static struct step *steps;
static size_t nsteps;
static unsigned buttons; /* held this frame */
#define PATH_LEN 4096
static char sysdir[PATH_LEN], savedir[PATH_LEN];
static enum retro_pixel_format pixfmt = RETRO_PIXEL_FORMAT_0RGB1555;
static uint64_t video_hash, audio_hash;
static unsigned last_w, last_h;
static size_t last_pitch;
static uint8_t *last_img;
static size_t last_img_size;
static int verbose;

static void die(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fputs("psx_run: ", stderr);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
    exit(1);
}

static uint64_t fnv(uint64_t h, const void *p, size_t n) {
    const uint8_t *b = p;
    while (n--) {
        h ^= *b++;
        h *= 0x100000001B3ULL;
    }
    return h;
}
#define FNV_INIT 0xCBF29CE484222325ULL

static void core_log(enum retro_log_level level, const char *fmt, ...) {
    if (level < RETRO_LOG_WARN && !verbose)
        return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

static bool environment(unsigned cmd, void *data) {
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = core_log;
        return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        *(const char **)data = sysdir;
        return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = savedir;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        pixfmt = *(enum retro_pixel_format *)data;
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v = data;
        for (int i = 0; options[i][0]; i++)
            if (!strcmp(options[i][0], v->key)) {
                v->value = options[i][1];
                return true;
            }
        v->value = NULL;
        return false;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)data = false;
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *(bool *)data = true;
        return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
        return true;
    case RETRO_ENVIRONMENT_SET_PERFORMANCE_LEVEL:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS:
        return true;
    default:
        return false;
    }
}

static void video_refresh(const void *data, unsigned w, unsigned h, size_t pitch) {
    if (!data) { /* the frame before, repeated */
        video_hash = 0;
        return;
    }
    size_t bpp = pixfmt == RETRO_PIXEL_FORMAT_XRGB8888 ? 4 : 2;
    uint64_t hash = fnv(FNV_INIT, &w, sizeof w);
    hash = fnv(hash, &h, sizeof h);
    if (last_img_size < pitch * h) {
        last_img_size = pitch * h;
        last_img = realloc(last_img, last_img_size);
    }
    for (unsigned y = 0; y < h; y++) {
        const uint8_t *row = (const uint8_t *)data + y * pitch;
        hash = fnv(hash, row, w * bpp);
        memcpy(last_img + y * w * bpp, row, w * bpp);
    }
    video_hash = hash;
    last_w = w, last_h = h, last_pitch = w * bpp;
}

static void audio_sample(int16_t l, int16_t r) {
    int16_t s[2] = {l, r};
    audio_hash = fnv(audio_hash, s, sizeof s);
}

static size_t audio_batch(const int16_t *data, size_t frames) {
    audio_hash = fnv(audio_hash, data, frames * 4);
    return frames;
}

static void input_poll(void) {}

static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id) {
    if (port != 0 || device != RETRO_DEVICE_JOYPAD || index != 0)
        return 0;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK)
        return (int16_t)buttons;
    return id < 16 && (buttons >> id & 1);
}

static void read_script(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f)
        die("%s: %s", path, strerror(errno));
    char line[1024];
    int lineno = 0;
    while (fgets(line, sizeof line, f)) {
        lineno++;
        char *hash = strchr(line, '#');
        if (hash)
            *hash = 0;
        char *tok = strtok(line, " \t\r\n");
        if (!tok)
            continue;
        char *end;
        unsigned long frame = strtoul(tok, &end, 0);
        if (*end)
            die("%s:%d: bad frame '%s'", path, lineno, tok);
        if (nsteps && frame < steps[nsteps - 1].frame)
            die("%s:%d: frames out of order", path, lineno);
        unsigned b = 0, held = 0, every = 0;
        int in_tap = 0;
        while ((tok = strtok(NULL, " \t\r\n"))) {
            if (!strcmp(tok, "-"))
                continue;
            if (!strcmp(tok, "every")) {
                tok = strtok(NULL, " \t\r\n");
                every = tok ? (unsigned)strtoul(tok, &end, 0) : 0;
                if (!tok || every < 2 * TAP_FRAMES || *end || in_tap)
                    die("%s:%d: bad 'every'", path, lineno);
                held = b, b = 0, in_tap = 1;
                continue;
            }
            int i;
            for (i = 0; i < NBUTTONS; i++)
                if (button_names[i] && !strcmp(tok, button_names[i]))
                    break;
            if (i == NBUTTONS)
                die("%s:%d: unknown button '%s'", path, lineno, tok);
            b |= 1u << i;
        }
        steps = realloc(steps, (nsteps + 1) * sizeof *steps);
        if (in_tap && !b)
            die("%s:%d: 'every' without buttons to tap", path, lineno);
        steps[nsteps++] = in_tap ? (struct step){(unsigned)frame, held, b, every}
                                : (struct step){(unsigned)frame, b, 0, 0};
    }
    fclose(f);
}

static void write_file(const char *dir, unsigned frame, const char *ext, const void *data, size_t size,
                       const char *header) {
    char path[PATH_LEN + 32];
    snprintf(path, sizeof path, "%s/%u.%s", dir, frame, ext);
    FILE *f = fopen(path, "wb");
    if (!f)
        die("%s: %s", path, strerror(errno));
    if (header)
        fputs(header, f);
    if (size && fwrite(data, size, 1, f) != 1)
        die("%s: write failed", path);
    fclose(f);
}

static int cmp_uint(const void *a, const void *b) {
    unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv) {
    if (argc < 5 || argc > 6)
        die("usage: psx_run CORE.so GAME.cue OUTDIR FRAME[,FRAME...] [SCRIPT]");
    const char *core_path = argv[1], *game = argv[2], *outdir = argv[3];
    verbose = getenv("PSX_RUN_VERBOSE") != NULL;

    unsigned *frames = NULL;
    size_t nframes = 0;
    for (char *p = argv[4]; *p;) {
        char *end;
        unsigned long v = strtoul(p, &end, 0);
        if (end == p || (*end && *end != ',') || v == 0)
            die("bad frame list '%s'", argv[4]);
        frames = realloc(frames, (nframes + 1) * sizeof *frames);
        frames[nframes++] = (unsigned)v;
        p = *end ? end + 1 : end;
    }
    if (!nframes)
        die("no frames");
    qsort(frames, nframes, sizeof *frames, cmp_uint);
    if (argc == 6 && argv[5][0])
        read_script(argv[5]);

    if (mkdir(outdir, 0777) && errno != EEXIST)
        die("%s: %s", outdir, strerror(errno));
    /* the core's system directory (a BIOS, if any) and save directory: empty
       and of this run alone, so every run starts from blank memory cards */
    snprintf(sysdir, sizeof sysdir, "%s/system", outdir);
    snprintf(savedir, sizeof savedir, "%s/saves", outdir);
    mkdir(sysdir, 0777);
    mkdir(savedir, 0777);
    const char *bios = getenv("PSX_BIOS");
    char bios_link[sizeof sysdir + 16];
    snprintf(bios_link, sizeof bios_link, "%s/scph1001.bin", sysdir);
    unlink(bios_link);
    if (bios && *bios) {
        char *abs = realpath(bios, NULL);
        if (!abs || symlink(abs, bios_link))
            die("$PSX_BIOS %s: %s", bios, strerror(errno));
        free(abs);
    } else {
        options[0][1] = "HLE";
    }

    void *core = dlopen(core_path, RTLD_NOW | RTLD_LOCAL);
    if (!core)
        die("%s", dlerror());
#define SYM(name) typeof(&name) p_##name = dlsym(core, #name); if (!p_##name) die("%s: no %s", core_path, #name)
    SYM(retro_set_environment);
    SYM(retro_set_video_refresh);
    SYM(retro_set_audio_sample);
    SYM(retro_set_audio_sample_batch);
    SYM(retro_set_input_poll);
    SYM(retro_set_input_state);
    SYM(retro_init);
    SYM(retro_load_game);
    SYM(retro_set_controller_port_device);
    SYM(retro_run);
    SYM(retro_get_memory_data);
    SYM(retro_get_memory_size);
    SYM(retro_unload_game);
    SYM(retro_deinit);

    p_retro_set_environment(environment);
    p_retro_set_video_refresh(video_refresh);
    p_retro_set_audio_sample(audio_sample);
    p_retro_set_audio_sample_batch(audio_batch);
    p_retro_set_input_poll(input_poll);
    p_retro_set_input_state(input_state);
    p_retro_init();
    struct retro_game_info info = {.path = game};
    if (!p_retro_load_game(&info))
        die("%s: the core couldn't load it", game);
    p_retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    p_retro_set_controller_port_device(1, RETRO_DEVICE_NONE);

    struct { unsigned id; const char *ext; } mems[] = {
        {RETRO_MEMORY_SYSTEM_RAM, "ram"}, {RETRO_MEMORY_VIDEO_RAM, "vram"}, {SPU_RAM_ID, "spu"}};
    for (size_t i = 0; i < sizeof mems / sizeof mems[0]; i++)
        if (!p_retro_get_memory_data(mems[i].id) || !p_retro_get_memory_size(mems[i].id))
            die("%s: no memory %#x (not built by tools/get_psx_core.sh?)", core_path, mems[i].id);

    char log_path[PATH_LEN + 16];
    snprintf(log_path, sizeof log_path, "%s/frames.txt", outdir);
    FILE *log = fopen(log_path, "w");
    if (!log)
        die("%s: %s", log_path, strerror(errno));

    size_t step = 0, next = 0;
    for (unsigned frame = 1; next < nframes; frame++) {
        while (step < nsteps && steps[step].frame <= frame)
            step++;
        if (step) {
            const struct step *s = &steps[step - 1];
            buttons = s->held;
            if (s->every && (frame - s->frame) % s->every >= s->every - TAP_FRAMES)
                buttons |= s->tap;
        }
        audio_hash = FNV_INIT;
        video_hash = 0;
        p_retro_run();
        fprintf(log, "%u %u %u %016llx %016llx\n", frame, last_w, last_h,
                (unsigned long long)video_hash, (unsigned long long)audio_hash);
        while (next < nframes && frames[next] == frame) {
            for (size_t i = 0; i < sizeof mems / sizeof mems[0]; i++)
                write_file(outdir, frame, mems[i].ext, p_retro_get_memory_data(mems[i].id),
                           p_retro_get_memory_size(mems[i].id), NULL);
            char header[64];
            snprintf(header, sizeof header, "%u %u %zu %d\n", last_w, last_h, last_pitch, (int)pixfmt);
            write_file(outdir, frame, "img", last_img, last_pitch * last_h, header);
            next++;
        }
    }
    fclose(log);
    p_retro_unload_game();
    p_retro_deinit();
    unlink(bios_link);
    rmdir(sysdir);
    rmdir(savedir); /* if the core left nothing there */
    return 0;
}
