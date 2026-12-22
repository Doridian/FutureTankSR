# port/gpu: the GPU and libgpu

FutureTankSR's GPU (a port of Steel Reign).  Three layers, each usable
without the ones above it:

- **The front end** (`gpu.h`, `gpu.c`): the GPU's input, GP0 and GP1
  words, assembled into commands, with the GPU's state (the E1-E6
  settings, the display registers).  Each command goes to a *renderer*,
  decoded and with all the state it is drawn with.
- **The renderers**: a `PsxRenderer` is a table of callbacks.  The
  software renderer (`gpu_soft.h`, `gpu_soft.c`) is the reference, the GPU's
  rules exactly; the GL renderer (`gpu_gl.h`, `gpu_gl.c`: OpenGL 3.3
  core, OpenGL ES 3.0 / WebGL 2) draws at a higher resolution, equal to it
  at scale 1 ("The GL renderer").
- **libgpu** (`libgpu.c`, `libgpu_port.h`): Psy-Q's library as the game calls
  it, over the front end.

The repo is AGPLv3.  Nothing here is Sony's: libgpu is written from the
library's documented interface and from what the game's own copy of it
(`asm/libgpu/`, extracted from the disc) sends to the GPU.

## The renderer interface

```c
typedef struct PsxRenderer {
    void *ctx;
    void (*polygon)(void *ctx, const PsxPrim *p);   /* 3 or 4 vertices */
    void (*line)(void *ctx, const PsxPrim *p);      /* one segment */
    void (*rect)(void *ctx, const PsxPrim *p);      /* top-left, w, h */
    void (*fill)(void *ctx, int x, int y, int w, int h, uint16_t color);
    void (*vram_write)(void *ctx, int x, int y, int w, int h, const uint16_t *data,
                       uint16_t mask_set, uint16_t mask_check);
    void (*vram_read)(void *ctx, int x, int y, int w, int h, uint16_t *out);
    void (*vram_copy)(void *ctx, int sx, int sy, int dx, int dy, int w, int h,
                      uint16_t mask_set, uint16_t mask_check);
    void (*display)(void *ctx, const PsxDisplay *d);
} PsxRenderer;
```

A `PsxPrim` has the GP0 command byte, flags (gouraud, textured, raw,
semi-transparent), its vertices (drawing offset added; colour, u/v), a
rectangle's size, and a `PsxDrawState`: the texture page and depth, the
primitive's CLUT, the semi-transparency mode, dithering, the texture
window, the drawing area and offset, the mask settings and the rectangle
flips; a textured polygon's own texpage already applied.  Polylines arrive
as their segments.  The front end leaves every drawing rule to the
renderer (the size limits too), so a renderer can draw a primitive its own
way: the accelerated one at a higher resolution, with sub-pixel vertices.

The renderer owns VRAM: every access to it (the three transfers and the
fill) goes through the table, so VRAM can live on the graphics card.  A
VRAM-to-CPU transfer reads its whole rectangle when the command arrives.

`PsxPrim.hint` is the host's side channel: whatever the feeder set with
`psxgpu_set_hint()`.  libgpu's `DrawOTag` and `DrawPrim` set it from a hook,
`libgpu_port_set_prim_hint()`, called with each primitive before its words
go in: the accelerated back end uses it to know the glyph a character's
`POLY_FT4` is (4B16C's text: one per character; `--hd-text`, below), and
can use it for where a primitive's sub-pixel vertices are.  The software
renderer ignores it.

## The software renderer's rules

From psx-spx (problemkaputt.de/psx-spx.htm, "GPU"), and for what it leaves
open (the sub-pixel edge and interpolation rules) Mednafen's findings on
the hardware, which DuckStation shares:

- polygons: a quad is two triangles, v0 v1 v2 then v1 v2 v3, each skipped
  when an edge is 1024 or more wide or 512 or more tall; the left and top
  edges drawn, the right and bottom ones not; colours and texture
  coordinates interpolated across the plane from the leftmost vertex, in
  fixed point (12 fraction bits);
- lines: from the left end, every step of the major axis, both ends drawn;
  a gouraud line's colour stepped with 12 fraction bits;
- rectangles: clipped to the drawing area, never dithered, a texel a pixel
  (flipped by E1 bits 12-13);
- textures: 4-bit and 8-bit through the CLUT, 15-bit direct, through the
  texture window, `(texel * colour) >> 7` a component when modulated; a
  texel of 0x0000 is transparent, and a textured pixel is semi-transparent
  only when its texel's bit 15 is set (and keeps it);
- dithering (E1 bit 9) on gouraud polygons, modulated textured polygons
  and gouraud lines: psx-spx's 4x4 matrix added to the 8-bit components
  before they are cut to 5 bits;
- semi-transparency: B/2+F/2, B+F, B-F, B+F/4, each component clamped;
- the mask bit: E6 bit 1 keeps pixels with bit 15 set, E6 bit 0 sets bit
  15 on everything drawn or transferred (fills excepted);
- fills: x down to a multiple of 16, the width up to one, no clip, offset
  or mask; VRAM-to-VRAM copies through a 128-pixel buffer; everything wraps
  at VRAM's edges.

Not modelled: the texture cache (a primitive drawing into its own texture
page sees its new texels at once), interlaced fields (in 480i every line is
drawn), and timing (the GPU is never busy).

`psxsoft_display_rgba()` gives the displayed picture: the display area at
the mode's width (256, 320, 368, 512, 640) and the vertical range's
height, 15-bit or 24-bit, as RGBA bytes.

## The GL renderer

`gpu_gl.h`, `gpu_gl.c`: a `PsxRenderer` on OpenGL 3.3 core or OpenGL ES
3.0 (WebGL 2), the same C and GLSL for both (the GLSL version line is
chosen from the context; no geometry shaders, no GL 4 feature, reads only
in formats WebGL has).  The caller makes the context current
(port/host/video_gl.c: the window's through SDL, or SDL's offscreen
driver, EGL, headless); `psxgl_create()` takes the scale, the
multisampling and the dithering, `psxgl_present()` draws the display into
a framebuffer and `psxgl_display_rgba()` reads it back.

**The images.**  VRAM is two images on the graphics card:

- `vram`, 1024x512 `R16UI`: VRAM at native resolution, what every
  primitive samples (`texelFetch`): 4-bit and 8-bit texels through the
  CLUT (the CLUT lookup before anything else), 15-bit direct, after the
  texture window;
- the target, (1024 S)x(512 S) `RGB10_A2`, standing for all of VRAM at
  scale S, which the primitives are drawn into: a 5-bit component c is
  stored as 32c/1023 (exact both ways), bit 15 as alpha.  With `--msaa N`
  they are drawn into a multisampled renderbuffer, resolved into the
  target when it is read.

The target is always current.  `vram` is current except in the 16x16
blocks drawn since they were last brought down (a bit each, 64 to a row).
A textured primitive whose texels (the range of its u, v in its texture
page) or CLUT lie in a dirty block, a VRAM-to-CPU transfer and a
VRAM-to-VRAM copy's source first bring those blocks down: each native
pixel from the target's sample at its top-left corner, the very point the
GPU samples (below), so at scale 1 that is the pixel itself.  Transfers to
VRAM and fills write both images (the upload into `vram`, then `vram`'s
rectangle drawn into the target S x S); a block they cover whole is clean.
Copies go through a buffer in each image, the target's with its detail.
Masked transfers and copies (none in the game), copies that wrap at
VRAM's edge or overlap by more than 128 pixels go through the CPU.

**Coordinates.**  Native (x, y) is the target's window point (S x + 0.5,
S y + 0.5), VRAM's row 0 GL's bottom row: at scale 1 GL's pixel centres
are the GPU's sample points, the pixels' top-left corners, with every
vertex on a pixel centre, so GL's tie rule decides which triangle owns an
edge pixel.  radeonsi's is the GPU's (left and top edges in, right and
bottom out, in VRAM's orientation); llvmpipe gives an edge pixel to the
neighbour now and then (below).

**Colours and texture coordinates** are not GL's interpolation.  Each
triangle carries its plane as the software renderer computes it (the
same choice of core vertex, the gradients in 12 fraction bits), and the
fragment shader evaluates it at the pixel's native point: at scale 1 in
the same 32-bit integer arithmetic as `gpu_soft.c` (12 fraction bits, 12
of padding, the same wrap), above it in floating point at each
sub-pixel's corner, the texture coordinates rounded at 1/(2S) so that a
texel a native pixel stays one at any scale.  Rectangles and scale 1's
lines are evaluated per native pixel (a rectangle's texel is the GPU's at
any scale); a line is gpu_soft.c's steps, one pixel quad each, at scale 1,
and a quad one native pixel wide along the segment above it.  Dithering is
psx-spx's matrix at the native pixel: by default on at scale 1, off above
it (`--dither`, `--no-dither`).

**Semi-transparency.**  Primitives are batched (one draw for a run of
primitives whatever their texture page, CLUT or shading; a batch ends at
a change of drawing area or mask check, a texture read of a dirty block,
a VRAM operation, or a semi-transparent primitive overlapping an earlier
semi-transparent one of the batch).  Each batch is drawn twice: pass 1
writes the opaque pixels (untextured opaque primitives, and of the
textured ones every texel without bit 15) without blending; pass 2, when
the batch has semi-transparent primitives, the semi-transparent pixels
(texels with bit 15, or every pixel of an untextured one), blended in the
shader against the target as pass 1 left it: the GPU's four equations in
5-bit integers, clamped.  As no two semi-transparent primitives of a batch
overlap, each pixel of pass 2 is written once, so with a texture barrier
(GL 4.5, ARB_ or NV_texture_barrier) pass 2 reads the image it draws into
after `glTextureBarrier()`; without one (ES, WebGL, macOS) and with
`--msaa` it reads a copy of the box of those primitives taken after pass 1
(docs/PORT.md, "Determinism", has why not always the copy).  The order is kept by a depth buffer: each primitive's
depth is its place in the drawing order (a count that only grows, the
depth buffers cleared when it wraps at 2^21), pass 1 writes it with the
opaque pixels, and pass 2 draws a semi-transparent pixel only where its
primitive is later than the opaque one there, so an opaque primitive
drawn over an earlier semi-transparent one joins its batch.  The overlap
test is a grid of the batch's semi-transparent shapes: boxes, and for
triangles the triangles themselves, two being apart when an edge of one
has the other wholly beyond it (by 1/64 of a pixel: GL snaps the vertices
to its sub-pixel grid) or is exactly an edge of the other with the two on
its sides (GL's rule, as the GPU's, gives such an edge's pixels to one of
them): a quad's two triangles, a mesh's neighbours.  (Fixed-function
blending was the first try: B/2+F/2 with a constant half rounds where the
GPU floors, and the half-bits pile up in 10 bits until a component comes
out one too high: 10350 pixels over mission1.)  The mask bit: E6 bit 0
sets alpha; E6 bit 1 is blending by the target's alpha in pass 1 and a
discard in pass 2, and with it any primitive overlapping a
semi-transparent one ends the batch.

**Sub-pixel vertices**: a polygon whose `hint` is a `PsxGlPrecise`
(`PSXGL_PRECISE_MAGIC`, then each corner's offset from its integer
vertex and its 1/depth) is covered and planed from the moved vertices.
port/host/precise.c makes them from the GTE's precise path (`world`
set), `--interpolate` moves them (`moved`).  Above scale 1, for `world`
hints, `gl_precise.c` adds what `psxgl_set_enhance` asks: sub-pixel
vertices, perspective-correct texturing (planes of u/z, v/z, 1/z in
`GlVtx.pu/pv/pw`, the triangle's u/v range in `uvb`), bilinear filtering
after the CLUT (four texels, each through the window and the CLUT,
transparency and bit 15 by weight), true colour (gouraud and blending
unrounded; the target's 10 bits keep 4 times the 8-bit colour, rounded
to them by the shader, not by the driver's export of the colour, so the
copy back to VRAM is still 5 bits).  At scale 1 none of it applies.  `PsxPrim.hint` is a chain: each hint starts with a
`PsxHint` (its magic, the next one), `psxhint_find()` walks it, so a
primitive can carry more than one kind (the wide picture's side, precise
vertices, a glyph).

**The wide picture** (`gl_wide.c`; docs/PORT.md, "Widescreen"):
`psxgl_set_aspect()` wider than 4:3 gives each screen (a drawing area of
the display's width and height at the display's column, made on its first
draw, at most four, the least recently used dropped) an image of its own,
`off` = w (3A/4 - 1) / 2 native columns wider on each side, at the scale,
with batches of its own (`GlBatch`: `gpu_gl.c`'s batching, planes and
passes take the batch to draw into; the target's is `hb`).  Everything
drawn into the screen is drawn into the image too, moved by `off`:
primitives (the same planes, the dither index kept the screen's by
`u_dorg`), fills (one as wide as the screen fills the sides too) and
uploads and copies (mirrored from the target after they are done; an
upload that reaches the screen's edge blacks out that side).  The host
says, around each draw call (`psxgl_wide_begin(gl, world)`,
`psxgl_wide_end`), whether it is the 3D view's: there a primitive whose
drawing area is the whole screen is clipped by the whole image, so the
projection goes on into the sides, and one whose hint is a
`PsxGlWideHint` (side -1 or 1) is moved by `off` to that edge.  A
full-width 2D quad is widened.  `psxgl_wide_only()` draws polygons into
the image alone (the host's sky columns).  The display shows the image of
the screen it shows when that screen's last draw call was a 3D one, else
the 4:3 screen pillarboxed (`psxgl__display_into`'s `u_xpad`).  The
target and `vram` are not touched: at scale 1 the target is what it was,
and `make gl-check` doesn't see the wide picture.

**The twin** (`psxgl_twin_begin(gl, x, y, w, h, disp_x, disp_y)`,
`psxgl_twin_end`; the host's `--interpolate`, docs/PORT.md "Frame
rate"): a second target the size of the first (and of its multisampled
one), which the rectangle x, y, w, h of the target is copied into, and
which primitives and fills then go into in place of the target; VRAM
uploads and copies are dropped, textures come from `vram` as it is, and
the display set while it is up (and the dirty blocks) are put back at the
end.  The wide picture's screens in the rectangle get a twin image the
same way (`psxgl__wide_twin`; no screen is made or freed meanwhile), and
`psxgl_wide_state()` gives the draw call's world and wide-only state for
a recorder to put back.  So an in-between picture can be drawn from a
recorded frame's primitives and shown without changing VRAM or the
target.

**Kept frames** (`psxgl_keep_frame`, `psxgl_keep_prim`,
`psxgl_keep_records`, `psxgl_keep_upload`, `psxgl_keep_semi`,
`psxgl_keep_draw`; the host's interp.c): an in-between picture drawn
from the frame's own batches rather than its primitives walked again.
While a frame is kept (slot 0-3, one per recorded frame), each batch's
vertices go into that frame's buffers (16 MB each, orphaned when the
frame starts again) instead of the stream buffer, and are drawn from
there; the batch's drawing area, mode, mask check, semi-transparent box
and destination (the target, or a wide screen by its serial) are noted,
and so are the fills and the depth's wraps, in order.  Each primitive's
corners carry a slot (`GlVtx.mv`, the fourth component of position 0:
slot + 1; a polygon's corner k is slot + k, a line's two corners slot and
slot + 1 with the weight of the second in `c1[3]`; --hd-hud's shapes take
each grown corner's nearest; --hd-text's glyph quads their corners'), and
the primitives blended in pass 2 are marked by their first slot
(`psxgl_keep_semi`).  For the pair of frames a picture is between, the
host fills two RGBA32F textures of rows of 1024 texels, once for all the
pair's pictures: the slots' records (unit 7: the corner's vertex record,
how its primitive moves, an offset) and the vertices' (unit 8, three
texels each: the camera-space position in the frame shown, or for a
vertex the world holds still its view, whose map from the next frame's
camera space to the shown one's is a `u_wa`, `u_wb` uniform; the
position in the next frame; the projection's H, OFX and OFY).  A picture
is then `u_t` and the noted batches drawn again into the twin with
`u_move`: the vertex shader works each corner's move out by interp.c's
rules (where the position at t projects, as the GTE would with its
clamps, less where the next frame's does; a corner clamped at t by its
primitive's others; a sprite's corner by its centre's vertex, scaled by
its depth; lines' and glyphs' moves whole pixels), moves the corner, and
passes the point where the frame had it (`v_ref`, interpolated: for a
triangle the map is affine), at which the fragment shader takes the
triangle's planes (colours, texture coordinates, the perspective's, the
shapes' edges, the glyph's atlas), so the texture stays on the moved
triangle.  The twin's depth buffers are cleared before and after (the
kept places are older than the counter's); a semi-transparent batch's
copy is its box grown by the farthest a blended primitive's corner can
move.  Triangles outside the drawing area are kept in a kept frame
(scissored away in the frame itself, joined to their batch as opaque
ones) when they can move, but for the 4:3 target's beside the wide
picture.  A kept in-between can differ from the replayed one where moved
semi-transparent primitives overlap in one batch (each blended against
the batch's copy), in the planes' rounding and in the moves' (single
precision; docs/PORT.md, "Frame rate"); a primitive not moved is drawn
exactly as it was.

**HD text** (`--hd-text`, docs/FONTS.md): a polygon whose `hint` is a
`PsxGlGlyph` (`PSXGL_GLYPH_MAGIC`, the font, the character, its cell's
size: the host's hdtext.c recognizes the game's characters) is, above
scale 1 and when `psxgl_text_set()` gave that font an outline font, drawn
from the outline glyph: `gl_text.c` reads the cell's texels back once
(again only when `psxgl_vram_serial()`, a write count per 16x16 block,
says VRAM under the cell or its CLUT changed), `text_fit.c` fits the
outline glyph to the bitmap's ink box and ink area (a distance field from
stb_truetype; DozerEncore's fit) at the internal resolution, into an RG8
atlas (ink and drop-shadow coverage: `PsxGlTextShadow`).  The quad keeps
its corners, colour and semi-transparency; the shader modulates the
glyph's brightest texel as the GPU would, and blends part-covered pixels
in pass 2 (so a glyph quad is batched as a semi-transparent one).  At
scale 1, and in the software renderer, hints are ignored.

**The HUD's line art** (`--hd-hud`, `psxgl_set_hud()`, docs/PORT.md
"The HUD's line art"): a primitive whose `hint` chain holds a
`PsxGlHud` (`PSXGL_HUD_MAGIC`; the host's hdhud.c recognizes the HUD's)
is drawn as vectors above scale 1.  `PSXGL_HUD_SHAPE` on a flat or
Gouraud polygon or a line: the convex outline (a line's quad) is drawn
grown by a pixel, each pixel's coverage at its centre from its distance
to the edges (`aa_shape`: the edges in GlVtx's `pu`, `pv`, `pw`, `rb`,
`rbox`, `VF_AA`), blended in pass 2.  `PSXGL_HUD_IMAGE` on a textured
quad (its texels' rectangle): `gl_hud.c` traces the image once at k
pixels a texel (k from the quad's texture map and the scale) with
`hud_trace.c` into an RGBA8 atlas (unit 6: the CLUT entry each pixel
shows, the outline's coverage, how much it shows the image's picture)
and the quad samples it (`EF_VEC`), the colour from the live CLUT, so a
palette change (the shields' colours, a blink) needs no tracing again;
a many-coloured interior (`psxhud_picture`: the colours that don't run
along the outline, in an image of more than four) isn't traced, its
texels sampled there sharp-bilinearly within the image's (GlVtx's
`uvb`), as the 2D art's filter does; a trace is redone when `vram`'s CPU
shadow (kept by every upload, fill and copy, a serial per 16x16 block)
says its texels or CLUT changed.  A pack's replacement wins over a
traced image, and a traced image over the 2D art's filter (the HUD's
unturned images: the compass, the sight, the outlines); at scale 1 and in
the software renderer the hint is ignored.

**Resource packs and the 2D art** (`texpack.c`, `gl_pack.c`, docs/PORT.md
"Resource packs" and "The 2D art"): `psxgl_pack_set()` gives the renderer
a host (`PsxPackHost`: `find(name, w, h, &k)` a replacement's straight
RGBA, k times the texture's size; `find_ref`, `dump(name, w, h, rgba)`).
The names, records, entries and CLUT relations' gains are `texpack.c`'s
(`PsxPack`, nothing of GL), the GL renderer's atlas and shaders
`gl_pack.c`'s; the software renderer takes the same through
`psxsoft_set_pack()` (`PsxSoftPack`'s hooks, `psxpack_soft()`).  Each
upload is a record (its rectangle, an FNV-1a 64 hash of its halfwords),
dropped when VRAM under it changes; a textured polygon whose texels lie
in one record is named `t4-<texels>-<clut>`, `t4-<texels>` (any CLUT),
`t8-...` or `t15-<texels>`, and above scale 1 samples its replacement
from an RGBA8 2D-array atlas (unit 4; GlVtx's `rb`, `rbox`, `rk`: the
atlas origin of the polygon's (0, 0), the box of its texels, the scale,
layer, semi-transparency bit and whether it blends part-covered pixels).
An upload with a `t15` replacement is drawn from it into the target.
An any-CLUT replacement with a reference image (`find_ref`) is drawn
relative to the colours the polygon's CLUT gives its texels: each of the
four replacement pixels around the sample is the GPU's texel plus a gain
times its difference from the reference, the gain (one, fitted over the
polygon's texels) and both images' atlas places a row of an RGBA32F
texture (unit 5) that GlVtx's `rk.w` names.  A record outlives a write
over part of it (its changed boxes are left out).
`psxgl_set_2d_filter()`: the 2D art (textured quads square to the screen,
u along x and v along y, no precise hint, no texture window) sampled
nearest, sharp-bilinearly (the default) or by xBR level 1, within the
quad's texels (GlExtra's `uvb`); uploads drawn into the target get xBR
too (`prog_upx`).  The 2D filter not at scale 1 (gl-check's picture).
At scale 1, and in the software renderer, a replacement stands in for
its texels: each texel the average of its k x k pixels (`psxpack_avg`, an
entry of k 1), at the GPU's own texel (u, v), its alpha cut at half, its
colour under its coverage rounded to 5 bits, through the relation as
above, then modulated, blended and dithered as a texel is
(`gpu_soft.c`'s `span_repl`; GL's draw program the same, so both draw
the same frames); an upload with a `t15` replacement is drawn from the
averages (the software renderer writes them over the upload in its VRAM,
the semi-transparency bits kept).  Without a pack nothing of it runs.

**What it costs**: mission1's 2.39 million primitives in 179,000
batches, two draws for those with semi-transparency; at scale 1 the
port's 7800 headless frames take 4.0 s of CPU against the software
renderer's 8.0 (a Radeon RX 7900 XTX), 2.6 s at scale 4 with 4x MSAA.

### gl-check

`make VERSION=us gl-check` (after `gpu-check`, whose log it reads) runs
`tools/gl_replay.c`: the recording fed to one front end whose commands go
to both renderers, the software one and the GL one in an offscreen
context, VRAM compared after every frame and set back to the emulator's
(`--no-resync`: never); GPUREAD's words from both compared too.  Each
differing pixel is put down to what wrote it last in the software
renderer and to the largest 5-bit difference.  It runs once in an OpenGL
3.3 core context and once in an OpenGL ES 3.0 one (GLSL ES 3.00).
`GL_CHECK_LIMIT` (0) is the pixels allowed to differ; `GL_CHECK_FLAGS`
passes `--scale N`, `--msaa N`, `--dither`, `--shots DIR --shot-frames
F,...` (the displayed picture of both renderers as PPMs), `--dump DIR`,
`-v`; `GLR_PROBE=F,X,Y` prints a pixel after every command of frame F.

Over us's frames 1-7800 at scale 1:

- radeonsi (Mesa 26.3, RX 7900 XTX), GL 3.3 and ES 3.0: every frame's
  VRAM equal to the software renderer's (and so to the emulator's), every
  bit, with and without resyncing; GPUREAD's 1088 halfwords equal.
- llvmpipe (`LIBGL_ALWAYS_SOFTWARE=1`): 6285 frames equal, 5360 pixels
  differ in the 1515 others (0.0001% of the VRAM compared, at most 25 in
  a frame), every one a polygon's edge pixel drawn by the neighbouring
  triangle: llvmpipe's tie rule on the pixel centres is not the GPU's
  everywhere.  (llvmpipe also returned stale texels from a read of the
  `R16UI` image right after a draw into it, until a `glFinish` before
  each read.)

The port itself, headless with mission1.us.txt: the 7800 frames' picture
hashes with `--renderer gl` are the software renderer's, the intro movie
(16x240 uploads into the display areas) included.

Above scale 1 VRAM can't be equal (dithering off, texture coordinates
rounded per sub-pixel, smooth lines): at scale 4, 3.7% of the compared
VRAM differs, mostly by one step; GPUREAD stays equal.  The game reads
back 8 times (545 words, StoreImage) and never samples a block drawn the
same frame (no texture flush in mission1): no render-to-texture.

## libgpu

`libgpu.c` has the functions the game calls (`symbol_addrs.us.txt` names
them; the C in `src/` calls them): `ResetGraph`, `SetGraphDebug`,
`DrawSyncCallback`, `SetDispMask`, `DrawSync`, `ClearImage`, `LoadImage`,
`StoreImage`, `ClearOTagR`, `DrawPrim`, `DrawOTag`, `PutDrawEnv`,
`PutDispEnv`, `SetDrawEnv`, `SetDefDrawEnv`, `SetDefDispEnv`, `LoadTPage`,
`LoadClut`, `GetClut`, `AddPrim`, `SetSemiTrans`, `OpenTIM`, `ReadTIM`; and,
as cheap, `ClearOTag`, `MoveImage`, `DrawOTagEnv`, `GetDrawEnv`,
`GetDispEnv`, `GetTPage`, `LoadClut2`, `SetShadeTex`, `NextPrim`,
`IsEndPrim`, `AddPrims`, `CatPrim`, `TermPrim`, the `SetPoly*`/`SetSprt*`/
`SetTile*`/`SetLine*` initialisers, `SetVideoMode`/`GetVideoMode` (declared
in libgpu.h, though Psy-Q has them in libetc), `SetGraphQueue`,
`GetGraphType`, `GetGraphDebug`.  Each sends the GPU what Psy-Q 3.6's does:
the same words in the same order, the same clamps (`LoadImage` writes the
clamped size back into the caller's RECT, `PutDispEnv` stores the video
mode in `pad0` and reprograms only what changed since the last call).

The GPU draws as it is fed, so nothing is queued: `DrawSync` returns 0 at
once and the `DrawSyncCallback` runs at the end of each operation Psy-Q
would have queued (`DrawOTag`, `DrawOTagEnv`, `PutDrawEnv`, the image
transfers), from the caller's thread, not an interrupt.

The host side (`libgpu_port.h`): `libgpu_port_init(renderer)` attaches a
renderer (NULL: the software one; the first libgpu call does that on its
own), `libgpu_port_gpu()` and `libgpu_port_soft()` give the front end and
the software renderer, `libgpu_port_set_prim_hint()` sets the hint hook.
`libgpu_port_set_prim_watch()` sets an observer beside it: called with
each primitive after the hint hook (which may send primitives of its own
first, `libgpu_port_send_direct()`'s, which it sees too), just before its
words, and with NULL at the end of each `DrawOTag` (`--interpolate`'s
recorder: which primitive the renderer gets next, where a frame's table
ends).

### The primitive tag (TARGET_PC)

On the PlayStation every primitive, and every ordering-table entry, starts
with a word: the next primitive's address in 24 bits and the primitive's
length in words.  A host pointer doesn't fit, so `include/psyq/libgpu.h`
has, under `TARGET_PC` only:

```c
typedef struct OTTag {
    void *addr;      /* the next primitive; NULL ends a list (0xFFFFFF) */
    uintptr_t len;   /* the GPU words after the tag */
} OTTag;
typedef struct P_TAG { void *addr; uintptr_t len; u8 r0, g0, b0, code; } P_TAG;
```

and every primitive's `u32 tag` is an `OTTag tag`.  The GPU words follow
the tag in the same order as on the PlayStation, so `DrawOTag` sends the
`len` words after it (assuming a little-endian host, as the u8/s16 fields
then make the same words).  On the PlayStation `OTTag` is `u32`, so its
build doesn't change.  The macros (`setaddr`, `getaddr`, `nextPrim`,
`isendprim`, `getlen`, `setlen`, `addPrim`) work on both; on the host they
go through `OTTag`, as an ordering-table entry is no more than that (UBSan
checks it).  The game's ordering tables must be `OTTag` arrays on the
host (they are `u32` arrays in its headers now), and C that treats a
primitive's address as a number (259C4's `p |= 0x80000000`) needs a
`TARGET_PC` branch.  Primitives are reached through both `P_TAG` and the
game's own types, as on the PlayStation, so the port builds with
`-fno-strict-aliasing` (the `psx_gpu` target exports it).

## Tests

`make selftest` (and `ctest` in a CMake build) runs `tests/test_gpu.c`,
which needs no disc: libgpu's ordering tables (`ClearOTagR`, `AddPrim`,
`DrawOTag`'s order, the end), the hint hook, the environments (`PutDrawEnv`
with its background, `PutDispEnv`'s registers), the image transfers, and
the rasteriser's rules on small cases worked out by hand.

`ctest` also runs `tests/test_gl_copy.c`, which copies a whole screen with
the OpenGL renderer at every scale and compares the picture with the
software renderer's (skipped without OpenGL, SDL2 or libepoxy).

`make VERSION=us gpu-check` is the replay test against an emulator.  It
runs the original disc headless in PCSX-ReARMed with mission1's input, as
the shift check does, while `psx_run` records what the GPU is fed
(`$PSX_RUN_GPULOG`, `$PSX_RUN_GPULOG_FRAMES`; `tools/pcsx_gpulog.patch`
adds the recorder to the core) and VRAM after every frame; then
`tools/gpu_replay.c` feeds the recording to the front end and the software
renderer, starting from the emulator's VRAM and state, and compares VRAM
after every frame (set back to the emulator's after each one, unless
`--no-resync`).  `GPU_FRAMES=A-B[,C-D]` picks the frames (default
1-7800, about 520 MB in `build/<v>/gpu.log`: it holds the game's data and
is never committed); `GPU_REPLAY_FLAGS` takes `--census` (the commands and
states exercised), `--dump DIR` (PPMs of the differing frames' VRAM),
`--who F,X,Y` (every primitive that wrote a pixel in a frame), `-v`.

PCSX-ReARMed's GPU (gpulib with Exophase's "neon" renderer, in C on x86)
is not the hardware either: where it and the software renderer differ, the
software renderer follows psx-spx and Mednafen.  What the replay shows:

- **us**, frames 1-7800 (the BIOS's HLE boot, the intro movie, the logos,
  the menus, the briefing, the first mission played until the tank sinks,
  the second try): all 7800 frames' VRAM equal to the emulator's, every
  bit, 2.39 million primitives (flat, gouraud and textured-modulated
  triangles and quads, 4-bit and 8-bit textures, semi-transparency modes
  0-2, dithering on, gouraud lines), 3656 uploads, 2244 fills and 545
  words read back; also without resyncing (VRAM ours from the first frame
  to the last).
- **eu**, frames 1-6500: 6455 equal, 45 differ by 599 pixels in all, every
  one a gouraud line (the game's tracer lines) where the emulator's
  renderer is off: its zero-length lines take the second vertex's colour
  where the hardware takes the first's, and on long lines (one end far
  off-screen) and some steep ones its colours are not the ones stepped
  from one end to the other (a whole stretch in the far end's colour).
  The software renderer keeps the hardware's rule (Mednafen's); `--who`
  shows each case.  `tools/src/gpu_oracle.c` draws the recording with
  Mednafen's GPU too: over eu's 7000 frames it draws all 599 pixels as
  the software renderer does, and differs from the emulator nowhere else
  (docs/PORT.md, "Checking the port against the emulator": port-check's
  list of the emulator's known pixels).

The game never uses rectangles, 15-bit textures, mode 3 (B+F/4), the mask
bit, VRAM-to-VRAM copies or polylines on this path; those rules are
covered by `tests/test_gpu.c` alone.

## Building

`port/CMakeLists.txt` adds this directory: the `psx_gpu_core` library (the
front end and the software renderer, no game headers), `psx_gpu` (libgpu
over it, with `include/`), `gpu_replay` and `test_gpu`; with libepoxy,
`psx_gpu_gl` (the GL renderer) and, with SDL2 too, `gl_replay`.  It builds on its
own too: `cmake -S port/gpu -B build/gpu && cmake --build build/gpu &&
ctest --test-dir build/gpu` (TARGET_PC and VERSION_US=1 then defined for
it).
