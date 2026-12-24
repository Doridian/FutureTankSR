# Roadmap

The end state is the one DozerEncore (a PC port of Blast Corps,
`../DozerEncore`) and Fuse64 (Bomberman 64, `../Fuse64`) reached:

- both discs rebuild byte for byte from one source tree;
- all of the game's code is C, with no `GLOBAL_ASM` left: Chantemar's code
  and Psy-Q's libraries (or, for the libraries, the port's own
  replacements);
- every object has its real type, with no byte offsets anywhere;
- the disc's assets are editable files that rebuild to the same bytes;
- the same C builds **FutureTankSR**, a PC port: native (Linux, Windows,
  macOS) and in the browser (WebAssembly), playing the whole game from the
  player's own disc, with enhancements: higher frame rates, widescreen,
  higher resolution, and the PlayStation's rendering artefacts optional.

A matching decompilation is the route there, not the goal: the sha1 checks
are what tell us each C function is right.  The port then needs C that
doesn't depend on addresses, data with real types, and a platform layer in
place of Psy-Q's libraries and the PlayStation's hardware (GPU, GTE, SPU,
MDEC, CD-ROM).

Versions: **us** (`SCUS-94902`) is the working version, and **eu**
(`SCES-01023`) builds from the same C with `#if`s, the way DozerEncore and
Fuse64 do it.  See docs/LAYOUT.md for the discs and the executables.

## Phase 0 — scaffolding (done)

- Repo, submodules (asm-differ, m2c, decomp-permuter, maspsx), a venv with
  pinned splat64/spimdisasm (`make setup`).
- `tools/get_gcc.sh`: Psy-Q's candidate GCCs (2.6.3, 2.7.2, 2.8.1, from
  decompals/old-gcc).
- `sr.<v>.sha1` for every track of both discs, and `make check`, which
  unpacks Redump's zips from the top directory.
- A disc-free CI job (`.github/workflows/ci.yml`): the tools install, the
  sector framing's C and Python agree, the Python parses.

## Phase 1 — stage 1: the disc as named pieces, matching (done)

`make extract && make` builds each disc from its pieces, every track
sha1-checked (docs/LAYOUT.md, "The disc"):

- every file of the data track as a file (`assets/disc/files/`), the
  movies and XA audio as raw Mode 2 sectors, everything else (system area,
  descriptors, directories) as raw sectors, with `layout.yaml`;
- sync, headers, EDC and ECC recomputed for all 137,116 (us) and 137,233
  (eu) sectors; the one sector each disc's mastering got wrong (its last)
  kept as it is;
- `build/<v>/sr.<v>.cue`: a playable image.

**Not yet:** files can't move or grow past their sectors.  The directories
and path tables are kept as bytes; generating them from `layout.yaml`
(with the original's dates and order, byte for byte) comes with phase 5.

## Phase 2 — stage 2: the executable split and reassembled (done)

`make extract && make` disassembles the executable and builds it, and the
disc, back from the asm, sha1-checked, for us and eu (docs/LAYOUT.md,
"Stage 2"):

- `sr.<v>.yaml` is generated from the PS-X EXE (`tools/layout.py`):
  `.rdata`, `.text`, `.data`, `.sdata`, `.sbss`/`.bss`, from crt0 and the
  header; the three 8-byte stamps in the libraries' code found and kept
  as data.
- `tools/postsplit.py` leaves no address in the image absolute;
  `tools/find_abs.py` reports 0 for both.
- `make SHIFT=1` links everything moved by `SHIFT_PAD`.

**Left:**

- [x] **The shift check.**  `make VERSION=<v> shift-check` (docs/LAYOUT.md,
      "The shifted build"): the original's disc and the shifted one's run
      headless in libretro's PCSX-ReARMed (pinned, built by
      `tools/get_psx_core.sh`, the HLE BIOS, no BIOS file needed) behind
      `tools/src/psx_run.c`, with `tools/inputs/mission1.<v>.txt` on the
      pad: boot, the intro skipped, the menus, a new game, the first tank,
      the first mission's briefing and over a minute of the mission
      (driving, every weapon, the tank lost; us also the retry).  Every
      frame's picture and sound is the same (7800 frames in us, 6900 in
      eu), and at each of 14-16 checkpoints VRAM and SPU RAM are the same
      and main RAM is too (the kernel's, the stack, every data and bss
      label through the two ELFs, addresses translated).  Passes for us
      and eu.  The random seed needed no pinning: it's a constant
      (`srand(0x17)`).  Not covered: later missions, the two-player
      game, saving and loading (the memory cards start blank), and code
      only reached from those.
- [x] **Object boundaries.**  `tools/objects.py` proposes them from the
      evidence (`.rdata`'s order and jump-table alignment, `.sbss`/`.bss`
      statics' order, the graph of what refers to what) and writes
      `objects.us.txt` and `objects.eu.txt` (eu mapped from us by
      function), which `tools/layout.py` turns into one subsegment per
      object and section (docs/LAYOUT.md, "Objects"): 187 objects in
      `.text` (crt0, 20 of the game's, the libraries' 166 from
      `lib_objects.<v>.txt`), one with only `.rdata`, and 33/16/2/10/4
      pieces of `.rdata`/`.data`/`.sdata`/`.sbss`/`.bss`.  LIBAPI's
      stamp is data now, like LIBGTE's and LIBC's.
      **Left:** the game's objects are bigger than its C files: where the
      evidence says nothing, nothing is cut; decompiling an object shows
      where it splits (add the evidence to the tool).  The game's `.data`
      (1.4 MB) and most of its `.sdata` are one piece each: its globals
      aren't in link order, so they get cut by their C, as Fuse64's
      `data_split.txt` does (phase 4).

## Phase 3 — the compiler and the libraries (mostly done)

- [x] **The compiler** (docs/DECOMPILING.md, "The compiler"): GCC 2.7.2
      `-O2 -G8`, maspsx `--aspsx-version=2.56 --expand-div -G8`, matching
      13 of the game's functions byte for byte where 2.6.3, 2.8.1, `-O1`,
      `-O3` and `-G0` don't.  In the Makefile as `CC1`, `CFLAGS`,
      `MASPSX_FLAGS`.  The game's objects put all
      their jump tables after all their strings in `.rdata`, the
      libraries' interleave them (docs/LAYOUT.md, "Objects").
- [x] **The libraries** (docs/LIBRARIES.md): Psy-Q 3.6, with a later
      libapi/libcard.  `tools/libmatch.py` matches every release's
      signatures (lab313ru/psx_psyq_signatures, relocations masked);
      `tools/gen_symbols.py` writes 413 names per version below
      `symbol_addrs.<v>.txt`'s marker, each with its evidence, and
      `lib_objects.<v>.txt`, the 164 objects' ranges for the object split.
- [ ] **What the signatures leave**: four ambiguous objects (identical
      code, different names), two unexplained ranges (0x8C and 0x68 bytes,
      libcard's), and every library data symbol: the signatures carry no
      relocations.  Psy-Q 3.6's `.LIB` files, parsed with their
      relocations, would settle all three.
- [ ] **The libraries as source.**  For the matching build, the libraries
      can stay assembled from the objects (they aren't the game's code);
      where a decompiled source is available under a usable licence, or
      once we write one, it becomes C.  The port replaces them anyway
      (phase 6).
- [x] eu's names from us's: `vermap.eu.txt` (`tools/vermap.py`), so eu's
      asm carries us's names and the C uses one set of names everywhere.

## Phase 4 — decompilation (done but for one near miss)

Matching C for all of Chantemar's code, leaves first, one object at a
time, in `src/` (DozerEncore's and Fuse64's docs/DECOMPILING.md are the
model):

- [x] `INCLUDE_ASM` (splat's) for what isn't C yet; `tools/progress.py`
      counts C against asm, per version (`make progress`).
- [x] `tools/m2c.sh`, `tools/fdiff.py` (one function, the original against
      the build), the permuter (`tools/permute.sh`), with maspsx in the
      loop; `diff_settings.py` for asm-differ.
- [x] **The data as C.**  Each object's `.data`, `.rodata` and `.sdata`
      defined by its C, typed; the bss too.  Sizes from the compiler, cut
      from the asm at those (`data_split.txt`, `tools/data_split.py`).
- [x] **eu** from the same C, its differences `#if VERSION_EU`
      (`vermap.eu.txt`: us's names at eu's addresses).
- [x] **NON_MATCHING drafts**: near misses kept beside their asm,
      `make nonmatching-check`.
- [x] The first objects: `48A24` (CD file loading) and `53738` (a timing
      meter), C and data, matching in us and eu.
- [x] The rest of the game's objects (`53BF0` is handwritten asm and
      stays asm): 19 of the 21 in `src/` are C whole, 99.6% of the code's
      bytes (`make progress`, us).
- [ ] What is left: `8E34`'s `func_8001A0E4`, 18 words off, and the 25
      fakes `make progress` counts.
- [x] `53BF0`'s C for the port (`src/53BF0.c`, TARGET_PC only), equal to
      the asm on every case `make port-equiv-check` runs, us and eu
      (docs/DECOMPILING.md, "Handwritten code").

Rules for the C, from the start, so it ports cleanly (CLAUDE.md, "Rules"):

- No hardcoded addresses, not even in casts; `extern`s and linker
  symbols.  The hardware's registers (`0x1F80xxxx`) and the scratchpad
  (`0x1F800000`) go through named macros the port defines differently.
- **Everything typed, every field a field.**  No `M2C_FIELD`, no
  `*(s32 *)(p + 0x1C)`, no `u8 *` or `void *` standing in for an object,
  no sizes or offsets written out where they aren't the point.  Each
  struct defined once (`tools/structs.py --check`).  m2c's output is
  typed before it goes in `src/`.
- Names from evidence only: strings, Psy-Q's documented APIs, the call
  graph.  Everything else keeps `func_`/`D_` address names (us's
  addresses in every version).
- Port-only changes are `#ifdef TARGET_PC`.

## Phase 5 — assets

docs/ASSETS.md will have the inventory and the formats.

- [ ] **The disc's directories generated**, so files can grow and move;
      `SHIFT=1` then moves the files on the disc too, and the shift check
      proves the game finds them by name (`CdSearchFile`) and not by LBA.
- [ ] **TIM** images as PNGs (the 146 full screens: maps, tank skins,
      titles), rebuilding to the same bytes.
- [ ] **LVL** (levels and vehicles), **AI**, **TUN**, **MNU**: their
      formats, from the code that reads them, as typed records (YAML or
      similar) with a byte-exact rebuild; what isn't understood yet stays
      hex.  The models and their textures in a viewable form.
- [ ] **Sound**: the VAB (`BATT.VH`/`.VB`) as its programs and ADPCM
      samples (WAV), rebuilt exactly; the XA tracks; the CD audio tracks
      as they are.
- [ ] **Movies**: `.STR` (MDEC video and XA audio) decoded for checking,
      kept as they are on the disc.
- [ ] Data referenced from the executable (tables in `.data`) typed in C
      (phase 4) and, where it is content (text, menus), extractable.

## Phase 6 — the PC port, FutureTankSR

`port/` is a second build over the same `src/`, selected with
`TARGET_PC`, while the PlayStation build stays matching.  The same
architecture as DozerEncore's and Fuse64's (their docs/PORT.md), and their
`port/host` (SDL, input, audio out, pacing, files, the test harness) is
the starting point: whatever is game-agnostic is copied with attribution
in NOTICES.md.

- [x] **One CMake build**: the game's C compiled by the host's compiler,
      in host byte order and pointer size (64-bit, LP64), an ordinary C
      program under ASan and UBSan.  No dependency on the PlayStation's
      memory layout: no 2 MB RAM array, every fixed buffer an object of
      its own (Fuse64's "default layout").
- [x] **The last near miss in the port as C**: 8E34's `func_8001A0E4`
      (a debug menu, Memory Usage) is 18 words off, only in scheduling;
      the port builds its NON_MATCHING C (functionally equivalent), the
      PlayStation build keeps its asm.  It need not match first.
- [x] **Psy-Q's libraries replaced** by a platform layer with their APIs:
      - libgpu/libgs: ordering tables and primitives handed to a
        renderer interface, primitive by primitive (not a stream of
        VRAM writes), so a back end can draw them at any resolution.
        Two back ends, as DozerEncore's (its docs/PORT.md, "Graphics"):
        - **the software renderer**, the reference: it follows the GPU's
          rules exactly (VRAM as a 1024x512 image, TIM uploads, CLUTs,
          texture pages, semi-transparency, dithering, the mask bit),
          checked against the emulator's VRAM; headless runs and the
          tests use it;
        - **the 3D-accelerated renderer**, the default with a window:
          OpenGL 3.3 core natively and the same code on WebGL 2 in the
          browser (phase 7), so one shader path serves both.  VRAM stays
          an image it owns (uploads, CLUT and 4/8-bit texture lookups in
          the shader, render-to-VRAM effects read back where the game
          uses them), but the primitives are drawn at the window's
          resolution with the precise GTE's sub-pixel vertices.  Every
          enhancement below is built on it; the software renderer stays
          1x and exact.  It is checked against the software one (the same
          frames, at 1x with the enhancements off, within a tolerance
          that the differences are written down for).
      - libgte: the GTE's operations in C, bit-exact in the default mode
        (the game's simulation may depend on them), with a precise path for
        rendering (below).
      - libspu/libsnd: an SPU (ADPCM voices, envelopes, reverb) for the
        VAB and sequences; XA-ADPCM and CD-DA for the music.  (Done and
        wired in: port/spu, port/xa, the drive's clock in port/psyq's
        libcd, the output in port/host/audio.c.  The port loads as
        fast as it can, only the streams keeping the console's pace (the
        drive's seeks, speed changes and reads take DuckStation's model's
        time only with `--drive-timing`, for comparison, with
        DuckStation's rules for a pause's own time, a pause refused during
        a seek and the sector buffer's overruns); LEVELS.XA's
        18900 Hz channels keep Mednafen's drop rule, as decided: the disc
        can't tell the rules apart, they are silence.  Left, for the user (a console):
        the model checked on one.)
      - libpress: an MDEC decoder for the movies.  (Done and wired in:
        port/mdec, libcd's streaming; the intro's frames are the
        emulator's, but for PCSX-ReARMed's MDEC rounding.)
      - libcd: files read from the player's disc image (bin/cue, and the
        browser's upload), by name; streaming, XA and CD-DA on a drive
        with its own clock (done for bin/cue).
      - libpad and memory cards: SDL input (keyboard, gamepads, mouse
        where the game can use it) and card files.  (Card files done: raw
        128 KiB images, the format emulators use, libcard and the BIOS's
        "bu" files over them; `make card-check` saves in the port and the
        emulator and loads each in the other, us and eu; cards put in,
        taken out and swapped while running (keys, a dropped file, a menu
        on the window, F8 or a gamepad's, the page's import and export and
        its buttons), `--card-timing`, a frame a vertical blank.  Left, for the user: a real BIOS's check.)
      - libapi/libetc: threads, events, VSync and the root counters on the
        host clock.
- [x] **Every version** runs: us and eu (50 Hz).  (eu to the same point
      as us: the movie, the menus, mission1's script to its end, saves.)
- [x] **Frame for frame the emulator's**: `make port-check` (docs/PORT.md,
      "Checking the port against the emulator") runs the port with the
      emulator's timing (its library calls' answers and frames, traced
      by psx_run) and compares every frame's picture with the emulator's.
      Done for mission1's script: all of us's 7793 frames and eu's 6993,
      but for 599 pixels of eu's (90 frames, from 4547) that the
      emulator's GPU plugin draws wrong: semi-transparent gouraud lines
      off the screen, which Mednafen's GPU draws as the port does
      (`tools/src/gpu_oracle.c`); port-check lists them by frame, pixel
      and hash, and fails on any other difference.  Other scripts:
      below, "Deterministic from the start".
- [x] **Deterministic from the start**: headless runs against committed
      references, the gameplay state's digest equal to an emulator's
      (the shift check's harness, phase 2), sanitizers, a big-endian and
      a 32-bit host, as in DozerEncore.  (Done: the committed references
      (`port/ref/mission1.<v>.txt`, `make port-ref-check`), the digest
      of the game's variables, the same on every host, the big-endian
      (s390x) and 32-bit (i386, and wasm32) hosts giving x86-64's
      pictures, digests and sound (`make port-hosts-check`), the
      sanitizers, ASLR'd runs of both renderers (`make
      port-determinism`), and every script of us's and eu's (mission1,
      missions, saveload, twoplayer, versus) the emulator's frame for
      frame (`make port-check`, but for the emulator's GPU plugin's
      wrong pixels, which Mednafen's GPU draws as the port) and its
      variables the emulator's RAM at every checkpoint (`make
      port-ram-check`).  What differs there is one field for a reason
      that is the emulator's, not the port's: the looping sounds' voices
      (port/ref/ram_known.<v>.txt), which libsnd chooses by the voices'
      ENVX, which dfsound gives as it was at its last rendering and with
      its voices starting later than the hardware's (`snd_replay
      --emu-timing`: on that timing the port's libraries make every one
      of the emulator's writes).  Left: the GL renderer's own
      nondeterminism on radeonsi, the driver's (docs/PORT.md,
      "Determinism").)
- [x] **Enhancements**, each on by default in a window, each with a
      `--no-` option, none of them changing the simulation (the gameplay
      digest is the same with every one on or off), all of them in the
      accelerated renderer and so in the browser too.  DozerEncore's
      docs/PORT.md ("Frame rate", "Widescreen", "Graphics" and
      docs/FONTS.md) did each of these for Blast Corps and is the model:
      - [x] **higher frame rates**: the simulation at its own rate (its
        step the vertical blanks since its last frame, 2-3 in a mission
        on the PlayStation), rendering interpolated between its frames up
        to the display's refresh (`--interpolate`, headless `--fps N`):
        every GTE projection recorded with its camera-space position and
        name, the next frame's primitives replayed into the GL renderer's
        twin with each corner moved part of the way, the world held still
        under the two views where a vertex has no name, sprites by their
        centre, cuts skipped, the 2D overlay as the next frame draws it;
        the simulation's state and sound the same with it on or off
        (`--state-log`, `--wav`); every stored position checked against
        the GTE's own arithmetic (the "1 in 10" corners thought the
        CPU's were the floating-point check's rounding), the pictures
        timed by the game's step (docs/PORT.md, "Frame rate");
      - [x] **widescreen**: a wider picture to the window's shape
        (`--aspect window`, `W:H`), the game's projection going on past
        the 4:3 edges in the GL renderer (the GTE and the game's SX
        values left as they are: the lock-on reads them), the HUD
        anchored to the edges, menus, the briefing, TIMs and movies
        pillarboxed, the sky's ring extended; the simulation's state the
        same at 4:3, 16:9 and 21:9 (`--state-log`); the land's fan
        widened past its 45 degrees for pictures wider than 2:1 by the
        draw distance's pass on saved state (docs/PORT.md, "Widescreen");
      - [x] **higher resolution**: the renderer at the window's resolution,
        with multisampling (`PORT_GL_MSAA`);
      - [x] **real fonts in place of the bitmap ones** (`--hd-text [FONT]`):
        wherever the game draws text through its text routines
        (game/text.h: 4B16C's cursor, one POLY_FT4 a character), the
        glyphs come from an outline font (a freely licensed one fitted
        to each of the game's fonts' metrics, chosen in docs/FONTS.md,
        which inventories the game's fonts) rendered at the window's
        resolution, with the game's positions, colours and
        semi-transparency kept; text baked into images (TIMs, menu art)
        stays the image's, or a resource pack's.  *Written* (docs/
        FONTS.md): the three fonts (20, 12 and 9 lines, one squared
        techno sans) from Rajdhani Bold (OFL), recognized from the port's
        side by their image's CLUT, page and cells, fitted per glyph to
        the bitmap's ink box and weight, font 2's baked-in drop shadow
        kept; the debug menus' text too (`--debug-menu`);
      - [x] **the PlayStation's artefacts optional**: sub-pixel vertices (no
        wobble, from the precise GTE path), perspective-correct
        texturing, no affine seams or T-junction cracks, optional
        dithering, texture filtering (with the CLUT lookup first, so
        filtering never mixes palette indices), 24-bit colour.
        *Written* (docs/PORT.md, "The precise GTE path"): the GTE
        projected again in floating point through gte_watch.h, kept by
        each SXY's address (88% of the polygons every corner, 6% the
        others clamped), `PsxGlPrecise` hints composed with
        `--interpolate`'s; sub-pixel vertices, perspective-correct
        texturing, bilinear after the CLUT (`--filter`, off by default),
        true colour, dithering off above scale 1; the land's LOD
        T-junctions are its mesh's and stay;
      - [x] **the 2D art scaled cleanly** (an integer or sharp-bilinear
        scale, or a resource pack's replacement).  *Written* (docs/
        PORT.md, "The 2D art"): `--2d-filter nearest|sharp|xbr`, sharp
        bilinear by default, for the quads square to the screen with no
        GTE hint and for pictures uploaded where they are shown; the
        HUD's line art at a native pixel a texel stays the GPU's;
      - [x] **the HUD's green line art as vectors**: the radar, the
        compass ring, the sights and lock-on boxes, the weapon and tank
        outlines and the other green wireframe and line graphics drawn
        at the window's resolution, not as the 320x240 picture's pixels
        scaled up.  Where the game draws them as lines and flat
        primitives, draw them as smooth (anti-aliased, sub-pixel) lines
        and polygons at full resolution from the precise path's
        coordinates; where they are textures (the HUD's icons and
        outlines on a TIM page), trace each one once into vector paths
        (recognized as `--hd-text` recognizes the font's glyphs, by
        page, CLUT and cells) and draw those, with the game's colours,
        positions, blinking and semi-transparency kept, `--no-hd-hud`
        for the original's; the simulation untouched (`--state-log`).
        *Written* (docs/PORT.md, "The HUD's line art"): the host's
        hdhud.c hints the HUD's untextured primitives as shapes and
        knows the level's HUD images by tpage, CLUT and u, v; above
        scale 1 the shapes are drawn with coverage from their edges and
        the images traced once each (hud_trace.c: staircases
        straightened, Chaikin between the corners, exact area coverage)
        into an atlas of CLUT entries and coverage, coloured from the
        live CLUT; the compass's letters (pixel letters in the radar's
        frame, no font's glyphs) traced too, the unturned images taken
        before the 2D filter; many-coloured interiors (the arrow's
        picture, the shields' glow) not traced but sampled sharp-
        bilinearly inside the outline; the radar's map and the text are
        left to the 2D filter and `--hd-text`; `--state-log` the same on
        and off, us and eu;
      - [x] **a longer draw distance** (`--draw-distance N|max`): the
        world drawn N times as far, the fog with it.  *Written* (docs/
        PORT.md, "Draw distance"): the view's drawing run again by the
        host after the game's, into its own ordering table, pools and
        land blocks, with the game's whole state taken before and given
        back after.  `--state-log` is identical at 1, 2 and max, us and
        eu.  Up to 2.5 (the ordering table's depth); not for two players;
      - [x] **better sound** (`--hq-audio`, `--no-hq-audio` for the
        original's): the SPU's voices resampled at a higher quality
        than its Gaussian interpolation, the music and XA at the host's
        rate.  *Written* (docs/PORT.md, "Better sound"): a band-limited
        windowed sinc for the voices (pitch modulation, loops and key on
        through the voice's ring), the reverb at full precision, XA by a
        windowed sinc in step with the zigzag tables, the output resampled
        to the device's rate with the SPU's clock kept at 44100; the
        simulation's state, the frames and the drive's sector timing the
        same with it on or off; measured in test_spu and test_xa.
- [x] **Skipping the logos and the introductions** (`--skip-intro`, as
      DozerEncore's "Skipping the logos and the introductions"): straight
      to the title, the simulation's state the same as after them.
      *Written* (docs/PORT.md, "Skipping the logos and the
      introductions"): straight to the main menu, by the game's own ways
      of leaving out eu's anti-piracy screen, the movie and the logos.
      The state matches a run skipped with START, but for the frame
      counters and the movie player's own variables; no `rand()` calls
      are skipped.  On with a window, and in the web page's settings.
- [x] **Performance**: a measured optimization pass, native and above all
      in the browser (DozerEncore's docs/PORT.md, "Performance", took five
      rounds), with the gameplay digest unchanged.
      *Four rounds* (docs/PORT.md, "Performance"; `--bench`, `make
      port-bench`, web_check's `--cpu-profile`): the GL renderer's drawing
      order in a depth buffer, so a batch ends only where semi-transparent
      triangles overlap (a third of the batches and draws); the in-between
      images' recorder only when they can be shown; the precise path's
      tables; the soft renderer's spans.  The page with every enhancement
      keeps 59-60 frames/s with the CPU throttled 6x (34-41 before), and the
      soft renderer 60 on SwiftShader.  Every picture and `--state-log` the
      same.  Not met: a 120 Hz display with the CPU throttled 6x.  The game
      keeps its own 60 frames/s there, but no in-between image fits: one
      costs 0.87 ms of the CPU natively (the frame's primitives drawn again),
      and with 13.7 ms of the game's own in a 16.7 ms frame the page's one
      thread can't give the browser two pictures a frame.  Measured again
      with `--cpu-profile` (2026-12-13): 0.6 ms an image at 1x, about 3.6
      at 6x where 1-2.5 are left, and no browser turn inside the frame to
      show it at; it needs the frame's work cut, a GPU-kept image and a
      turn at DrawOTag together (docs/PORT.md, "Performance").  *A fifth
      round* (2026-12-13): the page's turns inside the frame (the game's
      frame shown at DrawOTag's end, the in-between at the vertical
      blank), the display's rate from the 10th percentile of its spacings,
      the in-between images waiting while the game is behind; the SPU's
      silent voices and sinc table, the recorder's maps, the twin's 4:3
      target left out.  At 6x: 120 pictures a second in mission1's lighter
      stretches on a quiet machine, the game's own 53 frames/s (47 before)
      where it is heavy; at 1x 37 in-between images a second (22 before).
      Every picture, the sound and `--state-log` the same.  A laptop's GPU
      not measured (the user's to check).  *A sixth round* (2026-12-13):
      one GTE watcher for the precise path and the recorder, and the
      in-between image drawn from the frame's batches kept on the GPU,
      its corners moved in the vertex shader (`--interp-replay` the
      replay, the reference: its hashes as before; the kept picture
      0.5-0.8% of its pixels differ, 0.001-0.003% by more than 32).  At 6x 24
      in-between images a second (11 before), 60 in mission1's last
      stretches; an image 1.0 ms of the page's CPU (2.2).  Still not
      throughout: the game's own frame where it is heavy (14-15 ms at 6x:
      DrawOTag and the SPU), which is good enough as it is (the user's
      decision, 2026-12-13: not cut further).
- [x] **The in-between images' vertex moves on the GPU**: `move_vertices`
      (port/host/interp.c), every recorded vertex projected again on the
      CPU for each in-between image, the larger part of an image's cost
      since the kept frames (0.85 of its 1.3 s in the sixth round's
      profile), done in the vertex shader from each vertex's camera-space
      positions in the two frames and the two views, with the replay's
      rules (unnamed vertices held, sprites by their centre, cuts skipped)
      kept; the in-between pictures within the kept path's tolerance of
      `--interp-replay`'s, `--state-log` and `--wav` the same.  *Done*
      (docs/PORT.md, "The kept frames", "Performance": the seventh round):
      the pair of frames worked out once for all its images (where each
      vertex was, by its name or held in the world, the cut), the
      vertices' and slots' records in two textures, the world held still
      by the two views' map in the shader where it can't have moved too
      far; an image a uniform t and the kept batches' draws.  The pictures
      0.53-0.78% of their pixels from the replay's, 0.0012-0.0027% by
      more than 32 (as before); `--interp-replay`'s hashes, `--state-log`
      and `--wav` the same.  Natively an image's CPU time halves where a
      pair has two (`--fps 120` headless: `interp: images` 0.66 to 0.35
      ms a frame); in the page at 120 Hz, one image a pair, it is what it
      was: the pair's own work (each vertex checked, named and held, the
      cut), which the rules need on the CPU, is the old image's.
- [x] **The pair's CPU pass cut**: `pair_prep` and `keep_records`
      (port/host/interp.c), all of an in-between image's CPU time in the
      page, where a pair has one image: each vertex of the next frame
      named by a map made of the frame before's, projected again for the
      check, looked up for the sprites; made cheaper with the replay's
      rules kept, so that the page has time for more images.  *Done*
      (docs/PORT.md, "The kept frames", "Performance": the eighth round):
      the names the recorder's own (its map kept with the frame, each
      projection linked to its source's next), looked for first as far
      along the frame before as the last; the check against the
      positions the GTE made (`rtp_done`, a new watcher hook); the pass
      over the stored vertices only, records only for the corners'; the
      kept batches' GL state set only where it changes.  The pictures,
      `--interp-replay`'s hashes, `--state-log` and `--wav` as before,
      none replayed (us and eu).  An image's CPU time in the page at 6x
      1.30 to 0.94 ms, `pair_prep`'s 0.88 to 0.51, at 1x 0.23 to 0.15;
      natively `interp: images` 0.44 to 0.27 ms a frame.  The page's
      in-between images a second are as before (19-22 at 6x, 34 at 1x):
      at 120 Hz there is one at most a game frame, and which turns are
      free for one is decided by the game's own frame (10.4 ms of 16.7
      at 6x, the page 62% busy), not by the image's millisecond.
- [x] **`--hd-text`'s glyphs in the kept frames**: a frame whose text moves
      between its two frames has no slots for the glyphs' corners, so its
      in-between images are replayed (about 20 of mission1's 2456); the
      glyphs' quads given slots as the primitives' are, so that every
      frame's in-between images come from its kept batches.  *Done*
      (docs/PORT.md, "The kept frames"): the glyph quad's six vertices
      carry their corners' slots; over mission1 at `--fps 120` (3x 16:9,
      draw distance 2) all 12682 in-between images come from the kept
      frames (84 replayed before), none replayed.
- [x] **Resource packs** (replacement textures, as DozerEncore's) and
      later mod support.  *Done* (docs/PORT.md, "Resource packs",
      "Mods"): the textures named by their content (a hash of the
      uploaded texels, and of the CLUT), `--pack` (zips or directories
      with a `pack.yaml`, any whole multiple of the size), the user's
      `packs/`, the page's "Load resource pack", `--dump-textures` and
      `port/tools/make_pack.py`; one replacement for each texture drawn
      under any CLUT relative to its reference image, so the fog, the
      lighting and animated CLUTs are kept; records that outlive a write
      over part of them; no texture drawn into VRAM, none across two
      uploads, none under 4x4 (all measured); eu's names compared (17 of
      its 21 textures us's; one pack of both dumps serves both);
      `--state-log` the same with and without a pack (`make
      port-pack-check`).  Mods: `--mod` (directories or zips with a
      `mod.yaml`), the disc's files replaced by ISO path, XA and movies
      as raw sectors, the page's "Add a mod", netplay's hello comparing
      their digest (`make port-mod-check`).  At scale 1 and in the
      software renderer each texel is its replacement's pixels averaged,
      then modulated, blended and dithered as the GPU's (one piece of
      code for both renderers, port/gpu/texpack.c; GL's frames at scale
      1 the software renderer's with a pack, as without).
- [x] **Multiplayer: every player sees their own full view.**  The
      game's two-player mode is split-screen on one PlayStation.  In the
      port, each player gets a view of their own, the same as
      single-player's (the whole window, the single-player HUD and
      camera), with each player on their own instance.  Split-screen
      stays only for local multiplayer: two players at one machine,
      as on the PlayStation.  The simulation stays the game's, the same
      for every player (deterministic, phase 6's checks), so only what
      is drawn and heard differs per player.  Done (docs/PORT.md,
      "Multiplayer"; docs/NETPLAY.md): `--view N` draws player N's view
      again after the split screen's, the state given back (`--state-log`
      the same for split, 1 and 2 over the versus scripts' 6000 frames);
      the game doesn't pan per player, so the sound is its own mix.
      Online matches: `--netplay host|join CODE` and the page's "Online
      match", delay-based lockstep over WebRTC (libdatachannel natively,
      the browser's on the page), per-frame digests compared, `make
      port-net-check`.  Since then:
      - `--draw-distance` inside a player's own view, with `--state-log`
        the same;
      - `--windows 2`: each player's view in a window of its own, from one
        simulation, the state log the split screen's;
      - rollback (`--net-rollback W`, a `-DPORT_ROLLBACK=ON` build: the
        game on a fiber, snapshots of its state and the libraries';
        `--rollback-check`), lockstep kept as the default and the
        fallback; on the page (Emscripten's fibers, the page's waits on
        the host's loop) and in CI's packages (Windows' and macOS's
        switch the port's own, `--rollback-selftest` in every job);
      - STUN by default, TURN servers and `--net-relay`, natively and on
        the page, which was played in Firefox;
      - the transport in CI's packages.

      Left, for the user: a match between two networks across the
      internet, and Safari.

## Phase 7 — WebAssembly and packages

- [x] The port in the browser (Emscripten, GitHub Pages): the page asks for
      the player's disc image once and keeps it in the browser's storage,
      as DozerEncore's and Fuse64's pages do.  The accelerated renderer on
      WebGL 2 with every enhancement of phase 6 (widescreen, higher frame
      rates, higher resolution, real fonts), at full speed on an ordinary
      laptop; the software renderer only as a fallback.  *Written*
      (docs/PORT.md, "WebAssembly"): the Emscripten build (node headless,
      and the page with SDL2, WebGL 2 and Asyncify), the page (the disc
      as .cue + .bin, .bin or the Redump .zip, kept in IndexedDB; the card
      in IDBFS; the options as settings; full screen, keyboard, gamepads),
      node's and the page's pictures equal to native's over mission1, 60
      frames/s in headless Chromium with every enhancement on.  Deployed
      to GitHub Pages by CI from the snapshot (docs/PORT.md, "The
      snapshot", "The page"): the port builds without the disc.  The page
      takes either disc (the us or the eu module loaded by the disc's
      SYSTEM.CNF), plays its sound through an AudioWorklet of its own,
      chooses the software renderer by itself where WebGL 2 is missing or
      the CPU's (with a note, and a setting to override), has every option
      in its settings (Display, Enhancements, Sound, Controls: the keys
      rebound, `--key`), on-screen buttons on touch screens (pad 1's, pad
      2's by a 1|2 button, or both pads side by side for two people at one
      tablet: checked with Chromium's touch emulation, several fingers at
      once), buttons for the memory cards while playing (a slot's card
      out and in, the two swapped), and in-between
      frames above 60 Hz (seen with Chromium's animation frames unlimited).
      Rollback in online matches too (Emscripten's fibers).  Left, for the
      user: a real laptop's numbers (the CPU's and the GPU's share).
- [x] Packages built by CI on every push and attached to `v*` releases:
      an AppImage for Linux (x86-64, arm64), an `.exe` for Windows, an app
      for macOS, and a zip of the page.  None of them carries any of the
      disc's data: the port reads everything from the player's disc.
      *Written* (docs/PORT.md, "Packages", "Windows", "macOS"):
      `.github/workflows/build.yml` builds, for us and eu, the AppImages
      (x86-64 and arm64, on Ubuntu 22.04: `port/tools/appimage.py`), the
      Windows zip (MSYS2 CLANG64, one static `.exe`), the macOS dmg (a
      universal app, SDL2 linked in, OpenGL from the system's framework,
      signed ad hoc) and the page's zip, from the snapshot on every push,
      and attaches them to `v*` releases; started from its icon, a
      package asks for the disc (`port/host/discfind.c`).  Checked here:
      both AppImages built in CI's environment (a container; arm64 under
      qemu) and the Windows `.exe` (zig, with MSYS2's SDL2 and libepoxy)
      under wine play mission1 with the same hashes as Linux x86-64, and
      `disc_free_check.py --disc` finds nothing in any of them or in the
      macOS Mach-Os (zig).  Online matches are in every package
      (`PORT_NETPLAY=FETCH`, OpenSSL and the C++ runtime static, the
      licenses carried, `--net-selftest` run by CI; both AppImages built
      so here), and rollback (`-DPORT_ROLLBACK=ON`, `--rollback-selftest`
      run by CI; the Windows build's rollback checked under wine).  CI has built, tested and released all of them (v0.1.0 to v0.2.1).
      Left, for the user: the app on a real Mac, the GL renderer on Windows (wine
      here gives no GL context).  Notarization isn't planned.

## Out of scope, for now

- For online matches: a lobby, spectators, and GGPO's time sync (a peer
  ahead slowing down rather than waiting at the window's end).
- Other releases (a Japanese one, demos, prototypes): none in this
  directory.
