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
  decode as jumps out of RAM): the stamps at the start of libgte's and
  libc's objects that carry one (docs/LIBRARIES.md, "The stamps").
  `tools/layout.py` finds them and makes them `textbin` subsegments.  A
  third, libapi's, decodes as a branch and stays disassembled as code.

### Stage 2: the disassembly

`make extract` runs splat on the executable (`asm/`), then
`tools/postsplit.py`:

- splat's `undefined_syms_auto.<v>.txt` gave an absolute address to
  every symbol it saw referenced, including the ones it then defined as
  labels; a linker-script assignment wins over a label, so those would
  never move.  They are dropped.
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

and matching shows they are Psy-Q 3.6's, with a later libapi and libcard:
docs/LIBRARIES.md, with what is named and where each object is
(`lib_objects.<v>.txt`).  They are the end of `.text`, from 0x80071CC8
(us) and 0x800721D4 (eu).
