/* FutureTankSR: --hd-text's glyph atlas for the GL renderer (gl_text.c;
 * private to gpu_gl.c).  A hinted character (PsxGlGlyph) gets an image
 * from its font's outline (text_fit.c), fitted to the texels its quad
 * would have drawn, kept in one R8 texture until VRAM there changes.
 */
#ifndef PORT_GPU_GL_TEXT_H
#define PORT_GPU_GL_TEXT_H

#include <stdint.h>

#include "gpu_gl.h"

typedef struct GlText GlText;

/* a glyph's image in the atlas (red the ink's coverage, green its
   shadow's): its top-left texel, its size, the texels a texel of the
   bitmap glyph became (k), the texel its ink stands for (the bitmap
   glyph's brightest: what the GPU would have modulated) and its shadow's */
typedef struct {
    int ax, ay, w, h, k;
    uint16_t ink, shade;
} GlTextImage;

GlText *gltext_new(void);
void gltext_free(GlText *t);
/* font `font` from ttf (NULL: none), its bitmap glyphs' shadow (NULL:
   none); 0 if it can't be read */
int gltext_set_font(GlText *t, int font, const unsigned char *ttf, const PsxGlTextShadow *shadow);
int gltext_has_font(const GlText *t, int font);
/* the image for primitive p, a character g drawn at k pixels a texel; NULL:
   draw the texels (no font, no such glyph, no ink).  May flush gl's batch
   and read VRAM (when the glyph is new, or VRAM under it changed). */
const GlTextImage *gltext_lookup(GlText *t, PsxGl *gl, const PsxPrim *p, const PsxGlGlyph *g, int k);
/* the atlas (GL texture name, RG8, linear) and its size */
unsigned gltext_texture(const GlText *t);
int gltext_atlas_size(const GlText *t);

#endif /* PORT_GPU_GL_TEXT_H */
