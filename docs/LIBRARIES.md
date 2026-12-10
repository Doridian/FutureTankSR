# The libraries

Psy-Q's libraries, linked statically, are the end of `.text` in both
executables: from 0x80071CC8 (us) and 0x800721D4 (eu) to the end of the
code, 0x13424 bytes in each.  Everything before is Chantemar's code.  The
two executables link the same library objects in the same order, eu's
0x50C bytes further on.

`tools/gen_symbols.py <v>` (`make VERSION=<v> symbols`) writes what is
found: the names, below the marker line of `symbol_addrs.<v>.txt`, and the
objects, `lib_objects.<v>.txt`.  Both are generated: don't edit them.

## The release: Psy-Q 3.6

Most of the code is Psy-Q 3.6's.  The signature set has two 3.6 releases,
3.6.10 and 3.6.11; 3.6.11's signatures match every 3.6 object here, 3.6.10's
all but LIBSND's `MIDIREAD.OBJ`, so it's 3.6.11's (or a release with the
same objects).  The version strings in the code agree: `intr.c 1.73`
(1995-11-10), `sys.c 1.126` (1996-09-13), `bios.c 1.80` (1996-09-11).

Not all of it is 3.6's:

- **LIBAPI** is a later build.  Its stamp (below) says `36 20` where 3.6's
  says `36 10`, with a later date, and its `COUNTER.OBJ`, `PAD.OBJ` and
  `PATCH.OBJ` are 3.7's (3.6's differ; `PAD.OBJ` matches 3.7 only).  The
  pad handling is the newer one (`SetPatchPad`, `_patch_pad`,
  `DesablePAD`, ...).
- **LIBCARD**'s `FORMAT.OBJ` (`_card_format`, `_card_sector_write`) matches
  only 4.0's signature; 3.6's and 3.7's libcard have no such object in the
  set.  It is linked among LIBAPI's objects.
- **LIBGTE**'s `MSC00.OBJ` (`InitGeom`) and **LIBC**'s `A63.OBJ` (`puts`)
  are 3.6's once their stamps are masked (below).

So the game was built with Psy-Q 3.6 and an updated libapi/libcard (the
memory card and pad fixes Sony shipped between 3.6 and 3.7, presumably).

### The stamps

One object in some libraries begins its `.text` with 8 bytes that aren't
code: `50 73` (`40 CD` in older releases), the library's number, a date and
the version.  `tools/layout.py` finds all three (`50 73`, then `36` in
the second word's third byte) and keeps them as data, `textbin`
subsegments; two decode as jumps out of RAM, LIBAPI's as a branch:

| at (us) | object | bytes | 3.6.11's signature has |
| --- | --- | --- | --- |
| 0x8007A2CC | LIBAPI `C114.OBJ` (`_96_remove`) | `50 73 00 11 8B 5B 36 20` | `40 CD 01 0A 1A CF 36 10` |
| 0x8007F8E4 | LIBGTE `MSC00.OBJ` (`InitGeom`) | `50 73 09 0A 1A E9 36 10` | `40 CD 25 0A 1A E9 36 10` |
| 0x80080044 | LIBC `A63.OBJ` (`puts`) | `50 73 01 0A 1A D1 36 10` | `40 CD 05 0A 1A D1 36 10` |

LIBGTE's and LIBC's have 3.6's dates with a newer header; LIBAPI's is a
newer build altogether.  `tools/libmatch.py` masks a stamp's 8 bytes and
reports them; the evidence for those objects says "(stamp masked)".

## How

The references are [lab313ru/psx_psyq_signatures](https://github.com/lab313ru/psx_psyq_signatures),
pinned by `tools/get_psyq_sigs.sh` (into `tools/psyq_sigs/`, ignored by
git: they come from Sony's libraries, which aren't in this repository).
For every object of every library of Psy-Q 2.6 to 4.7 there is its `.text`
as bytes, with the bytes a relocation fills in masked, and the offsets of
the symbols it defines.  `tools/libmatch.py <v>` prints a report:

- Every release's signatures are tried at every word of `.text`; an object
  matches where every unmasked byte is the executable's.  The releases
  whose signature matches are the evidence.
- The libraries' region starts at the first object of 0x100 bytes or more
  that matches exactly once in all of `.text`, and grows back over what
  abuts it.  Matches before it are not taken: they are short ones in the
  game's code (LIBSND's 16-byte `VM_VIB.OBJ` matches in a dozen places;
  `__udivdi3`'s 32 bytes match the game's own 64-bit division at
  0x8001E688 (us), whose helper isn't LIBSN's).
- Longest first, a match is placed if it overlaps nothing placed and its
  signature matches nowhere else in the region that isn't already
  explained by a longer object, until nothing more is placed.  The BIOS
  call stubs (A0/B0/C0 tables: 16 bytes each, the call number unmasked)
  are unique; a one-call wrapper isn't.
- Objects with the same bytes are one match with several candidates.
  Where some candidates are the main release's (3.6.11), the others are
  dropped.  Where the remaining candidates define the same names at the
  same offsets, the names are proven (`C112.OBJ` is in both LIBAPI and
  LIBCARD); where they don't, nothing is named.
- A name two objects define (a static function) is given to the one that
  is called from outside its object, if exactly one is (`memcpy`,
  `memset`: LIBC's stubs, not LIBCD's and LIBGPU's static copies); else to
  none (`memclr`, static in three LIBETC objects).

Only the symbols the signatures name are named; their generic labels
(`loc_*`, `text_*`) are not.  The names are `type:func`: splat makes each
a function, including the many no code calls (LIBGPU's `SetTile`, ...),
which splat had merged into the function before them.

## What matched

Identical for us and eu:

| library | objects | bytes | names |
| --- | ---: | ---: | ---: |
| LIBAPI | 37 (+1 shared with LIBCARD) | 0x740 | 53 |
| LIBC | 13 | 0xE0 | 13 |
| LIBCARD | 13 | 0x668 | 17 |
| LIBCD | 16 | 0x4144 | 66 |
| LIBETC | 6 | 0xD8C | 28 |
| LIBGPU | 4 | 0x51C0 | 107 |
| LIBGTE | 10 | 0x760 | 10 |
| LIBPRESS | 2 | 0xAF8 | 19 |
| LIBSND | 43 | 0x5564 | 71 |
| LIBSPU | 15 | 0x1B8C | 30 |
| ambiguous | 4 | 0xD0 | 0 |
| **total** | **164** | **0x13330** | **414** |

(`InitHeap`, LIBAPI's `C57.OBJ`, was named by hand from crt0 already; the
match agrees, and the generated part doesn't repeat it: 413 names below
the marker.)  No LIBGS, LIBSN, LIBMATH, LIBPAD or LIBMCRD object matches
anywhere but among the ambiguous candidates: the game uses LIBAPI's pad
functions and LIBCARD.

## What didn't

- **Ambiguous** (placed, not named; both listed in `lib_objects`):
  - 0x80071CC8 (us): LIBSND `SSINIT_C.OBJ` (`SsInit`) or `SSINIT_H.OBJ`
    (`SsInitHot`), the same code;
  - 0x80071CF8: LIBSPU `S_I.OBJ` (`SpuInit`) or LIBSND `UT_ROFF.OBJ`;
  - 0x80072BB4: a one-call wrapper, five candidates (LIBSND `SSNOFF.OBJ`,
    `SSQUIT.OBJ`, LIBSN's `_OP_VNEW`/`_OP_VDEL`, LIBGS `GS_106.OBJ`);
  - 0x80078CCC: LIBSPU `S_R.OBJ` (`SpuRead`) or `S_W.OBJ` (`SpuWrite`).
  The signatures carry no relocation targets, so what the code calls
  can't tell them apart.
- **Unexplained**, two ranges in the region (`?` in `lib_objects`):
  - 0x8007987C-0x80079908 (us), 0x8C bytes: one function, called by the
    game, that compares its argument with a string (`strncmp`) and calls
    B0 0x41 (`format`) or `_card_format`: LIBCARD's, of a build the set
    doesn't have.
  - 0x80085084-0x800850EC, 0x68 bytes, the last code: called by LIBCARD's
    `StopCARD`, it copies a patch into the BIOS's B0 table (`B0 0x56`,
    `FlushCache`) between `EnterCriticalSection` and
    `ExitCriticalSection`: another LIBCARD patch object of that build.
- **Data**: the signatures have no data and no relocation targets, so the
  libraries' variables (and `.rdata` strings, jump tables) aren't named.
  They list some objects' common (`xbss`) symbols by name and size (e.g.
  LIBETC `PAD.OBJ`'s `PadIdentifier`), but not where they are, so those
  aren't named either.  Naming them needs Psy-Q 3.6's `.LIB` files, whose
  objects carry the relocations (an object parser, as in pcsx-redux's
  psyq-obj-parser); not found online for this release.

## lib_objects.&lt;v&gt;.txt

One library object per line, in address order, comments `#`:

    start end library object releases

- `start`, `end`: the object's `.text`, end exclusive, `0x%08X`.
- `library`, `object`: e.g. `LIBSPU.LIB S_INI.OBJ`.  Where the match has
  several candidates, both are `|`-separated lists of the same length, the
  i-th library going with the i-th object.  `? ?` for a range of the
  region no signature explains.
- `releases`: the Psy-Q releases whose signature matches (`3.6.11`, `3.7`,
  ...), `,`-separated; `-` for `?`.

The lines cover the region from its start to the end of `.text` without a
hole: each `start` is the previous `end`.  An object's `.rdata`, `.data`
and `.bss` aren't known (above).

`tools/objects.py` makes each line an object of the split (docs/LAYOUT.md,
"Objects"): `libspu/s_ini` for one candidate, named by its offset for
several or `?`; their `.rdata`, `.data`, `.sbss` and `.bss` are cut where
data only one object's code uses shows it, the rest stays in larger pieces.
