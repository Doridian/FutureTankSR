# Decompiling

How the C is written and checked (docs/ROADMAP.md, phase 4).  The C is in
`src/<object>.c`, one file per object of `objects.us.txt` (the game's
objects, named by us's image offset, the same in every version); C for
`48A24` (the CD file loader) and `53738` (a timing meter) matches in both
versions and shows each step below.

## The pipeline

- **An object is C when `src/<object>.c` exists.**  `tools/layout.py`
  then makes its text a `c` subsegment of `sr.<v>.yaml`; splat writes no
  `asm/<object>.s` but one `asm/nonmatchings/<object>/<function>.s` per
  function the file still has as `INCLUDE_ASM("asm/nonmatchings/<object>",
  <function>);` (include/common.h; the asm goes in through maspsx's
  `__maspsx_include_asm_hack_`, since GCC 2.7.2 puts top-level asm before
  everything).  `tools/c_stub.py <object>` writes the file with every
  function `INCLUDE_ASM`: it builds and matches as it is, and is where an
  object starts.
- **The rule** (Makefile): `cpp -P -undef -nostdinc -I include -I src
  -DVERSION_<V>=1 | cc1 -quiet -G8 -O2 | maspsx --aspsx-version=2.56
  --expand-div -G8 --use-comm-section --macro-inc | as`.  A file that
  needs other flags gets a target-specific line (`$(OBJ_DIR)/src/X.c.o:
  OPT_FLAGS := -O1`); none does yet.  `tools/cc.sh` is the same pipeline
  as one command (the permuter's compiler).
- **Data** stays in `asm/data/` until the C defines it, then
  `data_split.txt` places the C's (below, "Data").
- **The link**: `tools/data_split.py <v> --prelink` checks every C object
  against `data_split.txt` and writes the link's list of undefined symbols
  without what the C defines; a reference from asm into the middle of C
  data (`D_801DF9CE`, a field of `D_801DF9C4`) becomes relative to the C's
  symbol (`D_801DF9CE = D_801DF9C4 + 0xA;`), so it moves with it.
- **eu** builds from the same C: `vermap.eu.txt` (`tools/vermap.py`) names
  eu's functions and data with us's names at eu's addresses, from the
  alignment `tools/objects.py` already makes (same object, same function
  order; a function whose code differs is still mapped, and `--functions`
  says which); eu's own symbols that have no us counterpart are
  `<name>_eu` (`func_800584E0_eu`).  Differences are `#if VERSION_EU`.

## The loop

One object at a time, leaves first (the objects that call least of the
others; `tools/objects.py --explain` and the call graph).  For object `X`
(us extracted, `make clean && make VERSION=us extract` first):

1. **Claim it.**  `tools/c_stub.py X`, then `tools/layout.py us && make
   VERSION=us extract && make VERSION=us`: still matching, now with
   `asm/nonmatchings/X/*.s`.  Write `include/X.h` with the prototypes of
   X's functions, in address order, as they become known (other objects
   include it; one header per object keeps parallel work out of each
   other's files).
2. **Draft a function.**  `tools/m2c.sh <function>` (m2c with every header
   of `include/` as context; `--valid-syntax`, `--globals=none` help).
   Type it: Psy-Q's calls from `include/psyq/` (our declarations of the
   documented API), the game's structs from `include/game/` or the owner's
   `include/<object>.h`; no byte offsets, no `void *` for an object.
3. **Replace its `INCLUDE_ASM`** with the C, `make VERSION=us`, and
   `tools/fdiff.py <function>` (the original's words against the build's;
   relocated fields masked; `-a` shows the bytes).  Iterate on the C
   until it says OK.  `tools/permute.sh <function> [draft.c]` sets up the
   permuter when the difference is register allocation or scheduling:
   `nice -n 10 .env/bin/python3 tools/decomp-permuter/permuter.py -j8
   permuter/nonmatchings/<function>`; read what it finds for the idea, not
   the code (it finds `x++; x--;` too).
4. **Data.**  When X's functions are C, its data is next: define it in
   the C (typed, in the original's order, `tools/data_c.py` for a first
   initializer), `tools/data_split.py us --add X` for the
   `data_split.txt` lines, then `tools/layout.py us && tools/layout.py eu`,
   extract and build (below).
5. **eu.**  `make clean && make VERSION=eu extract && make VERSION=eu`;
   `tools/vermap.py --functions X` lists X's functions eu changed; fix
   them with `#if VERSION_EU` and `tools/fdiff.py` (eu extracted).
6. **Near misses** that resist stay `INCLUDE_ASM` with their C beside them
   (below), so the build keeps matching.
7. **Check and commit**: both versions from `make clean` (extract, build,
   `find-abs`, `layout-check`, `nonmatching-check`), `make SHIFT=1` and
   `shift-check` after data moved, `make selftest`; `make progress`.

## Data

Each C object's `.rodata`, `.data`, `.sdata`, `.sbss` and `.bss` is placed
by a line of `data_split.txt`:

    # object  section  size    us          eu
    53738     data     0x220   0x801DF804  0x801DFD18

The size is the compiler's (`tools/data_split.py` fails the link when it
isn't; `us=..,eu=..` where the versions' C differs, `-` for none); the
addresses are where the data starts in each version (`--add` reads them
from the C's first symbol and `vermap.eu.txt`).  `tools/layout.py` cuts
the asm's data pieces there, so the rest stays asm around it.  A C object
may have data only where `data_split.txt` places it: anything else fails
the link's check.

- Globals in `.data` need an initializer (`= { 0 }`), or GCC makes them
  commons (`.comm`, with `--use-comm-section`): a common is not the
  object's, and goes where the libraries' bss is.  Define them in the
  original's order: GCC 2.7.2 emits them in definition order.
- Data the C only uses stays `extern` (in the owner's header) until the
  owner is C.
- `$gp`: maspsx makes an access `$gp`-relative only for a symbol the file
  defines in `.sdata`/`.sbss` or declares as a common; an `extern` gets
  `lui`/`addiu` (48A24's `D_801F88F0`, in `.sdata`, is reached that way:
  the file declares it `extern`).

## Headers

- `include/common.h`: the types (`s32`, `u8`, ...), `INCLUDE_ASM`,
  `SIZE_CHECK`, `ARRAY_COUNT`, the version macros.
- `include/psyq/`: Psy-Q's libraries as we declare them (`libcd.h`,
  `libgpu.h`, `libapi.h`, ...), from the documented API, not Sony's
  headers: add what a function needs, with Sony's names and types.
- `include/<object>.h`: what object X exports (prototypes, its globals as
  `extern`, structs only it owns), in address order.
- `include/game/<topic>.h`: structs and globals shared by several objects
  (`heap.h`: the arena `D_8010304C`).
- A struct whose meaning isn't known is `UnkStruct_<address>` (the
  address of a global of the type, or of the function that shows it best),
  its fields `unkXX` by offset, each with a comment when something is
  known; `SIZE_CHECK(type, size)` after it.  `tools/structs.py --check`
  (in `make layout-check`) fails on a struct defined twice, one in
  `include/` without a `SIZE_CHECK`, or headers that don't compile
  together.

## Near misses

A function that doesn't match yet keeps its C next to its asm:

    #ifdef NON_MATCHING
    /* 4 differing words (us 4, eu 4): the wrap's constant folded */
    void func_80063344(s32 slot) { ... }
    #else
    INCLUDE_ASM("asm/nonmatchings/53738", func_80063344);
    #endif

`tools/nonmatching.py` (`make nonmatching-check`) compiles every such file
with `-DNON_MATCHING` and fails when a function differs in more words than
its comment records for the version.

## Fakes

When a near miss only matches with C nobody would have written (a dead
statement such as `if (x) {}` or `x = x;`, a variable used once just to
move a register, a missing `return`, a statement order that makes no
sense), it may go in as a match for now, with the oddity marked where it
is:

    /* fake: <what it does and why only it matches> */

Fuse64 does the same.  `make progress` counts the markers per object;
they are burned down later as each one is understood (a natural spelling
found, or the original's shape explained), like Fuse64's.  A fake never
changes behaviour on PC: when it would (a missing `return`, an
uninitialised read), the port's correct code goes beside it under
`#ifdef TARGET_PC`.  Prefer a natural spelling when one is found; a fake
that only lowers a near miss's count, without matching, isn't worth it.

An asm alias for the same variable is an accepted fake, for code the
original reaches differently from the rest of its file: 4B16C's
func_80060624 declares `extern s32 count[] __asm__("D_801F8A2C+0");` in
its block, so GNU as (not maspsx) expands it with `lui` where the file
otherwise uses `$gp`, with the plain assignment under `#ifdef TARGET_PC`.
It names the same variable, so it isn't an extern standing in for a field.

## Handwritten code

`53BF0` is handwritten asm (docs/LAYOUT.md, "Handwritten code"): GCC
can't match it, and the PlayStation build keeps `asm/53BF0.s`.  The port
gets C for it all the same, in `src/53BF0.c`, the whole file under
`#ifdef TARGET_PC`; its prototypes are `include/53BF0.h`'s, as for any
object.  `tools/layout.py` (`PORT_ONLY_C`) doesn't count such a file as
the object's C, so splat, the link and `tools/data_split.py` never see it.

Nothing matches against a sha1 there, so the C is checked against the asm
instead: `make VERSION=<v> port-equiv-check` builds
`tools/src/equiv_53BF0.c` with the host's compiler (UBSan, trapping) and
`src/53BF0.c`, loads the version's original executable from
`assets/disc/files/` (so it isn't in `make selftest`: it skips without an
extracted tree), runs 53BF0 in a small R3000A interpreter (only the
instructions 53BF0 has, with both delay slots and add/sub's overflow
traps), and compares each case's results with the C's: about 6.9 million
cases, random and the edges (every distance for 48 fogs, every root from
-0x20000 to 0x20000 and around each square, lists of every kind up to 700
entries, equal keys among them), and every instruction of the object must
have run.  The C reproduces the asm's quirks rather than fixing them: the
quicksort's saved word keeps 8 bits of each end, so a list of 256 entries
or more comes back partly unsorted, as on the PlayStation;
func_800634AC's root is of 2b² (a² is dropped).  Its stack switch
(func_800633F0, onto the scratchpad, for speed) is a plain call in the
port: nothing yields, reads the stack or checks its depth (the two stack
gauges, func_8006369C and func_800636C4, have no caller).

## Pitfalls

- **Inline functions.**  `func_800584B8` matched only once the heap
  arithmetic was three `static inline` functions taking the heap's
  address: GCC 2.7.2 keeps an inlined function's pointer parameter in a
  register of its own, which decides where `&D_8010304C` is computed and
  which loads are shared.  When a load is shared (or not) where it
  shouldn't be, try a small inline function.
- **Statement order is register order.**  Loop variables (`i * 8 + 30`)
  become induction variables in the order the loop first uses them, and
  a chain (`a = b = x`) or a temporary decides whether a value is copied
  before it's stepped; a `move` too many or too few is usually order.
- **Constants fold.**  `now - (start - 0x10000)` compiles to `(now +
  0x10000) - start`; the original kept `start - 0x10000` in a temporary.
- **Psy-Q macros are bitfields.**  `addPrim` is `setaddr(p, getaddr(ot)),
  setaddr(ot, p)` on `P_TAG`'s 24-bit `addr`: written with masks, the
  constants load in another order.
- **Unused locals take frame space.**  `func_80058284`'s frame has room
  for an 8-byte array it never uses (`u8 result[8]`); the frame size
  tells.
- **An initializer's literals come out backwards.**  Our GCC 2.7.2
  (decompals' `gcc-2.7.2-psx`) emits the strings of a table's
  initializer (`char *t[] = { "a", "b" }`) last to first (it defers them,
  on a stack); the game's tables have them first to last, in `.rodata`
  and `.sdata` alike (48EB4's movies, 49BA0's messages, 8E34's debug
  menu, 4B16C's), while Sony's libraries' (libcd's command names) are
  backwards.  g++ 2.7.2 emits them in order, but the game's code is C
  (`&&` as a value compiles otherwise in C++: 48A24, 4B16C).  So the C
  names each string (`static const char D_8001151C[] = "...";`, in
  order) and the table points at the names.  (`gcc-2.7.2-cdk`, Sony's
  build, may be the original's: not tried yet.)
- **`--use-comm-section` and `.comm`**: an uninitialised global is a
  common, not the object's data (above, "Data").
- **The assembler's dependencies**: `as --MD` names the `.include`d
  `asm/nonmatchings/*.s`; the Makefile adds empty rules for them, so a
  function that became C doesn't leave a stale dependency.
- **asm-differ** (`diff_settings.py`) needs the venv's Levenshtein, which
  may not load on NixOS (`libstdc++.so.6`); `tools/fdiff.py` needs nothing.

## Names

`symbol_addrs.<v>.txt` has every name, with its evidence on the line above
it.  Names given by hand (crt0's `__SN_ENTRY_POINT`, `InitHeap`, `main`)
are above the marker line; below it, Psy-Q's library names are generated
by `tools/gen_symbols.py` (docs/LIBRARIES.md) and edits there are lost.
Everything else keeps its address name (`func_8001D790`, `D_801F8860`),
us's address in every version (eu's through `vermap.eu.txt`).

## The compiler

Chantemar's code was built with **Psy-Q's GCC 2.7.2 (cc1psx) at `-O2
-G8`**, assembled by Psy-Q's ASPSX, which maspsx reproduces as
**`--aspsx-version=2.56 --expand-div -G8`** (any of 2.56 to 2.81 gives the
same bytes so far).  The Makefile has it as `CC1`, `CFLAGS`, `MASPSX`,
`MASPSX_FLAGS` (and `CPP`: cc1 wants preprocessed C), plus maspsx's
`--use-comm-section --macro-inc` for the build (above, "The pipeline").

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
