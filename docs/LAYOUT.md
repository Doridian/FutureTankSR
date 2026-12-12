# Layout

What is on the disc, what is in the executable, and how the build cuts and
rejoins them.  Everything here is generated or checked by the tools named;
when a tool and this file disagree, the tool is right and this file is
out of date.

## The releases

| | us | eu |
| --- | --- | --- |
| Redump name | Steel Reign (USA) | Steel Reign (Europe) |
| Serial | SCUS-94902 | SCES-01023 |
| Executable | `SCUS_949.02` (2,015,232 bytes) | `SCES_010.23` (2,017,280 bytes) |
| Volume date | 1997-08-09 | 1997-11-18 |
| Tracks | 1 data (Mode 2/2352), 8 audio | the same |

`sr.<v>.sha1` has every track's and the cue sheet's sha1.  The eight audio
tracks are the same seven recordings in both (tracks 3 and 6 of us are the
same), in a different order: us's tracks 2-9 are eu's 2, 3, 9, 4, 5, 6, 7,
8.  The game's string `SteelReign 1.4` is in both executables.  The
developer was Chantemar Creations (the executable's `Chantemar Heap:`).

## The disc

`tools/disc.py` (`make extract`, `make`) cuts the data track into named
pieces and builds it back, byte for byte, sha1-checked:

- every file of the ISO 9660 tree as `assets/disc/files/<path>`.  A file
  whose sectors are all Form 1 with plain subheaders is its user data; the
  movies (`STEEL/MOVIES/*.STR`, Form 1 video interleaved with Form 2 audio)
  and `STEEL/XA/LEVELS.XA` (Form 2 XA-ADPCM) are raw Mode 2 sectors, 2336
  bytes each, subheader included.
- the sectors that are no file's (the system area with the licence text and
  logo, the volume descriptors, the path tables, the directories) as
  `assets/disc/meta/<lba>.bin`, raw sectors.
- `assets/disc/layout.yaml`: the order, the tails of files' last sectors
  (all zero on both discs), and the sectors the framing doesn't reproduce.

The sync, headers, EDC and ECC are recomputed (`tools/cdsector.py`, in C
in `tools/src/cdsector.c`).  A Form 2 sector's EDC is optional: where the
original left it zero (the movies' audio sectors, the system area's last
four), it stays zero.  The one sector the framing gets "wrong" is the
track's last one in both releases, whose ECC the mastering left
inconsistent; it is kept as it is (`fixups:`).

`make` then writes `build/<v>/sr.<v>.cue` with the data track built and
the audio tracks linked from `disc/<v>/`, and checks every track.

**Not yet:** a file can change size only within its sectors, and nothing
moves: the directories and path tables are kept as their bytes.  Writing
them (and the directory records' sizes) from `layout.yaml` comes with the
assets (docs/ROADMAP.md, phase 5).

### The files

Both discs have the same tree, 243 files (us) and 244 (eu: `PIRACY.TIM`,
the anti-piracy screen) in 20 directories, about 270 MB:

| What | Where | Count | Size (us) |
| --- | --- | ---: | ---: |
| The executable | `SCUS_949.02`/`SCES_010.23` | 1 | 1.9 MB |
| `SYSTEM.CNF` | root | 1 | 68 bytes |
| Levels: `L<x><mission><part>.LVL`, `L<x>0A1.LVL` | `STEEL/LA`..`STEEL/LK` | 20 | ~20 MB |
| Vehicles: `V00`-`V11.LVL` | `STEEL/VEHICLE` | 12 | ~1 MB |
| Level AI: `L<x>A<n>.AI` | `STEEL/L*` | 19 | 0.3 MB |
| Level menus and briefings: `MENU<x>.MNU` | `STEEL/L*`, `STEEL/MENU` | 13 | 0.5 MB |
| `*.TUN` (tuning?) | `STEEL/L*` | 20 | 0.3 MB |
| TIM images (maps, the tank skins `TANK<x>_<y>.TIM`, title screens) | `STEEL/L*`, `STEEL/TIM` | 146 | 34 MB |
| Sound bank (VAB header and body) | `STEEL/VAB/BATT.VH`, `BATT.VB` | 2 | 0.5 MB |
| Movies (MDEC, `.STR`) | `STEEL/MOVIES` | 7 | 206 MB |
| Level music/voice (XA) | `STEEL/XA/LEVELS.XA` | 1 | 2.1 MB |
| `CF_DVLC.BIN` (probably the MDEC's VLC table) | `STEEL/L0` | 1 | 64 KB |

Every TIM is 245,780 bytes (a 512x240 16-bit image and its header).  The
executable names its files by pattern, filling in the letters:
`\STEEL\L@\L@$%.LVL;1`, `\STEEL\L#\L#$%.AI;1`, `\STEEL\VEHICLE\V~~.LVL;1`,
`\STEEL\L{\MENU{.MNU;1`.  It also names `\STEEL\VAB\MISSION.SEQ;1` and
`PRESSON.SEQ;1`, which aren't on either disc.

Between us and eu: 155 files are the same; the menus, most levels, AI,
`.TUN` files and five vehicles differ; `SYSTEM.CNF` names the other
executable.  The
formats are phase 5's (docs/ROADMAP.md).

## The executable

`tools/layout.py <v>` writes splat's config, `sr.<v>.yaml`, from the
PS-X EXE alone; `--info` prints what it found.  The memory map:

| | us | eu |
| --- | --- | --- |
| load address (`.rdata`) | 0x80010000 | 0x80010000 |
| entry, crt0 (`.text`) | 0x80012AB4 | 0x80012B00 |
| `.text` end, `.data` | 0x800850EC | 0x800855F8 |
| `$gp`, `.sdata` | 0x801F8510 | 0x801F8A24 |
| bss start (`.sbss`, `.bss`) | 0x801F8A48 | 0x801F8F68 |
| bss end | 0x801FE000 | 0x801FE520 |
| image end (header's size) | 0x801FB800 | 0x801FC000 |
| stack (`SYSTEM.CNF`) | 0x801FFFF0 | 0x801FFFF0 |

- Psy-Q's linker order: `.rdata` (strings and jump tables), `.text`,
  `.data`, `.sdata`, then `.sbss` and `.bss`.  crt0
  (`__SN_ENTRY_POINT`) is the first code: it clears the bss, sets up the
  stack and `$gp`, calls `InitHeap` and then `main`.
- About 470 KB is code.  `.data` is most of the image, 1.5 MB, and most of
  that is zeros: the game's big buffers are initialised arrays, not bss.
- `$gp`-relative accesses reach 0x5E0 bytes from `$gp`: `.sdata` and
  `.sbss` together.
- The image runs on past the bss start with zeros to its sector-rounded
  end (`exe: tail:` in the yaml); `tools/psxexe.py` writes them.
- Three 8-byte pieces in the libraries' code are data, not code: the
  stamps at the start of the libapi, libgte and libc objects that carry
  one (docs/LIBRARIES.md, "The stamps": `50 73` and a version `36 ..`).
  `tools/layout.py` finds them and makes them `textbin` subsegments.

### Stage 2: the disassembly

`make extract` runs splat on the executable (`asm/`), then
`tools/postsplit.py`:

- splat's `undefined_syms_auto.<v>.txt` and `undefined_funcs_auto.<v>.txt`
  gave an absolute address to every symbol it saw referenced, including
  the ones it then defined as labels (an `alabel` inside a function that
  another object calls, say); a linker-script assignment wins over a
  label, so those would never move.  They are dropped.
- the bss end becomes the linker's `main_BSS_END`; two masks spimdisasm
  took for addresses become numbers.
- data words holding an address in the image that spimdisasm left as
  numbers (libcd's table of command names points into the middle of
  `.rdata`'s strings; one table of pointers sits at the end of an array of
  halfwords) become `label + offset`.

What stays absolute is the kernel's RAM below the executable
(0x80000000-0x8000FFFF), which the hardware and BIOS fix.
`tools/find_abs.py <v>` (`make find-abs`) checks the link for any word or
`lui` that makes an address in the image without a relocation: 0 for both
versions.

`make` assembles `asm/`, links `build/<v>/sr.<v>.elf`, makes the PS-X EXE
(`tools/psxexe.py`: the header, with the entry and size from the link),
sha1-checks it, and builds the disc with it.

### Objects

The executable is cut into the original's objects (translation units),
so that it can be decompiled one C file at a time.  `tools/objects.py`
reads both executables (from `assets/` or the disc images) and writes
`objects.us.txt` and `objects.eu.txt`, generated and committed;
`tools/layout.py <v>` turns `objects.<v>.txt` into splat's subsegments, and
`make layout-check` checks both.  Each line is an object, in link order:
its name, where its text starts, and where its part of `.rdata`, `.data`,
`.sdata`, `.sbss` and `.bss` starts (`-`: none cut for it there), with
the evidence for the text's start.  A game object is named after us's
image offset of its text (`8E34`: `asm/8E34.s`, `asm/data/8E34.rodata.s`),
the same name in every version, as in Fuse64.  An object with no code is
named after its first data's offset (`9FC`).

The text shows nothing by itself: Psy-Q's GCC aligns functions to 4 and
the linker objects to 4, so there is no padding between objects.  The
evidence is what the code refers to (`objects.py --explain` lists it):

- **`.rdata`** (strings, constants, jump tables) is the strongest.  Only
  the object that emits a string or a jump table refers to it, and each
  object's `.rdata` comes in link order.  In the game's objects every
  string and constant comes before every jump table (GCC puts the jump
  tables at the end; the libraries' objects don't: libcd's jump table for
  0x80080C18 comes before the next function's strings).  So: a string two
  functions share, or a string placed after another whose users come
  later, makes everything between them one object (glue); a string after a
  jump table starts a new object somewhere between their users (a cut);
  and two jump tables a word apart mod 8 are in different objects (GCC
  aligns them to 8 in the object, the linker the object only to 4: splat's
  "jumptables not aligned file-wise").
- **`.sbss` and `.bss`**: the statics are in link order too, so a datum
  only functions within 16 KB of each other use, placed after one whose
  users come later, glues them.  (The initialised globals in `.data` and
  `.sdata` are defined far from where they are used, and their order
  says nothing.)
- **The graph** of what refers to what: every datum, string or function
  joins the functions that use or call it, each user's share 1.  The
  game's text is cut into the runs with the highest modularity (Newman's,
  by dynamic programming over the runs, the glue and cuts above as
  constraints); then every cut the graph alone made is dropped unless the
  weight joining its two sides is at most half what chance would put
  there and chance would put at least 0.5 (so a function nothing ties to
  anything joins the object before it).
- **Handwritten code** is an object of its own: a run of functions with
  what GCC 2.7.2 never emits (`add`/`sub`/`addi` rather than the `u`
  forms, `or x,y,$zero` or `xor x,x,x` as moves and zeroes, `and
  x,$zero,..`, a frame under 0x18 bytes in a function that calls) is cut
  out before the graph runs, and everything else keeps its cuts.  In us
  that is `53BF0` (0x800633F0-0x80063738, 0x348 bytes): it stays asm in
  the PlayStation build; the port has C equivalents in `src/53BF0.c`
  (TARGET_PC only), tested against the asm by `make port-equiv-check`
  (docs/DECOMPILING.md, "Handwritten code").
  (34B68, 259C4 and 5DD08 have functions with GTE `cop2` code, which is
  compiled C with inline asm, not handwritten.)
- **The libraries** start at the first function from which on nothing
  calls back (0x80071CC8 in us, where `lib_objects` starts too; Psy-Q's
  libraries don't call the game),
  and each data section's libraries' part where the data only they use
  starts (`.rdata` 0x80011F6C, `.data` 0x801E093C, `.sbss` 0x801F8AB0,
  `.bss` 0x801F8CA8).  The libraries' text is cut the same way, without
  the `.bss` order and the jump-tables-last rule; that is only a fallback
  for `lib_objects.<v>.txt` (below).

The data are cut per object where it has data only it uses: the longest
run of those in link order gives each object's first datum, and a cut is
kept only if no such datum lies on the wrong side of it.  In the game's
`.rdata` a string only data points at is the object's whose code uses
that data (the nearest address at or below the pointing word that code
refers to), as a literal is emitted by the file whose initializer uses it:
`48EB4`'s movies' names (its table at 0x80102EAC), `4B16C`'s
"BASCUS-94902" (its `.sdata` at 0x801F8960), `8E34`'s "SteelReign 1.4"
(`.sdata` it reaches through `$gp`) and its debug menu's tables' names.
Not when that object's jump tables come before the string (its own
strings come first).  The strings left, after an object's last jump table,
go with the next object, unless its jump tables' alignment says its
`.rdata` starts later: then they are an object with no code of their own
(`9FC`: the font's characters, which 0x801F8530 points at; 3370 reaches
that through `$gp`, so it is a common there or 3370's text is two files),
and the next one starts where its jump tables allow.
In the libraries' `.rdata`, such strings go with the object whose `.data`
holds the words pointing at them (libcd's command and interrupt names:
their tables are `libcd/bios`'s, and with them its jump table is 8-aligned
in its `.rdata`, as GCC puts it).  What lies between cuts stays with the
cut before.

What there is in us (eu the same), the game's and the libraries':

| | pieces | the game's | the libraries' |
| --- | ---: | ---: | ---: |
| `.text` | 187 | 21 (crt0 and 20) | 166 (`lib_objects`) |
| `.rdata` | 33 | 14 (13 and `9FC`, which has no code) | 19 |
| `.data` | 16 | 1 (all 1.4 MB of it) | 15 |
| `.sdata` | 2 | 2 | 0 |
| `.sbss` | 10 | 6 | 4 |
| `.bss` | 4 | 3 | 1 |

How sure each cut is:

- the seven the `.rdata` forces (`8E34`, `1C4B8`, `259C4`, `28D28`,
  `2E710`, `33060`, `34B68`) are certainly boundaries; where exactly
  between the two functions is the graph's guess, and for `8E34` a weak
  one (the cut must fall in 0x80015388-0x800194A4, which holds `main`,
  and the graph ties the two sides together more than chance);
- the graph's own cuts are as good as the share of chance their link is
  (the evidence column): `D924`, `48A24`, `53738`, `53F38` have next to nothing
  joining their sides; `5DD08`, `1F950`, `4B16C` (around 0.45) are the
  weakest;
- objects are certainly bigger than C files tend to be (`34B68` is 71 KB,
  `D924` 60 KB): where nothing says where to cut, nothing is cut.  A
  decompiled object that turns out to be two files is cut again by
  adding the boundary's evidence to the tool.

Not cut: the game's `.data` (its globals aren't in link order: the data
only `34B68`'s functions use lie in three places, 0x8008E664, 0x8008EE50
and 0x80102978), most of `.sdata` for the same reason, and the few words
crt0 uses (`.sbss` 0x801F8A48, where it keeps `ra`, stays with `8E34`'s
piece; `.data` 0x801F0A20 with `libpress/libpress`'s).  `.sbss` ends
with 0x801F8AF0, a common the game uses, after the libraries' `.sbss`.

**The libraries' objects** are `lib_objects.<v>.txt`'s
(docs/LIBRARIES.md; `tools/gen_symbols.py` writes it from Psy-Q's
signatures).  One line per object, in address order, `#` starting a
comment:

    start end library object releases
    0x80071D18 0x80071E8C LIBSPU.LIB S_INI.OBJ 3.6.10,3.6.11

`start` and `end` bound its `.text` (end exclusive).  Where objects
with the same code are candidates, `library` and `object` are
`|`-separated lists of equal length (the i-th library with the i-th
object); `? ? -` is a range no signature explains.  Each line is an
object: named `<library>/<object>` in lower case, less `.LIB`/`.OBJ`
(`libspu/s_ini`: `asm/libspu/s_ini.s`), or, for a list of candidates or
`?`, by its offset like the game's (`624C8`), since no name is known.
Each object's start is also a function start for the evidence (the
function finder misses some, which end without `jr ra`).  The libraries
start at the list's first object; a hole in the list, or code past its
end, would be a piece of its own, named by offset.  Three objects start
with Psy-Q's 8-byte stamp (docs/LIBRARIES.md, "The stamps"), which
`tools/layout.py` keeps as data: `<object>_stamp`, a `textbin`.  Without
the list (a version that has none) the libraries' text is cut by the
evidence instead, as the game's is (without the `.bss` order and the
jump-tables-last rule), into far fewer, larger pieces.

**eu.**  eu's objects are us's, with us's names: the two function lists
are aligned on their bodies with what the linker fills in masked
(difflib; 1296 of us's 1338 functions are the same, the rest changed in
place; eu has three more), and each game text start goes to the function
us's aligns with.  The libraries' objects are `lib_objects.eu.txt`'s,
paired with us's line by line (the two lists name the same objects in
the same order; if they didn't, they would be mapped like the game's).  Each
data cut goes to the address the same instruction of the aligned function
refers to in eu; a section's start to eu's; a datum no code refers to
(strings only data points at) as far from the nearest mapped one as in
us.  Every cut lands on a datum in eu too, and splat finds no jump table
misaligned in either.

### The shifted build

`make SHIFT=1` links the same objects with `SHIFT_PAD` (0x10) bytes of
zeros at the start of `.rdata`, `.text` and `.data` (`tools/ld_shift.py`),
into `build/<v>-shift/`, so every address in the image moves.  The
executable keeps its size (the tail of zeros shrinks), so it fits the
disc as it is.  It links, and `find_abs.py` finds nothing in it.

`make shift-check` runs it against the original in an emulator and
compares what the game does (`tools/shift_check.py`):

- **The emulator.**  libretro's PCSX-ReARMed (tag r26l, its source
  tarball sha256-pinned), built by `tools/get_psx_core.sh` into
  `build/tools/pcsx_rearmed/`: the interpreter (no dynarec), and two lines
  added so the frontend can read the GPU's VRAM and the SPU's RAM as well
  as main RAM.  `tools/src/psx_run.c` (`build/tools/psx_run`) is the
  frontend: it loads the cue sheet, runs frame by frame as fast as it can,
  with no video or audio output, plays an input script on controller 1, and
  saves main RAM, VRAM, SPU RAM and the screen at the checkpoints, and a
  hash of every frame's picture and sound.  The CD, GPU and SPU run on the
  emulation's thread (no read-ahead, no render or sound threads), memory
  cards start blank, and two runs of the same disc are the same to the
  byte.
- **The BIOS.**  None is needed: the core's HLE BIOS boots both discs and
  plays them as far as the scripts go.  `PSX_BIOS` can name a real BIOS
  dump to use instead (not tried yet: none was at hand); none is in the
  repository.
- **The input.**  `tools/inputs/mission1.<v>.txt`: the intro movies skipped,
  the main menu, a new one-player game, the first tank, the first
  mission's briefing, then the mission (Hidden Desert Base) played for
  over a minute: driving, turning, firing every weapon, until the tank
  sinks in the water; us goes on through the lost mission's screens and
  back into it.  The scripts' comments say what is on the screen when.
  The checkpoints (16 in us, 14 in eu: the script's `# frames:`) are
  spread from the logos to the end.
- **What is compared.**  The original runs twice, the shifted build once.
  Every frame's picture and sound (hashes of each frame's image and audio
  samples) has to be the same, from power-on to the end (7800 frames in us,
  6900 in eu).  At each checkpoint, VRAM (frame buffers and textures) and
  SPU RAM (the samples) have to be the same byte for byte, and main RAM
  word by word: the kernel's RAM (0x80000000-0x8000FFFF) and the stack
  above the bss at the same addresses, and every label of `.rdata`,
  `.data`, `.sdata` and the bss at its own address in each build, found by
  name in the two ELFs (`.text` isn't: its relocated instructions differ
  by design).  A word holding an address in the image is translated
  first (label + offset in the original, the same label's new address +
  offset in the shifted build), as a KSEG0 or KSEG1 address or as a 24-bit
  physical one under a tag byte (the GPU's ordering tables and primitive
  lists).  Also accepted: the jump that the game copies into the
  kernel's RAM at 0x80000028 (`lui`, `addiu`, `jr`, from a stub in the
  libraries' code, eu's at 0x800853F0, to the handler after it), and InitHeap's
  arguments as the BIOS keeps them (the bss's end + 4, and the size from
  there to the stack, both moved with the bss).  A handful of words differ
  as values made from addresses would (by how far something moved, in a
  dead stack slot, or a stale pointer under a string's terminator): they
  are listed, not failed.  Whatever differs between the original's own two
  runs would be left out (nothing does).  Anything else fails, reported by
  label.

Both versions pass: every frame the same, VRAM and SPU RAM the same at
every checkpoint, and main RAM the same at every checkpoint with 3,700 to
19,000 words of it addresses that moved and were translated.  A run takes
about 40 seconds (the three emulators run side by side, each several times
faster than the console).

The game's random numbers need no pinning: they are the BIOS's `rand()`
(A0:0x2F), seeded once with the constant 0x17 by `srand()` (A0:0x30) in
`func_8001428C` (us).  Everything else the game's timing reads (vsyncs,
root counters, the CD's responses) is emulated, the same every run.  crt0's `InitHeap` gets a negative size,
-0x6000 in us (the bss ends at 0x801FE000, above 2 MiB less the 0x8000 of
stack), so the BIOS's `malloc` has no room: the game's allocator must be
its own (`Chantemar Heap:`).

## The libraries

Psy-Q's, linked statically; the version strings in us:

    $Id: intr.c,v 1.73 1995/11/10 05:29:40 suzu Exp $
    $Id: sys.c,v 1.126 1996/09/13 06:29:54 noda Exp $
    $Id: bios.c,v 1.80 1996/09/11 07:02:15 ayako Exp $

and matching shows they are Psy-Q 3.6's, with a later libapi and libcard:
docs/LIBRARIES.md, with what is named and where each object is
(`lib_objects.<v>.txt`).  They are the end of `.text`, from 0x80071CC8
(us) and 0x800721D4 (eu).

Their data is at the end of each section ("Objects", above).  Their
objects' `.rdata` interleaves each function's strings and jump tables,
where the game's puts all of an object's jump tables after all of its
strings.
