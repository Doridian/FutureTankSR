/*
 * mdec_check: port/mdec against the player's disc: libpress's tables,
 * DecDCTvlc against the executable's own, and the movie's frames against
 * what an emulator uploaded to VRAM.
 *
 *   mdec_check EXE SYMBOLS STR [GPULOG] [-n FRAMES] [-v] [--dump DIR]
 *
 * EXE is the version's executable and STR a movie (assets/disc/files/,
 * from `make extract`: read at run time, never committed); SYMBOLS its
 * symbol_addrs.<v>.txt.  Without EXE or STR it says so and exits 0.
 *
 * 1. The tables: the VLC tables port/mdec/vlc.c generates against the
 *    ones in libpress's data (found from DecDCTvlc's instructions), and the
 *    quantization and IDCT tables against DecDCTPutEnv's, byte for byte.
 * 2. DecDCTvlc: every frame of STR (or the first FRAMES), as port/mdec's
 *    demuxer puts it together, through the executable's DecDCTvlc in the
 *    R3000A interpreter of tools/src/r3000_gte.h and through port/mdec's,
 *    the outputs compared halfword for halfword; every seventh frame again
 *    with a DecDCTvlcSize limit, call after call.
 * 3. GPULOG (psx_run's $PSX_RUN_GPULOG, `make mdec-check` records the
 *    intro): the movie's slices the emulator's game sent with LoadImage
 *    (16 pixels wide, the frame's height), put together into frames and
 *    matched with the frames port/mdec's libpress decodes, as the game
 *    does (48EB4: DecDCTin mode 2, DecDCTout a slice at a time).  Each is
 *    reported exact or by its differences.  --dump writes PPMs of the
 *    first differing frames, the emulator's and ours.
 * Exit status 1 when the tables or DecDCTvlc differ (the emulator's
 * frames are reported, not failed: its MDEC is not the hardware's).
 */
#include "psyq/libpress.h"

#include "gpu.h"
#include "libpress_port.h"
#include "str.h"
#include "vlc.h"

#define TOOL "mdec_check"
#include "r3000_gte.h"

#define FRAME_AT  0x80300000u
#define OUT_AT    0x80340000u
#define OUT_WORDS 0x8000u

static u32 sym(const char *path, const char *name) {
    FILE *f = fopen(path, "r");
    char line[512];
    size_t n = strlen(name);
    u32 a = 0;
    if (f == NULL) {
        fprintf(stderr, TOOL ": no %s\n", path);
        exit(2);
    }
    while (fgets(line, sizeof(line), f) != NULL)
        if (strncmp(line, name, n) == 0 && strncmp(line + n, " = 0x", 5) == 0) {
            a = (u32) strtoul(line + n + 3, NULL, 16);
            break;
        }
    fclose(f);
    if (a == 0) {
        fprintf(stderr, TOOL ": no %s in %s\n", name, path);
        exit(2);
    }
    return a;
}

/* the addresses a function's lui/addiu pairs build, in order */
static int addresses(u32 fn, int count, u32 *out, int max) {
    u32 hi[32] = {0};
    int n = 0;
    for (int i = 0; i < count && n < max; i++) {
        u32 op = rd32(fn + 4 * (u32) i);
        u32 rt = op >> 16 & 31, rs = op >> 21 & 31;
        if (op >> 26 == 0x0F)
            hi[rt] = (op & 0xFFFF) << 16;
        else if (op >> 26 == 0x09 && rs == rt && hi[rs])
            out[n++] = hi[rs] + (u32) (s32) (s16) (op & 0xFFFF), hi[rs] = 0;
    }
    return n;
}

static int compare_bytes(const char *what, u32 addr, const void *ours, size_t size) {
    const u8 *a = mem(addr, (u32) size), *b = ours;
    size_t diffs = 0, first = 0;
    for (size_t i = 0; i < size; i++)
        if (a[i] != b[i] && !diffs++)
            first = i;
    if (diffs)
        fail("%s (%08X, %zu bytes): %zu bytes differ, the first at +%zu", what, addr, size, diffs, first);
    else
        printf(TOOL ": %s (%08X, %zu bytes): equal\n", what, addr, size);
    return diffs != 0;
}

static void le_words(const u32 *w, size_t n, u8 *out) {
    for (size_t i = 0; i < n; i++)
        for (int k = 0; k < 4; k++)
            out[i * 4 + k] = (u8) (w[i] >> (8 * k));
}

static void check_tables(u32 a_vlc, u32 a_putenv) {
    u32 a[8];
    if (addresses(a_vlc, 8, a, 8) < 3) {
        fail("DecDCTvlc's tables not found");
        return;
    }
    const PsxVlcTables *t = psx_vlc_tables();
    static u8 buf[0x10000];
    le_words(&t->ac[0][0], 8192 * 2, buf);
    compare_bytes("the AC table", a[1], buf, 0x10000);
    le_words(t->ac_long, 512, buf);
    compare_bytes("the long AC codes' table", a[2], buf, 0x800);
    le_words(t->dc_luma, 256, buf);
    compare_bytes("the luma DC table", a[1] - 0x800, buf, 0x400);
    le_words(t->dc_chroma, 256, buf);
    compare_bytes("the chroma DC table", a[1] - 0x400, buf, 0x400);
    if (rd32(a[0]) != 0x00FFFFFF)
        fail("DecDCTvlcSize's word: %08X", rd32(a[0]));

    /* DecDCTPutEnv: iq_y, iq_c, the quantization command, the IDCT's */
    if (addresses(a_putenv, 40, a, 8) < 4) {
        fail("DecDCTPutEnv's tables not found");
        return;
    }
    u8 iq[64];
    int16_t m[64];
    psx_mdec_default_iq(iq);
    compare_bytes("the luma quantization table", a[0], iq, 64);
    compare_bytes("the chroma quantization table", a[1], iq, 64);
    psx_mdec_default_idct(m);
    for (int i = 0; i < 64; i++)
        buf[2 * i] = (u8) m[i], buf[2 * i + 1] = (u8) ((u16) m[i] >> 8);
    compare_bytes("the IDCT matrix", a[3] + 4, buf, 128);
    if (rd32(a[2]) != 0x40000001 || rd32(a[3]) != 0x60000000)
        fail("the tables' commands: %08X %08X", rd32(a[2]), rd32(a[3]));
}

/* ---- DecDCTvlc, the executable's and ours ---- */

static u32 a_vlc, a_vlcsize;
static PsxVlc vlc;
static u32 c_out[OUT_WORDS];
static long vlc_frames, vlc_limited, vlc_diffs;

static void asm_out_fill(void) {
    memset(mem(OUT_AT, OUT_WORDS * 4), 0xA5, OUT_WORDS * 4);
}

static void check_vlc(const u8 *frame, size_t size, u32 number) {
    int limited = vlc_frames % 7 == 3;
    s32 limit = 64 + (s32) (rnd() % 3000);
    int r_asm, r_c, calls_asm = 1, calls_c = 1;

    memcpy(mem(FRAME_AT, (u32) size), frame, size);
    asm_out_fill();
    memset(c_out, 0xA5, sizeof c_out);
    if (limited) {
        setup((u32) limit, 0, 0, 0);
        run(a_vlcsize);
        psx_vlc_size(&vlc, limit);
    }
    setup(FRAME_AT, OUT_AT, 0, 0);
    run(a_vlc);
    r_asm = (s32) reg[2];
    while (r_asm == 1 && calls_asm < 10000) {
        setup(0, 0, 0, 0);
        run(a_vlc);
        r_asm = (s32) reg[2];
        calls_asm++;
    }
    r_c = psx_vlc_decode(&vlc, frame, c_out);
    while (r_c == 1 && calls_c < 10000) {
        r_c = psx_vlc_decode(&vlc, NULL, NULL);
        calls_c++;
    }
    if (limited) { /* back to no limit */
        setup(0, 0, 0, 0);
        run(a_vlcsize);
        psx_vlc_size(&vlc, 0);
        vlc_limited++;
    }
    const u8 *a = mem(OUT_AT, OUT_WORDS * 4);
    for (u32 i = 0; i < OUT_WORDS; i++) {
        u32 w = a[4 * i] | a[4 * i + 1] << 8 | a[4 * i + 2] << 16 | (u32) a[4 * i + 3] << 24;
        if (w != c_out[i]) {
            fail("DecDCTvlc, frame %u%s: word %u: asm %08X, C %08X", number, limited ? " (limited)" : "", i,
                 w, c_out[i]);
            vlc_diffs++;
            break;
        }
    }
    if (r_asm != r_c || calls_asm != calls_c) {
        fail("DecDCTvlc, frame %u: asm %d after %d calls, C %d after %d", number, r_asm, calls_asm, r_c, calls_c);
        vlc_diffs++;
    }
    vlc_frames++;
}

/* ---- the frames, decoded as the game does, and by the emulators' MDECs ---- */

/* the oracles (tools/src/mdec_oracle_{mednafen.cpp,pcsx.c}) */
void med_mdec_reset(void);
void med_mdec_run(const uint32_t *in, size_t n, uint32_t *out, size_t cap, size_t *pos);
void pcsx_mdec_init(void);
void pcsx_mdec_in(const u32 *words, size_t n);
void pcsx_mdec_out(u32 *out, size_t n);

#define MAX_W 640
#define MAX_H 512
#define MAX_WORDS (MAX_W * MAX_H / 2)
typedef struct {
    u32 number;
    int w, h;
    u16 *px;      /* port/mdec's */
    u16 *px_pcsx; /* PCSX-ReARMed's */
} Frame;
static Frame *frames;
static size_t nframes;
static long med_frames, med_diffs, pcsx_frames, pcsx_diffs;

static u32 slice_buf[16 * MAX_H / 2];
static u32 raw[MAX_WORDS], raw_med[MAX_WORDS], raw_pcsx[MAX_WORDS];
static size_t raw_n, slice_words;
static int dec_w;

static void on_slice(void) {
    memcpy(raw + raw_n, slice_buf, slice_words * 4);
    raw_n += slice_words;
    if (raw_n / slice_words < (size_t) dec_w / 16)
        DecDCTout(slice_buf, (s32) slice_words);
}

/* the MDEC's output (macroblocks of 16x16 15-bit pixels, top to bottom,
   then left to right) as a picture */
static u16 *picture(const u32 *w, int width, int height) {
    u16 *px = calloc((size_t) width * height, 2);
    int rows = height / 16;
    for (int mb = 0; mb < width / 16 * rows; mb++)
        for (int i = 0; i < 256; i++) {
            int x = mb / rows * 16 + i % 16, y = mb % rows * 16 + i / 16;
            px[y * width + x] = (u16) (w[mb * 128 + i / 2] >> (16 * (i & 1)));
        }
    return px;
}

static u32 mdec_buf[0x4000 * 2];

static void oracle_tables(void) {
    u32 w[33];
    DECDCTENV env;
    size_t pos = 0;
    DecDCTGetEnv(&env);
    w[0] = 0x40000001;
    for (int i = 0; i < 32; i++) {
        const u8 *b = i < 16 ? env.iq_y + i * 4 : env.iq_c + (i - 16) * 4;
        w[1 + i] = b[0] | b[1] << 8 | b[2] << 16 | (u32) b[3] << 24;
    }
    med_mdec_run(w, 33, NULL, 0, &pos);
    pcsx_mdec_in(w, 33);
    w[0] = 0x60000000;
    for (int i = 0; i < 32; i++)
        w[1 + i] = (u16) env.dct[2 * i] | (u32) (u16) env.dct[2 * i + 1] << 16;
    med_mdec_run(w, 33, NULL, 0, &pos);
    pcsx_mdec_in(w, 33);
}

static void decode_frame(const u8 *frame, const PsxStrHeader *h, int keep) {
    static int reset;
    if (!reset) {
        DecDCTReset(0);
        med_mdec_reset();
        pcsx_mdec_init();
        oracle_tables();
        reset = 1;
    }
    DecDCToutCallback(on_slice);
    if (h->width > MAX_W || h->height > MAX_H || h->width % 16 || h->height % 16)
        return;
    DecDCTvlc((u32 *) frame, mdec_buf); /* the frame is word-aligned: a malloc'd copy */
    size_t words = (size_t) h->width * h->height / 2;
    slice_words = 16 * (size_t) h->height / 2;
    dec_w = h->width;

    /* ours, through libpress as the game calls it */
    raw_n = 0;
    DecDCTin(mdec_buf, 2);
    DecDCTout(slice_buf, (s32) slice_words);
    /* Mednafen's, from the same words */
    size_t in_words = 1 + ((mdec_buf[0] & 0xFFFF) >> 5 << 5), pos = 0;
    memset(raw_med, 0, words * 4);
    med_mdec_run(mdec_buf, in_words, raw_med, words, &pos);
    if (memcmp(raw, raw_med, words * 4)) {
        size_t i = 0;
        while (raw[i] == raw_med[i])
            i++;
        fail("frame %u: the MDEC's output differs from Mednafen's, first at word %zu: %08X, Mednafen %08X",
             h->frame, i, raw[i], raw_med[i]);
        med_diffs++;
    }
    med_frames++;
    /* PCSX-ReARMed's, a slice at a time as the emulator ran the game */
    pcsx_mdec_in(mdec_buf, in_words);
    for (size_t s = 0; s < words; s += slice_words)
        pcsx_mdec_out(raw_pcsx + s, slice_words);
    if (memcmp(raw, raw_pcsx, words * 4))
        pcsx_diffs++;
    pcsx_frames++;

    if (!keep)
        return;
    Frame *f;
    frames = realloc(frames, (nframes + 1) * sizeof *frames);
    f = &frames[nframes++];
    f->number = h->frame;
    f->w = h->width;
    f->h = h->height;
    f->px = picture(raw, f->w, f->h);
    f->px_pcsx = picture(raw_pcsx, f->w, f->h);
}

/* ---- the emulator's uploads ---- */

static u16 *emu_slices;   /* 16 x h each */
static size_t emu_n, emu_cap;
static int emu_h;

static void capture_write(void *ctx, int x, int y, int w, int h, const uint16_t *data, uint16_t ms, uint16_t mc) {
    (void) ctx, (void) x, (void) y, (void) ms, (void) mc;
    if (w != 16 || h != emu_h)
        return;
    if (emu_n == emu_cap) {
        emu_cap = emu_cap ? emu_cap * 2 : 1024;
        emu_slices = realloc(emu_slices, emu_cap * 16 * (size_t) h * 2);
    }
    memcpy(emu_slices + emu_n * 16 * (size_t) h, data, 16 * (size_t) h * 2);
    emu_n++;
}

static void read_gpulog(const char *path) {
    FILE *f = fopen(path, "rb");
    PsxGpu gpu;
    PsxRenderer r = {0};
    u32 head, *buf = NULL;
    size_t cap = 0;
    if (!f) {
        fprintf(stderr, TOOL ": no %s\n", path);
        exit(2);
    }
    r.vram_write = capture_write;
    psxgpu_init(&gpu, &r);
    while (fread(&head, 4, 1, f) == 1) {
        u32 n = head & 0xFFFFFF, kind = head >> 24;
        if (n > cap) {
            cap = n;
            buf = realloc(buf, cap * 4);
        }
        if (n && fread(buf, 4, n, f) != n) {
            fprintf(stderr, TOOL ": %s is truncated\n", path);
            exit(2);
        }
        if (kind == 0)
            psxgpu_gp0_words(&gpu, buf, n);
        else if (kind == 1)
            psxgpu_gp1(&gpu, buf[0]);
    }
    fclose(f);
    free(buf);
    psxgpu_free(&gpu);
}

static void write_ppm(const char *dir, const char *name, unsigned n, const u16 *px, int w, int h) {
    char path[4096];
    snprintf(path, sizeof path, "%s/%04u-%s.ppm", dir, n, name);
    FILE *f = fopen(path, "wb");
    if (!f)
        return;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        u8 rgb[3] = {(u8) ((px[i] & 31) << 3), (u8) ((px[i] >> 5 & 31) << 3), (u8) ((px[i] >> 10 & 31) << 3)};
        fwrite(rgb, 3, 1, f);
    }
    fclose(f);
}

static int verbose_frames;

static void compare_emulator(const char *dump) {
    if (!nframes)
        return;
    int w = frames[0].w, h = frames[0].h, per = w / 16;
    size_t emu_frames = emu_n / (size_t) per, cursor = 0, exact = 0, exact_pcsx = 0, matched = 0, dumps = 0;
    unsigned long long pix_total = 0;
    int max_comp = 0;
    u16 *emu = malloc((size_t) w * h * 2);
    printf(TOOL ": the emulator uploaded %zu slices of 16x%d: %zu frames of %dx%d\n", emu_n, h, emu_frames, w, h);
    for (size_t e = 0; e < emu_frames; e++) {
        for (int s = 0; s < per; s++)
            for (int y = 0; y < h; y++)
                memcpy(emu + y * w + s * 16, emu_slices + ((e * per + s) * (size_t) h + y) * 16, 32);
        /* the nearest of the next few frames, as PCSX's MDEC decodes them */
        size_t best = 0;
        unsigned long best_diff = ~0ul;
        for (size_t c = cursor; c < nframes && c < cursor + 8; c++) {
            unsigned long diff = 0;
            if (frames[c].w != w || frames[c].h != h)
                continue;
            for (int i = 0; i < w * h; i++)
                diff += emu[i] != frames[c].px_pcsx[i];
            if (diff < best_diff)
                best = c, best_diff = diff;
            if (!diff)
                break;
        }
        if (best_diff == ~0ul)
            break;
        matched++;
        if (!best_diff)
            exact_pcsx++;
        else
            printf("  emulator frame %zu = movie frame %u: %lu pixels differ from PCSX's MDEC's\n", e,
                   frames[best].number, best_diff);
        /* and as ours does */
        unsigned long diff = 0;
        int comp = 0;
        for (int i = 0; i < w * h; i++)
            if (emu[i] != frames[best].px[i]) {
                diff++;
                for (int k = 0; k < 15; k += 5) {
                    int dd = abs((emu[i] >> k & 31) - (frames[best].px[i] >> k & 31));
                    comp = dd > comp ? dd : comp;
                }
            }
        if (!diff)
            exact++;
        pix_total += diff;
        max_comp = comp > max_comp ? comp : max_comp;
        if (verbose_frames && diff)
            printf("  emulator frame %zu = movie frame %u: %lu pixels differ from ours, by up to %d\n", e,
                   frames[best].number, diff, comp);
        if (diff && dump && dumps < 10) {
            write_ppm(dump, "emu", frames[best].number, emu, w, h);
            write_ppm(dump, "ours", frames[best].number, frames[best].px, w, h);
            dumps++;
        }
        cursor = best + 1;
    }
    printf(TOOL ": %zu emulator frames matched to the movie's (no frame dropped: %s): %zu equal to PCSX's "
           "MDEC's, %zu to ours; %llu pixels differ from ours (%.2f%%), each component by up to %d of 31\n",
           matched, cursor == matched ? "yes" : "no", exact_pcsx, exact, pix_total,
           matched ? 100.0 * (double) pix_total / ((double) matched * w * h) : 0.0, max_comp);
    free(emu);
}

int main(int argc, char **argv) {
    const char *exe = NULL, *syms = NULL, *str = NULL, *gpulog = NULL, *dump = NULL;
    long max_frames = -1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-n") && i + 1 < argc)
            max_frames = strtol(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "-v"))
            verbose_frames = 1;
        else if (!strcmp(argv[i], "--dump") && i + 1 < argc)
            dump = argv[++i];
        else if (!exe)
            exe = argv[i];
        else if (!syms)
            syms = argv[i];
        else if (!str)
            str = argv[i];
        else if (!gpulog)
            gpulog = argv[i];
    }
    if (!str) {
        fprintf(stderr, "usage: mdec_check EXE SYMBOLS STR [GPULOG] [-n FRAMES] [--dump DIR]\n");
        return 2;
    }
    FILE *f = fopen(exe, "rb");
    FILE *fs = fopen(str, "rb");
    if (!f || !fs) {
        printf(TOOL ": no %s (make VERSION=<v> extract first): skipped\n", f ? str : exe);
        return 0;
    }
    u8 hdr[0x800];
    if (fread(hdr, 1, sizeof hdr, f) != sizeof hdr || memcmp(hdr, "PS-X EXE", 8) != 0) {
        fprintf(stderr, TOOL ": %s is not a PS-X EXE\n", exe);
        return 2;
    }
    u32 t_addr = hdr[0x18] | hdr[0x19] << 8 | hdr[0x1A] << 16 | (u32) hdr[0x1B] << 24;
    u32 t_size = hdr[0x1C] | hdr[0x1D] << 8 | hdr[0x1E] << 16 | (u32) hdr[0x1F] << 24;
    if (t_addr < RAM_BASE || t_addr + t_size > FRAME_AT || fread(mem(t_addr, t_size), 1, t_size, f) != t_size) {
        fprintf(stderr, TOOL ": %s: text %08X+%X doesn't fit or is short\n", exe, t_addr, t_size);
        return 2;
    }
    fclose(f);

    a_vlc = sym(syms, "DecDCTvlc");
    a_vlcsize = sym(syms, "DecDCTvlcSize");
    check_tables(a_vlc, sym(syms, "DecDCTPutEnv"));
    psx_vlc_init(&vlc);

    /* the movie */
    PsxStrDemux d;
    psx_str_init(&d);
    static u8 sector[PSX_SECTOR_XA];
    long audio = 0, sectors = 0;
    int decode = 1;
    while (fread(sector, 1, sizeof sector, fs) == sizeof sector) {
        int r = psx_str_feed(&d, sector, sizeof sector);
        sectors++;
        if (r == PSX_STR_AUDIO)
            audio++;
        if (r != PSX_STR_FRAME)
            continue;
        size_t size;
        PsxStrHeader h;
        const u8 *frame = psx_str_frame(&d, &size, &h);
        size_t whole = (size_t) h.sectors * PSX_STR_PAYLOAD;
        check_vlc(frame, whole, h.frame);
        if (decode) {
            u8 *copy = malloc(whole + 64);
            memcpy(copy, frame, whole);
            memset(copy + whole, 0, 64);
            decode_frame(copy, &h, gpulog != NULL);
            free(copy);
        }
        if (max_frames >= 0 && vlc_frames >= max_frames)
            break;
    }
    fclose(fs);
    printf(TOOL ": %s: %ld sectors, %ld audio, %ld frames (%u incomplete dropped)\n", str, sectors, audio,
           vlc_frames, d.dropped);
    printf(TOOL ": DecDCTvlc: %ld frames (%ld with a limit), %ld differ from the executable's\n", vlc_frames,
           vlc_limited, vlc_diffs);
    printf(TOOL ": the MDEC: %ld frames, %ld differ from Mednafen's; PCSX-ReARMed's differs in %ld of %ld\n",
           med_frames, med_diffs, pcsx_diffs, pcsx_frames);
    psx_str_free(&d);

    if (gpulog && nframes) {
        emu_h = frames[0].h;
        read_gpulog(gpulog);
        compare_emulator(dump);
    }
    libpress_port_shutdown();
    return failures ? 1 : 0;
}
