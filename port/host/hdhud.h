/* FutureTankSR: --hd-hud (hdhud.c, docs/PORT.md "The HUD's line art"):
   the HUD's images and shapes recognized among the primitives, for the GL
   renderer's vectors */
#ifndef HDHUD_H
#define HDHUD_H

extern int hdhud_on; /* --hd-hud (1), --no-hd-hud (0); -1: the default (on with gl) */

/* the primitive's PsxGlHud (a HUD image's, or with in_hud, a flat
   polygon's or a line's: the HUD's pools' ranges, wide.c), or NULL */
const void *hdhud_hint(const void *prim, int in_hud);

#endif /* HDHUD_H */
