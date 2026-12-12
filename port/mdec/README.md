# port/mdec: the MDEC, libpress and the movies' streams

FutureTankSR's movie decoding (FutureTankSR is a port of Steel Reign). It
has three layers, and each works without the ones above it:

- **The MDEC** (`mdec.h`, `mdec.c`): the hardware. It takes command and
  parameter words (what MDEC0 and DMA0 would carry) and gives back its
  output words (what DMA1 would take). It covers every command and output
  depth, and its arithmetic is the hardware's.
- **DecDCTvlc** (`vlc.h`, `vlc.c`): libpress's Huffman decoder, which turns
  a frame's bitstream into the MDEC's run-level words. It is translated
  step by step from the game's copy of it, with its tables generated
  (`psx_vlc_tables()`).
- **The .STR demuxer** (`str.h`, `str.c`): it turns raw CD sectors into
  whole movie frames. It is for the port's libcd (`St*`) and its tests.

Over these sits **libpress** (`libpress.c`, `libpress_port.h`): Psy-Q's
library as the game calls it (`include/psyq/libpress.h`).

The repo is AGPLv3, and nothing here is Sony's. libpress is written from
the library's documented interface and from what the game's copy of it
(`asm/libpress/`) does. Its tables (the Huffman tables, the quantization
tables, the IDCT matrix) are generated: from the MPEG-1 run-level code
list (ISO 11172-2 table B.14, extended as the PlayStation extends it),
from the standard JPEG luma table, and from the cosine formula.
`mdec_check` compares every one of them with the executable's, byte for
byte.

## The MDEC

```c
PsxMdec m;
psx_mdec_init(&m);
psx_mdec_write(&m, words, n);              /* commands and their parameters */
size_t got = psx_mdec_read(&m, out, max);  /* output words, in RAM order */
psx_mdec_pending(&m);                      /* output words waiting */
psx_mdec_status(&m);                       /* MDEC1's status word */
psx_mdec_reset(&m);                        /* MDEC1 bit 31 */
psx_mdec_free(&m);
```

- Command 1 decodes run-level words. Its depth comes from bits 27-28 (4,
  8, 24 or 15 bits). Bit 26 makes the output signed, and bit 25 sets bit
  15 on every 15-bit pixel. Command 2 loads the quantization tables (luma,
  then chroma if bit 0 is set). Command 3 loads the IDCT matrix. Any other
  command does nothing.
- The arithmetic follows psx-spx and Mednafen:
  - The DC coefficient is scaled by the table's first entry, without the
    qscale. The AC coefficients are `((c * q * qscale) >> 3) * 16`, plus or
    minus 8 toward zero, clamped to `[-0x4000, 0x3FFF]`.
  - The IDCT runs in two passes with the matrix shifted down by 3. Each
    pass rounds at bit 15. The second pass wraps to 9 bits and clamps to
    8.
  - Colour conversion uses the hardware's 8-bit multipliers, with green's
    two products truncated to 32 and 8.
  - 15-bit output is rounded to 5 bits.
- Output comes out in the order the console's DMA channel 1 puts it in
  RAM. In 15 and 24 bits that is one whole 16x16 macroblock, row by row,
  after its fourth luma block. In 4 and 8 bits it is one 8x8 block at a
  time.
- A decode command throws away any output nobody read, as the hardware
  does.

The host has no DMA timing. Output is ready as soon as its input is in,
and `psx_mdec_read` takes whatever is there.

## DecDCTvlc and the bitstream

A frame's bitstream (from the .STR, below) starts with four halfwords:

1. the number of MDEC words the frame decodes to (a multiple of 32);
2. 0x3800;
3. the frame's qscale;
4. the version: 2 or 3 (STEEL.STR has both).

Then come little-endian 32-bit words, read from the top bit down. Each
block starts with its DC coefficient:

- In version 2 it is 10 raw bits.
- In version 3 it is a Huffman-coded difference from the last DC of the
  same component (Cr, Cb or Y), shifted left by 2. The two DC tables are
  JPEG's luma and chroma size codes.

Then come AC run-levels:

- MPEG-1's codes, looked up through an 8192-entry table on the top 13
  bits, with a second 512-entry table for the codes starting with 8
  zeros.
- An escape (000001) followed by 16 raw bits.
- 10, the block's end (0xFE00).

The frame's end is 0x1FF (version 2) or 0x3FF (version 3) where a DC
would be. After it, 65 more 0xFE00 halfwords are written.

`DecDCTvlcSize(n)` limits a call to about n halfwords of output: the limit
is checked only after each DC. `DecDCTvlc(NULL, ...)` resumes where the
last call stopped. The port keeps this state in a `PsxVlc`, as libpress
keeps it in its `.data`.

The game loads `\STEEL\L0\CF_DVLC.BIN` (identical to libpress's 64 KB AC
table) over the table's address in `.data` (D_801E7D08, 3370.c). It does
this because it uses that area as a buffer in between. The port's
libpress uses its own generated tables, so D_801E7D08 stays the game's
buffer and the file is loaded but not needed.

## libpress

| Function | On the PlayStation | In the port |
|---|---|---|
| `DecDCTReset(0)` | `ResetCallback`, MDEC reset, tables uploaded | the same: libpress's callbacks cleared, the MDEC reset, its tables uploaded |
| `DecDCTReset(1)` | MDEC reset only | the same |
| `DecDCTGetEnv`, `DecDCTPutEnv` | the tables; PutEnv takes the quantization tables only and uploads both tables | the same |
| `DecDCTBufSize(bs)` | the frame's first halfword | the same |
| `DecDCTin(buf, mode)` | sets the depth (bit 0: 24-bit) and bit 15 (bit 1) in `buf[0]`; DMA0 sends `buf[0] & 0xFFFF` words, in blocks of 32 | the words go into the MDEC at once; the in-callback runs |
| `DecDCTout(buf, n)` | DMA1 takes n words (in blocks of 32); the out-callback runs at the end | the words are copied at once if the MDEC has them, then the callback runs; otherwise it waits for the next `DecDCTin` |
| `DecDCTinSync`, `DecDCToutSync` | wait (or poll, mode 1) | always 0: a transfer is done or is waiting for input that only the caller can bring |
| `DecDCTinCallback`, `DecDCToutCallback` | at the DMA's end, from the interrupt | from the caller, synchronously |
| `DecDCTvlc`, `DecDCTvlcSize` | as above | `vlc.c` |

The callbacks run from the caller's thread. A `DecDCTout` started inside
the out-callback (as the game's slice loop does) runs after the callback
returns, never nested in it. A frame of 20 slices is therefore a loop and
not a recursion 20 deep. `libpress_port_mdec()` gives the MDEC to the
port's other parts. `libpress_port_shutdown()` frees it.

## How the game plays its movies

Steel Reign has seven movies in `\STEEL\MOVIES\`: STEEL.STR (the intro),
VICTORY, CREDITS and STORY1-4. They are 320x240 at 15 frames a second,
with 37800 Hz stereo XA-ADPCM sound interleaved. The player is
`src/48EB4.c`:

1. It finds the file (`CdSearchFile`), resets libpress (`DecDCTReset(0)`),
   sets the out-callback, and gives libcd a ring of 32 sectors
   (`StSetRing`) and an open-ended stream (`StSetStream(0, 1, -1, NULL,
   NULL)`: 15-bit, from frame 1, to the end, no callbacks).
2. It seeks to the file's start (`CdControl(CdlSeekL)`) and starts reading
   with `CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT)`. That is double
   speed with real-time audio on and the filter off, so every XA sector
   plays through the SPU's CD input as it passes. Video sectors go to the
   ring.
3. On each frame of its loop (`VSync(2)`, 30 Hz) it:
   - takes the next frame off the ring (`StGetNext`, polled with a
     timeout). The frame comes with its `StHEADER`: frame number, width,
     height;
   - decodes it with `DecDCTvlc` into one of two run-level buffers
     (0x4000 words each), then frees the ring's sectors (`StFreeRing`);
   - starts the MDEC on the other buffer, decoded on the previous frame:
     `DecDCTin(buf, 2)` (15-bit, bit 15 set), then `DecDCTout` of one
     16x240 slice (1920 words).
4. The out-callback (`func_80058A10`) uploads each slice with `LoadImage`
   to the frame's next 16 columns and starts the next `DecDCTout`, until
   the frame's width is reached. Frames alternate between x=0 and x=320
   (the display's two buffers). In eu they sit 8 lines lower in PAL's 256
   lines.
5. The movie ends when the frame number reaches its frame count minus
   one. The counts are 2529, 3482, 2537, 380, 520, 515 and 532, a table in
   the executable. It also ends when a button skips it: the CD volume
   (`SsSetSerialVol`) then fades out over 16 frames.

The disc reads 150 sectors a second at double speed. A movie has 10
sectors a frame (9 video, plus 1 audio sector in every 8), so the CD's
rate is what paces the movie at 15 frames a second. The game's loop just
waits for the next frame.

### The .STR format

The files on the disc are raw Form 2 sectors: 2336 bytes from the
subheader on, as `tools/disc.py` extracts them. `psx_sector_view` also
takes full 2352-byte sectors.

- **Video sectors**: submode 0x42 (real-time, video; 0xC2 with EOF on the
  last), coding 0x80. Each has a 32-byte header:

  | Offset | Size | Field |
  |---|---|---|
  | 0 | 2 | 0x0160 |
  | 2 | 2 | 0x8001 (MDEC data) |
  | 4 | 2 | the sector's index in its frame |
  | 6 | 2 | the frame's sector count (9 here) |
  | 8 | 4 | the frame number (from 1) |
  | 12 | 4 | the frame's size in bytes |
  | 16 | 2 | width |
  | 18 | 2 | height |
  | 20 | 12 | the bitstream's first 12 bytes |

  2016 bytes of the bitstream follow the header.
- **Audio sectors**: submode 0x64 (real-time, audio, Form 2), coding 0x01
  (37800 Hz, 4-bit, stereo). There is one in every 8 sectors, all on
  channel 1. They go to port/xa.
- A few empty sectors (submode 0) are skipped.

```c
PsxStrDemux d;
psx_str_init(&d);
switch (psx_str_feed(&d, sector, 2336)) {  /* or 2352 */
case PSX_STR_FRAME: {                      /* a whole frame */
    size_t size; PsxStrHeader h;
    const uint8_t *bs = psx_str_frame(&d, &size, &h);  /* until the next feed */
    break;
}
case PSX_STR_AUDIO: /* an XA-ADPCM sector: psx_sector_view, then port/xa */ break;
case PSX_STR_DATA:  /* another data sector */ break;
}
psx_str_free(&d);
```

A frame whose sectors don't all arrive is dropped (`d.dropped`) when the
next frame starts.

## What libcd (P1) wires up

- `StSetRing`, `StSetStream`, `StGetNext`, `StFreeRing` and
  `CdRead2(CdlModeStream...)` go over `psx_str_feed`, fed from the disc
  image at the drive's rate. `StGetNext` gives the frame's bitstream and
  a `StHEADER` (the first 32 bytes of the frame's first sector: frame
  number at +8, width at +16, height at +18). `StFreeRing` releases it.
  The game busy-polls `StGetNext` with a timeout of 0x800000 tries. A
  call that has nothing yet should let the virtual drive move on, and
  should not spin the host.
- With `CdlModeRT` set, audio sectors go to port/xa's `psx_cdaudio_xa`.
  Apply the filter only when `CdlModeSF` is also set. The movies don't
  set it; LEVELS.XA does.
- Pacing: 150 sectors a second at double speed (75 at single), counted
  on the port's emulated clock and not the host's, so that it stays
  deterministic.
- This library replaces the stub libpress. Link `psx_mdec` instead.

## The checks

- `make selftest` runs `build/tools/test_mdec` (also `ctest` here): the
  tables, DecDCTvlc versions 2 and 3 and its limit on hand-written
  bitstreams, the MDEC's arithmetic on synthetic macroblocks, libpress's
  callback chain, and the demuxer. It also runs `av-oracle-check`'s
  `mdec_oracle` (`tools/src/mdec_oracle.c`): 3000 random decodes against
  Mednafen's MDEC (random tables, every depth and flag, every DC and
  qscale, saturating and over-long blocks).
- `make mdec-check` (`tools/src/mdec_check.c`, needs the extracted disc)
  checks the following:
  1. The Huffman tables, quantization tables and IDCT matrix equal the
     executable's, byte for byte.
  2. DecDCTvlc equals the executable's asm (run in P2's R3000A
     interpreter) on every frame of all seven movies, with every 7th
     frame limited by a random `DecDCTvlcSize`.
  3. Every frame's MDEC output, decoded through libpress as the game
     does, equals Mednafen's MDEC on the same words. It is also compared
     with PCSX-ReARMed's MDEC (`libpcsxcore/mdec.c`).
  4. The original disc is run in PCSX-ReARMed with nothing pressed, and
     the GPU's input is recorded (P3's `$PSX_RUN_GPULOG`) over
     `MDEC_FRAMES`. The intro's slices the emulator uploaded are compared
     with the decoded frames, matched in order.

  The emulators' sources come from `tools/get_av_oracles.sh` (pinned,
  test-only).

### Results (us)

| Check | Result |
|---|---|
| Tables | all equal: AC 64 KB, long codes 2 KB, both DC tables, iq_y, iq_c, the IDCT matrix |
| DecDCTvlc | 10,512 frames (all seven movies; 1,503 with a limit): 0 differ |
| MDEC against Mednafen | 10,512 frames: 0 differ. Random: 0 of 20,000 decodes differ |
| MDEC against PCSX-ReARMed | 10,422 of 10,512 frames differ (99%), by at most 1 of 31 per component |
| Emulator's uploads (frames 1-3000) | 675 intro frames, in order, none dropped. All 675 equal PCSX-ReARMed's MDEC fed the same words. 38 equal ours (the fades to and from black); the rest differ in 11.7% of their pixels overall, each component by 1 of 31 |

So the emulator's pictures are exactly its MDEC's output: the chain of
libcd, the demuxer, DecDCTvlc, libpress and LoadImage is the same in the
port as on the emulated console. The only differences are PCSX-ReARMed's
MDEC. It ignores the uploaded IDCT matrix (its command 3 does nothing)
and uses a fixed-point AAN IDCT and a colour conversion of its own,
neither of them the hardware's. Where it differs from port/mdec,
port/mdec agrees with Mednafen, whose MDEC was checked against the
hardware.

Known difference: when a decode command's words end partway through a
15- or 24-bit macroblock, Mednafen still gives out the luma blocks it has
finished. port/mdec gives out nothing for that macroblock. No movie does
this: their frames are whole macroblocks.
