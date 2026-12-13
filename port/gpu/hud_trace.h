/* FutureTankSR: --hd-hud's tracing (docs/PORT.md, "The HUD's line art"):
 * a texture's texels, as palette indices, traced into vector outlines and
 * drawn again at k pixels a texel.  gl_hud.c draws the HUD's images from
 * what this makes.  Nothing here depends on GL, the game or libgpu.
 *
 * Each colour's texels (and all of the opaque ones together, for the
 * outline's coverage) are traced along their texels' edges into closed
 * paths (texels touching at a corner are one shape), the paths' staircases
 * straightened (a vertex between two turns the other way is replaced by
 * its edges' midpoints; a vertex turning the same way as a neighbour, or
 * between two edges two texels long or more, is a corner, kept), rounded by two passes of Chaikin's corner cutting
 * between the corners, and filled with exact area coverage.  A path round
 * no more than two texels (a dot, a texel of a picture's noise) keeps its
 * texels' square.  Deterministic: the same bytes for the same input on
 * every host (IEEE single precision, no fused multiply-add: the port's
 * flags).  A many-coloured interior (psxhud_picture) can be left to the
 * renderer, which draws its texels filtered inside the outline.
 */
#ifndef PORT_GPU_HUD_TRACE_H
#define PORT_GPU_HUD_TRACE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the largest image traced, texels a side */
#define PSXHUD_MAX_TEXELS 256

/* The image whose texels are `labels` (w x h, rows top first: a colour's
   palette index 0..255, or -1 transparent; texels of one colour should
   have one label) traced and drawn at k pixels a texel: (w k) x (h k)
   pixels into idx (the label each pixel shows: its colour's, the nearest
   one's where it shows none) and cov (the outline's coverage, 0..255).
   With pic (may be NULL), the image's picture (psxhud_picture) isn't
   traced: pic gets, for each pixel, how much it shows its texel's picture
   (0..255: 255 inside a picture's texel, less where a line art's shape
   covers it), and idx there the texel's own label.
   Returns 0 if there is no opaque texel or the sizes are out of range. */
int psxhud_trace(const int16_t *labels, int w, int h, int k, uint8_t *idx, uint8_t *cov, uint8_t *pic);

/* Which of the image's labels are a picture (a many-coloured interior)
   rather than line art: pic[l] (256 entries) 1 for those.  A label is the
   line art's if most of its texels touch a transparent texel, the image's
   edge or a texel of the line art's (the outline, then the colours drawn
   along it); with more than four colours, the labels left are the
   picture's.  Returns whether there is a picture. */
int psxhud_picture(const int16_t *labels, int w, int h, uint8_t *pic);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GPU_HUD_TRACE_H */
