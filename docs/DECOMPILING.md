# Decompiling

How the C is written and checked.  Nothing is decompiled yet
(docs/ROADMAP.md, phase 4); this file starts with what that needs.

## Names

`symbol_addrs.<v>.txt` has every name, with its evidence on the line above
it.  Names given by hand (crt0's `__SN_ENTRY_POINT`, `InitHeap`, `main`)
are above the marker line; below it, Psy-Q's library names are generated
by `tools/gen_symbols.py` (docs/LIBRARIES.md) and edits there are lost.
Everything else keeps its address name (`func_8001D790`, `D_801F8860`).

## The compiler

Chantemar's code was built with **Psy-Q's GCC 2.7.2 (cc1psx) at `-O2
-G8`**, assembled by Psy-Q's ASPSX, which maspsx reproduces as
**`--aspsx-version=2.56 --expand-div -G8`** (any of 2.56 to 2.81 gives the
same bytes so far).  The Makefile has it as `CC1`, `CFLAGS`, `MASPSX`,
`MASPSX_FLAGS` (and `CPP`: cc1 wants preprocessed C).  No C is built into
the executable yet.

    cpp -P -undef -nostdinc f.c | tools/gcc/2.7.2/cc1 -quiet -O2 -G8 -o - \
      | .env/bin/python3 tools/maspsx/maspsx.py --aspsx-version=2.56 --expand-div -G8 \
      | mips-linux-gnu-as -EL -march=r3000 -mtune=r3000 -no-pad-sections -G0

### The evidence

Thirteen of the game's functions (us), written in C and compiled with each
candidate; a function matches when every word is the original's, the
fields a relocation fills masked.  The C and the comparison are kept in
`scratch/compiler/` of the main checkout (`cmp.py`, `game.c`, `inline.c`,
`sweep.sh`): leaves and simple callers, with struct fields, `$gp` and
non-`$gp` globals, a multiply, two loops, calls in a loop:

    func_80012C20 func_80014254 func_800141DC func_800176E4 func_800183C0
    func_800183EC func_8001D790 func_8001F7DC func_80023348 func_80071A0C
    func_80071AA8 func_80071B38 func_80071C30

| toolchain | match |
| --- | ---: |
| **GCC 2.7.2 -O2 -G8, ASPSX 2.56** | **13/13** |
| GCC 2.6.3 -O2 | 12/13: `func_80023348`'s two multiplies scheduled and allocated differently, either operand order |
| GCC 2.8.1 -O2 | 4/13: different register allocation and delay slots |
| GCC 2.7.2 -O1 | 5/13 |
| GCC 2.7.2 -O3 | 12/13: inlines `func_80071A0C` into `func_80071AA8`, its caller right after it, which the original calls |
| GCC 2.7.2 -O2 -G0 | 12/13: `func_8001F7DC`'s global isn't `$gp`-relative |
| GCC 2.7.2 -O2 -G4 | 13/13 (below) |
| ASPSX 2.21, 2.34 | 11/13: `li` of a small constant is `ori`, the original's `addiu` |
| ASPSX 2.56, 2.67, 2.79, 2.81 | 13/13 |

- **-G8 over -G4**: no test function tells them apart, so `-G8` stays on
  the strength of the hint that the last object reached through `$gp`,
  `D_801F8AF0` (us, at `$gp`+0x5E0), is followed by nothing for 8 bytes;
  if it is an 8-byte object, `-G4` wouldn't have made it small data.  A
  function that settles it is welcome.
- **ASPSX**: 2.50 or later (`li` via `addiu`).  The versions maspsx tells
  apart after that differ in `sltu` with a negative constant (none in the
  game), `$gp` for `symbol+offset` of a `.comm` (none found) and `la` via
  `$gp` (2.81+): `func_80012D50` takes `D_801F8514`'s address with
  `lui`/`addiu` while `func_800130C8`, probably in the same file, reaches
  it through `$gp`, which points below 2.81.  2.56 is the oldest that
  matches; revisit when a function separates them.
- **`--expand-div`**: `func_800182AC`'s two divisions carry ASPSX's checks
  (`break 7` for zero, `break 6` for overflow).  Its C (`scratch/compiler/
  div.c`) matches everywhere but the order of its first five loads; without
  `--expand-div` none of the divisions does.
- **Globals and `$gp`**: maspsx makes an access `$gp`-relative only for a
  symbol the file defines in `.sdata`/`.sbss` or declares as a tentative
  definition (`.comm`), not for an `extern`.  The game has both kinds:
  `func_8001F7DC` reaches `D_801F8860` through `$gp` (it was `int
  D_801F8860;`, a tentative definition, in that file), `func_800141DC`
  reaches `D_801F8538`, in `.sdata`, through `lui` (an `extern`).  The
  C has to say which.

The libraries are Psy-Q 3.6's (docs/LIBRARIES.md), matched as bytes; they
stay assembled, so their compiler isn't needed.
