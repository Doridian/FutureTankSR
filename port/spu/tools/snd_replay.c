/*
 * snd_replay: port/spu's library replay test.  Makes the game's calls into
 * libsnd and libspu again, as an emulator recorded them (psx_run's
 * $PSX_RUN_SPULOG with $PSX_RUN_SPULOG_CALLS, tools/src/psx_run.c: the
 * entries, their arguments, main RAM before the VAB calls), at the same
 * sample times, through port/spu's libraries and SPU, and compares the
 * register writes and DMA transfers they make with those the emulator's SPU
 * saw.
 *
 *   snd_replay [-v] [--dump PREFIX] [--emu-timing N] LOG
 *
 * --emu-timing N replays the tick (libsnd's SpuVmFlush reads every voice's
 * ENVX, then keys voices on and off) on the emulator's timing rather than
 * the console's: the ENVX it reads is the one at the end of the frame
 * before (dfsound renders at the vertical blank and at writes, not at a
 * read of ENVX, so what a read gives is as old as its last rendering), and
 * the tick's writes come N samples after the call (the CPU's time to them,
 * and dfsound starting a voice later than the hardware).  Off, the tick's
 * reads and writes are at the call's sample (port/spu/README.md, "The
 * libraries against the emulator").
 * --dump writes PREFIX.emu.txt and PREFIX.ours.txt: each call and the writes
 * after it, one a line, for diff(1).  The writes are compared as one stream
 * each (a register's writes, a transfer's length and data's hash), the
 * calls marking where they are: the DMA interrupt's handler runs inside the
 * call in the port, after it on the PlayStation, and the VSync interrupt
 * may land inside a call there.
 * Exit status: 1 if the streams differ, else 0.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libsnd.h"

#include "libspu_port.h"
#include "spu.h"

#define CYCLES_PER_SAMPLE 768
#define RAM_SIZE (2 * 1024 * 1024)

/* include/49BA0.h's, for the library's two unnamed wrappers */
void func_80071CC8(void);
void func_80072BB4(void);

static void die(const char *msg) {
    fprintf(stderr, "snd_replay: %s\n", msg);
    exit(2);
}

/* ---- the two streams: a line per write, the calls between them */
typedef struct Stream {
    char **line;
    size_t n, cap;
    size_t writes;
} Stream;
static Stream emu, ours;

static void add(Stream *s, int is_write, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
#include <stdarg.h>
static void add(Stream *s, int is_write, const char *fmt, ...) {
    char tmp[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 1 << 16;
        s->line = realloc(s->line, s->cap * sizeof *s->line);
        if (!s->line)
            die("out of memory");
    }
    s->line[s->n] = malloc(strlen(tmp) + 1);
    if (s->line[s->n])
        strcpy(s->line[s->n], tmp);
    if (!s->line[s->n])
        die("out of memory");
    s->n++;
    s->writes += is_write;
}

static uint32_t hash16(const uint16_t *d, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++)
        h = (h ^ d[i]) * 16777619u;
    return h;
}

static void trace(void *ctx, int kind, unsigned reg, uint16_t value, const uint16_t *data, size_t n) {
    (void)ctx;
    if (kind == 0)
        add(&ours, 1, "%03x=%04x", reg, value);
    else if (kind == 1) {
        /* the emulator's transfer is the words the game asked for: the
           port's is whole blocks, its tail zeros */
        add(&ours, 1, "DMA %zu %08x", n, hash16(data, n));
    }
}

/* ---- the game's side: main RAM as it was, the calls */
static uint8_t ram[RAM_SIZE];
static uint8_t *host(uint32_t addr) {
    return ram + (addr & (RAM_SIZE - 1));
}
static char *seq_table; /* SsSetTableSize's: the game's storage, ours here */

static const char *call_name(uint32_t pc) {
    switch (pc) {
    case 0x80071CC8: return "SsInit";
    case 0x80072BB4: return "SpuQuit";
    case 0x80073178: return "SsSetMVol";
    case 0x80072D50: return "SsSetSerialAttr";
    case 0x80074768: return "SsSetSerialVol";
    case 0x80074864: return "SsSetTableSize";
    case 0x80074A44: return "SsSetTickMode";
    case 0x8007342C: return "SsStart";
    case 0x800784A0: return "SsVabOpenHead";
    case 0x80078C0C: return "SsVabTransBody";
    case 0x80078DB4: return "SsVabTransCompleted";
    case 0x800780A0: return "SsVabClose";
    case 0x800753BC: return "SsUtKeyOffV";
    case 0x80074EE8: return "SsUtAllKeyOff";
    case 0x80075580: return "SsUtSetVVol";
    case 0x80074C70: return "SsSeqSetVol";
    case 0x80072B44: return "SsSeqPlay";
    case 0x80074714: return "SsSeqStop";
    case 0x80074BEC: return "SsVoKeyOn";
    case 0x80074BB0: return "SsVoKeyOff";
    case 0x8007346C: return "tick";
    }
    return NULL;
}

/* the call, with its arguments as the callee sees them (us's addresses) */
static void call(uint32_t pc, const uint32_t *a) {
    switch (pc) {
    case 0x80071CC8: func_80071CC8(); break;
    case 0x80072BB4: func_80072BB4(); break;
    case 0x80073178: SsSetMVol((s16)a[0], (s16)a[1]); break;
    case 0x80072D50: SsSetSerialAttr((char)a[0], (char)a[1], (char)a[2]); break;
    case 0x80074768: SsSetSerialVol((char)a[0], (s16)a[1], (s16)a[2]); break;
    case 0x80074864: {
        s16 s = (s16)a[1], t = (s16)a[2];
        free(seq_table);
        seq_table = calloc((size_t)(s > 0 ? s : 1) * (size_t)(t > 0 ? t : 1), 0xAC);
        if (!seq_table)
            die("out of memory");
        SsSetTableSize(seq_table, s, t);
        break;
    }
    case 0x80074A44: SsSetTickMode((s32)a[0]); break;
    case 0x8007342C: SsStart(); break;
    case 0x800784A0: SsVabOpenHead(host(a[0]), (s16)a[1]); break;
    case 0x80078C0C: SsVabTransBody(host(a[0]), (s16)a[1]); break;
    case 0x80078DB4: SsVabTransCompleted((s16)a[0]); break;
    case 0x800780A0: SsVabClose((s16)a[0]); break;
    case 0x800753BC: SsUtKeyOffV((s16)a[0]); break;
    case 0x80074EE8: SsUtAllKeyOff((s16)a[0]); break;
    case 0x80075580: SsUtSetVVol((s16)a[0], (s16)a[1], (s16)a[2]); break;
    case 0x80074C70: SsSeqSetVol((s16)a[0], (s16)a[1], (s16)a[2]); break;
    case 0x80072B44: SsSeqPlay((s16)a[0], (char)a[1], (s16)a[2]); break;
    case 0x80074714: SsSeqStop((s16)a[0]); break;
    case 0x80074BEC: SsVoKeyOn((s32)a[0], (s32)a[1], (u16)a[2], (u16)a[3]); break;
    case 0x80074BB0: SsVoKeyOff((s32)a[0], (s32)a[1]); break;
    case 0x8007346C: libsnd_port_tick(); break;
    default: die("a call to an entry it doesn't know");
    }
}

/* ---- time: the port's SPU run to the emulator's sample */
static uint64_t ours_n;

/* --emu-timing: the voices' ENVX at the end of the frame before the tick */
static uint16_t envx_then[24];
static int envx_then_on;
static uint16_t read_then(void *ctx, unsigned reg, uint16_t value) {
    (void)ctx;
    if (envx_then_on && reg < 0x180 && (reg & 0xF) == 0xC)
        return envx_then[reg >> 4];
    return value;
}
static void render_to(uint64_t k) {
    int16_t buf[2 * 256];
    while (ours_n < k) {
        size_t n = k - ours_n > 256 ? 256 : (size_t)(k - ours_n);
        libspu_port_render(buf, n);
        ours_n += n;
    }
}

static void dump(const Stream *s, const char *prefix, const char *what) {
    char path[1024];
    snprintf(path, sizeof path, "%s.%s.txt", prefix, what);
    FILE *f = fopen(path, "w");
    if (!f)
        die("can't write the dump");
    for (size_t i = 0; i < s->n; i++)
        fprintf(f, "%s\n", s->line[i]);
    fclose(f);
}

/* the writes alone, compared in order; the first difference reported with
   the calls before it */
static size_t compare(int verbose) {
    size_t i = 0, j = 0, bad = 0, lastcall_e = 0, lastcall_o = 0;
    for (;;) {
        while (i < emu.n && emu.line[i][0] == '#')
            lastcall_e = i++;
        while (j < ours.n && ours.line[j][0] == '#')
            lastcall_o = j++;
        if (i >= emu.n || j >= ours.n)
            break;
        if (strcmp(emu.line[i], ours.line[j])) {
            if (bad < 10 || verbose)
                fprintf(stderr, "differ: emulator %s (after %s), ours %s (after %s)\n", emu.line[i],
                        emu.line[lastcall_e], ours.line[j], ours.line[lastcall_o]);
            bad++;
        }
        i++, j++;
    }
    while (i < emu.n)
        bad += emu.line[i++][0] != '#';
    while (j < ours.n)
        bad += ours.line[j++][0] != '#';
    return bad;
}

int main(int argc, char **argv) {
    const char *path = NULL, *prefix = NULL;
    int verbose = 0, emu_timing = -1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v"))
            verbose = 1;
        else if (!strcmp(argv[i], "--dump") && i + 1 < argc)
            prefix = argv[++i];
        else if (!strcmp(argv[i], "--emu-timing") && i + 1 < argc)
            emu_timing = atoi(argv[++i]);
        else if (argv[i][0] != '-' && !path)
            path = argv[i];
        else
            die("usage: snd_replay [-v] [--dump PREFIX] [--emu-timing N] LOG");
    }
    if (!path)
        die("usage: snd_replay [-v] [--dump PREFIX] [--emu-timing N] LOG");
    FILE *f = fopen(path, "rb");
    if (!f)
        die("can't open the recording");

    PsxSpu *spu = psxspu_create();
    libspu_port_init(spu);
    libspu_port_set_trace(trace, NULL);
    libspu_port_set_read_hook(read_then, NULL);

    uint32_t *buf = NULL;
    size_t buf_cap = 0, calls = 0, seen_calls = 0;
    uint64_t base = 0, last_cycle = 0, frame_clock = 0;
    uint32_t last32 = 0, frame32 = 0;
    int started = 0, have_ram = 0;
    for (;;) {
        uint32_t h;
        if (fread(&h, 4, 1, f) != 1)
            break;
        unsigned kind = h >> 24, n = h & 0xFFFFFF;
        if (n > buf_cap) {
            buf_cap = n * 2;
            buf = realloc(buf, buf_cap * 4);
            if (!buf)
                die("out of memory");
        }
        if (fread(buf, 4, n, f) != n)
            die("the recording is cut short");
        if (kind == 24) {
            /* the sample clock's origin, as spu_replay finds it: the first
               frame's clock less its samples */
            long here = ftell(f);
            uint32_t hh, w[3];
            base = buf[0];
            while (fread(&hh, 4, 1, f) == 1) {
                if (hh >> 24 == 22 && fread(w, 4, 3, f) == 3) {
                    base = w[1] - (uint64_t)w[2] * CYCLES_PER_SAMPLE;
                    break;
                }
                fseek(f, (long)(hh & 0xFFFFFF) * 4, SEEK_CUR);
            }
            fseek(f, here, SEEK_SET);
            last_cycle = last32 = (uint32_t)base;
            frame_clock = frame32 = (uint32_t)base;
            started = 1;
            continue;
        }
        if (!started)
            die("no start record");
        if ((kind >= 16 && kind <= 21) || kind == 25 || kind == 26) {
            uint32_t c32 = buf[0];
            last_cycle += (uint32_t)(c32 - last32);
            last32 = c32;
        }
        switch (kind) {
        case 22:
            /* the SPU's sample clock as it has rendered, at the frame's end */
            frame_clock += (uint32_t)(buf[1] - frame32);
            frame32 = buf[1];
            break;
        case 16:
            if (seen_calls)
                add(&emu, 1, "%03x=%04x", buf[1] >> 16, buf[1] & 0xFFFF);
            break;
        case 17: {
            /* a transfer's words, rounded up to whole blocks as the port's */
            size_t hw = buf[1], whole = (hw + 31) / 32 * 32;
            uint16_t *d = calloc(whole ? whole : 1, 2);
            if (!d)
                die("out of memory");
            memcpy(d, buf + 2, hw * 2);
            if (seen_calls)
                add(&emu, 1, "DMA %zu %08x", whole, hash16(d, whole));
            free(d);
            break;
        }
        case 26:
            if (n != 1 + RAM_SIZE / 4)
                die("a RAM record of the wrong size");
            memcpy(ram, buf + 1, RAM_SIZE);
            have_ram = 1;
            break;
        case 25: {
            uint32_t pc = buf[1];
            const char *name = call_name(pc);
            if (!name)
                die("a call to an entry it doesn't know");
            if ((pc == 0x800784A0 || pc == 0x80078C0C) && !have_ram)
                die("a VAB call without main RAM before it");
            if (emu_timing >= 0 && pc == 0x8007346C && frame_clock > base) {
                render_to((frame_clock - base) / CYCLES_PER_SAMPLE);
                for (int v = 0; v < 24; v++)
                    envx_then[v] = psxspu_read(spu, (unsigned)v * 16 + 0xC);
                envx_then_on = 1;
                render_to((last_cycle - base) / CYCLES_PER_SAMPLE + (uint64_t)emu_timing);
            } else if (last_cycle > base)
                render_to((last_cycle - base) / CYCLES_PER_SAMPLE);
            add(&emu, 0, "# %s %x %x %x %x", name, buf[2], buf[3], buf[4], buf[5]);
            add(&ours, 0, "# %s %x %x %x %x", name, buf[2], buf[3], buf[4], buf[5]);
            seen_calls = 1;
            call(pc, buf + 2);
            envx_then_on = 0;
            calls++;
            break;
        }
        default: break;
        }
    }
    fclose(f);
    if (!calls)
        die("no calls recorded ($PSX_RUN_SPULOG_CALLS)");
    if (prefix) {
        dump(&emu, prefix, "emu");
        dump(&ours, prefix, "ours");
    }
    size_t bad = compare(verbose);
    printf("snd_replay: %zu calls; writes: emulator %zu, ours %zu; %zu differ\n", calls, emu.writes, ours.writes,
           bad);
    return bad ? 1 : 0;
}
