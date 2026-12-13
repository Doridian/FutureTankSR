# Fonts and text

How Steel Reign draws its text, what its fonts are, what replaces them in
FutureTankSR's `--hd-text`, and how the port draws them.  Measured on us
(SCUS-94902) with the port's own run of `tools/inputs/mission1.us.txt`.
No image of the game's glyphs is in the repository (they are the game's
art, read from the player's disc).

## How the game draws text

**One routine.**  Every string the game spells out goes through 4B16C's
text cursor (include/game/text.h): `func_80062DA0` sets a cursor up,
`func_800628CC` draws a string, `func_800626F0` draws one aligned in a
width, `func_80062794` in the middle of the screen, `func_80062868` a
number, `func_800625FC` starts a new line.  `func_800628CC` makes **one
`POLY_FT4` a character** in the frame's pool (game/display.h's
`D_8008E5C0`), its CLUT and texture page the font's image's
(`D_801F85A4[font->unk8]`), its u, v the image's corner plus the
character's cell, its size the cell's width and the font's height (times
the cursor's `unk4`/`unk6`, shifted right by `unk8`: 1:1 everywhere the
run goes), its colour the cursor's (`unk10`-`unk14`), semi-transparent
when the cursor's `unk18` is set (`func_80062DDC`, with a dark box behind
the text from `func_80062DFC`).  The next character starts one pixel past
the cell's width.  A space (and any character below the font's first) is
no quad.

**Three fonts.**  `D_80085CDC`, `D_80085CD0` and `D_80085CC4` (.data, the
3370 piece) are set up by 28D28's `func_80038D54` from three tables in the
executable (`D_801DF4C8`, `D_801DF5DC`, `D_801DF6F0`: the first
character, the height, a byte, then u, v, width for each character up to
`z`) and three images of the level file's header (`font0`, `font1`,
`font2`: indices into `D_801F85A4`).  Lower case has the capitals' cells;
a character of width 0 draws nothing (font 1's `!` stands for a gap in
"NEW GAME ! ONE PLAYER").

| font | variable | table | height | characters (width > 0) | image (the menus' level) |
| --- | --- | --- | ---: | --- | --- |
| 0, large | `D_80085CDC` | `D_801DF4C8` | 20 | space, `% .`, `0-9`, `A-Z` (widths 6-26) | 136x103 texels of tpage (960, 0), 4-bit, CLUT (512, 315) |
| 1, medium | `D_80085CD0` | `D_801DF5DC` | 12 | the same (widths 4-17) | 92x60 texels, same page and CLUT |
| 2, small | `D_80085CC4` | `D_801DF6F0` | 9 | the same and `/ :` (widths 3-14) | 72x45 texels, same page, CLUT (576, 315) |

The images are 4-bit with a grey ramp for a CLUT (0x3DEF, 15 of 31 in
each component, the brightest; 0x0000 transparent; the dimmer ones with
bit 15 set): anti-aliased white glyphs that the quad's colour modulates
(0x7F7F7F, 0xC0C0C0, green 0x207F20 and red in the run).  Font 2 also has
a **drop shadow drawn into its glyphs**: a texel of intensity 1-3 below
and right of the ink, which the GPU draws opaque and dark; fonts 0 and 1
have only their anti-aliased edges.  The image record's own size (the
`unk2C`, `unk32` of `D_801F85A4`) is a texel smaller than the cells
reach, so read the cells, not the record, to see a whole sheet.

**What uses which** (the port's run of mission1, frames):

| where | font | strings |
| --- | --- | --- |
| main menu (441-1187) | 1 | NEW GAME ! ONE PLAYER, NEW GAME ! TWO PLAYER, LOAD, OPTIONS |
| buttons (441-7381) | 2 | SELECT, BACK, CONTINUE |
| prototype selection (1189-) | 0 | PROTOTYPE SELECTION |
|  | 1 | the vehicle's name (SIDEWINDER) |
|  | 2 | SPEED, ARMOR, SHIELDS, SHELLS, NOTES; the notes in green (HOVER / STRAFE / FIXED TURRET, SPECIAL: QUAD PHOENIX) |
| HUD (1640-7799) | 2 | messages in the middle (FOLLOW RED ARROW, MINE FIELD DETECTED, GAME OVER), the weapon at the top left and its name sliding in (CHAIN GUN, CANNON : 2, PHOENIX MISSILES : 2, MARK 1 LASER, ION CANNON, PLASMA CANNON) |
| debug menu (8E34's `func_800194E8`, `--debug-menu`) | 0, 1, 2 | its title (STEELREIGN 1.4, TEST SOUNDS), the items (SUPER SHIELDS:, SPLIT SCREEN:, ...) and their values (NO, TOP/BOTTOM, INTRO, BFXLEVEL0, 96): all the outline font's, us and eu |

**Text that isn't text.**  The briefing (the mission's name, its
paragraphs, the map's labels), LOADING, the title logo and the button
icons are images, not glyphs: they don't go through the text cursor and
stay as they are with `--hd-text`.

## The typeface

All three fonts are one squared techno sans in three sizes: the round
letters (`O C G Q 0 6 9`) rounded rectangles, flat-topped `2 3 5 7`, `M`
with upright sides, `G` with a spur, `R` with a straight leg, a plain
`I`; heavy at 20 and 12 lines, a hand-tuned pixel version at 9.  It is in
the family of Eurostile Bold; at these sizes no particular digitization
can be told.

**The choice: Rajdhani Bold** (Indian Type Foundry, 2014; SIL Open Font
License 1.1, no Reserved Font Name), for all three fonts.  Candidates,
each fitted to every glyph of each font as the port fits them (below) and
compared by eye and by the mean difference of the result brought back to
the game's texels:

| font | licence | against the game's glyphs |
| --- | --- | --- |
| **Rajdhani Bold** | OFL 1.1 | the closest look: squared rounds, flat `2 3 5`, upright `M`, `Q`'s tail, plain `I`; among the best three by the numbers for all three fonts |
| Saira Semi Condensed Bold/ExtraBold | OFL 1.1 | as close by the numbers, but its `I` has slab serifs |
| Exo 2 ExtraBold | OFL 1.1 | close, with angled cuts the game doesn't have; variable-only upstream |
| Goldman Bold, Tomorrow Bold, Russo One, Days One | OFL 1.1 | squared too, heavier or rounder |
| Play Bold, Oxanium, Orbitron, Aldrich, Michroma, Chakra Petch | OFL 1.1 | further off (extended, chamfered or light) |
| Arimo, Roboto, Liberation Sans, Hind (grotesques) | OFL 1.1 | round where the game is square: font 1 isn't a grotesque, as it first looked |

The file is `port/fonts/Rajdhani-Bold.ttf`, unmodified, from
[google/fonts](https://github.com/google/fonts/tree/main/ofl/rajdhani)
(`ofl/rajdhani/Rajdhani-Bold.ttf`, 400680 bytes, sha256
`691470dd3286a14e9677940d0bf75796179841ba5215cbda1a2c8910a3226afd`), with
its licence as `port/fonts/OFL.txt` ("Copyright (c) 2014, Indian Type
Foundry"); NOTICES.md has the entry.  OFL 1.1 lets the font be bundled
with any software as long as the copyright notice and the licence go with
every copy (conditions 1-2), and it stays OFL inside the AGPL program (the
OFL FAQ, 1.3-1.4).  The build embeds the whole file in the executable
(`port/tools/embed.cmake`), so a binary release carries `OFL.txt` among
its notices.

## `--hd-text`

```
futuretanksr --renderer gl --scale 4 [--hd-text [FONT]] DISC.cue
```

On by default with the GL renderer; `--no-hd-text` turns it off, `FONT`
(a TrueType/OpenType file) replaces Rajdhani for all three fonts.  The
software renderer and the GL renderer at scale 1 draw the game's glyphs,
whatever the option: the hints are ignored there (exactness: `make
gl-check`'s replay has no hints at all).  Nothing in the game changes:
the same frames, the same sound (`--wav` the same with and without).

**Recognizing the characters, without touching src/** (`port/host/
hdtext.c`).  libgpu calls a hook with every primitive it sends
(`libgpu_port_set_prim_hint`, port/gpu/README.md).  A `POLY_FT4` whose
CLUT and texture page are one font's image's (`D_801F85A4[font->unk8]`)
and whose texture rectangle is exactly one of that font's cells (u, v
from the image's corner, the cell's width, the font's height) is that
character: the hook returns a `PsxGlGlyph` (font, character, cell size)
from a static table, which the primitive carries to the renderer as
`PsxPrim.hint`.  The game's variables are only read, through the game's
own headers; no game code knows about it.

**Drawing them** (`port/gpu/gl_text.c`, `port/gpu/text_fit.c`, the GL
renderer's `glyph_quad`).  Above scale 1, a hinted, flat, axis-aligned
textured quad is drawn from the outline font instead of its texels:

- *The fit*: the first time a character's cell is drawn (and again when
  VRAM under the cell or its CLUT has been written: a write serial per
  16x16 block), its texels are read back and turned into coverage (each
  texel's brightest component over the glyph's brightest).  The font's
  glyph, as a signed distance field (stb_truetype), is stretched to the
  box that coverage's ink covers (to a fraction of a texel from the edge
  texels), its outline moved in or out until its ink area is the bitmap's
  (a bisection), and rasterized at k pixels a texel, k the internal scale
  (times the quad's size over the cell's, should a quad be larger).  The
  fit is DozerEncore's (its docs/FONTS.md and `port/host/hdtext.c`; the
  same author), for any cell size instead of 32x32.
- *The shadow*: for font 2, texels up to intensity 3 are its drop shadow,
  not ink (`hdtext_shadow()`); the outline glyph gets one too, its ink
  moved a texel right and down, in the colour of the game's shadow texel.
- *The atlas*: one RG8 texture (2048 or 4096 square), red the ink's
  coverage, green the shadow's, filled in shelves and started again
  empty when full.
- *The quad*: the game's corners, colour and semi-transparency.  The
  shader takes the coverage at each pixel's centre along the quad's own
  texture slope (a quad w pixels wide spans w - 1 texels, as the GPU
  steps it), modulates the ink texel (the glyph's brightest) by the quad's
  colour as the GPU would, the shadow texel under it; full coverage is an
  ordinary texel (opaque, or blended by the GPU's equation where the
  texel has bit 15 and the quad is semi-transparent), part coverage is
  that much of it over what is there (in the second, blending pass, so a
  character's edges are kept apart from the batch's semi-transparent
  primitives as those are).

The bitmap glyphs' dark anti-aliased fringe (the GPU draws the dim texels
opaque) becomes real anti-aliasing; the text keeps its places, sizes and
colours.  Over the prototype screen's title the bright pixels' centroid
moves 0.8 of a pixel at scale 4 (0.2 of a native pixel) and their extent
not at all.

**Checked** (us, `--renderer gl --scale 4`, mission1's 7800 frames):
the main menu, the buttons, the prototype screen, the HUD's messages and
weapon names drawn from Rajdhani; the per-frame picture hashes the same
on two runs; at scale 1 the hashes are the software renderer's with and
without `--hd-text`; the sound the same with and without; `make
gl-check` (both GL 3.3 and ES 3.0) still every frame exact.  Side by side
shots: the developer's `scratch/fonts/` (not committed).

The debug menu, reached with `--debug-menu` (docs/PORT.md, "Skipping
the logos and the introductions"), is drawn through the same routine:
its title, items and values, in us and in eu, all come out of the
outline font, with the bitmap's glyphs nowhere left (scale 3, side by
side with `--no-hd-text`).

**Not done**: a weight option (DozerEncore's
`PORT_HD_TEXT_WEIGHT`) and a per-font `FONT`.
