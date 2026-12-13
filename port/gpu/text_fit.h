/* FutureTankSR: an outline font's glyph fitted to a bitmap font's glyph
 * (--hd-text: gl_text.c draws the game's characters with these; docs/
 * FONTS.md).  Nothing here depends on GL, the game or libgpu.
 *
 * Adapted from DozerEncore's port/host/hdtext.c (the same author, AGPL-3.0:
 * NOTICES.md): the font's glyph as a signed distance field (stb_truetype),
 * stretched to the box the bitmap glyph's ink covers, its outline moved in
 * or out until its ink area is the bitmap glyph's, rasterized at k pixels a
 * texel.  Deterministic: the same bytes for the same input on every host
 * (IEEE single precision, no fused multiply-add: the port's flags).
 */
#ifndef PORT_GPU_TEXT_FIT_H
#define PORT_GPU_TEXT_FIT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PsxTextFont PsxTextFont;

/* a TrueType/OpenType font (its bytes stay the caller's while it is used);
   NULL if stb_truetype can't read it */
PsxTextFont *psxtext_font_new(const unsigned char *ttf);
void psxtext_font_free(PsxTextFont *f);
/* whether the font has a glyph for ch */
int psxtext_font_has(PsxTextFont *f, int ch);

/* Character ch of f fitted to a bitmap glyph whose coverage is cov (w x h
   texels, 0..1, rows top first, 1 its ink at full intensity): the coverage
   at k pixels a texel, (w k) x (h k) bytes (0..255, rows top first) into
   out.  `weight` scales the ink area aimed at (1: the bitmap glyph's).
   Returns 0 (out untouched) if the font has no such glyph or cov no ink. */
int psxtext_fit(PsxTextFont *f, int ch, const float *cov, int w, int h, int k, float weight, uint8_t *out);

/* A line of text s (single bytes) in f at px pixels to the em, its
   coverage put into out (ow x oh bytes, rows top first; each pixel the
   larger of its own and the glyphs'), the line's top (the font's ascent
   above the baseline) at x, y; out NULL: only measured.  Returns its width
   in pixels.  (The host's card menu: port/host/menu.c.) */
int psxtext_line(PsxTextFont *f, const char *s, float px, uint8_t *out, int ow, int oh, int x, int y);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_TEXT_FIT_H */
