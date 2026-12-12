/* FutureTankSR: --hd-text (hdtext.c, docs/FONTS.md): the game's characters
   recognized among the primitives, for the GL renderer's outline fonts */
#ifndef HDTEXT_H
#define HDTEXT_H

/* the game's fonts: 0 the large (20 lines), 1 the medium (12), 2 the small (9) */
#define HDTEXT_FONTS 3

extern int hdtext_on;                /* --hd-text (1), --no-hd-text (0); -1: the default (on with gl) */
extern const char *hdtext_font_path; /* --hd-text FONT: a TrueType/OpenType file for every font, or NULL */

/* the outline font's bytes: FONT's, or the built-in Rajdhani Bold */
const unsigned char *hdtext_font(void);
/* the shadow font f's glyphs have in them (docs/FONTS.md): its texels
   of intensity up to *level (of 31), *dx, *dy texels from the ink; level 0:
   none */
void hdtext_shadow(int f, int *dx, int *dy, int *level);
/* the hint hook on libgpu, when hdtext_on is 1 (else none; with the wide
   picture's, wide.c's host_hints, which chains the two) */
void hdtext_attach(void);
/* a character's PsxGlGlyph for the primitive, or NULL */
const void *hdtext_hint(const void *prim);

#endif /* HDTEXT_H */
