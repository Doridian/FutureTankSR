# The GTE

(To be merged into docs/PORT.md as its section "The GTE".)

The PlayStation's geometry coprocessor (the GTE, coprocessor 2), the
game's GTE macros and the parts of Psy-Q's LIBGTE the game links, in C,
bit-exact: the game's simulation goes through them (positions, angles,
distances, culling), so the port computes what the PlayStation computes.

| File | What |
|---|---|
| `gte.h`, `gte.c` | the GTE: a `PsxGte` (all data and control registers), its commands and register reads/writes |
| `gte_macros.h`, `gte_macros.c` | `include/psyq/gte.h`'s macros as `port_gte_*` functions over the port's one GTE |
| `libgte_port.h`, `libgte.c` | LIBGTE's functions (`include/psyq/libgte.h`), and loading ratan2's table |
| `CMakeLists.txt` | the static library `psx_gte` |

The checks are tools-side: `make gte-check` (below).

## The GTE (`gte.h`)

```c
void psx_gte_reset(PsxGte *g);
uint32_t psx_gte_read_data(const PsxGte *g, unsigned reg);   /* mfc2, swc2 */
void psx_gte_write_data(PsxGte *g, unsigned reg, uint32_t v); /* mtc2, lwc2 */
uint32_t psx_gte_read_ctrl(const PsxGte *g, unsigned reg);   /* cfc2 */
void psx_gte_write_ctrl(PsxGte *g, unsigned reg, uint32_t v); /* ctc2 */
void psx_gte_op(PsxGte *g, uint32_t cmd);                     /* a cop2 command word */
uint32_t psx_gte_divide(uint16_t h, uint16_t sz, int *overflow);
```

Our own code, from the GTE's documented behaviour (psx-spx, "Geometry
Transformation Engine"); no state outside the `PsxGte`, no floating point,
nothing host-dependent (left shifts unsigned, right shifts of negative
values arithmetic, as every compiler the port supports does them).

- Every command: RTPS, RTPT, NCLIP, OP, DPCS, INTPL, MVMVA, NCDS, CDP,
  NCDT, NCCS, CC, NCS, NCT, SQR, DCPL, DPCT, AVSZ3, AVSZ4, GPF, GPL, NCCT,
  with their sf, lm, mx, v and cv fields.
- The arithmetic as the hardware does it: MAC1-MAC3 sums 44 bits wide,
  checked and wrapped after every addition (FLAG 30-25), shifted by sf*12,
  kept as 32 bits; MAC0 checked against 32 bits (FLAG 16/15); IR1-IR3
  saturated with or without lm (24-22), the colour FIFO (21-19), SZ3 and
  OTZ (18), SX2/SY2 (14/13), IR0 to 0..0x1000 (12), the divide's overflow
  (17); FLAG 31 the OR of 30-23 and 18-13.
- The quirks: RTPS/RTPT's IR3 flag taken from MAC3 >> 12 whatever sf, and
  without lm; SZ3 from the sum >> 12; MVMVA's cv=2 (the far colour: the
  first column's product only sets flags) and mx=3 (no matrix: -R*16, R*16,
  IR0; R13 x3; R22 x3); DPCT working through the colour FIFO; AVSZ's OTZ
  saturated in the overflow's direction when MAC0 overflows.
- The UNR divider: psx-spx's algorithm, its reciprocal table computed
  (`max(0, (0x40000 / (i + 0x100) + 1) / 2 - 0x101)`, equal to the
  hardware's ROM: checked against PCSX's copy of it, below).
- The registers as the CPU sees them: 16-bit registers read sign- or
  zero-extended as the hardware does (VZ, IR, the matrices' last
  elements, H, DQA, ZSF3/4 signed; OTZ, SZ unsigned), H unsigned in use
  but read back sign-extended, SXYP (r15) pushing the screen FIFO when
  written and reading as SXY2, IRGB (r28) writing IR1-IR3 as 5:5:5 and
  IRGB/ORGB reading them back saturated, LZCS (r30) setting LZCR,
  ORGB/LZCR read-only, r23 keeping what is written, FLAG's bits 0-11
  zero and bit 31 computed on a write.
- Where psx-spx says nothing we follow Mednafen's GTE, whose behaviour
  was tested on the hardware: opcode 0x00 runs as RTPS and 0x1A as DCPL,
  any other unknown opcode only clears FLAG.  The game issues none of
  these.

## The macros (`gte_macros.h`)

One function per macro of `include/psyq/gte.h`, named
`port_gte_<macro without gte_>`, same arguments, doing what the macro's
instructions do through the GTE's register reads and writes (so every
register quirk applies):

```
port_gte_SetRotMatrix(const MATRIX *)   port_gte_SetTransMatrix(const MATRIX *)
port_gte_SetLightMatrix(const MATRIX *) port_gte_ldtr_v(const void *)
port_gte_ldfc_sv(const void *)          port_gte_sttr(void *)
port_gte_ldv0(const void *)             port_gte_ldv3(const void *, const void *, const void *)
port_gte_ldlv0(const void *)            port_gte_ldclmv(const void *)
port_gte_ldsv_s(const void *)           port_gte_lddp(int32_t)
port_gte_rtps() port_gte_rtpt() port_gte_nclip() port_gte_avsz3() port_gte_avsz4()
port_gte_intpl() port_gte_rtv0() port_gte_rtv0tr() port_gte_rtir() port_gte_llv0()
port_gte_llv0tr()
port_gte_stclmv(void *) port_gte_stsv(void *) port_gte_stlvl(void *) port_gte_stlvnl(void *)
port_gte_stsxy(void *)  port_gte_stsz(void *) port_gte_stsxy3(void *, void *, void *)
port_gte_stopz(void *)  port_gte_stotz(void *)
port_gte_stsxy3_g4(void *)  port_gte_stsxy3_gt4(void *) port_gte_stsxy3_gt3(void *)
port_gte_stsxy3_ft3(void *) port_gte_stsxy3_ft4(void *) port_gte_stsxy3_f4(void *)
PsxGte *port_gte(void);   /* the port's GTE */
```

The macros take addresses of whatever the game keeps there (a VECTOR, a
MATRIX's `t`, an SVECTOR, a primitive's corner...), so the functions take
`void *` and read and write as the macro's loads and stores do: words as
the host's `s32`, halfwords as `s16`, at the macro's offsets; the
`stsxy3_*` by the corners' offsets in the libgpu.h type each is named
after (`offsetof`, so they follow if the port's primitives change).  A
screen position (SXY) is stored as two halfwords, x first: right for a
DVECTOR or a primitive's corner on any host; a game variable that keeps
one as an `s32` sees its halves in the PlayStation's order only on a
little-endian host.

`include/psyq/gte.h`'s TARGET_PC branch maps each macro to its function:

```c
#include "gte_macros.h"
#define gte_SetRotMatrix(r0) port_gte_SetRotMatrix(r0)
#define gte_ldv3(r0, r1, r2) port_gte_ldv3(r0, r1, r2)
#define gte_rtps() port_gte_rtps()
/* ... one line per macro, every one of them */
```

With exactly that (all 38), every file of `src/` that uses the GTE
compiles for the host with no diagnostic from them (gcc -Wall).  A macro
added to gte.h needs its function here: `gte_macros_check` fails until
both lists are the same.

## LIBGTE (`libgte.c`, `libgte_port.h`)

What the game links of the library (`lib_objects.<v>.txt`): `InitGeom`
(MSC00, with PATCHGTE's `_patch_gte`, a patch of the kernel's exception
handler: nothing to do in the port), `SquareRoot0` (MSC01),
`SetBackColor`, `SetGeomOffset`, `SetGeomScreen` (REG10/12/13),
`RotAverageNclip3`/`4` (CMB_06/07), `RotMatrix` (FGO_01), `ratan2` (RATAN),
declared by `include/psyq/libgte.h` and driving the port's GTE.  Written
from the library's asm, they give what it gives, the GTE flags included.

Their tables, the library's data in the executable:

- SquareRoot0's: 192 halfwords, `floor(4096 * sqrt(i / 64))` for i =
  64..255 (an integer square root): computed.
- RotMatrix's `rcossin_tbl`: 4096 (sin, cos) pairs, 4096 = 1.0; the first
  quarter of the sine `round(4096 * sin(2 pi i / 4096))` (no value is
  within 1/2000 of a half, so any libm gives the same), the second quarter
  the first's mirror one place off (`sin[1024 + k] = sin[1023 - k]`, as
  Sony's is), the second half the first's negation, the cosine the sine a
  quarter on: computed.
- ratan2's: 1025 halfwords of `2048 / pi * atan(i / 1024)`, rounded in a
  way we could not reproduce (not to nearest, up or down, nor at an offset
  index; 14 to 318 entries off for each rule tried).  So it is loaded from
  the player's executable at run time: `port_libgte_load_tables(exe,
  size)` finds it right after `rcossin_tbl` (the computed table, matched
  byte for byte, which also proves the computation), as the library lays
  them out, in us's and eu's alike.  Until it is loaded ratan2 uses an
  approximation (`port_libgte_tables_exact()` says which), not
  bit-exact.  Nothing of the executable is committed.

Where the library's result is no value of its own, the port gives a
defined one:

- `SquareRoot0` of a negative number (other than -1, which gives 0): the
  library indexes before its table, into other libraries' variables
  (libgpu's, libetc's); the port returns 0.  The game passes sums of
  squares, negative only when they overflow.
- `ratan2(0, INT32_MIN)`, `ratan2(INT32_MIN, 0)`: the library divides by
  zero (`break 7`, an exception); the port takes the quotient as 0.

## Checks (`make gte-check`)

`make gte-oracle-check` needs no disc and is part of `make selftest`;
`make gte-check` runs it and the libgte check.

**The GTE against two emulators'** (`tools/src/gte_oracle.c`;
`GTE_CASES`, default 1000000).  Their source is fetched by
`tools/get_gte_oracles.sh` (sha256-pinned tarballs, into
`build/tools/gte_oracles/`), compiled into the test only, never into the
port:

- Mednafen 1.32.1's GTE (`src/psx/gte.cpp`, its standalone
  `PSXDEV_GTE_TESTING` mode; its behaviour was checked against the
  hardware): every register and FLAG equal after every command, on any
  command word (all 64 opcodes, every sf/mx/v/cv/lm, junk in the unused
  bits) and any registers (random, edge values, game-like values);
  2,000,000 commands by default, none differ, and every FLAG bit 12-31 is
  set thousands of times (the test fails if one is set fewer than 100
  times).
- PCSX-ReARMed r26l's (`libpcsxcore/gte.c`): equal on the commands the
  game issues and Psy-Q's standard forms of NCS, NCCS, NCCT, CC, SQR, OP,
  GPF, GPL (sf=1) and DPCS, with the control vectors and MAC1-MAC3 below
  2^30 and ZSF3/ZSF4 small enough that AVSZ can't overflow (1,000,000
  commands by default, none differ); outside that domain it is known to
  differ from the hardware (next list), and the test counts those runs per
  opcode without failing.
- The divider alone against both, for every SZ3 and 48 H each
  (3,145,728), none differ (and once, all 2^32 pairs of H and SZ3: none
  differ).
- Every case writes all 64 registers in a random order through each
  GTE's own writes, compares all 64 reads, runs one to three commands and
  compares all 64 reads after each.

**PCSX's differences** from the hardware (from its gte.c against psx-spx;
the port follows the hardware, as Mednafen does):

- MAC1-MAC3 overflow is checked on the final, shifted sum against 32 bits,
  not after each addition against 44 bits (so with sf=0 it flags sums
  between 2^31 and 2^43), positive overflow doesn't set FLAG 31, and some
  commands skip the check.
- RTPS/RTPT ignore sf and lm.
- MVMVA: no cv=2 bug, and mx=3 is a zero matrix.
- The light stages of NCS/NCT/NCCS/NCCT/NCDS/NCDT force lm=1; NCT and
  NCDT saturate IR (and flag it) only after the last vector.
- NCDS/NCDT/CDP/DCPL round the depth cue's terms separately
  (`FC - (R*IR >> 8)`) and DPCS, DPCT, CDP, NCD* shift by 12 whatever sf;
  DPCT flags all three components' saturation as IR1's; GPF, GPL, DPCS
  and DPCT ignore lm, CC, NCCS and NCCT force it.
- AVSZ3/AVSZ4 take OTZ from MAC0's low 32 bits when MAC0 overflows.
- Unknown opcodes leave FLAG as it was (and 0x00/0x1A do nothing).

**The macros against gte.h's** (`tools/src/gte_macros_check.c`):
`tools/gte_macros_asm.py` assembles every macro of gte.h's PlayStation
branch on its own (`mips-linux-gnu-as`); each runs in an R3000A
interpreter (`tools/src/r3000_gte.h`, branch and load delays, the port's
GTE as its coprocessor 2) and its `port_gte_*` function on the host, from
the same registers and the same argument bytes: 20,000 cases per macro,
the bytes and all 64 registers equal.  The primitives' corners are
compared by field: the port's primitives start with a host tag (OTTag,
16 bytes on LP64), so the asm's buffer must hold SXY0-SXY2 at the
PlayStation's corners and nothing else changed, the host's struct the
same values in x0/y0..x2/y2 and nothing else changed.  Assumes a
little-endian host.

**LIBGTE against Psy-Q's asm** (`tools/src/equiv_libgte.c`, needs the
extracted executable; `equiv_libgte EXE symbol_addrs.<v>.txt`): the
library's functions in the player's executable, run in the interpreter
with the whole executable loaded (the library reads its own tables),
against the port's on the same inputs and GTE registers: InitGeom 1,000,
SetBackColor/SetGeomOffset/SetGeomScreen 100,000, SquareRoot0 3,048,792
(0..2^20 whole, every power of two and its neighbours, random), RotMatrix
696,608 (every angle on each axis), ratan2 3,438,114 (-600..600 squared
whole, edges, random), RotAverageNclip3 and 4 300,000 each; return values,
stores and all 64 GTE registers equal, for us and eu.

## For the port's build

- `add_subdirectory(gte)` and link `psx_gte` (it needs `include/` for
  `common.h`, `psyq/libgte.h`, `psyq/libgpu.h`, and `libm`).
- `include/psyq/gte.h`'s TARGET_PC branch: the mapping above.
- LIBGTE's functions are here: the port's other Psy-Q stand-ins don't
  define them.
- At start, before the game runs: read the executable from the player's
  disc (SCUS_949.02 / SCES_010.23) and call `port_libgte_load_tables()`;
  without it ratan2 is not exact.

## The watcher (`gte_watch.h`)

`port_gtewatch_set(&w)` gives the host an observer of the GTE (NULL, the
default, turns it off, and then nothing is called): `load(slot, src)`
where a vector register was loaded from (`gte_ldv0`, `gte_ldv3`'s three;
NULL for a load from registers or the stack's copies), `rtp(gte, n)` before
each RTPS (n 1) or RTPT (n 3) with the GTE's state (its inputs, the
rotation, translation and projection), and `store(dst, reg)` for each
SXY stored to memory.  The macros and LIBGTE's `RotAverageNclip3/4` call
it; it only looks, so the results are what they were (`make gte-check`
unchanged).  `--interpolate` (port/host/interp.c) uses it to know each
vertex's camera-space position, name and primitive.

`port_gtewatch_set` installs one watcher; `port_gtewatch_add` adds
another beside it (up to 4, called in the order added), so `--interpolate`
and the precise path watch at once.

## The precise path

`gte_precise.c` projects a vertex again in floating point
(`psx_gte_project`: the rotation, translation, H and offsets, divided by
the depth itself rather than through the UNR table), with `ok` 0 where
the GTE saturates, clamps or overflows its divide, and keeps the screen
FIFO's three (`psx_gte_precise_rtp` before each RTPS/RTPT).
`psx_gte_precise_sxy` gives the projection an SXY register holds, if it
agrees with the integer.  It never touches the GTE: the bit-exact path
stays what the simulation sees.  port/host/precise.c (docs/PORT.md, "The
precise GTE path") is its user.
