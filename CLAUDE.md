# Steel Reign decompilation

A matching decompilation of Steel Reign (Chantemar Creations / Sony,
PlayStation, 1997), aimed at a PC port, **FutureTankSR** (native and
WebAssembly). The port's own names (executable, window, web page,
docs/PORT.md) say FutureTankSR, introduced as a port of
Steel Reign; the game, its discs and the decompilation keep Steel Reign's
name (and `sr.*` in the build). The models are DozerEncore (Blast Corps,
`../DozerEncore`) and Fuse64 (Bomberman 64, `../Fuse64`): same goals,
same rules, and their tools are the first place to look before writing a
new one. Those are N64 games (IDO, libultra, big-endian); this is a
PlayStation game (Psy-Q's GCC and libraries, little-endian R3000A), so
their tools need adapting, not copying blind.

docs/ROADMAP.md has the phases. Phases 0 and 1 are done: both discs
rebuild from their pieces. Phase 2 is done: the executable rebuilds from
splat's asm, cut into the original's objects (`objects.<v>.txt`,
docs/LAYOUT.md "Objects"), nothing in it is absolute, and a shifted build
plays the same as the original in an emulator (`make shift-check`). Phase
4 is done but for one near miss (`func_8001A0E4` in 8E34): the game is C.
The port (phases 6 and 7, docs/PORT.md) is released. Phase 5, the assets as
editable files, is open. Phase 3 is mostly done: the libraries are Psy-Q 3.6's, matched and named
(docs/LIBRARIES.md), and the game's compiler is GCC 2.7.2 `-O2 -G8` with
maspsx as ASPSX 2.56 (docs/DECOMPILING.md, "The compiler").

## Versions

`VERSION` is `us` (SCUS-94902, the working version) or `eu`
(SCES-01023). Both build from one tree; eu's differences
are `#if`s in the same C (`VERSION_US`/`VERSION_EU`), with us's names
everywhere, as in DozerEncore and Fuse64.

## Build

```
make setup                     # once: submodules, .env venv, Psy-Q's GCCs, the sector helper
make VERSION=us extract        # disc sha1s, assets/disc/, sr.us.yaml, splat, postsplit
make VERSION=us                # assemble, link, PS-X EXE, disc; every step sha1-checked
make VERSION=us find-abs       # addresses in the image without a relocation (must be 0)
make VERSION=us SHIFT=1        # shifted build in build/us-shift/, not sha1-checked
make VERSION=us shift-check    # both builds run headless in PCSX-ReARMed, compared (~40 s)
make VERSION=us layout-check   # sr.us.yaml and objects.*.txt are what the tools write
make VERSION=us symbols        # the libraries' names and objects regenerated (then extract again)
make selftest                  # the disc-free checks CI runs
tools/disc.py ls us            # the data track's ISO 9660 tree, with LBAs and subheaders
tools/layout.py --info us      # the executable's memory map
tools/objects.py --explain     # the evidence for each object boundary (us)
```

`asm/` and `assets/` hold one version at a time. The Makefile refuses to
build a version other than the one in `.version`, so `make clean` first.
`disc/<v>/` holds the unpacked discs (from the zips in the top
directory); `build/<v>/sr.<v>.cue` is the rebuilt image.

Run emulator and build commands under `nice -n 10`, headless.
`make shift-check` (tools/shift_check.py) runs both builds with
`tools/inputs/mission1.<v>.txt` on the pad and compares every frame's
picture and sound, VRAM, SPU RAM and main RAM (docs/LAYOUT.md, "The shifted
build"); `SHIFT_CHECK_FLAGS="--keep DIR"` keeps the dumps and PNGs of the
checkpoints' screens. `build/tools/psx_run` (tools/src/psx_run.c) runs a
cue sheet with an input script on its own, for writing new scripts. No
BIOS file is needed (the core's HLE BIOS); `PSX_BIOS` names one, never
committed.

Drafts worth keeping (partial C, permuter bases, helper scripts) go in
`scratch/<topic>/` of the main checkout, by absolute path even from a
worktree: it is ignored by git and survives reboots. `/tmp` is a tmpfs
here, and worktrees are deleted once merged, so nothing that should
outlive the session belongs in either.

## Rules that already apply

- **The sha1 is the arbiter.** `sr.<v>.sha1` is the original disc, and
  `sr.<v>.yaml`'s `sha1` the original executable. Every change keeps
  `make` passing for both versions.
- **Configs are generated.** `sr.<v>.yaml` comes from `tools/layout.py
  <v>`, which reads the executable and `objects.<v>.txt`; those come from
  `tools/objects.py` (both versions at once, eu mapped from us), which
  takes the libraries' objects from `lib_objects.<v>.txt`. Change the
  generators, not their output, then run `make layout-check`.
  `assets/disc/layout.yaml` comes from `tools/disc.py extract`.
  `lib_objects.<v>.txt` and everything below the marker in
  `symbol_addrs.<v>.txt` come from `tools/gen_symbols.py`.
  `port/snapshot/<v>/` (what the port's build reads of the link and the
  executable, no game bytes) comes from `make VERSION=<v> port-snapshot`,
  for both versions whenever `make layout-check` says it's stale.
- **Sony's code stays out.** No `.LIB`/`.OBJ` or signature files in the
  repo: `tools/get_psyq_sigs.sh` fetches the signatures into
  `tools/psyq_sigs/`, which git ignores.
- **Pad bytes are data.** Sector tails, the executable's tail of zeros
  and the one sector each disc's mastering got wrong are kept as they are
  (docs/LAYOUT.md), never assumed.
- **Nothing absolute.** After a change to the split or the tools,
  `make find-abs` must report 0 and `make shift-check` must pass, for
  both versions. A new kind of reference splat leaves as a number gets a rule
  in `tools/postsplit.py`, not a hand-edited asm file (extract
  regenerates them). Only the kernel's RAM below 0x80010000 and the
  hardware's registers are fixed.
- **Don't guess names.** Only what the evidence shows gets a real name:
  Psy-Q's library functions from matching, crt0's calls, strings,
  asserts. The evidence goes on the line above each name in
  `symbol_addrs.<v>.txt`. Everything else keeps its `func_`/`D_` address
  name (us's addresses in every version: `vermap.eu.txt` maps them).
- **Everything typed, every field a field.** Objects get their real
  struct types: no byte offsets (`M2C_FIELD`, `p + 0x40` casts), no
  `u8 *`/`void *` placeholders for objects, and no sizes or offsets
  written out where they aren't the point. Each struct is defined once.
  m2c's output is typed before it goes in `src/`.
- **Port-only changes are `#ifdef TARGET_PC`.** The port must stay
  deterministic, and the PlayStation build matching.
- **For now, work goes directly on `main`** (GitHub,
  `Doridian/FutureTankSR`), as the user decided while the project is
  young. Agents work in worktree branches, which are merged into `main`
  once their checks pass (`make` for both versions, `make find-abs` 0,
  `make layout-check`, `make nonmatching-check`, `make shift-check` after
  a change to the split, the data or the tools).
- **Decompiling: one object per agent**, in `src/<object>.c` and its own
  `include/<object>.h`; shared structs in `include/game/`, each defined
  once (`tools/structs.py --check`). docs/DECOMPILING.md, "The loop".
  This will become pull requests later, as in the siblings.

## Pointers

- docs/LAYOUT.md: the discs, the files, the executable's memory map, the
  disassembly's fix-ups, the object split (`tools/objects.py`).
- docs/LIBRARIES.md: Psy-Q's release, how the libraries are matched, what
  is named and what isn't, `lib_objects.<v>.txt`'s format.
- docs/DECOMPILING.md: the C pipeline, the loop for one object (claim,
  draft, fdiff, data, eu, near misses, checks), data placement
  (`data_split.txt`), headers, pitfalls; names; the compiler.
- docs/ROADMAP.md: phases 0-7.
- `../DozerEncore` and `../Fuse64`: docs/DECOMPILING.md (the loop, data
  as C, types), docs/PORT.md (the port's architecture), and their tools.
