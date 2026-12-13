# port/spu: the SPU, libspu and libsnd

FutureTankSR's sound: the PlayStation's SPU in software (`spu.c`), and
over it the parts of Psy-Q's libspu and libsnd that Steel Reign uses
(`libspu.c`, `libsnd.c`), translated from the game's own copy of them so
the SPU is driven exactly as on the console.

| file | what |
|---|---|
| `spu.h`, `spu.c` | the SPU: registers, sound RAM, 24 voices, reverb, output at 44100 Hz (`psx_spu_core`, nothing of the game) |
| `libspu.c`, `libsnd.c` | the libraries the game calls (`psx_spu`, with the game's headers) |
| `libspu_port.h` | the host's side: attaching an SPU, rendering, libsnd's tick |
| `libspu_int.h` | what libspu.c and libsnd.c share |
| `tools/spu_replay.c` | an emulator's recording of the SPU's input, replayed into `spu.c` (`make spu-check`) |
| `tools/snd_replay.c` | the game's library calls from a recording, replayed through `libsnd.c` and `libspu.c` (`make snd-check`) |
| `tests/test_spu.c` | the disc-free tests (`make selftest`) |

## The SPU

`psxspu_tick()` runs the SPU for one sample (1/44100 s, 768 CPU cycles)
and gives its stereo output; `psxspu_render()` runs many. Everything the
hardware does on its own happens there, sample by sample, in the
hardware's order: per voice ADPCM decoding, interpolation, envelope,
capture, volume sweep, mixing (dry and into the reverb), then the pitch
counter (with pitch modulation from the voice before); key off and key on
at the sample's end; then CD audio, reverb, the main volume, noise.

```c
PsxSpu *psxspu_create(void);
void psxspu_destroy(PsxSpu *);
void psxspu_reset(PsxSpu *);
void psxspu_write(PsxSpu *, unsigned reg, uint16_t value); /* reg: offset from 0x1F801C00 */
uint16_t psxspu_read(PsxSpu *, unsigned reg);
void psxspu_dma_write(PsxSpu *, const uint16_t *data, size_t halfwords); /* at the transfer address */
void psxspu_dma_read(PsxSpu *, uint16_t *data, size_t halfwords);
void psxspu_tick(PsxSpu *, int16_t out[2]);
void psxspu_render(PsxSpu *, int16_t *out, size_t frames);
void psxspu_set_cd_input(PsxSpu *, PsxSpuCdInput fn, void *ctx);   /* CD-DA/XA, 44100 Hz stereo */
void psxspu_set_irq_callback(PsxSpu *, void (*fn)(void *), void *ctx);
void psxspu_set_interpolator(PsxSpu *, PsxSpuInterp fn, void *ctx); /* NULL: Gaussian */
int psxspu_set_hq(PsxSpu *, int on);                               /* "Better sound", below */
void psxspu_set_cd_input_hq(PsxSpu *, PsxSpuCdInputHq fn, void *ctx);
void psxspu_tick_hq(PsxSpu *, int16_t out[2], float hq[2]);
uint16_t *psxspu_ram(PsxSpu *);                                     /* 512 KiB, host-order halfwords */
```

What it models, and from where (none of it is Sony's code or data):

- **Sound RAM**, 512 KiB; DMA and I/O transfers at the transfer address
  (0x1A6), the IRQ address (0x1A4) checked on transfers, the voices'
  fetches and the capture writes (not yet on the reverb's accesses, which
  the hardware also checks; the game doesn't use the IRQ).
- **Voices**: ADPCM blocks with their loop flags (start, end, repeat),
  ENDX, the repeat address (0x0E, set by a block's loop-start flag or
  written), key on and off (0x188-0x18E) taking effect at the end of the
  sample, with the four samples' delay before a voice starts (Mednafen's
  model; the decoder runs ahead of the playback as the hardware's does).
- **Envelopes and sweeps**: ADSR and the volume sweeps on the counter
  model psx-spx and Mednafen describe (rate, step, exponential's slowing
  above 0x6000 and its proportional decrease), every case of mode,
  direction and phase.
- **Pitch**, 0x1000 = 44100 Hz, at most 0x3FFF; **pitch modulation**
  (0x190) by the previous voice's output; **noise** (0x194, clock in
  SPUCNT).
- **Interpolation**: Gaussian, four taps, the 512-entry table computed
  (`psxspu_gauss_table()`: a windowed sinc in double precision, scaled and
  rounded so each phase's four taps sum to 0x7F80 as the hardware's do; it
  equals every entry psx-spx lists). The newest tap is the current sample,
  the three before a voice's first sample zero (psx-spx, DuckStation).
- **Reverb**: the register-driven unit at 22050 Hz with its work area
  wrapping in [base, 512 KiB), the 39-tap half-band filters in and out,
  as psx-spx documents and Mednafen and DuckStation do it.
- **CD audio** in (a callback giving 44100 Hz stereo, volumes 0x1B0/0x1B2,
  SPUCNT's enable and reverb bits), and the **capture buffers** (CD left
  and right, voices 1 and 3) written every sample.
- **SPUSTAT** (0x1AE) with the transfer busy/mode bits, the IRQ flag and
  the capture half; the registers read back as written, ENVX (0x0C) and
  the current volumes (0x200-0x25F, 0x1B8) as they are.

Where the sources disagree, `spu.c` follows Mednafen and DuckStation
(both checked against hardware tests) rather than psx-spx's text:

- the four Gaussian products are summed and then shifted (psx-spx shifts
  each);
- the pitch step is clipped to 0x3FFF and treated as unsigned under
  pitch modulation (psx-spx: 0x4000, sign-expanded);
- key on doesn't copy the start address into the repeat address;
- with reverb off in SPUCNT the reverb's output is zero;
- noise is Mednafen's generator.

### Interpolation

`psxspu_set_interpolator()` replaces the Gaussian filter with any other
four-tap one (`PsxSpuInterp`: the taps oldest first, the 12-bit phase).
The default is the hardware's.  Each voice keeps its last 64 decoded
samples (a ring of 64: the hardware needs 4, the high-quality path's
kernel up to 33 of the past plus the block being decoded).

### Better sound

`psxspu_set_hq(spu, 1)` (the port's `--hq-audio`, on with a window) makes
a second output beside the hardware's, in floats, that nothing in the SPU
ever reads: the voices' `out` (pitch modulation's source), the capture
buffers, ENVX, sound RAM and the IRQ are the hardware's either way, so the
game sees the same SPU (docs/PORT.md, "Better sound", has the proof).
`psxspu_tick_hq()` gives both; with HQ off the second is the first.

- **The voices**: a Kaiser-windowed sinc (16 zero crossings each side,
  β 7, cut at 0.90 of the band) over the voice's ring, 8 source samples
  behind the Gaussian's point, at the voice's pitch counter's phase and
  step after pitch modulation.  Above pitch 0x1000 (a source faster than
  44100 Hz) the kernel widens by the step, so it band-limits to the
  output's Nyquist rather than aliasing; the taps are normalised by their
  sum, so the gain is 1 at any step.  At 0x1000 and below it is a 32-tap
  table at 256 phases.  Loop points and key on need nothing of their own:
  the decoder fills the ring as for the Gaussian, and key on clears it.
  The envelope and volumes are the hardware's values, applied in float.
  A silent voice (envelope 0) is skipped.
- **The reverb**: the hardware's algorithm (the same work area addresses,
  the same 22050 Hz half-band filters), run in floats on a float copy of
  sound RAM that every write to the RAM also updates, so nothing is
  rounded to 16 bits between its steps.  The work area in the SPU's own
  RAM is still the hardware's (the game can read it).
- **The CD input**: `psxspu_set_cd_input_hq()`'s frame, port/xa's
  high-quality resampling (port/xa/README.md, "High quality").
- **The output stage**: `resample.c` (`psx_resampler_*`), a Kaiser
  windowed sinc (24 zero crossings, β 8, 512 phases) for the host to take
  the 44100 Hz mix to the device's rate.  The SPU's clock stays 44100
  samples a second: the drive, libsnd and libspu run on it.

`test_spu` measures it (Blackman-Harris DFTs of ADPCM test tones made by
an exhaustive encoder):

| Test | Gaussian | HQ |
|---|---|---|
| image of a 6615 Hz tone at pitch 0x800 | -25.2 dB | -81.4 dB |
| 8820 Hz against 1 kHz at pitch 0x800 (the Gaussian's droop) | -8.4 dB | -0.13 dB |
| 30 kHz at pitch 0x2000, its alias at 14.1 kHz | -5.3 dB | -72.5 dB |
| THD+N of 1001 Hz at pitch 0x1000 | -59.8 dB | -58.0 dB |
| THD+N of 5512 Hz at pitch 0x800 | -32.5 dB | -92.8 dB |
| 44100 to 48000 Hz: 10 kHz, its image | | 0.00 dB, -97.6 dB |

At 0x1000 the two are the same samples, and HQ keeps the 4-bit ADPCM's
noise the Gaussian's droop takes off the top octave (the 1.8 dB).  The
test also checks that with HQ on (four voices, pitch modulation, reverb
and the CD into it) the hardware's output, every register (ENVX among
them) and sound RAM (the capture buffers, the reverb's work area) are
bit for bit what they are with it off.

## libspu and libsnd

The functions the game reaches, translated from the game's copy of the
libraries (`asm/libspu/`, `asm/libsnd/`, the four unnamed library objects
`asm/624C8.s`, `asm/624F8.s`, `asm/633B4.s`, `asm/694CC.s`), statement
for statement, so that each call makes the same register writes in the
same order with the same values, and the same transfers: the function
names are the game's (`include/psyq/libsnd.h`, and `func_80071CC8`,
`func_80072BB4` of `include/49BA0.h`). The libraries' state is named by
what it does, its PlayStation address beside it.

What the port does differently, and only that:

- the SPU is port/spu's, through `psxspu_write()`/`psxspu_read()`;
- DMA is the SPU's `psxspu_dma_write()`, done at once, and the DMA
  interrupt's handler (`_spu_FiDMA`) runs right after it; the kernel's
  event for a finished transfer is a flag; the DMA controller's registers
  have no counterpart;
- the libraries' busy waits (`_spu_FwaitFs`) run the SPU for
  `LIBSPU_WAIT_SAMPLES` (8) samples, kept for the host's next render (up
  to 128 ahead in mission1; the CD input those take comes from libcd's
  lead, below, so it is on the drive's clock);
- the interrupt libsnd installs (`_SsStart`: in the game's tick mode,
  VSync through `_SsTrapIntrVSync`) is the host's call of
  `libsnd_port_tick()`;
- `SsSetTableSize`'s records hold pointers, too big for the game's buffer
  on a 64-bit host: libsnd keeps them in its own storage;
- `GetVideoMode()` is what `main()` set: NTSC for us, PAL for eu (eu's
  tick mode then runs libsnd off root counter 2 at 60 Hz, every second
  interrupt: `libsnd_port_tick()` gives 6 ticks per 5 VSyncs there);
- paths that would read outside the libraries' tables on the PlayStation
  (none reachable from the game) abort with a message;
- `ResetCallback()`, critical sections and the root counters are libetc's
  and libapi's business, not repeated here.

libsnd's sequencer is dead code in this game: `SsSeqOpen` isn't linked,
so no sequence is ever open and `SsSeqCalledTbyT`'s per-sequence loop
never runs (the music is CD-DA, the films' sound XA). The sequence
interpreter isn't translated; libsnd.c says so where it would be.

## The host

The port does all of this in `port/host/audio.c` (docs/PORT.md, "Sound
and movies"); `port/psyq/libcd.c` gives the CD input.

```c
void libspu_port_init(PsxSpu *spu);             /* or NULL: one of its own, on first use */
void libspu_port_render(int16_t *out, size_t frames);
void libsnd_port_tick(void);
```

- **Rendering**: the host takes the SPU's output with
  `libspu_port_render()`, which first gives the samples the libraries'
  waits already ran, then new ones. The SPU isn't thread-safe: render on
  the game's thread, a frame's worth after each frame (735 samples at
  60 Hz for us, 882 at 50 Hz for eu, keeping the fraction), and queue them
  to the audio device (SDL_QueueAudio); never from the device's callback.
  That keeps the sound deterministic and in step with the game.
- **The tick**: `libsnd_port_tick()` once a VSync, from the same thread,
  where the PlayStation's VSync interrupt would call it (before or after
  the frame's game logic, consistently).
- **CD audio**: `psxspu_set_cd_input()` on the port's SPU once the CD-ROM
  side gives CD-DA and XA at 44100 Hz.  port/psyq/libcd.c takes each
  sample's CD frame from port/xa on the drive's clock before the host
  renders that sample (`port_cdrom_feed()`), and the CD input plays it
  `PORT_CDROM_LEAD` (256) samples later, so the samples the waits run
  ahead never take the CD's frames before the drive has them.
- **High quality**: `libspu_port_render_hq()` gives both outputs.

## Tests

### Disc-free: `make selftest`

`tests/test_spu.c`: the Gaussian table's per-phase sums and hash; a
hand-made ADPCM block played through key on's delay, around its loop,
with ENDX, sample for sample (through a pass-through interpolator); an
attack's linear steps; register readback; libspu's `SpuInit` against the
hash of the 181 writes the emulator recorded of the game's.

### Against the emulator: `make spu-check`

`tools/src/psx_run.c` runs the original disc in PCSX-ReARMed with
`tools/inputs/mission1.<v>.txt` and, with `$PSX_RUN_SPULOG`, records what
its SPU (dfsound) is fed: every register write and transfer with its CPU
cycle, each frame's output samples, and sound RAM every 300 frames
(`tools/pcsx_spulog.patch`, applied by `tools/get_psx_core.sh`; the core
set to Gaussian interpolation and unscaled output; CD audio off, it's the
CD-ROM's). `tools/spu_replay.c` feeds the same writes into `spu.c` at the
same samples and compares. The recordings hold the game's data and stay
out of git (`build/<v>/spu.log`, ~7 KB a frame).

us, 7800 frames (title, menus, mission 1):

- **sound RAM**: the sample area equal at all 26 checkpoints;
- **output**: 16.0 dB difference over the whole run (signal RMS 6711,
  difference RMS 1061), 7 to 23 dB by second. Shifted to line up (the
  menu music at −40 samples), the difference is 46-50 dB below the
  signal: decoding, interpolation, envelopes and volumes agree; what's
  left is dfsound's, not the hardware's:
  - dfsound starts a voice two source samples later than psx-spx and
    DuckStation (its decoder works in 28-sample blocks), and `spu.c`
    waits Mednafen's four output samples after key on: voices start at
    different times by tens of samples, so their sum differs;
  - dfsound applies register writes in batches (it renders up to the
    write only when 16 samples are pending, key on after 2), so a write
    takes effect up to 16 samples late;
  - dfsound's envelope is simplified (exponential increase only slows the
    rate; sweeps approximated) and its reverb is its own.

### The libraries against the emulator: `make snd-check` (us)

With `$PSX_RUN_SPULOG_CALLS` (the library's range and its entry points)
`psx_run` also records each call the game makes into libsnd and libspu
(the core's interpreter hook, `srcheck_set_pc_hook`): the entry, its
arguments, and main RAM before the VAB calls. `tools/snd_replay.c` makes
the same calls at the same samples through `libsnd.c` and `libspu.c`
into `spu.c` and compares their register writes and transfers with what
the emulator's SPU saw.

us, 7800 frames: 8936 calls (7592 ticks, 946 `SsUtSetVVol`, 282
`SsVoKeyOn`, the set-up, one VAB opened and sent), 51040 register writes
and transfers on each side:

- the first 57,896 lines of the two streams are identical: `SsInit`'s
  539 writes, the set-up, the VAB's 255,584-halfword transfer, and the
  first hundreds of key ons and ticks;
- after that, 106 writes in 27 places differ, all the same kind: libsnd
  gives a note to a different voice (the same writes, to another voice's
  registers; key-on masks with other bits). `SpuVmFlush` reads every
  voice's ENVX (0x0C) to choose voices, and ENVX is dfsound's, as of its
  last rendering, in the emulator, `spu.c`'s at the call here (below);
- the DMA interrupt's writes (`_spu_FiDMA`) come inside
  `SsVabTransBody` in the port, before `SsVabTransCompleted` on the
  PlayStation: the one place the order of calls and writes differs by
  design.

Those voices are the emulator's timing, not its envelope's arithmetic
(dfsound's ADSR steps as psx-spx's counters do): `SpuVmFlush` runs in
the vertical blank's interrupt, and dfsound renders at the blank and at
register writes (16 samples pending; key on and off, 2), never at a read
of ENVX, so the tick reads the envelopes as they were at the blank; and
a key on starts its voice later than the hardware's.  `snd_replay
--emu-timing N` replays the tick on that timing (its ENVX at the end of
the frame before, from the recording's frame records; its writes N
samples after the call): with N from 11 up, every one of the 51,040
writes is the emulator's (with 10 or less, the 107 again).  The first of
them: voice 9's sample (pitch 0x800) ends at sample 5,569,020 on the
port, 15 before the tick that reads it, but dfsound had rendered only
to 5,569,030 and started the voice later, so it still sounded there and
the next key on took voice 8.  With ENVX read when the tick reads it, as
the hardware's register is, it takes writes 16 samples late, where the
console's CPU takes about 5 to them and its voices start 4 samples after
a key on (Mednafen's model): the port's choice is the console's, and
the emulator's would mean an ENVX that follows dfsound's rendering.  So
port/ref/ram_known.<v>.txt keeps that field (docs/PORT.md,
"References").

The test exits 1 while anything differs; with the emulator's timing not
the hardware's, it is a report to read, not a pass/fail gate.

## Building

`CMakeLists.txt` builds `psx_spu_core` (the SPU), `psx_spu` (the
libraries, with `include/` and the version's definitions), `spu_replay`,
`snd_replay` and `test_spu`; the port's top-level build adds it with
`add_subdirectory(spu)` and links `psx_spu`. On its own:

```
cmake -S port/spu -B build/spu && cmake --build build/spu && ctest --test-dir build/spu
```
