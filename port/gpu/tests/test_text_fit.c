/* FutureTankSR: text_fit.c's disc-free test (--hd-text, docs/FONTS.md):
   the built-in font's glyphs fitted to bitmap glyphs drawn here (no game
   data): the ink stays in the bitmap glyph's box, as heavy as it, and the
   same bytes twice.
   test_text_fit FONT.ttf */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "text_fit.h"

static int fails;
#define CHECK(c, ...) \
    do { \
        if (!(c)) { \
            fails++; \
            printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__); \
            printf("\n"); \
        } \
    } while (0)

/* a w x h bitmap glyph: a box (x0, y0)-(x1, y1) of full ink, and a hole */
static void box_glyph(float *cov, int w, int h, int x0, int y0, int x1, int y1, int hx0, int hy0, int hx1, int hy1) {
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            cov[y * w + x] = x >= x0 && x <= x1 && y >= y0 && y <= y1 && !(x >= hx0 && x <= hx1 && y >= hy0 && y <= hy1);
}

static void check_fit(PsxTextFont *f, int ch, const float *cov, int w, int h, int k) {
    uint8_t *a = calloc((size_t)w * k * h * k, 1), *b = calloc((size_t)w * k * h * k, 1);
    CHECK(psxtext_fit(f, ch, cov, w, h, k, 1.0f, a), "'%c' fitted", ch);
    CHECK(psxtext_fit(f, ch, cov, w, h, k, 1.0f, b) && !memcmp(a, b, (size_t)w * k * h * k), "'%c' the same twice", ch);
    double want = 0, got = 0, outside = 0;
    int bx0 = w, by0 = h, bx1 = -1, by1 = -1;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (cov[y * w + x] > 0) {
                want += cov[y * w + x];
                if (x < bx0) bx0 = x;
                if (x > bx1) bx1 = x;
                if (y < by0) by0 = y;
                if (y > by1) by1 = y;
            }
    for (int y = 0; y < h * k; y++)
        for (int x = 0; x < w * k; x++) {
            double c = a[y * w * k + x] / 255.0;
            got += c;
            if (x < bx0 * k - 1 || x >= (bx1 + 1) * k + 1 || y < by0 * k - 1 || y >= (by1 + 1) * k + 1)
                outside += c;
        }
    got /= (double)k * k;
    CHECK(fabs(got - want) < 0.05 * want, "'%c' ink %.2f texels, the bitmap's %.2f", ch, got, want);
    CHECK(outside < 0.01 * want * k * k, "'%c' ink outside the box: %.2f", ch, outside);
    free(a);
    free(b);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: test_text_fit FONT.ttf\n");
        return 2;
    }
    FILE *fp = fopen(argv[1], "rb");
    if (!fp) {
        perror(argv[1]);
        return 2;
    }
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    unsigned char *ttf = malloc((size_t)n);
    if (fread(ttf, 1, (size_t)n, fp) != (size_t)n)
        return 2;
    fclose(fp);
    PsxTextFont *f = psxtext_font_new(ttf);
    CHECK(f != NULL, "the font reads");
    if (!f)
        return 1;
    CHECK(psxtext_font_has(f, 'A') && psxtext_font_has(f, '%') && !psxtext_font_has(f, 0x7F), "its characters");
    float cov[20 * 20];
    box_glyph(cov, 7, 20, 1, 2, 5, 18, -1, -1, -1, -1);             /* an I, 20 lines */
    check_fit(f, 'I', cov, 7, 20, 4);
    box_glyph(cov, 18, 20, 1, 2, 16, 18, 5, 6, 12, 14);             /* an O */
    check_fit(f, 'O', cov, 18, 20, 3);
    box_glyph(cov, 9, 9, 0, 0, 7, 7, 2, 2, 5, 5);                   /* a small one */
    check_fit(f, '0', cov, 9, 9, 8);
    box_glyph(cov, 9, 9, 0, 0, -1, -1, -1, -1, -1, -1);             /* no ink: nothing */
    uint8_t out[9 * 9];
    CHECK(!psxtext_fit(f, 'A', cov, 9, 9, 1, 1.0f, out), "no ink, no glyph");
    psxtext_font_free(f);
    free(ttf);
    printf("test_text_fit: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
