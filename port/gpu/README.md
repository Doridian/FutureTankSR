# port/gpu: the GPU and libgpu

FutureTankSR's GPU (a port of Steel Reign).  Three layers, each usable
without the ones above it:

- **The front end** (`gpu.h`, `gpu.c`): the GPU's input, GP0 and GP1
  words, assembled into commands, with the GPU's state (the E1-E6
  settings, the display registers).  Each command goes to a *renderer*,
  decoded and with all the state it is drawn with.
- **The renderers**: a `PsxRenderer` is a table of callbacks.  The
  software renderer (`gpu_soft.h`, `gpu_soft.c`) is the reference, the GPU's
  rules exactly; an accelerated one (OpenGL 3.3 core, WebGL 2) is to come
  and will carry the enhancements.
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
go in: the accelerated back end can use it to know the glyph a character's
`POLY_FT4` is (4B16C's text: one per character), or where a primitive's
sub-pixel vertices are.  The software renderer ignores it.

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
  shows each case.

The game never uses rectangles, 15-bit textures, mode 3 (B+F/4), the mask
bit, VRAM-to-VRAM copies or polylines on this path; those rules are
covered by `tests/test_gpu.c` alone.

## Building

`port/CMakeLists.txt` adds this directory: the `psx_gpu_core` library (the
front end and the software renderer, no game headers), `psx_gpu` (libgpu
over it, with `include/`), `gpu_replay` and `test_gpu`.  It builds on its
own too: `cmake -S port/gpu -B build/gpu && cmake --build build/gpu &&
ctest --test-dir build/gpu` (TARGET_PC and VERSION_US=1 then defined for
it).
