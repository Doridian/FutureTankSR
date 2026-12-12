/* FutureTankSR: port/mdec's disc-free tests: the default tables,
   DecDCTvlc on bitstreams written here bit by bit from MPEG-1's code
   tables, the MDEC's arithmetic on blocks worked out by hand (the 9-bit
   wrap included), libpress's transfers and callbacks, and the .STR
   demuxer on synthetic sectors.  The checks against the hardware's
   behaviour are elsewhere (port/mdec/README.md, "Tests"). */
#include "common.h"
#include "psyq/libpress.h"

#include "libpress_port.h"
#include "mdec.h"
#include "str.h"
#include "vlc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(c, ...)                                                                              \
    do {                                                                                           \
        if (!(c)) {                                                                                \
            printf("test_mdec: %s:%d: ", __FILE__, __LINE__);                                      \
            printf(__VA_ARGS__);                                                                   \
            putchar('\n');                                                                         \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

/* ---- a bitstream writer: halfwords filled from the top bit ---- */

typedef struct {
    uint8_t buf[4096];
    size_t bits;
} Bits;

static void put_bits(Bits *b, uint32_t v, unsigned n) {
    while (n--) {
        size_t hw = b->bits >> 4, bit = 15 - (b->bits & 15);
        if ((v >> n) & 1)
            b->buf[hw * 2 + (bit >> 3)] |= (uint8_t)(1u << (bit & 7));
        b->bits++;
    }
}

static void put_str(Bits *b, const char *s) {
    for (; *s; s++)
        put_bits(b, *s == '1', 1);
}

/* a frame: the header, then the bitstream from byte 8 */
static void header(Bits *b, uint16_t size, uint16_t q, uint16_t version) {
    memset(b, 0, sizeof *b);
    uint16_t h[4] = {size, 0x3800, q, version};
    for (int i = 0; i < 4; i++)
        b->buf[2 * i] = (uint8_t)h[i], b->buf[2 * i + 1] = (uint8_t)(h[i] >> 8);
    b->bits = 64;
}

static uint16_t out_hw(const uint32_t *w, size_t i) {
    return (uint16_t)(w[i >> 1] >> ((i & 1) * 16));
}

/* ---- the tables ---- */

static void test_tables(void) {
    uint8_t iq[64];
    int16_t m[64];
    psx_mdec_default_iq(iq);
    psx_mdec_default_idct(m);
    static const uint8_t iq_first[8] = {2, 16, 16, 19, 16, 19, 22, 22};
    CHECK(!memcmp(iq, iq_first, 8), "the default quantization table's start");
    CHECK(iq[63] == 83, "the default quantization table's end: %d", iq[63]);
    for (int x = 0; x < 8; x++)
        CHECK(m[x] == 0x5A82, "IDCT row 0: %04X", (uint16_t)m[x]);
    static const int16_t row1[8] = {0x7D8A, 0x6A6D, 0x471C, 0x18F8, -0x18F9, -0x471D, -0x6A6E, -0x7D8B};
    CHECK(!memcmp(m + 8, row1, sizeof row1), "IDCT row 1");

    const PsxVlcTables *t = psx_vlc_tables();
    /* `11` `0`: run 0 level 1, then `10`: the end, in 5 of the 13 bits */
    CHECK(t->ac[0x1A00 >> 0][0] == (0x0001u << 16 | 5) && t->ac[0x1A00][1] == 0xFE00,
          "AC table: 11 0 10 -> %08X %08X", t->ac[0x1A00][0], t->ac[0x1A00][1]);
    CHECK(t->ac[0][0] == 0, "AC table: 8 zeroes go to the long table");
    CHECK(t->dc_luma[0x80] == (3 | 0 << 16), "DC luma 100");
    CHECK(t->dc_chroma[0xFE] == (8 | 8u << 16), "DC chroma 11111110");
}

/* ---- DecDCTvlc ---- */

/* one block: DC, then a spread of codes */
static void block_codes(Bits *b) {
    put_str(b, "110");              /* 0/1 */
    put_str(b, "0111");             /* 1/-1 */
    put_str(b, "01000");            /* 0/2 */
    put_str(b, "000000000111111"); /* 0/16, negative (14 bits and a sign) */
    put_str(b, "00000000000100000"); /* 1/18 (16 bits) */
    put_str(b, "000001");           /* escape: run 5, level -300 */
    put_bits(b, 5u << 10 | ((uint32_t)-300 & 0x3FF), 16);
    put_str(b, "10");               /* the end */
}
static const uint16_t block_hw[] = {
    0x0001, 0x0400 | 0x3FF, 0x0002, 0x3F0, 0x0400 | 18, 5 << 10 | ((uint16_t)-300 & 0x3FF), 0xFE00,
};

static void test_vlc(void) {
    PsxVlc v;
    Bits b;
    uint32_t out[512];

    /* version 2: 10-bit DCs, two macroblocks, the end */
    header(&b, 0x40, 5, 2);
    for (int mb = 0; mb < 2; mb++)
        for (int blk = 0; blk < 6; blk++) {
            put_bits(&b, (uint32_t)(0x100 + mb * 6 + blk), 10);
            block_codes(&b);
        }
    put_bits(&b, 0x1FF, 10);
    psx_vlc_init(&v);
    memset(out, 0xAA, sizeof out);
    CHECK(psx_vlc_decode(&v, b.buf, out) == 0, "version 2: done");
    CHECK(out[0] == 0x38000040, "version 2: the command %08X", out[0]);
    size_t i = 2;
    for (int n = 0; n < 12; n++) {
        CHECK(out_hw(out, i) == (5 << 10 | (0x100 + n)), "version 2: DC %d: %04X", n, out_hw(out, i));
        i++;
        for (size_t k = 0; k < sizeof block_hw / 2; k++, i++)
            CHECK(out_hw(out, i) == block_hw[k], "version 2: block %d code %zu: %04X", n, k, out_hw(out, i));
    }
    for (int k = 0; k < 65; k++, i++)
        CHECK(out_hw(out, i) == 0xFE00, "version 2: the padding");
    CHECK(out_hw(out, i) == 0xAAAA, "version 2: nothing after the padding");

    /* version 3: DC differences per component, sizes from MPEG-1's codes */
    header(&b, 0x40, 1, 3);
    /* Cr +3 (size 2 `10`, bits 11), Cb -1 (size 1 `01`, bit 0), Y0 +5 (size
       3 `101`, 101), Y1 0 (`100`), Y2 -6 (size 3, 001), Y3 +1 (size 1 `00`, 1) */
    static const char *dc[6] = {"1011", "010", "101101", "100", "101001", "001"};
    static const int want[6] = {3, -1, 5, 5, -1, 0};
    for (int blk = 0; blk < 6; blk++) {
        put_str(&b, dc[blk]);
        put_str(&b, "10");
    }
    put_bits(&b, 0x3FF, 10);
    psx_vlc_init(&v);
    CHECK(psx_vlc_decode(&v, b.buf, out) == 0, "version 3: done");
    for (int blk = 0; blk < 6; blk++) {
        uint16_t want_hw = (uint16_t)(1 << 10 | (((uint32_t)want[blk] << 2) & 0x3FF));
        CHECK(out_hw(out, 2 + 2 * blk) == want_hw, "version 3: DC %d: %04X, not %04X", blk,
              out_hw(out, 2 + 2 * blk), want_hw);
        CHECK(out_hw(out, 3 + 2 * blk) == 0xFE00, "version 3: block %d's end", blk);
    }

    /* the limit: stopped after a DC past it, then on from there */
    header(&b, 0x40, 5, 2);
    for (int blk = 0; blk < 12; blk++) {
        put_bits(&b, 0x10, 10);
        block_codes(&b);
    }
    put_bits(&b, 0x1FF, 10);
    uint32_t whole[512], parts[512];
    psx_vlc_init(&v);
    psx_vlc_decode(&v, b.buf, whole);
    psx_vlc_init(&v);
    CHECK(psx_vlc_size(&v, 8) == 0xFFFFFF, "DecDCTvlcSize: the old word");
    int r = psx_vlc_decode(&v, b.buf, parts), calls = 1;
    while (r == 1 && calls < 100) {
        r = psx_vlc_decode(&v, NULL, NULL);
        calls++;
    }
    CHECK(r == 0 && calls > 2, "the limit: %d calls", calls);
    CHECK(!memcmp(whole, parts, (2 + 12 * 8 + 65) * 2), "the limit: the same halfwords");
}

/* ---- the MDEC ---- */

/* the MDEC's commands with libpress's tables */
static void load_tables(PsxMdec *m) {
    uint8_t iq[64];
    int16_t idct[64];
    uint32_t w[33];
    psx_mdec_default_iq(iq);
    psx_mdec_default_idct(idct);
    w[0] = 0x40000001;
    for (int i = 0; i < 32; i++)
        w[1 + i] = iq[(i * 4) & 63] | iq[(i * 4 + 1) & 63] << 8 | iq[(i * 4 + 2) & 63] << 16 |
                   (uint32_t)iq[(i * 4 + 3) & 63] << 24;
    psx_mdec_write(m, w, 33);
    w[0] = 0x60000000;
    for (int i = 0; i < 32; i++)
        w[1 + i] = (uint16_t)idct[2 * i] | (uint32_t)(uint16_t)idct[2 * i + 1] << 16;
    psx_mdec_write(m, w, 33);
}

/* one macroblock of DC-only blocks (Cr, Cb, Y0-Y3), in command `cmd` */
static void dc_macroblock(PsxMdec *m, uint32_t cmd, int cr, int cb, int y) {
    uint32_t w[7];
    int dc[6] = {cr, cb, y, y, y, y};
    w[0] = cmd | 6;
    for (int i = 0; i < 6; i++)
        w[1 + i] = (uint32_t)(dc[i] & 0x3FF) | 0xFE00u << 16;
    psx_mdec_write(m, w, 7);
}

static void test_mdec(void) {
    PsxMdec m;
    uint32_t px[192];
    psx_mdec_init(&m);
    load_tables(&m);

    /* DC 64: 64 * 2 * 16 - 8 = 2040; 2040 * 2896 rounded >> 15 = 180; 180 *
       2896 rounded >> 15 = 16: every Y 16, so 144 unsigned, (144 + 4) >> 3 = 18 */
    dc_macroblock(&m, 0x3A000000, 0, 0, 64);
    CHECK(psx_mdec_read(&m, px, 128) == 128, "15-bit: a macroblock is 128 words");
    for (int i = 0; i < 128; i++)
        CHECK(px[i] == 0xCA52CA52u, "15-bit, bit 15 set: %08X", px[i]);

    /* signed: the components' top bits flipped (16 + 128 back to 16: 0x0842) */
    dc_macroblock(&m, 0x3C000000, 0, 0, 64);
    psx_mdec_read(&m, px, 128);
    CHECK(px[0] == ((0x4A52u ^ 0x4210) * 0x10001u), "15-bit signed: %08X", px[0]);

    /* 24-bit: 768 bytes, every component 144 */
    dc_macroblock(&m, 0x30000000, 0, 0, 64);
    CHECK(psx_mdec_read(&m, px, 192) == 192, "24-bit: a macroblock is 192 words");
    CHECK(px[0] == 0x90909090u && px[191] == 0x90909090u, "24-bit: %08X", px[0]);

    /* the 9-bit wrap: Y and Cr at 127 make red 127 + 178 = 305, which wraps
       to -207 and clamps to -128: no red at all; blue 127: 31 */
    dc_macroblock(&m, 0x38000000, 511, 0, 511);
    psx_mdec_read(&m, px, 128);
    CHECK((px[0] & 0x1F) == 0 && ((px[0] >> 10) & 0x1F) == 31, "the 9-bit wrap: %08X", px[0]);

    /* monochrome 8-bit: one block, 16 words, 16 ^ 0x80 */
    uint32_t w[2] = {0x28000001, 64 | 0xFE00u << 16};
    psx_mdec_write(&m, w, 2);
    CHECK(psx_mdec_read(&m, px, 16) == 16 && px[0] == 0x90909090u, "8-bit: %08X", px[0]);

    /* the layout: Y0 bright, Y1-Y3 dark: the top-left 8x8 of the 16x16 */
    {
        uint32_t c[7] = {0x3A000006, 0xFE000000, 0xFE000000, 0xFE000000 | 64, 0xFE000000,
                         0xFE000000, 0xFE000000};
        psx_mdec_write(&m, c, 7);
        psx_mdec_read(&m, px, 128);
        const uint16_t *p = (const uint16_t *)px; /* little-endian hosts only, for the test */
        CHECK(p[0] == 0xCA52 && p[7] == 0xCA52 && p[8] != 0xCA52 && p[7 * 16] == 0xCA52 &&
                  p[8 * 16] != 0xCA52,
              "the macroblock's layout");
    }
    psx_mdec_free(&m);
}

/* ---- libpress ---- */

static u32 slice[128 * 2];
static int out_calls, depth, max_depth, slices_left;

static void on_out(void) {
    depth++;
    if (depth > max_depth)
        max_depth = depth;
    out_calls++;
    if (--slices_left > 0)
        DecDCTout(slice, 128);
    depth--;
}

static void test_libpress(void) {
    static u32 frame[512];
    Bits b;
    header(&b, 0x40, 1, 2);
    for (int mb = 0; mb < 4; mb++)
        for (int blk = 0; blk < 6; blk++) {
            put_bits(&b, blk >= 2 ? 64 : 0, 10);
            put_str(&b, "10");
        }
    put_bits(&b, 0x1FF, 10);

    DecDCTReset(0);
    DecDCToutCallback(on_out);
    CHECK(DecDCTvlc((u32 *)b.buf, frame) == 0, "DecDCTvlc");
    CHECK(DecDCTBufSize(frame) == 0x40, "DecDCTBufSize");
    DecDCTin(frame, 2);
    CHECK((frame[0] >> 24) == 0x3A, "DecDCTin: 15-bit, bit 15: %08X", frame[0]);
    slices_left = 4;
    DecDCTout(slice, 128);
    CHECK(out_calls == 4 && max_depth == 1, "callbacks: %d, nested %d", out_calls, max_depth);
    CHECK(slice[0] == 0xCA52CA52u, "the last slice: %08X", slice[0]);

    /* asking for more than there is: waits for the next DecDCTin */
    out_calls = 0;
    slices_left = 1;
    DecDCTout(slice, 128);
    CHECK(out_calls == 0 && DecDCToutSync(1) == 1, "DecDCTout waits");
    DecDCTvlc((u32 *)b.buf, frame);
    DecDCTin(frame, 2);
    CHECK(out_calls == 1 && DecDCToutSync(1) == 0, "DecDCTin finishes it");

    DECDCTENV env;
    DecDCTGetEnv(&env);
    CHECK(env.iq_y[0] == 2 && env.dct[0] == 0x5A82, "DecDCTGetEnv");
    libpress_port_shutdown();
}

/* ---- the demuxer ---- */

static void video_sector(uint8_t *s, uint16_t idx, uint16_t n, uint32_t frame, uint8_t fill) {
    memset(s, 0, PSX_SECTOR_XA);
    s[0] = s[4] = 1;
    s[1] = s[5] = 1;
    s[2] = s[6] = PSX_SUBMODE_RT | PSX_SUBMODE_VIDEO;
    s[3] = s[7] = 0x80;
    uint8_t *d = s + 8;
    d[0] = 0x60, d[1] = 0x01, d[2] = 0x01, d[3] = 0x80;
    d[4] = (uint8_t)idx, d[6] = (uint8_t)n;
    d[8] = (uint8_t)frame;
    d[12] = 0x10, d[13] = 0x0F; /* 3856 bytes */
    d[16] = 0x40, d[17] = 0x01, d[18] = 0xF0;
    memset(d + 32, fill, PSX_STR_PAYLOAD);
}

static void test_str(void) {
    static uint8_t s[PSX_SECTOR_XA];
    PsxStrDemux d;
    psx_str_init(&d);

    video_sector(s, 1, 2, 7, 0xBB);
    CHECK(psx_str_feed(&d, s, sizeof s) == PSX_STR_NONE, "half a frame");
    memset(s, 0, sizeof s);
    s[2] = PSX_SUBMODE_RT | PSX_SUBMODE_FORM2 | PSX_SUBMODE_AUDIO;
    CHECK(psx_str_feed(&d, s, sizeof s) == PSX_STR_AUDIO, "an audio sector");
    video_sector(s, 0, 2, 7, 0xAA);
    CHECK(psx_str_feed(&d, s, sizeof s) == PSX_STR_FRAME, "the frame complete");
    size_t size;
    PsxStrHeader h;
    const uint8_t *f = psx_str_frame(&d, &size, &h);
    CHECK(size == 3856 && h.frame == 7 && h.width == 320 && h.height == 240, "the header");
    CHECK(f[0] == 0xAA && f[PSX_STR_PAYLOAD - 1] == 0xAA && f[PSX_STR_PAYLOAD] == 0xBB, "the payloads in order");

    /* an incomplete frame is dropped when the next one starts */
    video_sector(s, 0, 2, 8, 0);
    psx_str_feed(&d, s, sizeof s);
    video_sector(s, 0, 2, 9, 0);
    psx_str_feed(&d, s, sizeof s);
    CHECK(d.dropped == 1, "dropped: %u", d.dropped);
    psx_str_free(&d);
}

int main(void) {
    test_tables();
    test_vlc();
    test_mdec();
    test_libpress();
    test_str();
    if (failures) {
        printf("test_mdec: %d failures\n", failures);
        return 1;
    }
    printf("test_mdec: ok\n");
    return 0;
}
