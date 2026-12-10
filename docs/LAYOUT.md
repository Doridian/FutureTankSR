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
- Two 8-byte pieces in the libraries' code are data, not code (they
  decode as jumps out of RAM; one is copied elsewhere at run time).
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
- **The libraries** start at the first function from which on nothing
  calls back (0x80071CC8 in us; Psy-Q's libraries don't call the game),
  and each data section's libraries' part where the data only they use
  starts (`.rdata` 0x80011F6C, `.data` 0x801E093C, `.sbss` 0x801F8AB0,
  `.bss` 0x801F8CA8).  The libraries' text is cut the same way, without
  the `.bss` order and the jump-tables-last rule; that is only a fallback
  for `lib_objects.<v>.txt` (below).

The data are cut per object where it has data only it uses: the longest
run of those in link order gives each object's first datum, and a cut is
kept only if no such datum lies on the wrong side of it.  In `.rdata` the
strings only data points at, after an object's last jump table, go with
the next object, unless its jump tables' alignment says its `.rdata`
starts later: then they are an object with no code of their own (`9FC`,
string tables), and the next one starts where its jump tables allow.
What lies between cuts stays with the cut before.

What there is in us (eu the same):

| | objects | pieces |
| --- | ---: | --- |
| `.text` | 28 | crt0, 20 of the game's, 7 of the libraries' (until `lib_objects`) |
| `.rdata` | 20 | 13 of the game's objects and `9FC`, 6 of the libraries' |
| `.data` | 7 | the game's whole `.data` (1.4 MB) is one piece; 6 of the libraries' |
| `.sdata` | 2 | |
| `.sbss` | 9 | |
| `.bss` | 4 | |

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
piece; `.data` 0x801F0A20 with the last library piece's).  `.sbss` ends
with 0x801F8AF0, a common the game uses, after the libraries' `.sbss`.

**The libraries' objects.**  `lib_objects.<v>.txt`, if it is there,
gives them (it comes from matching Psy-Q's libraries, phase 3): one line
per object, `<library> <object> 0x<start> 0x<end>` (its text, the end
exclusive), `#` starting a comment.  Each becomes an object named
`<library>/<object>` (less a `.obj`/`.o` suffix: `asm/libapi/heap.s`),
replacing every cut of ours inside it; an end that no object starts at
starts an unnamed piece (named by offset); where the list says nothing,
our cuts stay.  The libraries' start moves down to its first object (other
than one at crt0) if that is earlier.  eu uses `lib_objects.eu.txt` for
the objects it names, and maps us's for the rest.

**eu.**  eu's objects are us's: the two function lists are aligned on
their bodies with what the linker fills in masked (difflib; 1210 of
us's 1253 functions are the same, the rest changed in place; eu has
four more), and each text start goes to the function us's aligns
with (as far into it, for a library object starting inside one).  Each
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
disc as it is.  It links, and `find_abs.py` finds nothing in it; that it
runs the same as the original is not yet checked in an emulator
(docs/ROADMAP.md, phase 2).

## The libraries

Psy-Q's, linked statically; the version strings in us:

    $Id: intr.c,v 1.73 1995/11/10 05:29:40 suzu Exp $
    $Id: sys.c,v 1.126 1996/09/13 06:29:54 noda Exp $
    $Id: bios.c,v 1.80 1996/09/11 07:02:15 ayako Exp $

so the libraries are from the second half of 1996 (Psy-Q 3.6 or 4.0).
GTE setup in the style of libgte's `InitGeom` is at 0x8007F8EC (us).
Identifying every library function by matching Psy-Q's `.LIB` objects is
phase 3 (docs/ROADMAP.md).

They are linked after the game: their code from 0x80071CC8 (us; 0x800721D4
in eu) to the end of `.text`, the first function from which on nothing
calls back into the game, and their data at the end of each section
("Objects", above).  Their objects' `.rdata` interleaves each function's
strings and jump tables, where the game's puts all of an object's jump
tables after all of its strings: a hint for finding the game's compiler
(phase 3).
