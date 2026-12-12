/* FutureTankSR: port/gpu's disc-free tests: libgpu's ordering tables and
   environments, and the rasteriser's rules on small cases worked out by
   hand from psx-spx. */
#include "common.h"
#include "psyq/libgpu.h"

#include <stdio.h>
#include <string.h>

#include "gpu.h"
#include "gpu_soft.h"
#include "libgpu_port.h"

static int failures;
#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #cond); \
            failures++; \
        } \
    } while (0)

/* a renderer that records the rectangles' x (the order of the primitives)
   and the hints, in front of the software one */
static PsxRenderer soft_r;
static int order[32], norder;
static const void *hints[32];
static void rec_rect(void *ctx, const PsxPrim *p) {
    if (norder < 32) {
        hints[norder] = p->hint;
        order[norder++] = p->v[0].x;
    }
    soft_r.rect(ctx, p);
}

static void tile1(TILE_1 *t, int x) {
    SetTile1(t);
    setRGB0(t, 255, 255, 255);
    t->x0 = (s16) x;
    t->y0 = 0;
}

static const void *hint_self(const void *p) { return p; }

static void test_ot(void) {
    static PsxSoft s;
    psxsoft_init(&s);
    soft_r = psxsoft_renderer(&s);
    PsxRenderer r = soft_r;
    r.rect = rec_rect;
    libgpu_port_init(&r);

    OTTag ot[8];
    TILE_1 a, b, c, d;
    tile1(&a, 1), tile1(&b, 2), tile1(&c, 3), tile1(&d, 4);

    /* reversed: drawn from ot[7] down, each entry's last added first */
    CHECK(ClearOTagR(ot, 8) == ot);
    AddPrim(&ot[2], &a);
    AddPrim(&ot[5], &b);
    addPrim(&ot[5], &c);
    AddPrim(&ot[7], &d);
    norder = 0;
    DrawOTag(&ot[7]);
    CHECK(norder == 4);
    CHECK(order[0] == 4 && order[1] == 3 && order[2] == 2 && order[3] == 1);

    /* the end: every entry reached, the last one's next ends the list */
    int n = 0;
    void *p = &ot[7];
    while (!isendprim(p) && n < 100) {
        p = nextPrim(p);
        n++;
    }
    CHECK(n == 4 + 8); /* 8 entries, 4 primitives, then the end */

    /* forward: from ot[0] up; ClearOTag returns the last entry */
    CHECK(ClearOTag(ot, 8) == &ot[7]);
    AddPrim(&ot[6], &a);
    AddPrim(&ot[1], &b);
    norder = 0;
    DrawOTag(ot);
    CHECK(norder == 2 && order[0] == 2 && order[1] == 1);

    /* the hint hook: each primitive's own tag */
    ClearOTagR(ot, 2);
    AddPrim(&ot[1], &c);
    libgpu_port_set_prim_hint(hint_self);
    norder = 0;
    DrawOTag(&ot[1]);
    libgpu_port_set_prim_hint(NULL);
    CHECK(norder == 1 && hints[0] == &c);

    /* DrawPrim: one primitive */
    norder = 0;
    DrawPrim(&d);
    CHECK(norder == 1 && order[0] == 4);

    /* the primitive words follow the tag */
    CHECK((char *) &a.r0 - (char *) &a == (long) sizeof(OTTag));
    CHECK(getlen(&a) == 2 && getcode(&a) == 0x68);
    SetSemiTrans(&a, 1);
    CHECK(getcode(&a) == 0x6A);
    SetShadeTex(&a, 1);
    SetSemiTrans(&a, 0);
    CHECK(getcode(&a) == 0x69);
}

static void test_env(void) {
    libgpu_port_init(NULL);
    PsxSoft *s = libgpu_port_soft();
    CHECK(s != NULL);
    DRAWENV de;
    DISPENV di;
    SetDefDrawEnv(&de, 0, 240, 320, 240);
    CHECK(de.dtd == 1 && de.dfe == 1 && de.tpage == 0x0A && de.ofs[1] == 240);
    de.isbg = 1;
    setRGB0(&de, 255, 0, 0);
    PutDrawEnv(&de);
    CHECK(*psxsoft_vram_at(s, 0, 240) == 0x001F);
    CHECK(*psxsoft_vram_at(s, 319, 479) == 0x001F);
    CHECK(*psxsoft_vram_at(s, 320, 240) == 0);
    CHECK(*psxsoft_vram_at(s, 0, 239) == 0);
    /* not a multiple of 64 wide: a rectangle, through the offset */
    SetDefDrawEnv(&de, 0, 0, 100, 10);
    de.isbg = 1;
    setRGB0(&de, 0, 255, 0);
    PutDrawEnv(&de);
    CHECK(getlen(&de.dr_env) == 9 && (de.dr_env.code[6] >> 24) == 0x60);
    CHECK(*psxsoft_vram_at(s, 99, 9) == 0x03E0 && *psxsoft_vram_at(s, 100, 9) == 0);
    PsxGpu *g = libgpu_port_gpu();
    CHECK(g->st.clip_x1 == 99 && g->st.clip_y1 == 9 && g->st.dither == 1);

    SetDefDispEnv(&di, 0, 240, 320, 240);
    SetDispMask(0); /* else the screen (all zero) matches the saved one */
    PutDispEnv(&di);
    CHECK(g->disp.x == 0 && g->disp.y == 240 && g->disp.mode == 1);
    CHECK(g->disp.x1 == 0x260 && g->disp.x2 == 0x260 + 0xA00);
    CHECK(g->disp.y1 == 0x10 && g->disp.y2 == 0x100);
    SetDispMask(1);
    CHECK(g->disp.off == 0);
    uint32_t pic[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
    int w, h;
    CHECK(psxsoft_display_rgba(s, pic, &w, &h) && w == 320 && h == 240);
    CHECK(pic[0] == 0xFF0000FF); /* red, as bytes R G B A on a little-endian host */

    /* ClearImage: a fill */
    RECT rc = {64, 0, 64, 2};
    ClearImage(&rc, 0, 0, 255);
    CHECK(*psxsoft_vram_at(s, 64, 0) == 0x7C00 && *psxsoft_vram_at(s, 127, 1) == 0x7C00);
    CHECK(*psxsoft_vram_at(s, 128, 0) == 0);

    /* LoadImage and StoreImage, an odd size */
    u16 in[3 * 3 + 1], out[3 * 3 + 1];
    for (int i = 0; i < 10; i++)
        in[i] = (u16) (0x1234 + i * 0x111);
    RECT ri = {500, 300, 3, 3};
    LoadImage(&ri, (u32 *) in);
    CHECK(*psxsoft_vram_at(s, 502, 302) == in[8]);
    memset(out, 0, sizeof out);
    StoreImage(&ri, (u32 *) out);
    CHECK(memcmp(in, out, 9 * sizeof(u16)) == 0);

    CHECK(GetTPage(1, 2, 640, 256) == (1 << 7 | 2 << 5 | 1 << 4 | 10));
    CHECK(GetClut(320, 480) == (480 << 6 | 20));
}

/* the rasteriser, straight through the front end */
static PsxSoft rs;
static PsxGpu rg;

static void raster_reset(void) {
    psxsoft_init(&rs);
    PsxRenderer r = psxsoft_renderer(&rs);
    psxgpu_free(&rg);
    psxgpu_init(&rg, &r);
    psxgpu_gp0(&rg, 0xE3000000);
    psxgpu_gp0(&rg, 0xE4000000 | 511 << 10 | 1023);
}

static int count_pixels(int x0, int y0, int x1, int y1, uint16_t v) {
    int n = 0;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            n += *psxsoft_vram_at(&rs, x, y) == v;
    return n;
}

static void test_raster(void) {
    /* a flat triangle: right and bottom edges left out (4+3+2+1) */
    raster_reset();
    uint32_t tri[] = {0x200000FF, 0x00000000, 0x00000004, 0x00040000};
    psxgpu_gp0_words(&rg, tri, 4);
    CHECK(count_pixels(0, 0, 8, 8, 0x001F) == 10);
    CHECK(*psxsoft_vram_at(&rs, 3, 0) == 0x001F && *psxsoft_vram_at(&rs, 4, 0) == 0);

    /* a quad covering 0..3 x 0..3 exactly */
    raster_reset();
    uint32_t quad[] = {0x2800FF00, 0x00000000, 0x00000004, 0x00040000, 0x00040004};
    psxgpu_gp0_words(&rg, quad, 5);
    CHECK(count_pixels(0, 0, 8, 8, 0x03E0) == 16);

    /* too tall a triangle (512) is not drawn */
    raster_reset();
    uint32_t tall[] = {0x200000FF, 0x00000000, 0x00000004, 0x02000000};
    psxgpu_gp0_words(&rg, tall, 4);
    CHECK(count_pixels(0, 0, 8, 511, 0x001F) == 0);

    /* the drawing offset; a line includes both ends */
    raster_reset();
    psxgpu_gp0(&rg, 0xE5000000 | 10 << 11 | 10);
    uint32_t line[] = {0x40FFFFFF, 0x00000000, 0x00000005};
    psxgpu_gp0_words(&rg, line, 3);
    CHECK(count_pixels(0, 0, 30, 30, 0x7FFF) == 6 && *psxsoft_vram_at(&rs, 15, 10) == 0x7FFF);

    /* a polyline: two segments, ended by the terminator; then a fill */
    raster_reset();
    uint32_t pl[] = {0x48FFFFFF, 0x00000000, 0x00000004, 0x00040004, 0x55555555,
                     0x02FF0000, 0x00100005, 0x00010003};
    psxgpu_gp0_words(&rg, pl, 8);
    CHECK(count_pixels(0, 0, 8, 8, 0x7FFF) == 9);
    /* the fill: x down to a multiple of 16, w up to 16 */
    CHECK(count_pixels(0, 16, 31, 16, 0x7C00) == 16 && *psxsoft_vram_at(&rs, 0, 16) == 0x7C00);

    /* semi-transparency B+F clamps; the mask bit kept and checked */
    raster_reset();
    *psxsoft_vram_at(&rs, 0, 0) = 0x0018;
    *psxsoft_vram_at(&rs, 1, 0) = 0x8000;
    psxgpu_gp0(&rg, 0xE1000000 | 1 << 5);
    psxgpu_gp0(&rg, 0xE6000002);
    uint32_t tile[] = {0x620000FF, 0x00000000, 0x00010002};
    psxgpu_gp0_words(&rg, tile, 3);
    CHECK(*psxsoft_vram_at(&rs, 0, 0) == 0x001F);
    CHECK(*psxsoft_vram_at(&rs, 1, 0) == 0x8000);
    /* B-F floors at 0; B+F/4 */
    psxgpu_gp0(&rg, 0xE6000000);
    *psxsoft_vram_at(&rs, 0, 0) = 0x0004;
    psxgpu_gp0(&rg, 0xE1000000 | 2 << 5);
    uint32_t t1[] = {0x6A000040, 0x00000000};
    psxgpu_gp0_words(&rg, t1, 2);
    CHECK(*psxsoft_vram_at(&rs, 0, 0) == 0x0000);
    *psxsoft_vram_at(&rs, 0, 0) = 0x0004;
    psxgpu_gp0(&rg, 0xE1000000 | 3 << 5);
    psxgpu_gp0_words(&rg, t1, 2);
    CHECK(*psxsoft_vram_at(&rs, 0, 0) == 0x0006);
    /* E6 bit 0: bit 15 set on what is drawn */
    psxgpu_gp0(&rg, 0xE6000001);
    uint32_t t2[] = {0x68000040, 0x00000005};
    psxgpu_gp0_words(&rg, t2, 2);
    CHECK(*psxsoft_vram_at(&rs, 5, 0) == 0x8008);

    /* a 4-bit textured sprite: texels through the CLUT, 0 transparent,
       raw (unmodulated) */
    raster_reset();
    *psxsoft_vram_at(&rs, 64, 0) = 0x0210; /* texels 0, 1, 2, 0 */
    *psxsoft_vram_at(&rs, 0, 256) = 0x0000; /* a CLUT colour of 0 is transparent */
    *psxsoft_vram_at(&rs, 1, 256) = 0x7FFF;
    *psxsoft_vram_at(&rs, 2, 256) = 0x0421;
    *psxsoft_vram_at(&rs, 200, 100) = 0x5555;
    *psxsoft_vram_at(&rs, 203, 100) = 0x5555;
    psxgpu_gp0(&rg, 0xE1000001); /* page x 64, 4-bit */
    uint32_t spr[] = {0x65808080, 100 << 16 | 200, (uint32_t) (256 << 6) << 16, 0x00010004};
    psxgpu_gp0_words(&rg, spr, 4);
    CHECK(*psxsoft_vram_at(&rs, 200, 100) == 0x5555); /* transparent */
    CHECK(*psxsoft_vram_at(&rs, 201, 100) == 0x7FFF);
    CHECK(*psxsoft_vram_at(&rs, 202, 100) == 0x0421);
    CHECK(*psxsoft_vram_at(&rs, 203, 100) == 0x5555);
    /* modulated by 0x40: half */
    spr[0] = 0x64404040;
    psxgpu_gp0_words(&rg, spr, 4);
    CHECK(*psxsoft_vram_at(&rs, 201, 100) == (15 | 15 << 5 | 15 << 10));

    /* VRAM to VRAM, CPU to VRAM with the mask */
    raster_reset();
    uint32_t up[] = {0xA0000000, 0x00000000, 0x00010002, 0x22221111};
    psxgpu_gp0_words(&rg, up, 4);
    uint32_t cp[] = {0x80000000, 0x00000000, 0x00000010, 0x00010002};
    psxgpu_gp0_words(&rg, cp, 4);
    CHECK(*psxsoft_vram_at(&rs, 16, 0) == 0x1111 && *psxsoft_vram_at(&rs, 17, 0) == 0x2222);
    uint32_t rd[] = {0xC0000000, 0x00000010, 0x00010002};
    psxgpu_gp0_words(&rg, rd, 3);
    CHECK(psxgpu_read(&rg) == 0x22221111);

    /* dithering: a flat-colour gouraud triangle of 0x80 grey varies */
    raster_reset();
    psxgpu_gp0(&rg, 0xE1000200);
    uint32_t gt[] = {0x30808080, 0x00000000, 0x00808080, 0x00000010, 0x00808080, 0x00100000};
    psxgpu_gp0_words(&rg, gt, 6);
    CHECK(*psxsoft_vram_at(&rs, 0, 0) == (15 | 15 << 5 | 15 << 10));  /* 128-4 */
    CHECK(*psxsoft_vram_at(&rs, 0, 1) == (16 | 16 << 5 | 16 << 10));  /* 128+2 */
}

int main(void) {
    test_ot();
    test_env();
    test_raster();
    psxgpu_free(&rg);
    if (failures) {
        fprintf(stderr, "test_gpu: %d failed\n", failures);
        return 1;
    }
    printf("test_gpu: ok\n");
    return 0;
}
