/* FutureTankSR: --hd-hud's tracing (port/gpu/hud_trace.c), disc-free:
 * rectangles and dots keep their texels' squares, a staircase becomes a
 * straight line, a ring a round one, and each colour stays where its
 * texels are.  test_hud_trace [-v]: -v prints the shapes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hud_trace.h"

static int fails;
static int verbose;

#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
            fails++;                                                                                                   \
        }                                                                                                              \
    } while (0)

/* the coverage at texel position (x, y) (texel units), k pixels a texel */
static int cov_at(const uint8_t *cov, int w, int k, float x, float y) {
    return cov[(int)(y * k) * w * k + (int)(x * k)];
}

static void show(const char *name, const uint8_t *cov, const uint8_t *idx, int W, int H) {
    if (!verbose)
        return;
    printf("%s:\n", name);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            int c = cov[y * W + x];
            putchar(c == 0 ? '.' : c == 255 ? (char)('0' + idx[y * W + x] % 10) : c < 128 ? ':' : '+');
        }
        putchar('\n');
    }
}

int main(int argc, char **argv) {
    verbose = argc > 1 && !strcmp(argv[1], "-v");
    enum { K = 8, MW = 24, MH = 24 };
    static int16_t lab[MW * MH];
    static uint8_t cov[MW * MH * K * K], cov2[MW * MH * K * K], idx[MW * MH * K * K];

    /* a rectangle with a hole: exactly its texels */
    {
        int w = 8, h = 6;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                lab[y * w + x] = (x >= 1 && x <= 6 && y >= 1 && y <= 4 && !(x >= 3 && x <= 4 && y >= 2 && y <= 3)) ? 5 : -1;
        CHECK(psxhud_trace(lab, w, h, K, idx, cov, NULL), "rectangle: traced");
        int bad = 0;
        for (int y = 0; y < h * K; y++)
            for (int x = 0; x < w * K; x++) {
                int in = lab[(y / K) * w + x / K] >= 0;
                if (cov[y * w * K + x] != (in ? 255 : 0) || (in && idx[y * w * K + x] != 5))
                    bad++;
            }
        CHECK(bad == 0, "rectangle: %d pixels not its texels'", bad);
        show("rectangle", cov, idx, w * K, h * K);
    }
    /* a dot: its square */
    {
        int w = 3, h = 3;
        for (int i = 0; i < 9; i++)
            lab[i] = i == 4 ? 1 : -1;
        CHECK(psxhud_trace(lab, w, h, K, idx, cov, NULL), "dot: traced");
        CHECK(cov_at(cov, w, K, 1.05f, 1.05f) == 255 && cov_at(cov, w, K, 1.95f, 1.95f) == 255 &&
                  cov_at(cov, w, K, 0.95f, 1.5f) == 0,
              "dot: not its square");
    }
    /* a staircase one texel wide (texels touching at their corners): one
       straight band, the steps' corners cut and the notches filled */
    {
        int w = 10, h = 10;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                lab[y * w + x] = x == y ? 2 : -1;
        CHECK(psxhud_trace(lab, w, h, K, idx, cov, NULL), "staircase: traced");
        show("staircase", cov, idx, w * K, h * K);
        for (int i = 2; i < 7; i++) {
            CHECK(cov_at(cov, w, K, i + 0.5f, i + 0.5f) == 255, "staircase: texel %d's middle not covered", i);
            CHECK(cov_at(cov, w, K, i + 0.9f, i + 0.1f) == 0, "staircase: step %d's corner not cut", i);
            CHECK(cov_at(cov, w, K, i + 1.1f, i + 0.9f) == 255, "staircase: notch %d not filled", i);
            CHECK(idx[(int)((i + 1.1f) * K) * w * K + (int)((i + 0.9f) * K)] == 2, "staircase: notch %d's colour", i);
        }
    }
    /* a ring (a circle of radius 8 drawn one texel wide): round, every
       pixel on it within its band */
    {
        int w = 21, h = 21;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                float dx = x - 10.0f, dy = y - 10.0f, d2 = dx * dx + dy * dy;
                lab[y * w + x] = d2 >= 7.5f * 7.5f && d2 < 8.5f * 8.5f ? 3 : -1;
            }
        CHECK(psxhud_trace(lab, w, h, K, idx, cov, NULL), "ring: traced");
        show("ring", cov, idx, w * K, h * K);
        int out = 0;
        for (int y = 0; y < h * K; y++)
            for (int x = 0; x < w * K; x++) {
                float fx = (x + 0.5f) / K - 10.5f, fy = (y + 0.5f) / K - 10.5f, d2 = fx * fx + fy * fy;
                if (cov[y * w * K + x] == 255 && (d2 < 6.8f * 6.8f || d2 > 9.2f * 9.2f))
                    out++;
            }
        CHECK(out == 0, "ring: %d pixels covered away from the circle", out);
        /* (the same bytes again) */
        psxhud_trace(lab, w, h, K, idx, cov2, NULL);
        CHECK(!memcmp(cov, cov2, (size_t)w * h * K * K), "ring: not the same twice");
    }
    /* two colours side by side, a third's line across: each where its texels are */
    {
        int w = 12, h = 8;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                lab[y * w + x] = y == 4 ? 9 : x < 6 ? 1 : 2;
        CHECK(psxhud_trace(lab, w, h, K, idx, cov, NULL), "colours: traced");
        int bad = 0;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                if (idx[(y * K + K / 2) * w * K + x * K + K / 2] != lab[y * w + x])
                    bad++;
        CHECK(bad == 0, "colours: %d texels' middles of another colour", bad);
        show("colours", cov, idx, w * K, h * K);
    }
    /* an outline of two colours round a picture of eight (the radar's
       arrow): the picture's labels found, shown inside, the outline traced */
    {
        static uint8_t pic[MW * MH * K * K];
        uint8_t pl[256];
        int w = 12, h = 10;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int edge = x == 0 || y == 0 || x == w - 1 || y == h - 1, in = x == 1 || y == 1 || x == w - 2 || y == h - 2;
                lab[y * w + x] = edge ? 5 : in ? 1 : 8 + (x * 7 + y * 3 + (x * y) % 5) % 8;
            }
        CHECK(psxhud_picture(lab, w, h, pl), "picture: none found");
        int wrong = pl[5] || pl[1];
        for (int l = 8; l < 16; l++)
            wrong |= !pl[l];
        CHECK(!wrong, "picture: the labels' parts");
        CHECK(psxhud_trace(lab, w, h, K, idx, cov, pic), "picture: traced");
        int bad = 0;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                size_t o = (size_t)(y * K + K / 2) * w * K + x * K + K / 2;
                int l = lab[y * w + x];
                if (idx[o] != l || pic[o] != (l >= 8 ? 255 : 0))
                    bad++;
            }
        CHECK(bad == 0, "picture: %d texels' middles wrong", bad);
        /* (a few colours: line art) */
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                if (lab[y * w + x] >= 8)
                    lab[y * w + x] = 8 + (x & 1);
        CHECK(!psxhud_picture(lab, w, h, pl), "picture: four colours aren't one");
    }
    /* nothing opaque, too large */
    {
        for (int i = 0; i < 16; i++)
            lab[i] = -1;
        CHECK(!psxhud_trace(lab, 4, 4, K, idx, cov, NULL), "nothing: traced");
        CHECK(!psxhud_trace(lab, PSXHUD_MAX_TEXELS + 1, 1, 1, idx, cov, NULL), "too large: traced");
    }
    printf("test_hud_trace: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
