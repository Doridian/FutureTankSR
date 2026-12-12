# port/xa: the CD's audio, XA-ADPCM and CD-DA

FutureTankSR's CD audio (FutureTankSR is a port of Steel Reign): what the
CD controller hands the SPU's CD input. It takes XA-ADPCM sectors, decoded
and resampled to 44100 Hz as the hardware does, and red-book (CD-DA)
sectors, passed through. Its output is a queue of 44100 Hz stereo frames,
and the SPU (P4) takes one frame for each of its samples. Volume is not
applied here: the CD controller's volume (`CdMix`), the SPU's CD volume
and muting are all the SPU's.

The repo is AGPLv3. This library is written from psx-spx's description
("CDROM XA Audio ADPCM Compression", "25-point Zigzag Interpolation").
The rounding follows Mednafen's and DuckStation's findings.

```c
PsxCdAudio a;
psx_cdaudio_init(&a);
psx_cdaudio_xa(&a, coding, data);     /* an XA-ADPCM sector: subheader's coding byte, the 2324 bytes after it */
psx_cdaudio_cdda(&a, sector);         /* a CD-DA sector: 2352 bytes, 588 frames */
psx_cdaudio_available(&a);            /* frames waiting */
psx_cdaudio_read(&a, lr, n);          /* up to n frames, interleaved left, right */
psx_cdaudio_reset(&a);                /* history cleared, queue emptied: a seek, a stop */
psx_cdaudio_free(&a);

psx_xa_decode(prev, coding, data, out);  /* the ADPCM alone, at the sector's own rate */
```

## Decoding

A sector holds 18 sound groups of 128 bytes:

- 16 bytes of parameters (the shift and filter of each of 8 units, each
  given twice);
- then 28 words that interleave the units' samples.

A 4-bit sector has 8 units a group, and an 8-bit sector has 4. In stereo,
the even units are left and the odd units right, each with its own
history.

Each sample is the nibble (or byte) at the top of a 16-bit word, shifted
right by the unit's shift. Then `(prev1 * f0) >> 6` and
`(prev2 * f1) >> 6` are added, each rounded down on its own. The filter
pairs are (0, 0), (60, 0), (115, -52) and (98, -55). The sum is clamped
to 16 bits, and the clamped value is what the next sample's history
holds. The history carries across units and across sectors.

The reserved values follow psx-spx and DuckStation: a shift of 13-15
acts as 9, and the filter is its low 2 bits. Mednafen differs on both.
It shifts by 13-15 as given, and it has a fifth filter (122, -60). No
sector on Steel Reign's disc uses these values.

## Resampling to 44100 Hz

- **37800 Hz**: psx-spx's zigzag interpolation. A ring of the last 32
  samples is kept for each channel. Once every 6 input samples, 7 outputs
  are computed, one through each of psx-spx's seven 29-point tables (the
  newest sample at tap 1). Each product is shifted down by 15 on its own,
  the sum clamped. This is DuckStation's model too.
- **18900 Hz**: the same tables cut to 25 points, one for each seventh of
  a sample. The phase moves by 3/7 of an input sample per output, and a
  new input is taken each time it passes a whole sample. The 25 products
  are summed, then shifted down by 15. This is Mednafen's and
  DuckStation's model.
  - One tap differs from psx-spx's printed tables: Table 5's 24th tap is
    -2 here, not -1. That makes it the mirror image of Table 1's 6th, as
    every other pair of taps is. Mednafen's and DuckStation's tables
    agree with this.

Every table sums to about 29,700/32,768, so XA plays about 0.85 dB
quieter than the samples' own level, as on the console.

## CD-DA

A red-book sector is 588 frames of little-endian 16-bit left and right
samples, 44100 Hz already, so `psx_cdaudio_cdda` passes them through.
Steel Reign plays its 8 audio tracks (`src/49BA0.c`) with
`CdlModeDA | CdlModeAP | CdlModeRept` and `CdlPlay`, at the track
positions from `CdGetToc`.

## How the game uses XA

- **Movies**: each .STR interleaves 37800 Hz stereo 4-bit sectors on
  channel 1, one in every 8 sectors (port/mdec/README.md). The movies
  read with `CdlModeRT` and no filter, so every audio sector plays.
- **LEVELS.XA** (`src/46130.c`): 1056 sectors, file 1, channels 0-16
  interleaved one sector each. The channels are mono 4-bit at 37800 Hz
  (coding 0x00) or 18900 Hz (coding 0x04). Channels 0-11 hold some
  sectors of each rate, 12-16 only 18900 Hz. A few data sectors (submode
  0x42) are mixed in, and the first holds the channels' lengths
  (`CdGetSector`, 16 words). The game reads with
  `CdlModeSpeed | CdlModeRT | CdlModeSF` and `CdlSetfilter(file 1,
  channel N)`, then `CdlReadN`.

A channel that takes one sector in 16 at double speed gets 9.375 sectors
a second. That is exactly 37,800 mono samples a second, which is right
for the 37800 Hz sectors. It is twice what the 18900 Hz sectors play
through. The console's CD controller holds one decoded sector: Mednafen
skips a sector that comes before the last one has finished playing.
How the hardware handles the 18900 Hz channels at double speed needs a
look when the drive is wired up.

## What the port's libcd (P1) and SPU (P4) wire up

- **libcd (P1)**: give every XA-ADPCM sector the drive plays to
  `psx_cdaudio_xa`:
  - only with `CdlModeRT` set;
  - with `CdlModeSF`, only the sectors whose file and channel match
    `CdlSetfilter`'s;
  - Form 2 with the subheader's audio bit (0x04); the data sectors still
    go to the CPU.

  In `CdlModeDA` (`CdlPlay` of an audio track), give every sector to
  `psx_cdaudio_cdda`. Call `psx_cdaudio_reset` on a seek, a stop or a
  pause. Sectors come at the drive's rate (75 or 150 a second), timed on
  the port's emulated clock, so the queue stays about a sector deep. When
  a sector arrives while the last one's output is still waiting, the
  hardware's rule above applies: drop it, as Mednafen does, rather than
  let the queue grow.
- **SPU (P4)**: at each 44100 Hz sample, take one frame with
  `psx_cdaudio_read(&a, lr, 1)`, or a block at a time (0, 0 when the
  queue is empty). Then apply the CD volume (`CdMix`'s four volumes, then
  `SpuSetCommonAttr`'s CD volume and its enable bit) and mix, as the SPU
  does for its CD input. `SsSetSerialVol` (the movies' fade) is that CD
  volume.

## The checks

- `make selftest` runs `build/tools/test_xa` (also `ctest` here): every
  coding, shift and filter on hand-made sound groups, clamping, the
  tables' symmetry and gain, steady signals through both resamplers,
  stereo, CD-DA. It also runs `av-oracle-check`'s `xa_oracle -n 32`:
  random sectors of every coding against Mednafen's decoder and
  resampler (`tools/src/xa_oracle_mednafen.cpp`; Mednafen's CD
  controller code cut out by `tools/get_av_oracles.sh`, test-only).
- `make xa-check` runs the same comparison on every XA channel of the
  disc's movies and LEVELS.XA.

### Results (us)

| Check | Result |
|---|---|
| Decoded samples (before resampling) | equal to Mednafen's on every sector: 32 random sectors of each of the 8 codings, LEVELS.XA's 17 channels (1023 audio sectors), and all seven movies' audio (13,144 sectors) |
| 18900 Hz, resampled | equal to Mednafen's, sample for sample. The 25-point tables equal Mednafen's |
| 37800 Hz, resampled | differs from Mednafen's, by design: Mednafen resamples 37800 Hz with its 18900 Hz tables. port/xa's output leads Mednafen's by 3 frames. The difference is 28-38 dB below the signal on the movies, 24-31 dB on LEVELS.XA, and 20 dB on random (white-noise) sectors |

The 37800 Hz difference is a difference of filter, not an error in
either. A sine through each (200 Hz to 10 kHz, 8-bit samples) comes out
as clean as the 8-bit input allows from both: the error is 47-48 dB
below the signal. The difference between the two is
in phase and in how much high frequency each keeps. psx-spx's tables,
which port/xa uses, are the hardware's as measured. DuckStation uses the
same tables.
