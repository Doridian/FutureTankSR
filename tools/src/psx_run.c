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
 * TRIANGLE START SELECT UP DOWN LEFT RIGHT L1 R1 L2 R2, or one of them
 * after `2:` for controller 2 (2:CROSS): controller 2 is plugged in only
 * when the script presses one of its buttons (else it is left out, as
 * without a script).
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
 *
 * With $PSX_RUN_GPULOG set to a file and $PSX_RUN_GPULOG_FRAMES to frame
 * ranges (A-B[,C-D...]), it also records what the GPU is fed during those
 * frames, for port/gpu's replay test (port/gpu/tools/gpu_replay.c): records
 * of a word (kind << 24 | n) and n words,
 *   0  GP0 words, as written or DMA'd (a chain's packets without their tags)
 *   1  a GP1 word
 *   2  words read from GPUREAD (what the CPU got)
 *   3  the end of a frame: 1 word, its number; a VRAM record follows
 *   4  VRAM, as changes from the record's last VRAM (zeros at first):
 *      [skip, count, count halfwords (padded to a word)]...
 *   5  a range's start: its first frame, the last E1-E6 words and the last
 *      GP1(03)-(08) words (13 words); a VRAM record follows
 * With $PSX_RUN_TRACE set to a file and $PSX_RUN_HOOKS to a file of lines
 * ADDR NAME FLAGS (hex address of a function, its name, E and/or R), it
 * writes a line for each entry of each such function (E) and each return
 * from it (R), in order, through the interpreter's PC hook:
 *   FRAME E NAME A0 A1     FRAME R NAME V0 RA
 * (FRAME the frame being run, from 1; the registers in decimal, RA the
 * return address in hex), and for
 * flag I (a callback, from anywhere) FRAME I NAME A0 A1, for flag M (what
 * a call wrote) after its R, FRAME M NAME N W... (the A1 words at A0;
 * flag @RxW: the W words at register R's address).
 * `callers LO HI` restricts E, R and M to the calls from [LO, HI).  The
 * port's --timing follows it (docs/PORT.md).  With $PSX_RUN_RAM_AT set to
 * one of those functions' names (E), each FRAME's <frame>.ram is instead
 * main RAM at the first entry of that function (from the callers' range)
 * after the frame's end (in a later frame), the run going on past the
 * last FRAME for it: the same point of the game's frame as the port's
 * --digest-at under --timing, for port-ram-check (docs/PORT.md,
 * "References").  The core's interpreter hook
 * (tools/pcsx_spulog.patch) is $PSX_RUN_SPULOG_CALLS's too: one or the other.
 * Needs the core built by tools/get_psx_core.sh (tools/pcsx_gpulog.patch).
 *
 * With $PSX_RUN_SPULOG set to a file, it records what the SPU is fed from
 * the first frame to the last, for port/spu's replay test
 * (port/spu/tools/spu_replay.c), the core's SPU set to Gaussian
 * interpolation and its output not scaled (srcheck_spu_config(2, 1024)),
 * and without CD audio (CD-DA and XA are the CD-ROM's: the core's options
 * pcsx_rearmed_nocdaudio and _noxadecoding; $PSX_RUN_SPULOG_CD=1 keeps them):
 * records of a word (kind << 24 | n) and n words,
 *   16  a register write: the CPU cycle, reg << 16 | value (reg & 0x3FE)
 *   17  a DMA write: the cycle, halfwords, the data (padded to a word)
 *   18  a DMA read: the cycle, halfwords
 *   19  CD-DA samples: the cycle, bytes, the samples (stereo s16)
 *   20  the CD-ROM's volumes: the cycle, ll | lr << 8 | rl << 16 | rr << 24
 *   21  XA samples: the cycle, n | stereo << 16 | freq/100 << 20, the data
 *   22  the end of a frame: its number, the SPU's sample clock (CPU cycles,
 *       768 a sample, as the SPU has rendered), the stereo samples output
 *       during the frame (n), then those n samples
 *   23  sound RAM: the frame, then 512 KiB; after the frames that are
 *       multiples of $PSX_RUN_SPULOG_RAM (default 300) and the last
 *   24  the start: the SPU's sample clock before the first frame
 * and with $PSX_RUN_SPULOG_CALLS set to LO-HI:PC[*],PC[*],... (a library's
 * range and its functions' entries; the core's interpreter hook), the
 * calls into the library from outside it, for port/spu's library replay
 * (port/spu/tools/snd_replay.c):
 *   25  a call: the cycle, the entry, a0-a3, ra, the stack's four argument
 *       words (sp + 0x10)
 *   26  main RAM: the cycle, then 2 MiB; before the calls of a PC marked *
 * Cycles are the core's 32-bit counter (it wraps).  Needs the core built by
 * tools/get_psx_core.sh (tools/pcsx_spulog.patch).
 * The recordings hold the game's data: keep them out of the repository.
 *
 * With $PSX_RUN_CARD1 set to a file, slot 1's memory card is that file (a
 * raw 128 KiB image, the port's and emulators' format): read at the start
 * if it exists (else the core's blank card), written back at the end of
 * the run.  (Slot 1's card is the core's RETRO_MEMORY_SAVE_RAM; slot 2 is
 * off.)
 *
 * With $PSX_RUN_POKE set to FRAME:ADDR=VALUE[,FRAME:ADDR=VALUE...], the
 * 32-bit word at main RAM's ADDR (0x80000000 + offset) is set to VALUE
 * before frame FRAME runs: a test's shortcut (a mission won, say).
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
static unsigned buttons; /* held this frame: controller 1's, controller 2's << 16 */
static int pad2_used;     /* the script presses controller 2's buttons */
#define PATH_LEN 4096
static char sysdir[PATH_LEN], savedir[PATH_LEN];
static enum retro_pixel_format pixfmt = RETRO_PIXEL_FORMAT_0RGB1555;
static uint64_t video_hash, audio_hash;
static unsigned last_w, last_h;
static size_t last_pitch;
static uint8_t *last_img;
static size_t last_img_size;
static int verbose;

/* $PSX_RUN_GPULOG */
#define VRAM_HALFWORDS (1024 * 512)
static FILE *gpulog;
static int gpulog_on;
static uint16_t gpulog_vram[VRAM_HALFWORDS];

/* $PSX_RUN_SPULOG */
static FILE *spulog;
static uint32_t *spu_audio; /* this frame's output */
static size_t spu_audio_n, spu_audio_cap;
static int spu_no_cd; /* the core's CD audio off */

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
        if (spu_no_cd && (!strcmp(v->key, "pcsx_rearmed_nocdaudio") ||
                          !strcmp(v->key, "pcsx_rearmed_noxadecoding"))) {
            v->value = "disabled"; /* sic: "disabled" turns them off */
            return true;
        }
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

static void spu_audio_add(const int16_t *data, size_t frames) {
    if (!spulog)
        return;
    if (spu_audio_n + frames > spu_audio_cap) {
        spu_audio_cap = (spu_audio_n + frames) * 2;
        spu_audio = realloc(spu_audio, spu_audio_cap * 4);
        if (!spu_audio)
            die("out of memory");
    }
    memcpy(spu_audio + spu_audio_n, data, frames * 4);
    spu_audio_n += frames;
}

static void audio_sample(int16_t l, int16_t r) {
    int16_t s[2] = {l, r};
    audio_hash = fnv(audio_hash, s, sizeof s);
    spu_audio_add(s, 1);
}

static size_t audio_batch(const int16_t *data, size_t frames) {
    audio_hash = fnv(audio_hash, data, frames * 4);
    spu_audio_add(data, frames);
    return frames;
}

static void input_poll(void) {}

static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id) {
    if (port > 1 || device != RETRO_DEVICE_JOYPAD || index != 0)
        return 0;
    unsigned b = buttons >> (port * 16) & 0xFFFF;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK)
        return (int16_t)b;
    return id < 16 && (b >> id & 1);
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
            int i, pad = 0;
            if (!strncmp(tok, "2:", 2))
                tok += 2, pad = 1, pad2_used = 1;
            for (i = 0; i < NBUTTONS; i++)
                if (button_names[i] && !strcmp(tok, button_names[i]))
                    break;
            if (i == NBUTTONS)
                die("%s:%d: unknown button '%s'", path, lineno, tok);
            b |= 1u << (i + pad * 16);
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

static void gpulog_record(int kind, const uint32_t *words, int n) {
    if (!gpulog_on || n <= 0)
        return;
    uint32_t head = (uint32_t)kind << 24 | (uint32_t)n;
    fwrite(&head, 4, 1, gpulog);
    fwrite(words, 4, (size_t)n, gpulog);
}

/* the core's VRAM, as changes from the last one written */
static void gpulog_vram_record(const uint16_t *vram) {
    uint32_t *out = malloc((VRAM_HALFWORDS + 2) * 4 * 2), n = 0;
    if (!out)
        die("out of memory");
    for (size_t i = 0; i < VRAM_HALFWORDS;) {
        size_t skip = 0;
        while (i + skip < VRAM_HALFWORDS && vram[i + skip] == gpulog_vram[i + skip])
            skip++;
        if (i + skip == VRAM_HALFWORDS)
            break;
        /* a run of changes, up to 4 equal halfwords inside it */
        size_t start = i + skip, end = start, same = 0;
        while (end < VRAM_HALFWORDS && same <= 4) {
            same = vram[end] == gpulog_vram[end] ? same + 1 : 0;
            end++;
        }
        end -= same;
        out[n++] = (uint32_t)skip;
        out[n++] = (uint32_t)(end - start);
        for (size_t k = start; k < end; k += 2)
            out[n++] = vram[k] | (k + 1 < end ? (uint32_t)vram[k + 1] << 16 : 0);
        i = end;
    }
    uint32_t head = 4u << 24 | n;
    fwrite(&head, 4, 1, gpulog);
    fwrite(out, 4, n, gpulog);
    memcpy(gpulog_vram, vram, sizeof gpulog_vram);
    free(out);
}

/* $PSX_RUN_TRACE: the calls of given functions (the core's interpreter
   hook, tools/pcsx_spulog.patch), for the port's timing (docs/PORT.md, "Checking the port against
   the emulator") */
#define MAX_HOOKS 128
#define MAX_PENDING 256
static struct hook {
    uint32_t addr;
    char name[64];
    int entry, ret, intr, mem;
    int mem_reg, mem_words; /* @RxW: W words at register R's address, at the return */
} hooks[MAX_HOOKS];
static int nhooks;
static uint32_t hook_map[0x200000 / 4 / 32];
static struct pending {
    uint32_t ra, sp, a[4];
    int hook;
} pending[MAX_PENDING];
static const uint8_t *trace_ram;
static int npending;
static FILE *trace;
static unsigned trace_frame;
static uint32_t callers_lo = 0, callers_hi = 0xFFFFFFFFu; /* the calls hooked: from code here */
/* $PSX_RUN_RAM_AT: the hook, the frames whose RAM is written at its entry */
static int ram_at_hook = -1;
static const unsigned *ram_at_frames;
static size_t ram_at_n, ram_at_next;
static const char *ram_at_dir;
static void write_file(const char *dir, unsigned frame, const char *ext, const void *data, size_t size,
                       const char *header);

static int map_test(uint32_t a) {
    uint32_t i = (a & 0x1FFFFF) >> 2;
    return hook_map[i >> 5] >> (i & 31) & 1;
}

static void map_set(uint32_t a) {
    uint32_t i = (a & 0x1FFFFF) >> 2;
    hook_map[i >> 5] |= 1u << (i & 31);
}

static void trace_hook(unsigned int pc, unsigned int cycle, const unsigned int *gpr) {
    (void)cycle;
    if (!map_test(pc))
        return;
    /* a return: the address a hooked call returns to, at the stack it was
       called with (the most recent first) */
    for (int i = npending - 1; i >= 0; i--)
        if (pending[i].ra == pc && pending[i].sp == gpr[29]) {
            struct pending *p = &pending[i];
            fprintf(trace, "%u R %s %u %x\n", trace_frame, hooks[p->hook].name, gpr[2], pc);
            const struct hook *hk = &hooks[p->hook];
            /* what it wrote: $a1 words at $a0 (M), or W at register R's (@RxW) */
            uint32_t at = hk->mem ? p->a[0] : hk->mem_reg ? p->a[hk->mem_reg - 4] : 0;
            uint32_t n = hk->mem ? p->a[1] : (uint32_t)hk->mem_words;
            if (at && (hk->mem || hk->mem_reg)) {
                fprintf(trace, "%u M %s %u", trace_frame, hk->name, n);
                for (uint32_t k = 0; k < n && k < 4096; k++) {
                    uint32_t w;
                    memcpy(&w, trace_ram + ((at + 4 * k) & 0x1FFFFC), 4);
                    fprintf(trace, " %u", w);
                }
                fputc('\n', trace);
            }
            *p = pending[--npending];
            break;
        }
    int ours = gpr[31] - callers_lo < callers_hi - callers_lo;
    for (int h = 0; h < nhooks; h++) {
        if (hooks[h].addr != pc)
            continue;
        if (hooks[h].intr) /* a callback: called from anywhere (an interrupt) */
            fprintf(trace, "%u I %s %u %u\n", trace_frame, hooks[h].name, gpr[4], gpr[5]);
        if (!ours)
            continue;
        if (hooks[h].entry)
            fprintf(trace, "%u E %s %u %u\n", trace_frame, hooks[h].name, gpr[4], gpr[5]);
        if (h == ram_at_hook)
            while (ram_at_next < ram_at_n && ram_at_frames[ram_at_next] < trace_frame)
                write_file(ram_at_dir, ram_at_frames[ram_at_next++], "ram", trace_ram, 0x200000, NULL);
        if (hooks[h].ret) {
            if (npending == MAX_PENDING)
                die("$PSX_RUN_TRACE: too many calls pending");
            pending[npending++] = (struct pending){gpr[31], gpr[29], {gpr[4], gpr[5], gpr[6], gpr[7]}, h};
            map_set(gpr[31]);
        }
    }
}

/* the hooks: lines of ADDR NAME FLAGS (E: the entry, with $a0 and $a1; R:
   the return, with $v0; M: also the $a1 words at $a0 at the return; @RxW:
   also the W words at the address in register R (4-7: $a0-$a3), when it
   isn't 0, at the return; I: the
   entry from anywhere, a callback), and a line `callers LO HI`: E, R and M
   only for the calls from code in [LO, HI) (the game's, not the
   libraries' own) */
static void read_hooks(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f)
        die("%s: %s", path, strerror(errno));
    char line[256], name[64], flags[16];
    unsigned addr;
    while (fgets(line, sizeof line, f)) {
        unsigned lo, hi;
        if (sscanf(line, "callers %x %x", &lo, &hi) == 2) {
            callers_lo = lo, callers_hi = hi;
            continue;
        }
        if (line[0] == '#' || sscanf(line, "%x %63s %15s", &addr, name, flags) != 3)
            continue;
        if (nhooks == MAX_HOOKS)
            die("%s: too many hooks", path);
        struct hook *h = &hooks[nhooks++];
        h->addr = addr;
        snprintf(h->name, sizeof h->name, "%s", name);
        h->entry = strchr(flags, 'E') != NULL;
        h->ret = strchr(flags, 'R') != NULL || strchr(flags, 'M') != NULL;
        h->intr = strchr(flags, 'I') != NULL;
        h->mem = strchr(flags, 'M') != NULL;
        const char *at = strchr(flags, '@');
        if (at && (sscanf(at, "@%dx%d", &h->mem_reg, &h->mem_words) != 2 || h->mem_reg < 4 || h->mem_reg > 7))
            die("%s: bad flags %s (@RxW: R 4-7)", path, flags);
        if (at)
            h->ret = 1;
        map_set(addr);
    }
    fclose(f);
}

static void spulog_words(int kind, const uint32_t *head, int nhead, const void *data, size_t nbytes) {
    size_t nw = (nbytes + 3) / 4;
    uint32_t h = (uint32_t)kind << 24 | (uint32_t)(nhead + nw);
    fwrite(&h, 4, 1, spulog);
    fwrite(head, 4, (size_t)nhead, spulog);
    if (nbytes) {
        fwrite(data, 1, nbytes, spulog);
        uint32_t zero = 0;
        fwrite(&zero, 1, nw * 4 - nbytes, spulog);
    }
}

/* the core's recorder (tools/pcsx_spulog.patch) */
static void spulog_record(int kind, unsigned cycles, unsigned a, const void *data, int nbytes) {
    uint32_t head[2] = {cycles, a};
    switch (kind) {
    case 0: spulog_words(16, head, 2, NULL, 0); break;
    case 1: spulog_words(17, head, 2, data, (size_t)nbytes); break;
    case 2: spulog_words(18, head, 2, NULL, 0); break;
    case 3: spulog_words(19, head, 2, data, (size_t)nbytes); break;
    case 4: spulog_words(20, head, 2, NULL, 0); break;
    case 5: spulog_words(21, head, 2, data, (size_t)nbytes); break;
    }
}

/* $PSX_RUN_SPULOG_CALLS: the library's range and entries (sorted) */
static unsigned call_lo, call_hi, *call_pc, call_n;
static unsigned char *call_ram_flag;
static uint8_t *call_ram;

static void call_hook(unsigned pc, unsigned cycle, const unsigned *gpr) {
    unsigned lo = 0, hi = call_n, ra = gpr[31];
    if (ra - call_lo < call_hi - call_lo)
        return; /* from the library itself */
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (call_pc[mid] < pc)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo == call_n || call_pc[lo] != pc)
        return;
    if (call_ram_flag[lo])
        spulog_words(26, &cycle, 1, call_ram, 2 * 1024 * 1024);
    uint32_t w[11] = {cycle, pc, gpr[4], gpr[5], gpr[6], gpr[7], ra};
    unsigned sp = (gpr[29] + 0x10) & 0x1FFFFF;
    if (sp <= 2 * 1024 * 1024 - 16)
        memcpy(w + 7, call_ram + sp, 16);
    spulog_words(25, w, 11, NULL, 0);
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
    {
        const char *sl = getenv("PSX_RUN_SPULOG"), *cd = getenv("PSX_RUN_SPULOG_CD");
        spu_no_cd = sl && *sl && !(cd && !strcmp(cd, "1"));
    }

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
    p_retro_set_controller_port_device(1, pad2_used ? RETRO_DEVICE_JOYPAD : RETRO_DEVICE_NONE);

    struct { unsigned id; const char *ext; } mems[] = {
        {RETRO_MEMORY_SYSTEM_RAM, "ram"}, {RETRO_MEMORY_VIDEO_RAM, "vram"}, {SPU_RAM_ID, "spu"}};
    for (size_t i = 0; i < sizeof mems / sizeof mems[0]; i++)
        if (!p_retro_get_memory_data(mems[i].id) || !p_retro_get_memory_size(mems[i].id))
            die("%s: no memory %#x (not built by tools/get_psx_core.sh?)", core_path, mems[i].id);

    /* $PSX_RUN_GPULOG: the ranges, and the core's recorder */
    unsigned (*ranges)[2] = NULL;
    size_t nranges = 0;
    void (*p_gpu_sync)(void) = NULL;
    void (*p_gpu_state)(uint32_t *) = NULL;
    const char *gpulog_path = getenv("PSX_RUN_GPULOG");
    if (gpulog_path && *gpulog_path) {
        const char *spec = getenv("PSX_RUN_GPULOG_FRAMES");
        if (!spec || !*spec)
            die("$PSX_RUN_GPULOG needs $PSX_RUN_GPULOG_FRAMES (A-B[,C-D...])");
        for (const char *p = spec; *p;) {
            char *end;
            unsigned long a = strtoul(p, &end, 0), b;
            if (end == p || *end != '-' || !a)
                die("bad $PSX_RUN_GPULOG_FRAMES '%s'", spec);
            p = end + 1;
            b = strtoul(p, &end, 0);
            if (end == p || (*end && *end != ',') || b < a ||
                (nranges && a <= ranges[nranges - 1][1]))
                die("bad $PSX_RUN_GPULOG_FRAMES '%s'", spec);
            ranges = realloc(ranges, (nranges + 1) * sizeof *ranges);
            ranges[nranges][0] = (unsigned)a, ranges[nranges][1] = (unsigned)b;
            nranges++;
            p = *end ? end + 1 : end;
        }
        void (*p_set_log)(void (*)(int, const uint32_t *, int)) =
            (void (*)(void (*)(int, const uint32_t *, int)))dlsym(core, "srcheck_set_gpu_log");
        p_gpu_sync = (void (*)(void))dlsym(core, "srcheck_gpu_sync");
        p_gpu_state = (void (*)(uint32_t *))dlsym(core, "srcheck_gpu_state");
        if (!p_set_log || !p_gpu_sync || !p_gpu_state)
            die("%s: no GPU recorder (not built by tools/get_psx_core.sh?)", core_path);
        gpulog = fopen(gpulog_path, "wb");
        if (!gpulog)
            die("%s: %s", gpulog_path, strerror(errno));
        p_set_log(gpulog_record);
        /* run to the last range's end even past the last state frame */
        if (frames[nframes - 1] < ranges[nranges - 1][1]) {
            frames = realloc(frames, (nframes + 1) * sizeof *frames);
            frames[nframes++] = ranges[nranges - 1][1];
        }
    }
    size_t range = 0;

    /* $PSX_RUN_TRACE: the hooks ($PSX_RUN_HOOKS) on the core's interpreter */
    const char *trace_path = getenv("PSX_RUN_TRACE");
    if (trace_path && *trace_path) {
        const char *hooks_path = getenv("PSX_RUN_HOOKS");
        if (!hooks_path || !*hooks_path)
            die("$PSX_RUN_TRACE needs $PSX_RUN_HOOKS (a file of ADDR NAME FLAGS lines)");
        const char *calls = getenv("PSX_RUN_SPULOG_CALLS");
        if (calls && *calls)
            die("$PSX_RUN_TRACE and $PSX_RUN_SPULOG_CALLS: the core has one interpreter hook");
        read_hooks(hooks_path);
        void (*p_set_pc_hook)(void (*)(unsigned int, unsigned int, const unsigned int *), unsigned int,
                              unsigned int) =
            (void (*)(void (*)(unsigned int, unsigned int, const unsigned int *), unsigned int, unsigned int))dlsym(
                core, "srcheck_set_pc_hook");
        if (!p_set_pc_hook)
            die("%s: no PC hook (not built by tools/get_psx_core.sh?)", core_path);
        trace = fopen(trace_path, "w");
        if (!trace)
            die("%s: %s", trace_path, strerror(errno));
        trace_ram = p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
        p_set_pc_hook(trace_hook, 0x80000000u, 0x200000u);
        const char *at = getenv("PSX_RUN_RAM_AT");
        if (at && *at) {
            for (int h = 0; h < nhooks; h++)
                if (!strcmp(hooks[h].name, at) && hooks[h].entry)
                    ram_at_hook = h;
            if (ram_at_hook < 0)
                die("$PSX_RUN_RAM_AT %s: no such hook with E in $PSX_RUN_HOOKS", at);
            unsigned *copy = malloc(nframes * sizeof *copy);
            memcpy(copy, frames, nframes * sizeof *copy);
            ram_at_frames = copy, ram_at_n = nframes, ram_at_dir = outdir;
        }
    } else if (getenv("PSX_RUN_RAM_AT") && *getenv("PSX_RUN_RAM_AT")) {
        die("$PSX_RUN_RAM_AT needs $PSX_RUN_TRACE and $PSX_RUN_HOOKS");
    }

    /* $PSX_RUN_SPULOG */
    unsigned (*p_spu_cycles)(void) = NULL;
    unsigned spulog_ram_every = 300;
    const char *spulog_path = getenv("PSX_RUN_SPULOG");
    if (spulog_path && *spulog_path) {
        const char *every = getenv("PSX_RUN_SPULOG_RAM");
        if (every && *every)
            spulog_ram_every = (unsigned)strtoul(every, NULL, 0);
        void (*p_set_log)(void (*)(int, unsigned, unsigned, const void *, int)) =
            (void (*)(void (*)(int, unsigned, unsigned, const void *, int)))dlsym(core, "srcheck_set_spu_log");
        void (*p_config)(int, int) = (void (*)(int, int))dlsym(core, "srcheck_spu_config");
        p_spu_cycles = (unsigned (*)(void))dlsym(core, "srcheck_spu_cycles");
        if (!p_set_log || !p_config || !p_spu_cycles)
            die("%s: no SPU recorder (not built by tools/get_psx_core.sh?)", core_path);
        spulog = fopen(spulog_path, "wb");
        if (!spulog)
            die("%s: %s", spulog_path, strerror(errno));
        p_config(2, 1024);
        p_set_log(spulog_record);
        uint32_t start = p_spu_cycles();
        spulog_words(24, &start, 1, NULL, 0);

        const char *calls = getenv("PSX_RUN_SPULOG_CALLS");
        if (calls && *calls) {
            void (*p_set_hook)(void (*)(unsigned, unsigned, const unsigned *), unsigned, unsigned) =
                (void (*)(void (*)(unsigned, unsigned, const unsigned *), unsigned, unsigned))dlsym(
                    core, "srcheck_set_pc_hook");
            char *end;
            if (!p_set_hook)
                die("%s: no PC hook (not built by tools/get_psx_core.sh?)", core_path);
            call_lo = (unsigned)strtoul(calls, &end, 0);
            if (*end != '-')
                die("PSX_RUN_SPULOG_CALLS: LO-HI:PC[*],...");
            call_hi = (unsigned)strtoul(end + 1, &end, 0);
            if (*end != ':')
                die("PSX_RUN_SPULOG_CALLS: LO-HI:PC[*],...");
            while (*end == ':' || *end == ',') {
                unsigned pc = (unsigned)strtoul(end + 1, &end, 0);
                call_pc = realloc(call_pc, (call_n + 1) * sizeof *call_pc);
                call_ram_flag = realloc(call_ram_flag, call_n + 1);
                if (!call_pc || !call_ram_flag)
                    die("out of memory");
                call_ram_flag[call_n] = *end == '*';
                if (*end == '*')
                    end++;
                call_pc[call_n++] = pc;
            }
            if (*end || !call_n)
                die("PSX_RUN_SPULOG_CALLS: LO-HI:PC[*],...");
            /* sorted, the flags with them */
            for (unsigned i = 1; i < call_n; i++)
                for (unsigned j = i; j && call_pc[j - 1] > call_pc[j]; j--) {
                    unsigned t = call_pc[j];
                    unsigned char f = call_ram_flag[j];
                    call_pc[j] = call_pc[j - 1], call_pc[j - 1] = t;
                    call_ram_flag[j] = call_ram_flag[j - 1], call_ram_flag[j - 1] = f;
                }
            call_ram = p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
            if (!call_ram)
                die("%s: no main RAM", core_path);
            p_set_hook(call_hook, call_pc[0], call_pc[call_n - 1] + 4 - call_pc[0]);
        }
    }

    /* $PSX_RUN_CARD1: slot 1's card from its file */
    const char *card1 = getenv("PSX_RUN_CARD1");
    if (card1 && *card1) {
        uint8_t *mcd = p_retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
        size_t mcd_size = p_retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
        FILE *f = fopen(card1, "rb");
        if (!mcd || mcd_size != 128 * 1024)
            die("%s: no memory card 1", core_path);
        if (f) {
            if (fread(mcd, 1, mcd_size, f) != mcd_size || fgetc(f) != EOF)
                die("%s: not a 128 KiB memory card image", card1);
            fclose(f);
        } else if (errno != ENOENT) {
            die("%s: %s", card1, strerror(errno));
        }
    }

    /* $PSX_RUN_POKE */
    struct poke { unsigned frame, addr, value; } *pokes = NULL;
    size_t npokes = 0;
    const char *poke_spec = getenv("PSX_RUN_POKE");
    for (const char *p = poke_spec ? poke_spec : ""; *p;) {
        char *end;
        struct poke k;
        k.frame = (unsigned)strtoul(p, &end, 0);
        if (*end != ':')
            die("bad $PSX_RUN_POKE '%s' (FRAME:ADDR=VALUE,...)", poke_spec);
        k.addr = (unsigned)strtoul(end + 1, &end, 0);
        if (*end != '=' || (k.addr & 3) || (k.addr & 0x1FFFFF) > 0x200000 - 4)
            die("bad $PSX_RUN_POKE '%s' (FRAME:ADDR=VALUE,...)", poke_spec);
        k.value = (unsigned)strtoul(end + 1, &end, 0);
        if (*end && *end != ',')
            die("bad $PSX_RUN_POKE '%s' (FRAME:ADDR=VALUE,...)", poke_spec);
        pokes = realloc(pokes, (npokes + 1) * sizeof *pokes);
        pokes[npokes++] = k;
        p = *end ? end + 1 : end;
    }

    char log_path[PATH_LEN + 16];
    snprintf(log_path, sizeof log_path, "%s/frames.txt", outdir);
    FILE *log = fopen(log_path, "w");
    if (!log)
        die("%s: %s", log_path, strerror(errno));

    size_t step = 0, next = 0;
    unsigned frame;
    for (frame = 1; next < nframes || (ram_at_hook >= 0 && ram_at_next < ram_at_n); frame++) {
        if (next == nframes && frame > frames[nframes - 1] + 3000)
            die("$PSX_RUN_RAM_AT: no entry of %s in 3000 frames past the last", hooks[ram_at_hook].name);
        trace_frame = frame;
        while (step < nsteps && steps[step].frame <= frame)
            step++;
        if (step) {
            const struct step *s = &steps[step - 1];
            buttons = s->held;
            if (s->every && (frame - s->frame) % s->every >= s->every - TAP_FRAMES)
                buttons |= s->tap;
        }
        if (gpulog && range < nranges && frame == ranges[range][0]) {
            uint32_t start[13];
            start[0] = frame;
            p_gpu_sync();
            p_gpu_state(start + 1);
            gpulog_on = 1;
            gpulog_record(5, start, 13);
            gpulog_vram_record(p_retro_get_memory_data(RETRO_MEMORY_VIDEO_RAM));
        }
        for (size_t i = 0; i < npokes; i++)
            if (pokes[i].frame == frame) {
                uint8_t *ram = p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
                uint32_t v = pokes[i].value;
                memcpy(ram + (pokes[i].addr & 0x1FFFFF), &v, 4); /* little-endian host */
            }
        audio_hash = FNV_INIT;
        video_hash = 0;
        p_retro_run();
        if (gpulog_on) {
            p_gpu_sync();
            gpulog_record(3, &frame, 1);
            gpulog_vram_record(p_retro_get_memory_data(RETRO_MEMORY_VIDEO_RAM));
            if (frame == ranges[range][1])
                gpulog_on = 0, range++;
        }
        if (spulog) {
            uint32_t head[3] = {frame, p_spu_cycles(), (uint32_t)spu_audio_n};
            spulog_words(22, head, 3, spu_audio, spu_audio_n * 4);
            spu_audio_n = 0;
            if ((spulog_ram_every && frame % spulog_ram_every == 0) || frame == frames[nframes - 1])
                spulog_words(23, &frame, 1, p_retro_get_memory_data(SPU_RAM_ID), 512 * 1024);
        }
        fprintf(log, "%u %u %u %016llx %016llx\n", frame, last_w, last_h,
                (unsigned long long)video_hash, (unsigned long long)audio_hash);
        while (next < nframes && frames[next] == frame) {
            for (size_t i = 0; i < sizeof mems / sizeof mems[0]; i++)
                if (ram_at_hook < 0 || mems[i].id != RETRO_MEMORY_SYSTEM_RAM)
                    write_file(outdir, frame, mems[i].ext, p_retro_get_memory_data(mems[i].id),
                           p_retro_get_memory_size(mems[i].id), NULL);
            char header[64];
            snprintf(header, sizeof header, "%u %u %zu %d\n", last_w, last_h, last_pitch, (int)pixfmt);
            write_file(outdir, frame, "img", last_img, last_pitch * last_h, header);
            next++;
        }
    }
    fclose(log);
    if (card1 && *card1) {
        char tmp[PATH_LEN + 8];
        snprintf(tmp, sizeof tmp, "%s.tmp", card1);
        FILE *f = fopen(tmp, "wb");
        if (!f || fwrite(p_retro_get_memory_data(RETRO_MEMORY_SAVE_RAM), 1, 128 * 1024, f) != 128 * 1024 ||
            fclose(f) || rename(tmp, card1))
            die("%s: write failed", card1);
    }
    if (trace && fclose(trace))
        die("%s: write failed", trace_path);
    if (gpulog && fclose(gpulog))
        die("%s: write failed", gpulog_path);
    if (spulog && fclose(spulog))
        die("%s: write failed", spulog_path);
    p_retro_unload_game();
    p_retro_deinit();
    unlink(bios_link);
    rmdir(sysdir);
    rmdir(savedir); /* if the core left nothing there */
    return 0;
}
