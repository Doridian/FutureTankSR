# FutureTankSR

FutureTankSR is a port of Steel Reign (Chantemar Creations / Sony,
PlayStation, 1997) to the PC, built from this decompilation's C.  It is
Phase 6 of docs/ROADMAP.md, and follows the author's earlier ports,
DozerEncore (Blast Corps) and Fuse64 (Bomberman 64): their docs/PORT.md
are the model for what is here and what is planned (NOTICES.md says what
is adapted from them).

The player gives the port their own disc: nothing of the game's code or
data is in the repository or in a built port.  The page plays in the
browser at <https://doridian.github.io/FutureTankSR/> (below, "The page").

## Building and running

The port builds from the repository alone (clang, CMake, SDL2 and
libepoxy), from the snapshot of what it reads of the decompilation's
build (below, "The snapshot"):

```
cmake -S port -B build/port -G Ninja -DCMAKE_C_COMPILER=clang
cmake --build build/port
build/port/futuretanksr "disc/us/Steel Reign (USA).cue"
```

With the version's extract and build (`make setup && make VERSION=us
extract && make VERSION=us`), it reads those instead: that is how the
snapshot is made, and what a change to the game's C is built from.

CMake's options: `PORT_GL` (on: the OpenGL renderer, which needs
libepoxy and `PORT_SDL`), `PORT_VERSION` (`us`, the default, or `eu`),
`PORT_SNAPSHOT` (`AUTO`, the default: the extract when the tree is
extracted and built for `PORT_VERSION`, else `port/snapshot/<v>`; `ON`,
`OFF`), `PORT_SDL` (on: a window and input
through SDL2; off: headless only), `PORT_STATIC` (SDL2 and libepoxy
linked statically: the default on Windows, below "Windows"),
`PORT_NETPLAY` (`AUTO`, the default: online matches through libdatachannel when CMake finds it; `ON`, `FETCH`, `OFF`: docs/NETPLAY.md),
`PORT_RELEASE` (a tag's name, `v1.2.3`, which `--help` and `--version`
print: CI's packages on a tag) and `PORT_SANITIZE` (AddressSanitizer
and UndefinedBehaviorSanitizer, for the game's C and the host alike);
`PORT_AUTO_VAR_INIT` is `-ftrivial-auto-var-init`'s value (`zero`, the
default: locals start zeroed; `pattern` or `uninitialized` to see whether
anything reads one unset: "Determinism", below).
The compiler must be clang (port/tools/exe_data.py reads the C through
clang's AST).  The port was written for 64-bit hosts (LP64) first; the
WebAssembly build (below, "WebAssembly": `PORT_WASM_TARGET`,
`PORT_ASYNCIFY`) is a 32-bit one and plays the same.

The disc is a cue sheet with its bin files, a Redump image as the
repository's zips hold.  The port reads SYSTEM.CNF's boot file, takes the
version from its name (SCUS_949.02 is us, SCES_010.23 eu) and refuses a
disc of the other version than it was built for.

```
futuretanksr [options] [DISC.cue]
  (with a window and no DISC: the disc picked before, or a file dialog asks)
  --version         the release and the version, and exit
  --headless        no window (the default without SDL)
  --frames N        stop after N frames (vertical blanks)
  --fast            don't keep the PlayStation's pace (headless's default)
  --pace            keep it
  --hash            each frame's picture hash on stdout
  --shots DIR       a BMP of the picture every --shot-every frames (60)
  --shot-every N
  --shot-from N     no shots before frame N
  --input SCRIPT    controller 1 from a script (tools/inputs/*.txt's format)
  --key BUTTON=KEY  a key for a button of pad 1 (CROSS=Space, L1=Left Shift: SDL's
                    key names; none); the first for a button replaces its keys
  --analog MODE     auto (the default: a game controller's pad is a DualShock in
                    its analog mode, its guide button the ANALOG button), joystick
                    (the same as the analog joystick, its own control schemes), on
                    (always analog), off (the digital pad's)
  --gpulog FILE     record what the GPU is fed (psx_run's format, port_check)
  --timing TRACE    the emulator's timing (psx_run's $PSX_RUN_TRACE, below)
  --timing-hooks    list the calls --timing follows, for psx_run, and exit
  --renderer R      soft (port/gpu's software renderer, headless's default) or gl
                    (OpenGL 3.3, the default with a window)
  --scale N         gl: the internal resolution, N times the PlayStation's
  --scale window    gl: the window's (the default; headless: 1)
  --msaa N          gl: N-sample multisampling
  --no-dither       gl: no dithering (the default above scale 1)
  --dither          gl: the GPU's dithering at any scale
  --hd-text [FONT]  gl above scale 1: the game's text from an outline font (the
                    default; FONT a .ttf/.otf, else the built-in Rajdhani Bold)
  --no-hd-text      gl: the game's text as its bitmap fonts draw it
  --hd-hud          gl above scale 1: the HUD's line art as vectors (the default)
  --no-hd-hud       gl: the HUD's line art as the GPU's texels and pixels
  --aspect A        gl: the picture's shape, window (the default with a window), 4:3
                    (headless's), 16:9, 21:9, W:H: wider shows more of the world
  --no-widescreen   gl: 4:3 (as --aspect 4:3)
  --hud edges       the HUD at the wide picture's sides (the default); centre: where
                    the game puts it
  --interpolate     gl: in-between pictures between the game's frames, up to the
                    display's refresh (the default with a window: "Frame rate")
  --no-interpolate  gl: only the game's frames
  --fps N           headless --interpolate: N pictures a second (shots, --hash);
                    with a window: at most N a second (the display's refresh)
  --no-subpixel     gl above scale 1: vertices at the GTE's whole pixels (the
                    default: where the projection really is, "The precise GTE path")
  --no-perspective  gl above scale 1: textures mapped affinely, as the GPU does
                    (the default: perspective-correct, where the depths are known)
  --filter F        gl above scale 1: the world's textures nearest (the default)
                    or bilinear (after the CLUT lookup)
  --2d-filter F     gl above scale 1: the 2D art (HUD, menus, pictures, movies) scaled
                    sharp (the default: sharp bilinear), nearest or xbr ("The 2D art")
  --pack PATH       a resource pack's textures (a .zip or a directory with a pack.yaml);
                    again for more, the later ones first (at scale 1 and in the soft
                    renderer each texel the average of its replacement's pixels)
  --no-user-packs   not the packs in the user's data directory's packs/ (a window's
                    run takes them; a headless one never does)
  --mod PATH        a mod: the disc's files replaced by those in PATH (a .zip or a
                    directory with a mod.yaml, by their paths on the disc); again
                    for more, the later ones first ("Mods")
  --dump-textures DIR  every texture the game is seen to use, as DIR/NAME.png at exit
  --no-true-color   gl above scale 1: shading cut to 5 bits a component, as the
                    GPU does (the default: in full precision, no banding)
  --precise-stats   the precise path's counts at the end (how its vertices were found)
  --draw-distance N the world drawn N times as far (1: the game's, the default; up
                    to max, 2.5), the fog pushed out with it ("Draw distance")
  --skip-intro      straight to the main menu: no anti-piracy screen (eu), intro
                    movie or logos (the default with a window, without --input)
  --no-skip-intro   show them
  --debug-menu      the game's own debug menu in place of the main menu, once
                    ("Skipping the logos and the introductions")
  --state-log FILE  a digest of the game's variables each frame (a
                    PORT_STATE_SECTIONS build: "Widescreen", below)
  --state-dump N    and frame N's variables beside it
  --bench           each frame's CPU time by part, the GPU's, draw calls, at the end
                    ("Performance")
  --bench-from N    the report from frame N on (--bench)
  --bench-csv FILE  and every frame's to FILE
  --hq-audio        better sound: the voices resampled by a band-limited sinc, the
                    reverb at full precision, XA by a sinc too (the default with a
                    window; the game and the CD drive are the same either way)
  --no-hq-audio     the SPU's own sound: Gaussian, the reverb's 16 bits, XA's zigzag
                    (headless's default)
  --audio-rate N    the sound device's rate with --hq-audio (default: the device's
                    own; 44100 is the SPU's)
  --wav FILE        the sound to a WAV file (44100 Hz stereo, 16 bits; --hq-audio's
                    if on)
  --no-sound        no audio device (the sound is still made, for --wav)
  --drive-timing    the CD drive's seeks, spin-up and reads take the console's time
                    (the default: loads as fast as they can; movies and music keep
                    their pace either way)
  --card1 FILE      slot 1's memory card: a 128 KiB card image (or none, blank)
  --card2 FILE      slot 2's (none by default)
  --card-timing     the cards' own time: a frame a vertical blank (the default:
                    the host file's speed; the game shows nothing while it waits)
  --card-event N,SLOT,SPEC  at frame N, slot 1's or 2's card taken out (out, none),
                    put back (in) or replaced (blank, FILE); N,swap: the two swapped
  -q                no log
```

The memory cards are card image files (below, "Memory cards"): with a
window, slot 1's is `card1.mcd` in the user's data directory
(`$XDG_DATA_HOME/futuretanksr`, else `~/.local/share/futuretanksr`;
`%APPDATA%\FutureTankSR` on Windows, `~/Library/Application
Support/FutureTankSR` on macOS) unless `--card1` names another;
headless, slot 1 holds a blank card that isn't kept (as psx_run's
emulator runs), so a test never depends on the user's saves.

With a window: the arrow keys, X or Space (cross), C (circle), Z
(square), S (triangle), Q W A D (L1 R1 L2 R2), Return (start), Right
Shift or Backspace (select), and SDL's game controllers; F9 and F10 take
slot 1's and slot 2's memory card out and put it back, F11 swaps them, a
card file dropped on the window goes in slot 1 (Shift: slot 2), and F8
opens a menu for the cards (a gamepad's touchpad button, or both sticks
pressed: "Memory cards").  `--key
BUTTON=KEY` binds others (port/host/input.c): the first for a button
replaces its keys, the next add to them (up to 4), `none` leaves it
without; KEY is SDL's name for the key (`SDL_GetScancodeFromName`: X,
Space, Return, Left Shift, Keypad 8...).  The page's settings write them.

A game controller's sticks are the DualShock's (`--analog`,
port/host/input.c; port/psyq/libapi.c answers InitPAD's buffers).  The
game asks each pad's kind every frame (3370's `func_80017D0C`: 0x41 the
digital pad, 0x53 the analog joystick, 0x73 a DualShock in its analog
mode) and offers its control schemes with sticks only to the analog
kinds: forms 300-301 to the DualShock, 200-202 to the analog joystick,
100-102 to the digital pad (`func_80014C30`); a pad that is analog in
the menus also steers them by its sticks (8E34).  So the port answers
0x73 and the sticks (RX RY LX LY, 0x00 left or up, 0x80 centred; L3 and
R3 in the buttons' bits 1 and 2) for a pad with a game controller
attached, in a window (`--analog auto`, the default); the controller's
guide button switches the analog mode off and on, as the DualShock's
ANALOG button.  `--analog joystick` answers 0x53 instead, for the
analog joystick's three schemes; `on` makes both pads analog with or
without a controller; `off` keeps the digital pad.  Until this the port
always answered 0x41, so the sticks did nothing and the stick schemes
couldn't be chosen.  The keyboard stays digital.  Headless runs are
digital, as the emulator's pad in the checks is, unless a script's line
has `ANALOG` or a stick (`LX=0x00`, `2:RY=0xFF`: from that line, until
a line without; the port's only: psx_run's pad is digital and its
parser refuses them), so `port-check` and the references don't move.  An
online match carries each pad's kind and sticks with its buttons
(netplay.c), so a player's DualShock is analog on both sides, and
`--net-log`'s lines carry them for `--pads` replays (docs/NETPLAY.md).

`--input` takes the scripts `make shift-check` plays in the emulator
(tools/inputs/, tools/src/psx_run.c has the format), so a headless run
can go where the emulator's run goes:

```
build/port/futuretanksr --headless --frames 7800 --input tools/inputs/mission1.us.txt \
    --shots build/shots --shot-every 300 "disc/us/Steel Reign (USA).cue"
```

### How far it gets

us, headless, with mission1.us.txt (7800 frames, about 6 seconds on a
desktop): the intro movie (STEEL.STR, with its sound) until START skips
it and its sound fades, the logos, the title,
the main menu, the prototype selection, the first mission loaded and
played (the HUD, the radar, the sky, the terrain, the units and the
messages drawn by port/gpu's software renderer; the briefing's voice from
LEVELS.XA, the CD's music track, the sound effects), the mission lost and
started again.  The run is the port's own: without the precise
interrupts it diverges from the emulator's (the port loads as fast as
it can: it reaches the intro movie about 290 frames sooner than the
emulator, 12 frames later with `--drive-timing`), so the emulator's
frame numbers (the script's comments) are only a guide.

**Timing** (the siblings' policy, DozerEncore's "Lag frames" and
Fuse64's "Timing"): the port emulates time only so far as the game runs
at its right speed in play.  The game's own work takes no time, so there
are no lag frames: where the PlayStation's mission draws every two or
three vertical blanks with a step of 2 or 3, the port's draws every one
with a step of 1 ("Frame rate"), the same speed and smoother.  Loads are
as fast as the host: a read is there at once, a seek, the motor's
spin-up and a change of speed take no time, the cards answer at once.
What keeps the console's pace is what plays in real time: the vertical
blank (59.94 Hz, 50 in eu), and the drive's streams, a sector's time
each (the movies at their 15 frames a second, LEVELS.XA's voices, the
CD's music).  `--drive-timing` and `--card-timing` bring the console's
load times back, for comparison only; `make port-check` follows the
emulator's own timing (`--timing`).

With the emulator's timing (`make port-check`, below) it is frame for
frame the emulator's: all of us's 7793 frames compared (8 to 7800) are
the emulator's pictures, pixel for pixel (the intro movie, the logos, the
title, the menus with their cursor, the prototype selection, the loads,
the first mission played, lost and loaded again); two frames' VRAM
differs outside the picture (825 and 6941, where the two sides' uploads
differ in number: 10 against the emulator's 8, 256 against 257).  `rand()`'s numbers are the emulator's to the
end.  eu's 6993 frames (8 to 7000) are the emulator's too, 90 of them
(from 4547) but for a few pixels each that the emulator's GPU plugin
draws wrong: the game's tracers, semi-transparent gouraud lines with an
end off the screen, where PCSX-ReARMed's renderer steps the colours
wrongly and the software renderer and Mednafen's GPU agree, pixel for
pixel (`tools/src/gpu_oracle.c`, below); port-check lists those 599
pixels as the emulator's and fails on any other.  Its `rand()` too is
the emulator's to the end.  Three of eu's frames' VRAM differs outside
the picture (1438, 6553, 6618: the two sides' uploads differ in number,
as us's 825 and 6941).
The run is the same every time, picture and sound (`--hash`, `--wav`),
whatever the addresses (`make port-determinism`, "Determinism" below);
the sanitizer build (`PORT_SANITIZE`) runs it to the end too, with no
AddressSanitizer error and its pictures the plain build's (all 7793
frames the emulator's, us), and no UndefinedBehaviorSanitizer report, us
and eu (below, "The sanitizers' reports").

eu (`-DPORT_VERSION=eu`), headless, with mission1.eu.txt (7000 frames): the
anti-piracy screen (PIRACY.TIM, eu's own), the intro movie (with its
sound), the logos, the title, the main menu, the prototype selection, the
first mission loaded and played and lost, as us's, at 50 Hz (882 samples
a vertical blank, libsnd's 6 ticks every 5), the display 256 lines high
(512x256 in the menus and the mission, 320x256 for the movie and the
anti-piracy screen: the emulator's sizes).  Its run is the same every
time too; with the emulator's timing it is the emulator's frame for frame
to its end, but for the emulator's own wrong pixels (above, and below,
"Checking the port against the emulator").

Saving and loading work in both versions: tools/card_check.py (below,
"Memory cards") saves a game in the port and in the emulator, and each
loads the other's.

### Checking the port against the emulator

```
make VERSION=us port-check                          # ~40 s; build/us/port-check/
make VERSION=us port-check PORT_CHECK_FLAGS="--dump DIR --list 3"
make VERSION=eu PORT_BUILD=build/port-eu PORT_FRAMES=7000 port-check # (an eu tree extracted)
make VERSION=eu PORT_BUILD=build/port-eu PORT_FRAMES=7000 port-exceptions-check
```

runs the original disc in PCSX-ReARMed (psx_run) and the port, both with
`tools/inputs/mission1.<v>.txt` for `PORT_FRAMES` (7800) frames, each
recording every word its GPU is fed, and compares them frame by frame
with `port_check` (port/tools/port_check.c): each frame's picture (the
display area of VRAM, as the display registers show it) and VRAM.  It
reports the first frame whose picture differs: on each side the commands
of that frame (polygons, lines, rectangles, uploads, E1-E6, GP1 words),
the display, the rectangle of pixels that differ; `--dump DIR` writes
both pictures and VRAMs (PPM) and both sides' GP0 commands one a line
(without the bits the GPU doesn't read: the top byte of a Gouraud
polygon's later colours, the top half of the third and fourth texture
coordinates, which the game leaves as they were) for `diff`; `--align`
shows which of the emulator's frames each of the port's shows;
`--frames A-B`, `--at F`, `--list N`, `--vram` (VRAM, not the picture,
decides).  The recordings are psx_run's `$PSX_RUN_GPULOG` format (its
header has it); the port writes it with `--gpulog`.  Frames 1-7 are
left out: the emulator's HLE BIOS has the display on (640x480) before
the executable runs, the port has no BIOS.

Where the emulator itself is wrong, a frame can't be the emulator's.
PCSX-ReARMed's GPU plugin (gpulib's "neon" renderer) is not the
hardware; the software renderer follows psx-spx and Mednafen (port/gpu's
README).  `tools/src/gpu_oracle.c` (`build/tools/gpu_oracle`) settles it
for a recording: it draws the emulator's own GPU input frame by frame,
each frame from the emulator's VRAM, with both the software renderer and
Mednafen's GPU (src/psx/gpu*.cpp of Mednafen 1.32.1, fetched by
tools/get_av_oracles.sh, sha256-pinned and never committed, its timing
left out: `tools/src/gpu_oracle_mednafen.cpp`), and classes every pixel
where the software renderer differs from the emulator by what Mednafen
draws there.  On mission1.eu.txt's 7000 frames: 599 pixels in 45 frames
(each shown twice: the 90 frames), every one drawn by Mednafen as the
port draws it, none as the emulator; and Mednafen differs from the
emulator nowhere else.  Every one is the last write of one of the game's
tracers (a semi-transparent gouraud line, white fading to grey, one end
off the screen; `gpu_replay --who` shows each): the emulator's renderer
steps such a line's colours from the wrong end or not at all.  (us's
port-check is exact: there the emulator draws none wrong.)

So port-check takes a list of the emulator's known wrong pixels,
`port/tools/emu_exceptions/<script>.txt` (`mission1.eu.txt` has the 599):
lines `FRAME X,Y HASH`, the VRAM pixel drawn in that frame and a hash of
the emulator's and the port's value there (no colours).  `port_check
--exceptions` excuses a pixel from its frame on, for as long as both
sides keep those values, and counts a frame whose only differences are
excused as the same (reported apart: "90 pictures ... the same but for
1198 of the emulator's known pixels"); any other difference, or the same
pixel with other values, still fails.  `make port-exceptions` writes the
list from the emulator's recording with `gpu_oracle --exceptions` (only
the pixels where Mednafen draws the port's value);
`make port-exceptions-check` fails if Mednafen draws any differing pixel
as the emulator, or if the list is no longer what `gpu_oracle` gives.

The game's frames depend on time: its mission loop's step is how many
vertical blanks the last frame took, the CD-wait loop draws a square for
every poll of a read, 259C4 loads images only when `DrawSync(1)` says the
GPU is done, the XA player waits for a callback.  The port's work takes
no time, so on its own it can't be frame for frame the emulator's.  So
the emulator's run also writes a trace (psx_run's `$PSX_RUN_TRACE`,
through the core's interpreter hook, tools/pcsx_spulog.patch): every
call the game's code (3370's text to 624C8's) makes of the library
functions the port lists with `--timing-hooks` (VSync, DrawSync, the CD's
syncs and commands with their result bytes, CdGetSector's words,
CdSearchFile, CdInit, GetRCnt, TestEvent; the DrawSync and CdReady
callbacks from anywhere; 3370's VSyncCallback function; rand and srand),
with its frame and what it returned.  With `--timing TRACE` (port/host/timing.c) each such call of
the port's takes the emulator's next call of the same function, runs
vertical blanks until the port's frame is the emulator's, and returns the
emulator's answer; the callbacks are made when the emulator's were.
SetDispMask, PutDispEnv, LoadImage and DrawOTag are points that only
bring the frame (when the emulator's next call is theirs), where the
game's CPU time shows without any answer.  The VSyncCallback function
(func_800141DC, which steps the game's counter of vertical blanks
`D_801F8538`) runs after a blank only where the emulator's did: the
emulator can lose a blank's interrupt (us's frame 6943, where 28D28's
256 LoadImages keep the GPU's DMA interrupt busy over it).  Where the
game reads that counter after a frame's work with no hooked call before
it, the port's frame can still be one behind the emulator's: the mission
loop's step calls `port_timing_now()` (common.h: the frame of the
emulator's next hooked call), and 34B68's radar, whose blink is the
counter's bit 4, `port_timing_mark("func_80055514")` (the frame of the
emulator's entry into the function, an S hook of its own); where the
read follows a call of a game function, `port_timing_return(name)` (the
frame of the emulator's return from it, an R hook of its own: 2E710's
`func_800426F0` after `func_8003FCDC` and `func_80029944`).  `rand()` and
`srand()` aren't
replayed but checked: the first number that differs from the emulator's
is reported, the first sign that the game's state has left the
emulator's.  Everything else is the port's own, so what still differs is
a bug in the port.  Without `--timing` (`PORT_TIMING=`) the comparison
is of the port's own run (`--align` then shows how its timing drifts).

The emulator's frame n ends where its n-th `retro_run` does, just before
the vertical blank; the port's frame n ends at its n-th blank
(`port_vblanks == n`).  The script's buttons for frame n are the ones the
BIOS reads in the blank that starts it, as psx_run's.

**Other scripts**: `PORT_SCRIPT=NAME` checks tools/inputs/NAME.<v>.txt
instead of mission1's, in build/<v>/port-check-NAME/, for the frames its
`# length: N` line gives.  A script's `#poke FRAME NAME[+OFFSET] VALUE`
lines (a comment to psx_run) set the 32-bit word at a game variable
before frame FRAME runs, on both sides: the port reads them itself, by
the variable's name (port/host/input.c, through game_vars.py's tables),
and the Makefile hands psx_run the link map's addresses as
`$PSX_RUN_POKE` (tools/script_pokes.py).  `2:BUTTON` is controller 2's
(psx_run plugs controller 2 in only for a script that presses its
buttons).  us has three besides mission1:

- `missions` (17400 frames): six missions in a row, the first five won
  by pokes (D_801F8548 5, D_801F8544 14, what the level script's "won"
  opcode does, as card_check.py), the level's movie left out by CROSS
  held at its start (the emulator's MDEC rounds the movies' pictures its
  own way, port/mdec/README.md), the results, the prototype selection,
  the briefings and the missions in play: Hidden Desert Base, Occupied
  City, Enemy Air Base, Canyon Run, Wastelands, Fortified City;
- `saveload` (9000 frames): the first mission won, the game saved on a
  blank card from its results, the second mission, the pause menu's
  OPTIONS and MAP, then LOAD and the saved game played from its briefing;
- `twoplayer` (5400 frames): the two-player mode, both prototype
  selections, the arena selection (HOT TREADS), the split-screen match
  played by both controllers.

eu has the same three (missions.eu.txt 17100 frames, saveload.eu.txt
8700, twoplayer.eu.txt 5400): us's on eu's frames, the menu 100 frames
later and the missions 300 earlier, each checkpoint looked at in the
emulator; and versus.eu.txt with versus2.eu.txt for `port-net-check`.
What eu's found: the briefing's wait (49BA0's `func_8005A458`) idled
before its first poll of the pad, so a press that came the frame after
it started had no poll that saw the button up, and was lost (now it
polls first, as the PlayStation's loop does at once); a vertical blank
coming inside the pools' reset (`func_800219C4`'s mark); the emulator's
movie sectors, which the port's drive took sooner (below); and in the
last mission (missions.eu.txt, Fortified City) two blanks coming inside
a frame's work between calls the trace has, where the game stamps
objects with `D_801F8538`: the 16933rd between two of D924's
`func_8001F2C8`s (the smoke a hit sets up: on eu the fifth blank steps
the counter by 2, so the smoke's and its `D_800D1074` object's times
were 2 early, and that object went a frame before the emulator's: the
one polygon the emulator drew more at 16986, shown from 16989, its
commands otherwise the same word for word), and the 17014th between
2E710's `func_8003FCDC` (a shot against the map, whose hit makes the
smoke) and `func_800426F0`'s stamp of that shot (`D_800B803C`'s
`unkAC`, 1 early).  Now `func_8001F2C8` and its callers
`func_8001F8B0`/`func_8001F978` take `port_timing_now()` before the
stamps (the emulator's next hooked call is their own `rand()`), and
`func_800426F0` takes the frame of the emulator's return from
`func_8003FCDC` and from `func_80029944` (`port_timing_return`: R hooks
of their own) before it stamps the shot.

What they found: the second player's setting that D924's
`func_80021330` returns (34B68 draws the sight in the middle of each
half while it isn't 0) read `D_801F8590[kind]`, which the port defined
apart from `D_801F8594[2]` (exe_data's `HOST_COUNT`), never written: it
is `D_801F8594[kind - 1]` (GCC takes the -1 into the address, the label
the disassembly gave), and 34B68's `D_801F8598[unk568]` the same way
`D_801F859C[unk568 - 1]` (a count per player, 3370's).  And with a
movie that plays (the levels' movies after a win: the first mission won
by the pokes at 2500 and the movie left to run), the port's drive
streamed the movie's first sectors as soon as the game asked, about 25
vertical blanks before the emulator's (no call of the game's waits for
them): the ring (32 sectors) filled while the game was still busy and
frames 5 and 6 were lost.  Under `--timing` the drive now stops at a
stream's sector until the emulator's libcd has taken it
(`StCdInterrupt`, a hook): every frame is the emulator's, shown in the
same vertical blank, and differs only by PCSX-ReARMed's MDEC rounding
(1 in 31 in a component, about 7% of the pixels); the emulator's
interrupts of a frame come in before a `StGetNext` that finds nothing
idles, as they come while the game polls.  On its own timing the port
loses none, by default (instant reads; checked on us's level movie and
eu's, and on eu's intro: every frame from the first, in order, none
lost) and with `--drive-timing` (us: all of the movie's frames, one each
4 vertical blanks, 34 blanks after the emulator's, 29 of them from the
loads before the movie, DuckStation's reads against PCSX-ReARMed's, 5
from the seek).

Bugs this found, now fixed: B9E8's POLY_GT4 pools (0x12C00 bytes on the
host) overran `D_801E7D08` (0x10000) into .sdata, which made the
player's camera an unknown mode and nothing 3D was drawn (exe_data's
`HOST_COUNT`); `ClearOTag`'s terminator is Psy-Q's 4-NOP primitive; the
menus' cursor (4B16C's `D_80102CFC`, `D_80102C9C[4]`: below); the map's and radar's frame
colours (`D_8008EE84`, an alias of `D_8008EE4C.unk38` now:
`ALIAS_FIELD`); eu's .sdata past us's `.bss` start, which wasn't filled
(the eu port crashed loading its first level); `D_800B8C3C`'s objects
(the vehicles of D_800B803C's pool in use) typed as a second struct with
the PlayStation's offsets, whose kind 34B68's `func_8004CD4C` read from
the upper half of a pointer on the host (0x5555) and looked up far past
`D_80091304`: their models weren't drawn (the polygons missing from frame
2043), and once the variables' layout changed (`--state-log`'s build,
below) it crashed.  Then, in this
order: the kind-0x74 model's parts read through `D_800926FC`, a label of
its own in the original for `D_80091304[0x74].unk8` (two objects on the
host, the port's never set: those models weren't drawn); the mission
loop's step read a frame early (a frame of 3 blanks became 2 and the next
4: from frame 3046 every unit moved by another step, `rand()` apart at
4031; `port_timing_now`); 5DD08's `func_8006EE34` and `func_800700F0`
returning 0 past their box tests where the PlayStation returns what the
last test left in `$v0` (`in_box_v0`); the VSyncCallback function run
after a blank the emulator lost (the CD-wait squares blinking a frame
early from 6964); the radar's blink read a frame early (eu's 2036).

### The sanitizers' reports

`PORT_SANITIZE` (AddressSanitizer and UndefinedBehaviorSanitizer, the
alignment check included now that the heap's blocks are 8-aligned) over
mission1's script reports nothing, us (7800 frames) and eu (7000), its
pictures the plain build's; nor over us's missions, saveload and
twoplayer (the last two found the two reads below, "Indexes past a field
into the next", fixed).
What it found and how each was made right, the PlayStation's build
matching throughout:

- **Names the port couldn't make one object** (exe_data warned that one
  lay inside another across several parts):
  - `D_800CFFC4` was no variable: GCC folded D924's
    `&D_800D1EFC[id - 500].unk8` into one address 0x1F40 bytes before
    `D_800D1EFC`, which splat named.  The C says so now, on both builds.
  - `D_8010171C` is `D_801014A4.unk278`, the vehicles that may be chosen
    (8E34's codes set them, D924 as a pick-up is taken, 4B16C's
    `func_8005FD88` reads them): the C names the field.
  - `D_80102CFC[0]` and `[1]` are `D_80102C9C[4]` and `[7]`: the
    original's code had a label at `[4]` and stepped 0x48 bytes from it.
    D924's and 2E710's effects take those, and 4B16C's menus' cursor reads
    `[4]`'s frames on both builds (the `TARGET_PC` read is gone).
  - `D_800900D0` (the sound test's items) has 11: the run to the next
    name the C declares, rounded up to whole items, had taken in the
    string tables after it and the start of `D_80090318`.
  - `D_8009344C` stays an object of its own (exe_data's `APART`): only
    `D_800927FC`'s 0x48th kind lies over its row 0, past that array's
    data (28D28 clears 0x48 kinds, the data has room for 0x47 and 0x24
    bytes): the clearing's NULL lands on `[0][3]`, NULL already, and row 0
    (units no player drives) is never set otherwise.
- **Indexes past a field into the next**, each read as the PlayStation
  reads it:
  - B9E8's third display buffer (us), `unk0[2]`, written over the first
    ordering table, which is cleared before it is drawn, and which nothing
    points at: left out on the port (on the host it ran past the buffers).
  - The level header's 0x35 images from `unk70` to `unkDA` (28D28's loader
    in one loop, 4B16C's images 45 to 50): `LEVEL_IMAGES` (game/level.h)
    reads them as one array on the port; the fields between are all
    `s16` and bytes, laid out alike on both.
  - 53F38's copies of 25 `POLY_GT3` of 16, running on over the quads
    copied whole next: the port copies the 16.
  - 4B16C's `func_8005D514` and `func_8005D328` callers took the level
    header's images 13 and up through `unk70`, a field of 16: they read
    through `LEVEL_IMAGES` too (saveload's results screen).
  - D924's `D_801F85B4[unit->unk568]`, by player from 1: past the
    one-player word, the two players' `D_801F85B8` (3370's) on the
    PlayStation.  `D_801F85B4` is declared as the three words, so that
    exe_data makes `D_801F85B8` its `[1]` on the port (twoplayer).
  - 49BA0's message slots by `player - 1`, where D924's `func_80023388`
    passes 0 for a unit no player drives: the entry before, the previous
    slot's or the field before the array (all `s32`, laid out alike),
    through a pointer on the port (`SLOT_PLAYER`), so that it writes the
    same word.
- **The heap** (`D_8010304C`): what the game keeps there is allocated by
  the host's `sizeof`, larger where it holds pointers or primitives, and
  on the port in even words (game/heap.h's `heap_words_pc`, called by
  every allocator the files have, under `TARGET_PC`), so that each block
  is 8-aligned, as a host that traps on unaligned 8-byte loads needs.
  Against the emulator's RAM at the same places of the missions script
  (us), the host's bottom is 1.19 to 1.20 times the PlayStation's: the
  first mission's 175,412 words to 147,274, the second's 178,296 to
  148,223, the third's 186,094 to 156,702 and at its fullest (frame 8534)
  222,932 to 187,819; what the top holds (files) is the same bytes.  So
  `HEAP_WORDS` is 1.25 times the PlayStation's 0x36DB8 on the port
  (280,870 words): whatever fills the PlayStation's heap fits, with room
  to spare.  With the PlayStation's own count the third mission came
  within 1,764 words of the end (before the even rounding it ran short
  there).  The port reports the least room the heap had at the end of a
  run ("heap: at most N of its 280870 words used"): us's mission1 197,306,
  missions 222,932, saveload 216,834, twoplayer 178,930.  The
  executable's data has none of it, so only the debug menu's sizes show
  the difference.

### Determinism

```
make VERSION=us port-determinism                    # ~40 s; build/us/port-determinism/
make VERSION=us port-determinism PORT_DET_RUNS=5
```

runs the port `PORT_DET_RUNS` (2) times with each renderer at once
(tools/port_determinism.sh): the software renderer, and GL at scale 2 and
16:9 without in-between images, headless with mission1's input for
`PORT_FRAMES` (7800) frames, ASLR on (each run's heap, stack, libraries
and the executable itself somewhere else), and compares every frame's
picture hash and the sound (`--hash`, `--wav`) across the runs: they must
be the same files.  A pointer used as a number, a read of memory the run
never set, anything that depends on where things are or on the time
shows up there.

It holds: 5 or 6 runs of each, five times over, all the same (and the
software renderer's 40 runs before that, and the sanitizer build's).
What else was tried, mission1.us, us:

- the PORT_STATE_SECTIONS build's `--state-log` with ASLR on: the
  variables' digests differ from the first frame (pointers are among
  their bytes), but the GTE's registers and the `rand()` results and
  seeds are the same in every frame, with either renderer;
- `PORT_AUTO_VAR_INIT=pattern` and `=uninitialized`: the same pictures as
  the default `zero`;
- MemorySanitizer: below.

**MemorySanitizer** (by hand: `cmake -S port -B build/port-msan -G Ninja
-DCMAKE_C_COMPILER=clang -DPORT_VERSION=us -DPORT_SDL=OFF -DPORT_GL=OFF
-DPORT_AUTO_VAR_INIT=uninitialized "-DCMAKE_C_FLAGS=-fsanitize=memory
-fsanitize-recover=memory -fsanitize-memory-track-origins=2"
-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=memory`, run with
`MSAN_OPTIONS=halt_on_error=0`) reports nothing over us's mission1,
missions, saveload, twoplayer and versus, their pictures the plain
build's.  It found three reads of unset memory, none of which reached a
picture or a variable; each is set or left alone now, so the port no
longer leans on `-ftrivial-auto-var-init=zero` for them:

- 4B16C's `func_800628CC` widens a text's box (`unk20` to `unk26` of
  `UnkStruct_80062DA0`) with every character, and `func_80062DA0` doesn't
  set it first: a cursor on the stack (4B16C's and 34B68's eleven) starts
  with what the stack held on the PlayStation.  Only `func_80062DDC`'s box
  is ever read (`func_80062DFC`), so that never shows: on the port such a
  cursor is declared `TEXT_ON_STACK` (game/text.h), zeroes.  The menus'
  cursor in 8E34's `UnkStruct_8001AED4`, not on the stack, is as it was.
- 3370's front end, a saved game's results (state 24): `func_8005B4AC`
  fills a saved game on the stack but for the items held (`unk1D8`),
  which it reads, clearing those whose spawn points have objects out.
  Nothing reads them after (`func_8005BCE0` takes `D_801014A4`'s), so what
  the PlayStation's stack held there never shows either: the port clears
  the saved game first.
- The GTE's `ldv` read an SVECTOR's `pad`, which the register drops (VZ
  is the low half): 259C4's `func_80037164`, 34B68's `func_8004F540` and
  others leave it unset.  The port's `ldv` no longer reads it.

What did differ from run to run was the GL renderer on an RX 7900 XTX
(radeonsi, Mesa 26.3.2): about every other run of mission1 at scale 2,
one frame's picture, a different frame each run.  The check ran GL with
`AMD_DEBUG=nodcc,nooptvariant` for it; it doesn't now: 16 runs at once,
four times over, are all the same and the same as with them (and 12 at
4:3).  Three
things, found by keeping a run's pictures against a `nodcc,nooptvariant`
run's and looking at the frames that differed:

- **The colour's export.**  radeonsi has the fragment shader hand an
  `RGB10_A2` target's colour over as half floats, which the CB rounds to
  10 bits.  The shader's first variant converts to half floats rounding
  toward zero (`v_cvt_pk_rtz_f16_f32`, in its epilogue); the monolithic
  variant it compiles in the background folds the last multiplication
  into `v_fma_mix`, which rounds to nearest.  Where the colour isn't 5
  bits (the true colour, above scale 1) the two give 10-bit values a unit
  apart, so a frame drawn before the variant was ready differed (frame
  1463: 4 pixels a unit of green apart; `AMD_DEBUG=mono` draws as the
  late variant).  The shaders round to the target's steps themselves now
  (FS_DRAW's true colour, gl_pack.c's xBR and replacement uploads, the 8
  bits of the display's true colour), and a step's value comes through
  either rounding unchanged: `AMD_DEBUG=nooptvariant` and `=mono` give
  the same pictures.  (GLSL's `precise`, from ARB_gpu_shader5, didn't
  help: the rounding is the export's, not the arithmetic's.)
- **Pass 2's copy.**  A frame now and then had a 4x2-pixel block (at the
  block's alignment) of a target as it was before the batch's last
  draws: pass 2 had blended with a copy of the target (the blit of
  pass 1's box) that wasn't all there yet.  `glFinish()` after the blit
  made every run the same; `glTextureBarrier()`, `glMemoryBarrier()`,
  `glWaitSync()`, `AMD_DEBUG=forcegfxblit` or `forcecomputeblit`, and
  the copy drawn with a shader in place of the blit didn't.  So it is
  the driver's (with delta colour compression: never with `nodcc`), and
  the port no longer copies where it needn't: with a texture barrier
  (GL 4.5, ARB_ or NV_texture_barrier) pass 2 reads the image it draws
  into, after `glTextureBarrier()`, which that extension allows as each
  pixel of pass 2 is written once.  OpenGL ES (WebGL), macOS's 4.1 and
  `--msaa` (the blit resolves) still copy.
- **Drawing the display over the last one.**  The display is drawn into
  `out` (RGBA8) with one quad over the whole of it, and now and then a
  4x2 block of `out` kept the previous picture: on such a frame the image
  it was drawn from, read back twice, was every run's, and drawing the
  display again at once gave the right picture.  `glFinish()`,
  `glMemoryBarrier()` or `glTextureBarrier()` before the draw, `out` as
  `RGB10_A2`, or `out` read back through a copy didn't change it, and
  with `nodcc` it never happened: the driver's again.  The port clears
  `out` before each display (`psxgl__out_begin`, a fast clear), as the
  pillarboxed 4:3 display always did, and then it never does.

### References

```
make VERSION=us port-ref-check                      # ~25 s: the run against port/ref/mission1.us.txt
make VERSION=us port-ref                            # writes it again
make VERSION=us port-ram-check                      # the game's variables against the emulator's RAM
```

`port/ref/<script>.<v>.txt` (mission1's, us and eu) is committed: for
each of the run's frames (the port alone, headless, software renderer, no
sound, mission1's input), the picture's hash and a digest of the game's
variables, nothing of the game's.  `port-ref-check` runs the port and
says the first frame whose picture or variables differ.

**The digest** (`--digest-log FILE`, port/host/digest.c) is of every
variable the game's C defines and every one of the asm's it reads, each
as the PlayStation lays it out (gen/digest.c: exe_data.py's probes of
both layouts): its scalars little-endian at their PlayStation offsets,
of each pointer only whether it is NULL, no padding.  So it is the same
on every host (32-bit, big-endian: above), and the bytes it digests are
the ones the emulator's RAM has at the same addresses.  Left out
(exe_data.py's `DIGEST_POOLS`, each with its reason): the heap's and the
second arena's words (game/heap.h's `D_8010304C`, twice the size on the
port, and B9E8's `D_801E7D08`: memory the game hands out, holding
structures with pointers); the marks of how much of the heap things took
and where its bottom and top were (28D28's `D_801F85EC`..., the
scripts', the level's), which depend on the size of a pointer; every
SVECTOR's and VECTOR's `pad` (what the memory held there: 28D28 never
writes a level's spawn points', a message carries its caller's stack's;
the GTE never reads it); `D_801DF20C`'s TIM `crect`, which the copy of the background's
name past its 20 bytes reaches where a pointer is 4 bytes and doesn't
where it is 8; the unions that hold a pointer (a message's `unk8`, a
script's value or a cell: read as the number, it would be an address);
and the variables whose types the probes can't lay out (arrays of
function pointers, arrays without a size: gen/digest.c's comment lists
them).  A word the game
writes as bytes is taken as bytes (`DIGEST_BYTES`: `D_801DF20C`'s TIM
mode, under that name).
`--digest-at N,...` writes those frames' variables as a 2 MiB RAM image
and a mask of their bytes.

**Against the emulator** (`port-ram-check`, `PORT_SCRIPT=` as port-check):
psx_run runs the script with the hooks' trace and writes the RAM at each
checkpoint's first `VSync()` call after the frame's end
(`$PSX_RUN_RAM_AT=VSync`); the port, on that trace's timing (as
port-check), writes its variables at the same call of the same frame
(`--digest-at` under `--timing`, host_digest_point), and
port/tools/ram_compare.py compares them variable by variable, scalar by
scalar.  What may differ is port/ref/ram_known.<v>.txt (`--allow`: a
variable's field, by name, offset and stride, each with its reason above
it; the check fails on anything else).  us and eu, 2026-12-13:
mission1's checkpoints, missions', saveload's, twoplayer's and versus's
all equal but for the allow list's one entry, the voices of the looping
sound effects (`D_801DE73C[].unk8`).  That one is the emulator's:
libsnd's tick (`SpuVmFlush`) reads every voice's ENVX and gives a key on
a free silent voice, else the quietest; dfsound renders at the vertical
blank and at register writes, not at a read of ENVX, so what the tick
reads is the envelope at the blank before it, and it starts a voice
later than the hardware does.  `snd_replay --emu-timing N`
(port/spu/README.md) replays the game's calls through the port's libsnd
and SPU on that timing: with the ENVX of the frame's end and the tick's
writes 11 samples or more after the call, all of mission1's 51,040
writes are the emulator's (107 apart without: a voice whose sample ends
a few samples before the tick, silent on the port, still sounding in
the emulator); with ENVX read when the tick reads it, as on the
console, the writes would have to come 16 samples late, where the
console's CPU takes about 5 to them (the emulator's cycles) and its
voices start 4 samples after a key on (Mednafen's model, checked on
hardware).  Choosing the emulator's voices would mean the port's ENVX
following dfsound's rendering, not the SPU's, so the entry stays.  Since 2026-12-13 also 28D28's heap measures of the
level's parts (`D_801F85F4`...`D_801F8614`, only the debug menu reads
them): the port allocates in even words, so that every block is 8-aligned
("The sanitizers' reports", the heap).  What differed before, and why:

- the second controller: the emulator's run has none plugged in (the
  BIOS's buffer 0xFF 0xFF); the port gave a digital pad with nothing
  pressed.  Now the port has none unless a script presses its buttons,
  `--input2`/`--pads` gives it, an online match is on or a second game
  controller is plugged in (`port_pad_present`);
- values that change within a frame and stamps 2 apart: the dumps were
  taken at different points of the game's frame (now both at the same
  `VSync()` call), and where the game reads the vertical blank count
  (`D_801F8538`) mid-frame, after work that takes the emulator's CPU
  time, the port's `--timing` now catches up with the emulator's frame
  at that function's entry (`port_timing_mark`, as the radar's): D924's
  `func_8002A4A8` (stamps every pooled object at a level's start),
  2E710's `func_800426F0` (the shots that hit), D924's `func_80029944`
  (a hit unit, its shields' times) and 49BA0's `func_8005A14C` (a sound
  effect's next time);
- the units' positions and headings from 6600 (`D_800934AC`): they
  followed the hits' stamps, and are equal with the marks above;
- 49BA0's (`D_8008EBD0`) and the movie player's (`D_801F8C28`) fields:
  equal with the dumps at the same point and `CdGetToc` giving minutes
  and seconds only (the drive's GetTD: a track plays from its pregap, as
  on the PlayStation).

`port-hosts-check` (below) compares the same digest across hosts, where
it must be the same in every frame.

## How it works

### The build

`port/CMakeLists.txt` compiles every `src/*.c` with the host's clang as
ordinary C (`-std=gnu89`, `TARGET_PC`, `VERSION_US` or `VERSION_EU`,
`NON_MATCHING`), in the host's byte order and pointer size, with the
port's libraries (`port/psyq`, `port/gte`, `port/gpu`) and the host
(`port/host`), into one program.  No 2 MB RAM array: every variable is
an object of its own.  `NON_MATCHING` gives the port the C of the near
misses (8E34's `func_8001A0E4`, the debug menu); 53BF0's handwritten asm
has its C under `TARGET_PC` (checked by `make port-equiv-check`).

The PlayStation build doesn't change: every port-only line is under
`#ifdef TARGET_PC`, or portable C that compiles to the same code (the
sha1 says so).  Under `TARGET_PC`:

- `include/common.h`: `uintptr_t` is the host's; `SIZE_CHECK` is off (the
  sizes are the PlayStation's); `SCRATCHPAD` is an array of the port's in
  place of the 1 KB at 0x1F800000; `port_idle()` (below).
- `include/game/stack.h`: D_8008EBC4's stack's words are 8 bytes, so that
  a frame counted in words has room for its structures' pointers.
- `include/psyq/libc.h`, `libapi.h`: the BIOS's `rand`, `srand` and file
  functions are renamed (`port_bios_*`) so they don't meet the host's.
- `src/3370.c`: the game's `main` is `sr_main`; the host's `main` calls it.
- Functions that fall off their end without a `return` return what the
  PlayStation's `$v0` holds there, where it was worked out from the
  objects (4B16C's `func_80060F78`, 259C4, 3370, 5DD08's
  `func_8006EE34` and `func_800700F0`, whose last box test leaves its
  next operand there: `in_box_v0`).
- Where the original reads past an object into the next one in memory
  (an out-of-bounds index into a neighbour), the port reads the
  neighbour by name (D924's `func_80021D9C` and `func_8001D8D4`).
- 4B16C's forms file is read field by field from the PlayStation's
  offsets (its records have 4-byte pointers among their fields).

### The executable's data

The C still reads about 200 variables whose bytes the asm defines on the
PlayStation (`extern`s no C defines, and tentative definitions: docs/
DECOMPILING.md, "Globals and $gp").  The port's executable mustn't carry
the game's bytes, so `port/tools/exe_data.py` (run by the build) writes:

- `gen/tu/<object>.c`: `src/<object>.c`, then a definition (zeros) of each
  such `extern` it is the first to declare, of the C's type (an array the
  C leaves without a size runs to the next variable the C declares, or
  `HOST_COUNT`'s length where the code reaches further);
- `gen/exe_fill.c`: for each variable whose bytes aren't zeros, where they
  are in the executable and how they map onto the host's layout of its
  type: runs of bytes, from their PlayStation offsets to their host ones,
  and pointers, each resolved by the generator from the executable's
  word to the link's symbol it points into and an offset there (mapped
  onto that symbol's host layout).  The offsets come from two probes of
  each file, the port's C on the host and the PlayStation's C on i386
  with 8-byte values 8-aligned (which lays a structure out as the
  PlayStation does), read from clang's AST.  Data the C doesn't declare
  that a pointer reaches is copied as bytes.  A checksum of all those
  bytes says the disc is this build's version.
- `gen/port_aliases.h`, included before every file of the game: a name
  the C declares for a part of another variable (display.h's
  `D_8008E5C0` is `D_80085CE8.unk88D8`) is made that part,
  `#define D_8008E5C0 (*port_alias_D_8008E5C0)`, the pointer defined as
  the part's address (or, for an array that is a run of another's
  elements of the same type, the element it starts at).  30 for us.
  Where the alias spans several parts of
  the other, the generator warns and the two stay apart, unless exe_data's
  `APART` lists it with the reason (below, "The sanitizers' reports").

At startup `port/host/exefill.c` reads the disc's executable (SYSTEM.CNF's
boot file), checks the checksum and fills the variables; LIBGTE's tables
(ratan2's) come from it too.  us: 143 variables, 86 KB, 198 pointers;
eu: 144, 86 KB, 198.  Data the C names only to have it typed counts too:
8E34's `port_8E34_strings` (under `TARGET_PC`) names the debug menus'
lists of strings (8E34.h's `D_8008FF04` ... `D_801F8694`, each as long as
the link's label), which the items' `unkC` point at, so they are arrays
of `char *` resolved one by one, not 4-byte words a 64-bit host would
read as 8 (eu's names for them: tools/vermap.py maps data that only data
points at).  Where the executable's data ends (what follows is
the .sbss and .bss: zeros) is the link's `main_bss_VRAM`, each
version's own; of the link's names for one address the C's is the one a
pointer resolves to (eu's link also has `D_801F8E84_eu`, us's
`D_801F8968`).

### The snapshot

The port builds without the disc from `port/snapshot/<v>` (committed, us
and eu, 106 KB and 107 KB in two files each), as CI builds it. The build
reads nothing else outside the repository: exe_data.py's two inputs from
the extract, `build/<v>/sr.<v>.elf`'s symbols and the executable, are
all it takes from there, and the snapshot holds what it reads of them
and none of the disc's bytes; nothing in it depends on the host or the
compiler:

- `symbols.txt`: the link's symbols as exe_data.py keeps them (`nm -S`'s
  format: address, size, code or data, name; about 2950, the names
  `symbol_addrs.<v>.txt`'s and the asm's labels), `main_bss_VRAM` among
  them.
- `exe.json`: exe_data.py's answers from the executable's bytes, keyed by
  where in the file it asked: for each variable it considers (offset and
  size) whether its bytes are all zeros (174 for us); the word at each
  offset of a pointer it resolves, an address (or NULL: 264); and the
  runs the host fills from the player's disc (108, 85 KB) with their
  FNV-1a checksum, the one exefill.c checks at startup (one 32-bit sum
  over 85 KB: it tells this executable from another and says nothing of
  a value). exe_data.py reads the executable through these three
  questions only (its `Exe`), so the snapshot is everything it learns
  from it.

With the snapshot, gen/ (`tu/*.c`, `exe_fill.c`, `port_aliases.h`) is
the same, byte for byte, as from the extract, and so is the program:
`gen/exe_fill.c` holds names, offsets, sizes, symbol resolutions and the
checksum, never the game's bytes (its pointers are symbols and offsets;
a pointer it can't resolve would be the word, an address, and there are
none).

`port/tools/snapshot.py` writes it, after `make VERSION=<v> extract` and
`make VERSION=<v>`: it runs exe_data.py from the extract for the host's
clang and for emcc (wasm32, the other pointer size: `$EMSDK`'s or the
PATH's emcc), checks the two read the same, writes the two files and runs
`port/tools/disc_free_check.py` on them:

```
make VERSION=us port-snapshot   # then make clean, make VERSION=eu extract && make VERSION=eu port-snapshot
make port-snapshot-check        # (in make layout-check)
```

**When to regenerate it**: whenever `make port-snapshot-check` fails,
for both versions. It fails when a change to src/ or include/ changes the
data the snapshot covers: a variable the C newly declares and no C
defines (an `extern` of the asm's data), one it no longer reads, a type
that puts pointers elsewhere or changes a variable's size or extent, or
a change to the split or the link that moves the symbols. Its first part
needs no disc and runs in CI: exe_data.py from each version's snapshot
with `--strict`, which fails when the C asks for an answer the snapshot
doesn't have or no longer asks for one it has (a CMake build from a
stale snapshot fails the same way, at the generator). Its second part,
for the version the tree is extracted and built for, writes the snapshot
again from the extract into `build/snapshot/<v>/` and compares it with
the committed one, and compares the generated C from the two.

`disc_free_check.py --snapshot port/snapshot/<v>` checks the files' form
without the disc (every line of `symbols.txt` an address, a size and a
name; `exe.json`'s values booleans, NULL or addresses inside the 2 MB,
and one checksum); `--disc FILES...` scans any files whole, with the
extract, for runs of the disc's bytes: the executable's data the port
leaves out (the snapshot's fill runs) and every other file of the data
track (32 bytes or more with 6 or more distinct values, not a counting
progression: a font's tables count up too). The game's C and its own
initialized data are compiled in, as they are in the repository; those
aren't the bytes looked for.

Checked (2026-12-12, both versions): for native x86-64 (clang 21), the
page and node's build (emcc 6.0.12), CMake's build from the extract and
from the snapshot in one directory gives the same gen/ files and the same
binary (`futuretanksr`, `futuretanksr.wasm`), so mission1's 7800 frames
give the same `--hash` (us `9604c575...`, eu `6d55b1b3...`). A clone
without the disc, the extract or `.version` builds the native port for
both versions, the libraries' tests and the page from the snapshot
alone, with the same `--hash` over mission1 for both versions, and the
page plays from it in headless Chromium (web_check.mts, the us disc: the
executable's data filled, 60 frames/s). `disc_free_check.py --disc` finds
nothing of the disc's in the snapshots, the native binary or the page's
files. A test declaration of an asm variable in src/ fails the check
and the build ("no answer for whether the 0xCC bytes at 0x75904 are
zeros").

### Primitives and ordering tables

On the PlayStation every primitive, and every ordering-table entry,
starts with a word: the next primitive's address in 24 bits and the
primitive's length in words.  A host pointer doesn't fit, so on the port
(`include/psyq/libgpu.h`, P3's: port/gpu/README.md) the tag is
`OTTag { void *addr; uintptr_t len; }`, NULL ending a list where the
PlayStation has 0xFFFFFF, every primitive's `u32 tag` is an `OTTag tag`,
and the game's ordering tables are `OTTag` arrays.  The macros
(`setaddr`, `getaddr`, `nextPrim`, `isendprim`, `getlen`, `setlen`,
`addPrim`) work on both.  259C4's `func_800370A4` walks a table checking
it, and expects the PlayStation's lengths (a list ends at a tag of length
4 and no address).

### The GTE

`include/psyq/gte.h`'s macros (inline asm on the PlayStation) are, on the
port, one function each, `gte_<name>(...)` calling `port_gte_<name>(...)`
over one GTE in C (`port/gte`, P2's: port/gte/README.md), the 38 of
them (`port/gte/gte_macros.h`; `make selftest`'s gte_macros_check runs
each against its asm).  LIBGTE's functions (`InitGeom`, `RotMatrix`,
`ratan2`, ...) are `port/gte/libgte.c`'s.

### The libraries

`port/psyq` has the rest of what the game calls of Psy-Q's libraries and
the BIOS, from their documented interfaces.  A stub logs its first call
(`stub: NAME (frame N)`).

| Library | Written | Stubs |
| --- | --- | --- |
| libapi | critical sections, `SetMem`/`InitHeap` (no-ops), root counter 1 (`GetRCnt`: the lines of the frames so far), events (opened, delivered, tested), the pads' buffers (`InitPAD`), the scratchpad; the BIOS's files on the memory cards (`open`, `read`, `write`, `close`, `erase`, `firstfile2`, `nextfile` on "bu00:", port/psyq/bu.c: below, "Memory cards") | other counters, `WaitEvent`'s wait |
| libetc | `VSync` (the frame: below), `VSyncCallback`, `ResetCallback`, `PadInit`/`PadRead` | `VSyncCallbacks`, `InterruptCallback`, `DMACallback` |
| libcd | `CdSearchFile` over the disc's ISO 9660, `CdRead` (synchronous, also 2340-byte sectors), `CdReadSync`, `CdGetToc`, `CdIntToPos`/`CdPosToInt`; a drive with its own clock for the rest (below, "Sound and movies"): `CdControl` (`Setloc`, `SeekL`, `Setmode`, `Setfilter`, `Play`, `ReadN`/`ReadS`, `Pause`, `Stop`, `Mute`, ...), `CdRead2`, `CdReadyCallback`, `CdGetSector`, `CdMix`, the streaming ring (`StSetRing`, `StSetStream`, `StGetNext`, `StFreeRing`, `StClearRing`, `StUnSetRing`) | `CdlForward`/`Backward`, `CdlGetloc*`, `CdlGetTN`/`TD` (the game doesn't send them), `CdSyncCallback`'s and `CdReadCallback`'s calls |
| libsnd/libspu | port/spu (P4's: port/spu/README.md), translated from the game's copy, over an SPU in software | |
| libpress | port/mdec (P5's: port/mdec/README.md), over an MDEC in software | |
| libcard | the cards as files (below, "Memory cards"): `_card_info`, `_card_load`, `_card_read`, `_card_write`, `_card_clear`, `_new_card`, `_card_status`, `_card_format` (FORMAT.OBJ's, from its asm) | `InitCARD`, `StartCARD`, `StopCARD`, `_bu_init` (nothing to do) |
| libc (BIOS) | `rand`/`srand` (the BIOS's generator) | |
| unnamed | `func_80071CC8` (624C8: LIBSND's SsInit) and `func_80072BB4` (633B4: LIBSND's shut-down) are port/spu's; `func_8007987C` (6A07C, after FORMAT.OBJ: "buXY:" formatted by `_card_format`, from its asm) is libcard.c's | |

The port has no interrupts: `VSync()` is the frame boundary.  Each
vertical blank the host shows the picture, reads the input, keeps the
pace (59.94 Hz, 50 for eu, unless `--fast`), counts `--frames`, then runs
what the interrupt did, in the PlayStation's order: the pads' buffers,
then `VSyncCallback`'s function, then `port_vsync_hooks()` (the sound:
below).  A loop that spins on what the interrupt
changes (49BA0's `func_8005A458`, on D_801F8538) calls `port_idle()`
under `TARGET_PC`, which runs the next vertical blank.  The game runs on
the host's main thread; everything is synchronous (a `DrawSync` callback
runs at the end of the operation, a CD read completes in `CdRead`, the
CD drive's sectors come during the vertical blank's sound, below).

### Sound and movies

The SPU (`port/spu`, P4's), the MDEC (`port/mdec`, P5's) and the CD's audio
(`port/xa`, P5's) are linked as the game's libsnd, libspu and libpress,
and port/psyq's libcd drives them as the CD-ROM drive would.  Their
READMEs have the hardware and the libraries; this is how the port puts
them together.

**The clock.**  The port's emulated time is the SPU's samples: 44100 a
second, 735 a vertical blank for us (60 Hz) and 882 for eu (50 Hz), the
fraction carried (none at those rates: the emulator's and libsnd's
VSync is 1/60 or 1/50 s exactly).  After each vertical blank's work,
`port_vsync_hooks()` (`port/host/audio.c`, called last in libetc's
vertical blank) calls `libsnd_port_tick()` where the VSync interrupt
would (eu's tick runs off root counter 2, 6 ticks every 5 VSyncs: libsnd
does that), then renders the frame's samples with `libspu_port_render()`
in pieces, stopping at each of the CD drive's sectors
(`port_cdrom_until()`, `port_cdrom_advance()`): a sector every 588
samples at single speed (75 a second), 294 at double speed (150).  So
the drive, the CD audio and the voices keep the same time on every run,
whatever the host's speed, and nothing renders on another thread.  The
samples go to SDL's queue (`SDL_QueueAudio`, from the game's thread;
without the pace, `--fast`, a frame's sound is left out once a quarter of
a second waits) and to `--wav`'s file.

**The drive** (`port/psyq/libcd.c`): `CdlPlay`, `CdlReadN`/`CdlReadS` and
`CdRead2` start it, `CdlPause`, `CdlStop`, `CdlSeekL` and `CdRead` stop it
(and empty the CD audio's queue, `psx_cdaudio_reset`); a command with a
position seeks there first, as libcd sends `CdlSetloc`.  At each sector,
by Mednafen's rules (its `psx/cdc.cpp`):

- reading, with `CdlModeRT`: a real-time XA-ADPCM sector (Mode 2, the
  submode's real-time, Form 2 and audio bits) goes to port/xa
  (`psx_cdaudio_xa`), only if its file and channel are `CdlSetfilter`'s
  when `CdlModeSF` is set, and never to the CPU; any other sector goes to
  the ring when streaming (`CdRead2(CdlModeStream ...)`), else to the CPU
  (`CdReadyCallback`'s `CdlDataReady`, then `CdGetSector`).  LEVELS.XA's
  briefings (src/46130.c) read this way.
- playing (`CdlPlay`, CD-DA): the sector to port/xa (`psx_cdaudio_cdda`);
  with `CdlModeAP` the drive pauses at the track's end (`CdlDataEnd`).
  The music is the disc's audio tracks, played by src/49BA0.c with
  `CdlModeDA | CdlModeAP | CdlModeRept` at single speed; the game polls
  the status every second and plays the track again when it has stopped.
- an XA or CD-DA sector that comes while the last one's sound is still
  waiting is dropped (Mednafen's rule: the CD controller holds one).  At
  the drive's rate the movies' and the 37800 Hz channels' sectors come
  exactly as the last one ends, and none is dropped; LEVELS.XA's
  18900 Hz channels at double speed bring twice what they play, and
  every second sector of theirs is dropped.  That is Mednafen's
  behaviour, **not checked on the hardware**.

The CD audio reaches the SPU's CD input (`psxspu_set_cd_input`) through
the CD controller's volumes (`CdMix`, at reset left to left and right to
right) and `CdlMute`; the SPU's CD volume and enable are libspu's
(`SpuSetCommonAttr`, from `SsSetSerialVol` and `SsSetSerialAttr`: the
movies' fade out is the CD volume).  The drive's CD frames are taken from
port/xa on its clock before the host renders each sample
(`port_cdrom_feed()`) and played `PORT_CDROM_LEAD` (256) samples later,
so the samples libspu's waits run ahead of the host's renders (up to 128
in mission1) never take a frame the drive hasn't got yet: before, they
took them early and a movie's XA could run out a few samples before its
next sector (the whole CD's sound is 5.8 ms later than before for it).
Not modelled: `CdlModeRept`'s reports.  (A pause's own time and the
sector buffer's overruns are `--drive-timing`'s: below.)

**The drive's mechanics** (with `--drive-timing`, off by default: the
port loads as fast as it can, "Timing" above; never with `--timing`): a
seek takes the time
DuckStation's hardware-tested model gives it (its `GetTicksForSeek`, in
SPU samples: reading on from where the head is, or a jump back of a few
sectors, a sector's time; within the track's reach 50 or 100 ms without
the sled; farther 200-900 ms by the distance, its random part replaced by
its mean), the motor's spin-up a second, a change of speed 0.55 s to
double and 0.83 s back to single (a seek waits for it); a read's or a
play's first sector comes a sector's time after its seek.  `CdRead()` is
asynchronous as on the console: its sectors reach the buffer one by one
on the drive's clock, `CdReadSync(1)` counts them down and
`CdReadSync(0)` waits, each poll that finds sectors left running a
vertical blank, as the game's busy poll spans one on the console.
`CdSearchFile()` waits for the sectors libcd reads: the volume
descriptor and path table the first time, the directory's first sector
when it isn't the last one's.  With `--timing` (port-check) the
emulator's answers stand for all of it, and `CdRead()` fills its buffer
at once, as before.

Also only with `--drive-timing`, DuckStation's rules (its cdrom.cpp) for
a pause and the sector buffer:

- **a pause's own time**: `CdlPause` while reading or playing takes the
  head's jump back a track and its way to the sector again, a track's
  sectors' time (2 fewer reading) less the time since the last sector,
  at least 2,000,000 CPU cycles at single speed (59 ms) and 1,000,000 at
  double (30 ms); not reading, 7400 cycles (`GetTicksForPause`).  libcd
  sends the next command after a pause's second response, so the next
  read, play or seek (and `CdSearchFile()`'s reads) starts after it.
- **a pause during a seek is refused**: a `CdlPause` while a read's or
  play's seek is under way (before its first sector) or a `CdlSeekL`'s
  gets an error, and the drive goes on reading or playing (DuckStation's
  "verified with hardware tests").  libcd's `CdControlF` sends it again
  up to three times at once (its asm), all within the seek, so the game's
  pause is lost: the briefing's voice (46130's `CdControlF(CdlPause)`)
  or the music track (49BA0's `CdControl`) plays on until the game's next
  command.  The port logs each, with its frame.
- **the sector buffer's overruns**: a sector for the CPU replaces one the
  game hasn't read (the drive keeps the newest: DuckStation's "sector
  buffer was not read, previous sector dropped"), and `CdGetSector` reads
  on from where the last call left off in the same sector, as the data
  FIFO does.  The port's callbacks run at each sector's time, so only the
  sectors the game chooses not to read go: the briefing's callback reads
  only each 32-sector block's first (its lengths), and the rest are
  replaced unread, as on the console.  The stream's ring loses a frame
  with no room as before (below, "The movies").

Over mission1 (us, 7800 frames) the pictures with `--drive-timing` are
the same with these rules as without: its five pauses end before the
game's next command (the movie's, at double speed, 1650 samples), no
pause comes during a seek, and the briefing's unread sectors were the
game's to drop.  In missions and saveload a pause comes during a seek
(saveload: frames 4875 and 7515, the briefing's voice; 5402, the music),
and the drive plays on as described.  By default (and in every
reference) none of it applies: the drive pauses at once.

**The movies** (`port/psyq/libcd_stream.c`; the player is src/48EB4.c,
port/mdec/README.md has how it works): the ring takes the sectors the
drive streams through port/mdec's demuxer (`psx_str_feed`), keeps the
complete frames not yet freed (at most `StSetRing`'s 32 sectors' worth;
a frame with no room is lost, as libcd loses sectors), and `StGetNext`
gives the oldest with its `StHEADER` (frame number, width, height),
`StFreeRing` takes it back.  The frames' bytes are in the port's own
buffers, not the game's ring.  `StGetNext` with nothing ready while the
drive reads runs the next vertical blank (`port_idle()`), as the game's
busy poll (0x800000 tries) spans it on the PlayStation, so the drive's
150 sectors a second pace the movie at its 15 frames a second.
`DecDCTvlc`, `DecDCTin` and `DecDCTout` are port/mdec's libpress; the
out-callback's `LoadImage` puts the slices in VRAM.  A button skips the
movie as on the PlayStation.

**Against the emulator** (us, by hand: `psx_run` with `$PSX_RUN_SPULOG`
and `$PSX_RUN_SPULOG_CD=1`, its screens and output samples, against the
port's `--shots` and `--wav`):

- the intro movie with nothing pressed: each of the emulator's frames
  from 450 to 1500 (every 30th) is one of the port's 11-14 frames later
  (with the drive's mechanics; 287-291 frames earlier without them, when
  a read took no time: the port has no BIOS, and the rest is the BIOS's
  and the emulator's own timing), the same offset all along, so the
  movie keeps the emulator's pace; they differ by 1 of 255 per component
  on average, PCSX-ReARMed's MDEC rounding (port/mdec/README.md).  The
  seeks, the speed changes and the asynchronous `CdRead()` alone took the
  port from 289 frames earlier to 21; `CdSearchFile()`'s reads added
  about 80 (59 later); the drive starting at single speed, as after the
  BIOS's Init (psx-spx), rather than double, took 47 off (12 later);
- the movie's sound lines up with its frames at the same offset, each
  second's level 0.7-0.9 dB below the emulator's (port/xa's zigzag
  tables, psx-spx's, against PCSX-ReARMed's resampler);
- with mission1.us.txt the emulator plays the movie's XA, the briefing's
  37800 Hz mono LEVELS.XA channel, then track 2 (CD-DA) through the
  mission; the port plays the same sectors and track, earlier, and no XA
  or CD-DA sector is dropped.  The SPU's voices alone (without the CD)
  are heard throughout: the menus' music and the mission's effects.

### Better sound

`--hq-audio` (on with a window, off headless so the tests and `--wav`'s
references keep the hardware's samples; `--no-hq-audio` for the
original's sound; the page's settings, "Sound") plays a second mix made
beside the hardware's, which the game never sees:

- the SPU's voices through a band-limited Kaiser-windowed sinc instead
  of the Gaussian, at the voice's own pitch after modulation, widened
  above pitch 0x1000 so a fast voice doesn't alias; the reverb by the
  hardware's algorithm in floats, on a float copy of sound RAM
  (port/spu/README.md, "Better sound");
- XA through a 64-tap windowed sinc instead of the zigzag tables, in
  step with them: a sector gives as many frames either way
  (port/xa/README.md, "High quality");
- the mix taken to the device's rate (`--audio-rate N`, by default the
  device's own: SDL's default device's, the browser's AudioContext's) by
  port/spu/resample.c.  The SPU's clock, which runs the drive, libsnd and
  libspu, stays 44100 samples a second; only the output is resampled.

Nothing the simulation reads changes: the voices' outputs for pitch
modulation, ENVX, the capture buffers, sound RAM, the IRQ and the CD
drive's frames are the hardware's either way.  Checked over mission1
(us, 7800 frames): `--state-log` (a `PORT_STATE_SECTIONS` build) and
`--hash` identical with `--hq-audio` and `--no-hq-audio`; every sector
the drive reads or plays at the same sample with both (a log of the
drive's sectors, 9633 of them); with it off the output is the
hardware's sample for sample.  `test_spu` and `test_xa` measure the
quality (the tables in the READMEs: a 6615 Hz tone's image at pitch
0x800 -25 dB with the Gaussian, -81 dB with HQ; the Gaussian's droop at
8820 Hz -8.4 dB, HQ's -0.1 dB; a 30 kHz tone at pitch 0x2000 aliased at
-5 dB, at -73 dB with HQ).  It costs about 0.1 ms a frame natively.

### Memory cards

A card is a file: the card's 128 KiB as the card stores them, 1024 frames
of 128 bytes (psx-spx, "Memory Card Data Format"), the raw image
emulators use (.mcd, .mcr, PCSX-ReARMed's .srm), so saves go back and
forth between the port and an emulator.  DexDrive's .gme (a 3904-byte
header) and the .mem/.vgs images (64 bytes) are read too, their header
kept.  `port/host/cards.c` has the files: one image per slot in memory; a
file that isn't there is created, formatted as PCSX-ReARMed formats a new
card (frame 0 "MC", the 15 directory frames free, the 20 broken-sector
frames empty, the rest zeros); and at the end of each operation that
changed the card the whole image is written to `FILE.tmp`, synced, and
renamed over the card's file, so a card is never left half written.

The game (3370's `func_80016ED0` on, 4B16C) uses the card in slot 1
through two layers, both over the image:

- **libcard** (`port/psyq/libcard.c`), on frames: `_card_info` (is a card
  there), `_card_load` (the directory: here only whether the card is
  formatted, its frame 0 "MC"), `_card_read` and `_card_write` (a frame),
  `_card_clear` (a write of frame 63 from address 0: on the PlayStation
  the kernel's first 128 bytes, the port leaves the frame as it is),
  `_new_card`, and FORMAT.OBJ's `_card_format` as its asm does it (each
  frame written and read back until its checksum reads right; the
  directory free, the broken-sector frames' first word 0xFFFFFFFF, their
  next-block field 0, unlike PCSX-ReARMed's blank card's 0xFFFF, then frame
  0), called by 6A07C's `func_8007987C("bu00:")` when the player agrees to
  format.  Each delivers its event, software (SwCARD: `_card_info`,
  `_card_load`) or hardware (HwCARD: `_card_read`, `_card_write`): EvSpIOE
  when done, EvSpTIMOUT with no card, EvSpERROR for a frame past the end,
  EvSpNEW for a new card: the card's flag, set when it is inserted (at
  startup) and cleared by its first write, which `_card_info`,
  `_card_read` and `_card_write` report unless `_new_card()` came just
  before; `_card_load` reports EvSpNEW for an unformatted card.
- **the BIOS's files** (`port/psyq/bu.c`) on "bu00:" (slot 1) and "bu10:":
  the directory in block 0's frames 1-15 (frame i for block i: its state,
  0x51 a file's first block, 0x52 a middle one, 0x53 its last, 0xA0 free,
  0xA1-0xA3 a deleted file's; the size in the first; the next block,
  0xFFFF in the last; the name in the first; a checksum).
  `open(name, FCREAT | blocks << 16)` takes the first free directory
  frames in order (a deleted file's too) and fails when the file exists
  or there is no room; `open` without FCREAT finds the file; `read` and
  `write` go through its blocks from where the last left off, in
  multiples of 128 bytes, up to its size; `close` returns the descriptor
  (the game checks); `erase` marks the frames deleted; `firstfile2` and
  `nextfile` list the files a pattern matches ('?' a character, '*' the
  rest; an empty name is "*"), the DIRENTRY's size the file's, `head` its
  first frame, and `firstfile2` delivers a hardware EvSpIOE (it reads the
  card, as PCSX-ReARMed's HLE BIOS has it).

**The timing**: by default every operation finishes within its call and
its event is delivered before it returns, so the game's busy waits on
`TestEvent` (3370's `func_800177A0`, `func_800178A8`) end at once and no
vertical blank passes during a card operation.  On the PlayStation those
waits run no VSync either: the screen stands still while the card works,
and the game shows no saving indicator, so the host file's speed loses
nothing the player would see.  `--card-timing` models the card's own
time, simply and deterministically: Sony's kernel moves one frame (128
bytes) a vertical blank (psx-spx: the no$ kernel's fast card access
"allows to transfer more than one sector per frame"); the frame's 140
bytes at the kernel's 250 kHz with about 1500 cycles a byte to the next
interrupt, and a Sony card's 31000 more after a read's 7th byte, are 7 ms
of the frame's 16.7 (DuckStation's ACK delay, 170 cycles a byte, inside
that).  So each libcard operation's event comes at the vertical blank
after the last one's, `TestEvent` running the frames between
(`port_card_wait`, as libcd's waits run them), `_card_status` says busy
until then, and the BIOS's files take a vertical blank for each frame
they read or write (`firstfile2` 15, the directory).  With it the boot's
card check holds the title picture 60 frames longer and the first
mission's save (save.us.txt) stands still for 116 and 39 frames (2.6 s);
the card the same (us; eu's saved game 2 bytes apart, the mission's state
when saved), the game's frames after it later
(card-check).  The async BIOS mode (FASYNC) isn't modelled (the game
doesn't use it).

**Changing cards while running** (`cards.c`'s `host_card_change`): with
a window, F9 and F10 take slot 1's and slot 2's card out and put it back,
F11 swaps the two slots' cards, and a card file dropped on the window goes
in slot 1 (with Shift, slot 2); the page's settings load a card into
slot 1 (below, "The page"); `--card-event N,SLOT,SPEC` does it at frame
N, for tests and scripts (SPEC `out`, `in`, `none`, `blank` or a file;
`N,swap`).

**The card menu** (`port/host/menu.c`): F8 on the window (a gamepad's
touchpad or misc button, or both sticks pressed together) opens a menu
over the picture: each slot's card, by its file's name (or a blank card,
or empty), taken out, put back, or, in a slot that never had a file,
`card1.mcd` or `card2.mcd` put in from beside the other slot's file, else
from the data directory (made and formatted if new: `host_card_toggle`,
`host_card_new_path`); the two swapped; back to the game.  Up and Down
and Enter choose (a gamepad's d-pad or left stick and A or Start);
Escape, Backspace, F8 or B close it.  The changes are made as the keys
make them: at the next frame, and a card put in is a new card to the
game.  The game goes on
meanwhile without the keyboard's and the gamepads' buttons (input.c holds
them while the menu is open and until each is let go after: Enter doesn't
reach the game), while scripts' and an online match's pads go on; not in
an online match.  It is drawn in the built-in font (Rajdhani, `--hd-text`'s)
through port/gpu/text_fit.c's stb_truetype (`psxtext_line`) into an image of
its own, at the drawable's pixels (as big at any resolution as on a
640x480 window, smaller only on a drawable too small for it), put over the
picture after it is drawn: with the GL renderer a framebuffer blit
(`glBlitFramebuffer` from a texture, the renderer's bindings put back), with
the software one a texture of SDL's renderer.  Nothing of it reaches the
game's picture, `--shots` or `--hash`.  Checked (us): through SDL's
offscreen driver with the GL renderer (the window's framebuffer read back:
the menu over the title screen), and on the page in Chromium, with the
software renderer and WebGL 2 (F8, Down, Enter: card2.mcd made and put in,
the game's `card 2` line).  The page has the same in its settings ("The
page" below), and the menu itself, as its keyboard's.  A change is made at the start of a frame, between the game's
card operations (each finishes within its frame, or, timed, within the
waits that run the frames), and a card put in has its new-card flag set,
as the hardware sets it on insertion, so the game sees a new card (its
`_card_info` ends in EvSpNEW and the game reads the directory again); the
BIOS's files open on a card taken out are closed.  A card taken out keeps
its image (a blank one too) for when it is put back; a file's is read
again then.  Not in an online match, whose cards must be the same on both
sides.  card-check (below) takes slot 1's card out before the first
mission's save (the game says NO MEMORY CARD and saves nothing: shot in
the check's runs), takes it out and puts it back (saved), starts with
slot 1 empty and the card in slot 2 and swaps them (saved on it), and
saves with `--card-timing` (the same directory and file header).

**Against the emulator** (`make VERSION=<v> card-check`,
tools/card_check.py, both versions): the port (gdb winning the first
mission at the script's frame: D_801F8548 5, D_801F8544 14, what the level
script's "won" opcode does) and PCSX-ReARMed through psx_run
(`$PSX_RUN_CARD1`, `$PSX_RUN_POKE`) each play tools/inputs/save.<v>.txt
from a blank card: the results screen, SAVE GAME, the first slot.  The
two cards' directories and the save file's header (title "STEEL REIGN
ALPHA", the icon) are the same bytes (BASCUS-94902A for us, BESCES-01023A
for eu); the saved games differ in 2 bytes, the mission's state when it
was won (a gauge and the sum), since the two runs aren't the same frame
for frame; frame 63 differs too (the HLE BIOS's `_card_clear` writes its
RAM's first 128 bytes there).  Then each loads the other's card with
tools/inputs/load.<v>.txt (LOAD, the first file): both go on at the saved
level, 2, Occupied City.  By hand, also: a second save (BASCUS-94902B,
directory frame 2), an overwrite ("OVERWRITE YES": the file erased, frame
1 taken again by BASCUS-94902C) the same bytes in both, and an
unformatted card (all zeros): the port's game offers to format it and
formats it as FORMAT.OBJ does.  The emulator's HLE BIOS reports every card
formatted (its `_card_load` always ends in EvSpIOE), so there the game
says "NO SAVED GAMES" instead; a real BIOS (`$PSX_BIOS`, none here)
would be the check.  Then the port alone: the cards changed while running
and timed (above).

### Mods

A mod replaces the disc's files: the levels (`STEEL/LA/LAA1.LVL`...), the
menus' and the AI's files (`.MNU`, `.AI`, `.TUN`), the VAB sounds
(`STEEL/VAB/BATT.VB`, `.VH`), the pictures (`STEEL/TIM/BG.TIM`), the XA
audio (`STEEL/XA/LEVELS.XA`) and the movies (`STEEL/MOVIES/STEEL.STR`).
DozerEncore and Fuse64 have resource packs and no mods; this is the
port's own.  A mod is a directory or a zip with a `mod.yaml` at its root
(a zip of the folder works as well as one of its contents, as for packs):

```yaml
format: 1
name: my mod          # optional, for the log
```

and the files by their path on the disc from its root, as `tools/disc.py
ls` lists them (upper case; lower case is found too).  `--mod PATH`,
again for more: where two have a file, the later one's is taken.  The
page keeps its mods in the browser's storage (its settings, "Memory card
and mods": "Add a mod", the order added; "Remove all").

**How** (`port/host/mods.c`): the port's libcd finds a file by its name in
the disc's ISO 9660 tree (`CdSearchFile`, through `port_disc_find`) and
reads it by sector from where it starts (`CdRead`, the streams, XA by its
sectors).  At the start the disc's tree is walked and each file a mod
has is put in the disc's place: `port_disc_find` gives the mod's sector
and size, `port_disc_read` and `port_disc_read_raw` its sectors.  A file
no larger in sectors than the disc's stays where the disc's starts (the
drive's seeks as the disc's); a larger one goes past the disc's end (its
seeks longer with `--drive-timing`). Its sectors are built as the disc's:
each one's header with its address, the subheader the disc file's (its
last sector's for the last: end of record, end of file), the data after.
The game takes a file's size from `CdSearchFile` (48A24's loads allocate
it off the heap), so a size that differs is read whole; a file the game
reads by a size of its own (a format's fields) must keep what the game
expects.  A file of real-time sectors (a subheader with the real-time,
form 2, audio or video bit: LEVELS.XA, the movies) is a raw file instead:
whole 2352-byte sectors (sync, header, subheader, data, as a ripper
writes them) or 2336-byte ones (from the subheader on: the extract's
`assets/disc/files/`), its size on the disc 2048 bytes a sector as the
directory has it.  The executable and SYSTEM.CNF aren't replaced (the
port is the executable; its data comes from the disc's), nor are the CD
audio tracks (not files).  A mod's files are held in memory (STEEL.STR's
59 MB as a raw file).

**Mods change the game**: an online match's peers must have the same
ones (netplay.c's hello holds the mods' digest: each replaced file's
path, size and bytes, 0 without mods; docs/NETPLAY.md), and the checks
(port-ref-check, port-determinism...) run without any.

**The proof** (`make VERSION=<v> port-mod-check`, tools/port_mod_check.py):
it makes trivial mods from the extract's files (never committed) and
runs mission1's 7800 frames five times at once with `--digest-log` and
`--wav`: no mod; a zip with the disc's own BG.TIM, LEVELS.XA and STEEL.STR
(raw 2336-byte sectors), whose every picture, the game's variables and
the sound must be the same as without (they are: the mod's sectors are
read where the disc's were, byte for byte, the movie and the music
included); a directory with BG.TIM's picture inverted (110 pictures
change, the title's, and nothing else: shot `mod-bgtim-inverted-000480`
against `mod-none-000480`); that mod then the disc's own (the later's
file taken: the same as without); and BG.TIM inverted and 5000 bytes
longer (read past the disc's end, the run to its end). `make port-net-check` has a
peer with a mod refused. Without `--mod` nothing in the port changes
(port-ref-check: every frame of mission1 the reference's).

### The host

`port/host`: `main.c` (the options, the frame, the log, `port_stub`'s
first-call log), `audio.c` (the SPU's output to SDL and `--wav`, the
vertical blank's sound and CD drive), `disc.c` (the cue sheet, raw and data sectors, ISO
9660, SYSTEM.CNF), `exefill.c` (the executable's data), `video.c` (the
picture from port/gpu's software renderer, `psxsoft_display_rgba()`, or
the GL renderer's, to an SDL window, BMP shots and a hash per frame),
`video_gl.c` (`--renderer gl`: the window's OpenGL context, or
headless an offscreen one, and the renderer), `hdtext.c` (`--hd-text`:
the game's characters recognized for the GL renderer, docs/FONTS.md),
`hdhud.c` (`--hd-hud`: the HUD's images and shapes, "The HUD's line
art"), `input.c` (keyboard,
controllers, `--input`'s scripts), `cards.c` (the memory cards' files),
`wide.c` (widescreen's options and hooks, below), `state.c`
(`--state-log`), `discfind.c` (the disc when none is given: "Packages"),
`win32.c` (Windows' side: "Windows"), `web.c` (the page's side of the WebAssembly build: the
disc from the browser's storage, the frame's wait; its JavaScript is
`web_lib.ts`, and audio.c's worklet `audio_lib.ts`: "WebAssembly").

### The renderers

As DozerEncore's (its docs/PORT.md, "Graphics"), the back ends are chosen
by `--renderer`; both are port/gpu's `PsxRenderer`s behind the one GPU
front end libgpu feeds (port/gpu/README.md):

- `--renderer soft`: the software renderer, the reference, exact to the
  GPU's rules; the default headless, and what the tests use.
- `--renderer gl`: OpenGL 3.3 core, and the same C and GLSL on OpenGL ES
  3.0 (WebGL 2 in the page: "WebAssembly"); the default with a window, and headless on
  request (SDL's offscreen driver: EGL, no display).  VRAM is an `R16UI`
  image on the card, which the shaders take texels and CLUTs from, and a
  colour target at `--scale` times native that the primitives are drawn
  into, kept coherent by 16x16 dirty blocks (port/gpu/README.md, "The GL
  renderer", has how: the planes evaluated as the software renderer does,
  semi-transparency blended in the shader in two passes).  At scale 1
  with dithering it draws what the software renderer draws: `make
  gl-check` finds every frame of mission1's emulator recording equal on
  radeonsi (a few edge pixels differ on llvmpipe), and the port's
  headless run hashes the same with either.  Above it the polygons'
  edges, textures and lines are drawn at the target's resolution, with
  `--msaa`, without dithering by default; the window shows the display
  area at the picture's aspect (4:3, or wider: "Widescreen", below),
  filtered.  `--scale window` follows the window's height.  If
  the context can't be had (no GL 3.3, no SDL, a build with `PORT_GL`
  off), the port says so and draws with the software renderer.
  Above scale 1 the world's polygons get the GTE's precise vertices,
  perspective-correct textures and optional filtering ("The precise GTE
  path", below).  Above scale 1 the game's text is drawn from an
  outline font (`--hd-text`, docs/FONTS.md): the host's `hdtext.c`
  recognizes each character's `POLY_FT4` by its font's image and cell
  (from the port's side, src/ untouched) and hints it as a
  `PsxGlGlyph`; the renderer fits Rajdhani Bold's glyph to the bitmap
  glyph's ink and draws it anti-aliased with the game's colour,
  semi-transparency and font 2's drop shadow.  Text baked into images
  (the briefing, LOADING) stays as it is.  The HUD's line art is drawn
  as vectors too (`--hd-hud`, "The HUD's line art", below).

### Widescreen

```
futuretanksr --aspect window DISC.cue  # the window's shape (the default with a window)
futuretanksr --aspect 16:9 ...         # or 21:9, W:H, a number; 4:3 (headless's default)
futuretanksr --no-widescreen ...       # 4:3
futuretanksr --hud centre ...          # the HUD where the game puts it (default: edges)
```

As DozerEncore's ("Widescreen", "The HUD at the sides"), in the GL
renderer only: the software renderer and `--scale 1`'s exactness are
4:3 as before, and `make gl-check` and `make port-check` don't see it.

**What the game does with screen coordinates.**  The GTE projects to
the 4:3 screen (H = 0x40 with D_8008EE2C's scale, a half-angle of 33.7
degrees across); the polygons' SX values run past 0..511 and the GPU's
drawing area clips them.  So the game is left as it is, GTE and all: its
SX values are the original's, and the one the simulation reads keeps its
4:3 meaning: 34B68's `func_80049128` stores a unit's projected position
(`unk538`) and whether it is on the 4:3 screen (`unk53C`, x <= 0x200,
y <= 0xF0), which the radar (`func_8005292C`) uses to choose the
lock-on target.  A unit in the wide picture's sides is drawn but can't
be locked on, as on a PlayStation.  The renderer widens instead: each
screen the game draws into (a drawing area of the display's size at its
column) has a wide image `off` = w x (3A/4 - 1) / 2 columns wider on
each side (85 native columns at 16:9, 192 at 21:9), that every primitive,
fill, upload and copy into the screen is drawn into too, moved by `off`
(port/gpu/README.md, "The wide picture").  In a draw call of the 3D view
the primitives clipped by the whole screen are clipped by the wide image
instead, so the game's own projection goes on into the sides; in other
draw calls (menus, the briefing, the loads, the movie) the screen is
shown pillarboxed, black at the sides.  The target and VRAM are the 4:3
ones, untouched.

**The HUD.**  The game C tells the host two things under `TARGET_PC`,
neither changing anything of the game's (common.h, port/host/wide.c):
`port_wide_world()` in 259C4's `func_80037164` (this frame's draw call is
a 3D one), and `port_wide_hud(pools, side)` around 34B68's
`func_80055514`'s left half (gauges, weapon, radar: -1) and right half
(gauges, compass: 1) and `func_80053FF4`'s corner messages: the ranges
of the game's primitive pools (`D_8008E5C0.unkA4`'s cursors, read) the
HUD's primitives come from.  Those primitives carry a `PsxGlWideHint`
(libgpu's hint hook) and are moved by `off` to the wide picture's edges.
The centre's reticle (world-anchored), the centre messages, the text and
the menus stay where the game puts them.  `--hd-text`'s glyphs are drawn
in the wide picture too: libgpu's one hint hook is wide.c's, which puts
the side's hint ahead of hdtext.c's glyph in the hint chain
(`PsxHint.next`).

**Culling.**  What the game draws of the world is decided by angles and
distances, not by the screen's edges, and none of it is widened in the
game's run (each decision is the simulation's or its map's state):
- the land (259C4's `func_80035BA8`): a fan of cells from 0x40 units
  behind the eye, 45 degrees on each side (0x355 of 0x1000 looking down),
  0xC00 units out (0x733 with `D_801F8578` >= 2).  At 16:9 (41.6 degrees)
  the fan covers the whole picture to the full distance.  At 21:9 (49.4)
  the outer 4.4 degrees on each side would have land only within about
  0x250 units of the eye (where the fan's edge crosses them), the dome
  showing through past that.  So a picture wider than the fan (half its
  angle over 0x1F8, about 2:1) gets the land from `--draw-distance`'s
  pass ("Draw distance", below) at the game's own 0xC00: the view drawn
  again on the game's state, saved and given back, with the host's land
  rows, at least 60 degrees on each side and 4 more than the picture's
  half (32:9's 60.6), whose cells' fog, CLUT and light the pass's
  `func_800352C0` computes as the game would for cells in its fan, all of
  it put back after (distance.c's `fan_short`).  The models' tests are the
  game's (the distance is 0xC00), so only the land at the sides is new
  (mission1's frame 5700 at 21:9: 1112 pixels, at the horizon's ends);
- models (34B68's units, things, wrecks): by distance alone (0xC00), all
  of them in every direction;
- the sky's dome (`func_80045D74`): every face, culled only by its
  winding;
- the sky's ring of columns (`func_800467B8`): a quarter of them, 45
  degrees on each side, short of 21:9 and of 16:9's upper corners once
  the camera looks down.  Under `TARGET_PC` it makes 22.5 degrees more on
  each side as it makes its own, into primitives on its stack handed to
  the host (`port_wide_sky_prim`) with the GTE's registers given back
  after; the host draws them into the wide picture alone, just before the
  game's first column (after the dome).
- No game pool is used for anything wide-only: some of the game's
  decisions read its pools' cursors (the radar returns early when its
  POLY_F4s run out), so the wide picture takes nothing from them.

**The proof.**  `--state-log FILE` (port/host/state.c) writes, at each
vertical blank, digests of every variable of the game's C, of the GTE's
registers, and of the frame's `rand()` results and `srand()` seeds.  It
needs the build with the game's variables in sections of their own
(`cmake -DPORT_STATE_SECTIONS=ON`, port/include/game_sections.h), which
lays them out apart from the host's; it is a build of its own, because
that layout differs from the default build's.  Pointers are among the
bytes, so the runs compared are of one binary without ASLR:

```
cmake -S port -B build/port-state -G Ninja -DCMAKE_C_COMPILER=clang -DPORT_STATE_SECTIONS=ON
cmake --build build/port-state
for a in 4:3 16:9 21:9; do
  setarch -R build/port-state/futuretanksr --headless --renderer gl --scale 2 --aspect $a \
    --frames 7800 --input tools/inputs/mission1.us.txt --state-log state.$a.txt DISC.cue
done
setarch -R build/port-state/futuretanksr --headless --frames 7800 \
  --input tools/inputs/mission1.us.txt --state-log state.soft.txt DISC.cue
```

mission1's 7800 frames (the menus, the briefing, the mission played and
lost; 59263 `rand()` calls) give the same log, line for line, at 4:3,
16:9, 21:9 and with the software renderer; at 21:9 that is with the
land's widened pass in every frame of the 3D view.

### Frame rate

**How the game paces itself.**  The vertical blank's callback (3370's
`func_800141DC`, `VSyncCallback`) counts vertical blanks in `D_801F8538`
(eu counts two every fifth, so the count runs at 60 a second at 50 Hz
too).  The mission loop (3370) takes the count since its last frame as
the frame's step, `D_801F8540` (and `D_801F8542`), capped at 4: movement,
the camera and timers are scaled by it, so the game is a variable time
step in sixtieths of a second.  Each frame of the loop is, in order: the
simulation, the camera (`func_80043310`), the ordering table's and the
pools' flips (`func_8001B2A8`, `func_8001CABC`), the rendering (259C4's
`func_80037164` the 3D view, 34B68's `func_800547B8` and `func_80055514`
the HUD), `DrawSync(0)`, `VSync(0)`, the display and drawing
environments' flip (`func_8001B248`) and `DrawOTag` of the table just
built.  So when the display shows a frame, the next one is already built
and drawn into the other buffer.

In the emulator (mission1.us.txt's trace, `make port-check`'s), the
menus draw every vertical blank (4B16C's `DrawOTag`, 346 of them, one
vertical blank each), and the mission every two or three: 955 of its
frames take two vertical blanks and 866 three (frames 2200-6000, the
mission proper: 955 and 606), so the game runs at 20 to 30 frames a
second there.  The port takes no time of the PlayStation's: without
`--timing` the mission's step is 1 and it draws every vertical blank
(59.94 Hz, 50 in eu); with `--timing` it follows the emulator's steps
(`port_timing_now`).  Either way, the frames are the simulation's own,
and the frame rate above the game's is in-between pictures only.

**`--interpolate`** (the default with a window and the GL renderer;
`--no-interpolate`; headless with `--fps N`) draws pictures between the
displayed frame and the next one, which is already drawn: no frame of
latency is added.  The model is DozerEncore's `--interpolate` (its
docs/PORT.md, "Frame rate"), redone for this game's renderer
(port/host/interp.c, which explains it at length):

- Every vertex of Steel Reign's world goes through the GTE (RTPS, RTPT,
  `RotAverageNclip3/4` for the sky), and its screen position is nearly
  always stored straight into a primitive.  The GTE's watcher
  (port/gte/gte_watch.h) gives the host each projection's camera-space
  position (TR + R·V, in floating point), the projection (H, OFX, OFY),
  where V was loaded from and where each SXY is stored; 259C4 tells it the
  camera's view matrix (`port_view`, under `TARGET_PC`).
- libgpu's primitive watcher (`libgpu_port_set_prim_watch`) says which
  primitive the renderer gets next, so each corner of a recorded polygon
  finds its vertex: by the address of its word in the primitive, else by
  its value (positions copied from a temporary: the beams, the sky's wide
  columns).  The renderer wrapper records each frame's primitives (what
  is drawn into one display buffer between two flips) with their hints by
  kind (the HUD's side, `--hd-text`'s glyph) and the wide picture's state.
- A vertex is named by its SVECTOR's address and how many times that
  address was projected before in the frame (a model drawn twice).  Its
  position in the displayed frame is that name's; a vertex without a name
  (the land, built on the stack each frame) or not found holds still in
  the world: the displayed frame's view applied to the world position the
  next one's view gives.  A sprite (its corners its projected centre plus
  a size, no corner projected) moves with the vertex its centre is and
  scales with its depth.
- The picture at t (0 the displayed frame, 1 the next) is the next
  frame drawn again into the GL renderer's twin target
  (`psxgl_twin_begin`), each corner moved to where lerp(previous, next, t)
  projects, as the GTE would (its saturations and clamps).  The twin is a
  copy of the target (and of the wide picture's screens) that VRAM
  transfers don't touch: the game's VRAM is never changed by an
  in-between picture.  It is drawn from the frame's own batches, kept on
  the GPU as the frame drew them, with the corners' moves worked out and
  made in the vertex shader ("The kept frames" below); `--interp-replay`
  draws it the way it was first done, the reference: the next frame's
  primitives replayed through the renderer, each with its move as a
  sub-pixel `PsxGlPrecise` hint.
- Cuts and teleports: a vertex that moved more than a quarter of its
  distance (plus 32) is a different one and stays where the next frame
  has it; when more than half of at least 16 do, or more than 40% with
  more than 40% of the models' vertices not found by their names (a
  camera's snap: frames 2892 and 7250), the frame is a cut and no
  in-between is drawn (9 pictures at `--fps 144` in mission1).  A corner the GTE's clamps hold
  (too near the eye, too far out) moves with its primitive's others.
- The 2D overlay (the HUD, text, menus, movies, pictures) has no GTE
  vertices and stays where the next frame draws it; a frame with no 3D
  (the menus) gets no in-between, and nor does one with a VRAM transfer
  into it.
- t is the vertical blanks since the displayed frame was first shown,
  plus the picture's phase in the current one, over the game's step from
  the displayed frame to the next: the mission loop's `D_801F8540`, the
  vertical blanks the next frame's simulation moves on by, which 3370
  tells the host as it sets it (`port_interp_step`, under `TARGET_PC`,
  only looking), so the in-between pictures go at the game's own time.
  Outside the mission loop (no step told for the frame) it is the shorter
  of the last two holds, 1 to 4.

**Pacing.**  With a window the simulation keeps the PlayStation's clock
(59.94 or 50 Hz); between two vertical blanks, while a display refresh's
time is left, an in-between picture is presented with vsync, at the phase
it will be shown (the display's refresh from SDL's display mode; at 60 Hz
or less, none).  With `--fps N` there are at most N pictures a second,
the game's own and the in-between ones together, each on a refresh (120
on a 240 Hz display: every second refresh); the page's settings offer
90, 120 and 144.  Headless, `--fps N` draws N pictures a second of the
PlayStation's clock (60000/1001 vertical blanks a second for us, 50 for
eu): `--shots` writes them as NNNNNN_K.bmp beside the frame's NNNNNN.bmp,
`--hash` as lines `N.K hash`, and `--shot-from N` starts the shots at
frame N.

**The kept frames** (port/gpu/README.md, "Kept frames").  While frames
are recorded, the GL renderer keeps each one's batches: their vertices go
into buffers of the frame's (one of four, as the recorder's frames) and
are drawn from there, and the batches' state, the fills and the depth's
wraps are noted in order.  Each recorded polygon and line gets slots, one
a corner, which its triangles' vertices carry, `--hd-text`'s glyph quads
too.  The moves are the vertex shader's.  What doesn't depend on t is
worked out once for the pair of frames an image is between, however many
images it has (interp.c's `pair_prep`, `keep_records`): for each vertex
of the next frame whether it is moved at all (stored, as projected, not
clamped), where it was (by its name, or held still in the world) and
whether the pair is a cut; then two textures, the vertices' records (the
camera-space positions in the two frames, the projection) and the slots'
(each corner's vertex and how its primitive moves: by its corners, a
sprite by its centre, lines and glyphs by whole pixels, the precise
path's offsets at scale 1).  The pass goes over the vertices the next
frame stored only, which the recorder lists as they are stored (with the
primitives that may be sprites, for their centres): a vertex's name is
the recorder's own, the map it counted each SVECTOR's projections in
kept with the frame and the projections linked, looked for first as far
along the frame before as the last name found (the game draws its models
in the same order frame after frame); "as projected" compares the stored
position with the one the GTE made (its watcher's `rtp_done`); and only
the vertices a corner uses get a record.  A vertex the world holds still
is given as its view: the shader maps where it is under the two views (an affine map
a view, uniforms), where it can't have moved too far (beyond a distance
from the eye the two views give, the "quarter of its distance plus 32"
can't be reached; the CPU works the nearer ones out).  An image is then a
uniform t and a few draw calls: the vertex shader projects each corner's
position at t as the GTE would (its saturations and clamps) and moves the
corner by the difference from where the next frame has it, a corner
clamped at t by its primitive's others, and hands the fragment shader the
point where the frame had it, at which the triangle's planes (colours,
texture coordinates, the perspective's, a glyph's atlas) are taken, so
the texture moves with the triangle.  What the frame drew without moves
(the 2D overlay, a frame's unmoved primitives) is drawn exactly as it
was.  A frame whose kept batches can't be used (a wide screen made again
since it was drawn, no room for the records) is replayed: over mission1
at `--fps 120` (3x 16:9, draw distance 2) none is, all 12682 in-between
pictures come from the kept frames (84 were replayed before the glyphs
had slots: the 42 frames whose text moves between two frames).
Triangles outside the drawing area are kept in the batches, scissored
away in the frame itself, so an in-between can move them in (but for the
4:3 target's beside the wide picture, whose own in-between isn't drawn);
a semi-transparent batch's copy is grown by the farthest any corner of a
primitive it blends can go at any t (a projection goes along a line from
where it was to where it is).

The kept picture is not the replayed one to the bit, and can't cheaply
be: the replay plans each moved triangle again (its slopes rounded to 12
fraction bits from the moved corners, its core vertex chosen again), the
kept one maps the frame's plane affinely onto the moved triangle, its
moves in single precision (the replay's are doubles), and moved
semi-transparent triangles that come to overlap in one batch are each
blended against that batch's copy, where the replay would have ended the
batch.  Over mission1's frames 3000-3120 and 6000-6120 (3x 16:9, draw
distance 2, 480 pictures): 0.5-0.8% of the pixels differ, 90% of those
by 1 of 255 (the true colour's rounding), 0.001-0.003% by more than 32
(single texels at a texture's edge: a sample a hair either side of it);
with the moves in the vertex shader 0.78% and 0.53%, 0.0027% and 0.0012%
by more than 32, as with them worked out on the CPU (the two kept
pictures differ in 0.0004-0.0009% of their pixels).  `--interp-replay`
keeps the replay, which gives the same in-between hashes as before
(`--fps 120 --draw-distance 2 --hash`, 20482 lines), and `--interp-replay`
is what checks the rules.

**The proof.**  The simulation is untouched: with `setarch -R`, the
PORT_STATE_SECTIONS build's `--state-log` (every variable of the game's
C, the GTE's registers, `rand()`, "Widescreen" above) and `--wav` give
the same files with `--no-interpolate` as with `--fps 120` and `--fps
144`, at 4:3 and 16:9, at scale 2 and at scale 4 with 4 samples
(mission1's 7800 frames).  The game's own frames' pictures are those
without in-between images: with the kept frames, every one of the 7800
(3x 16:9, draw distance 2, `--hash` with `--fps 120` against without);
the replay leaves traces in the renderer's own state (its caches), and
with it 39 of them differed by a level or two in a pixel or two (frames
5725 on).  `make port-check` (the software renderer, no interpolation) is
as before.

**Results.**  mission1 at `--fps 144`: 15229 in-between pictures, 52
million corners moved (10.0 million by name, 41.9 million holding still
in the world, 38 thousand too far), 16.1 of 16.7 million primitives
moved, 445 thousand of them sprites; 15027 of the pictures timed by the
game's step.  At scale 4 (headless, Radeon RX 7900 XTX),
an in-between picture costs about 0.5 ms at 4:3 and 1.3 ms at 16:9 (a
frame of the game's 1.1 ms there), so the renderer can draw some 2000
pictures a second at 4:3 and 750 at 16:9: any display's refresh.

**The corners that seemed the CPU's.**  About one stored position in
eight (4.7 million of mission1's at `--fps 120`) used to fail the check
that it is its vertex's projection, and so was taken for a position the
game had made or moved on the CPU after the GTE.  None is: the check
projected in floating point, and the GTE works in whole units (IR1, IR2
and SZ3 are MAC >> 12, its divider a reciprocal table), which near the
eye, where a unit of depth is a large part of it, is several pixels off.
The check now projects as the GTE does (interp.c's `proj_gte`, gte.c's
divider), and every stored position matches it: 0 "not as projected"
over mission1, and those corners are moved like the others (13.28 of
13.72 million primitives moved, against 12.76).  What the game does make
on the CPU is the sprites' corners (a projected centre plus a size), moved
as billboards; a sprite corner that happens to equal some vertex's
position (one corner of a polygon found by its value alone, none by
where it was stored) is no longer taken for that vertex, which tore the
sprite.  No stored position is changed in place afterwards (a corner
found by its address always has its vertex's value).  What is left
without a vertex in a polygon with others found is about 0.1% of the
corners (mostly lines, the beams), which go with the others.

**Limits.**  A primitive with no corner moved stays where the next frame
has it.  The HUD's 3D parts (the radar's compass ring, the target's
reticle) move as sprites or not at all.  The game's step is the time its
simulation moves on, and the display shows each frame until the next
flip: where those differ (with `--timing`, the emulator's two and three
vertical blanks), the in-between pictures keep the game's time and the
next frame comes when it comes, as on the console.

### The precise GTE path

The GTE gives the game whole pixels, and the GPU maps textures affinely:
the PlayStation's wobble and swimming textures.  Above scale 1 the GL
renderer can do better without the game knowing: the simulation still
sees only the bit-exact GTE.

- **The projections.**  port/host/precise.c is a watcher of the GTE
  (`port/gte/gte_watch.h`, `port_gtewatch_add`).  While `--interpolate`
  records, its recorder is the one watcher of both: it takes the precise
  path's off and hands it the camera-space positions it has made
  (`host_precise_rtp_c`: TR + R V / 4096 is exact in a double, so the
  projections are the same) and each store (`host_precise_store`).  Before each RTPS/RTPT it projects the
  vertices again in floating point (`port/gte/gte_precise.c`: the same
  rotation, translation, H and offsets, divided by the depth itself, not
  by SZ3 through the UNR table) beside the GTE's screen FIFO.  A vertex the
  GTE saturates, clamps (SX/SY out of -0x400..0x3FF) or whose divide
  overflows (H >= 2 SZ3) has no precise projection: the integer is what
  it is.  A projection is only taken where it agrees with the integer
  the GTE gave (within a pixel of it divided by SZ3).
- **The association.**  When the game stores an SXY (`gte_stsxy*`), the
  offset of the precise position from the integer (dx = sx - 0.5 - SX:
  the GPU draws a vertex at its pixel's corner, so the offsets stay
  within half a pixel and the picture doesn't shift), and 1/depth, are
  kept by the address stored to, in two tables of open addressing (one
  per 4 vertical blanks, emptied when its turn comes: what is found
  depends only on what was stored, so pictures are the same every run),
  and by the integer pair (the value), for positions the game copies.
  libgpu's primitive hint hook asks for each polygon (codes 0x20-0x3F):
  each corner is looked for by the address of its x in the primitive,
  checked by the integers still there, else by value.  A polygon with
  every corner found, or with some by address and the others clamped
  (they stay at their integers, as in every polygon that shares them),
  gets one `PsxGlPrecise` in its hint chain (`world` set); one with none
  is drawn as the GPU would.
- **Coverage** (mission1, 7800 frames, `--precise-stats`): 6.53 million
  polygons, 87.9% with every corner by address, 0.04% with some by
  value, 5.6% with some by address and the others clamped (no
  perspective for them: their depths aren't known), 6.4% none (2D: the
  HUD, text, sprites, the sky's and the radar's quads, nearly all of them
  `POLY_FT4`/`POLY_F4`).  Of 21.5 million SXY stores, 1.4 million had no
  precise projection, 1.2 million of them clamped by the GTE.  Collisions
  can only move a corner within its pixel: two different projections
  stored with the same integers in a frame (858 thousand: the value table
  is the fallback for that reason), a corner whose value lookup would
  differ from its address's (191 thousand).
- **With `--interpolate`**: its in-between pictures move the same hint:
  P13's move (where lerp(previous, next) projects, minus where next
  projects) is added to the precise offsets, `moved` set, so the two
  compose in one `PsxGlPrecise` per primitive.

What the renderer (port/gpu/gl_precise.c, `psxgl_set_enhance`) does with
a `world` hint above scale 1, each separately:

- **Sub-pixel vertices** (`--no-subpixel` off): the polygon is covered
  and planed from the precise positions.  The wobble of the world's
  polygons as the view turns is gone; edges between polygons that share
  a vertex stay closed, since a shared vertex is one store and one
  projection.
- **Perspective-correct texturing** (`--no-perspective` off): planes of
  u/z, v/z and 1/z per triangle (1/z scaled to the triangle's largest),
  the coordinates clamped to the triangle's u/v range, then the texture
  window and the CLUT as before.  The game subdivides its land into small
  patches near the eye, so the difference there is small; it shows on
  the large polygons near the eye (the tank's hull, buildings, the
  bridge's sides), whose textures no longer bend along the quad's
  diagonal.
- **Filtering** (`--filter bilinear`): four texels, each through the
  texture window and the CLUT first (palette indices are never mixed),
  each texel's index clamped to the triangle's u/v range; transparent
  texels (0) weigh nothing, the pixel is transparent when they outweigh
  the others, and semi-transparency (bit 15) is the weightier side's.
  Off by default: the game's textures are small and drawn for nearest
  (the land's noise, the tank's panel lines and numbers, the buildings'
  windows), and filtered at 4x they go soft and muddy rather than
  smooth; the option is there for those who like it.
- **True colour** (`--no-true-color` off): gouraud shading and blending
  in full precision instead of 5 bits a component (the target is
  RGB10_A2, so the copy back to VRAM is still 5 bits): the sky's bands
  and the fog's steps are gone.  On by default, since without dithering
  (off above scale 1) the bands are plain to see.

**T-junctions and seams.**  Precise vertices don't open cracks between
polygons that share vertices, and no cracks are seen in the shots at 4x.
Where the land changes detail, a patch's edge midpoints are the game's
own (its heights halved in integers), not on the coarser neighbour's
edge: those T-junctions are the geometry's, and precise vertices neither
close nor widen them (a fix would be the game's own mesh, not the
renderer's).

**The proof.**  The PORT_STATE_SECTIONS build's `--state-log` (`setarch
-R`, mission1's 7800 frames) is the same file with the software renderer,
gl at scale 1, and gl at scale 4 with the defaults, everything off,
bilinear, affine, and bilinear with 16:9 and `--interpolate --fps 120`.
At scale 1 nothing changes (`make gl-check`: every frame exact; the
headless `--hash` with `--renderer gl --scale 1` is the software
renderer's), `make port-check` is unchanged, and two runs at scale 4
hash the same.  GLSL ES 3.00 compiles (`gl-check --es`).

**Limits.**  The 2D overlay and sprites have no projections (as they
should); corners with no precise projection (1 in 16 of the stores,
nearly all clamped by the GTE, the rest positions the game adjusts after
it) stay whole pixels, and their polygons get no perspective.  The cost
is small: two tables of 1.5 MB, and the shader's extra work only for
textured world polygons.

### Skipping the logos and the introductions

`--skip-intro` (`--no-skip-intro`; on by default with a window and
without `--input`, as DozerEncore's, whose logos can always be skipped)
goes straight to the main menu.  Before it, the game shows (src/3370.c's
`main`): eu's anti-piracy screen (PIRACY.TIM, 200 frames, which nothing
skips), the intro movie (STEEL.STR, 48EB4's `func_80058ECC`, which CROSS
held at its start leaves out, as START or CROSS stops it), then the
front end's state 0, `func_80014A0C`: the Sony and Chantemar logos
(BG.TIM, CHANT.TIM, 600 frames each, which a button press ends).  Each
is left out by the game's own way of leaving it out, through one
`port_skip_intro()` hook each (port/host/intro.c): the anti-piracy loop
not run (eu); `D_801F88FA` set, as CROSS held at the movie's start sets
it; and `func_80014A0C` returning as its pad test returns.  The menu then
loads the demo level and shows its form as it does after the logos.

`--debug-menu` (never on by default) opens the game's own debug menu
once, where the main menu would show (8E34's `func_800194E8`: "Super
Shields", "Split Screen", "Super Tank", "Test Sound", "Show Vehicles",
"Compile", "Load Level", "Build All", "Test Movie"), as the front end
opens it from state 0x19 when `func_8002BCB8` is true: 3370 asks
`port_debug_menu()` under `TARGET_PC` after the menu's display set-up,
and sets `D_801014CE` 0xE3 and the state.  It changes the game's course,
so a run with it is a run of its own.  Its values come from the string
lists the port now types ("The executable's data": "TOP/BOTTOM",
"INTRO", the sound test's "BFXLEVEL0", "BFSPLASMA", "BFSMACHINEGUN"), in
us and eu; with `--hd-text` every line of it, the title, the items and
their values, is the outline font's (docs/FONTS.md).

The proof (`scratch/distance/proof_intro*`, a PORT_STATE_SECTIONS build
under `setarch -R`): a run with `--skip-intro` against one with START
tapped every 8 frames from the first, each dumped one frame after the
main menu's form first shows (us: frames 10 and 97; eu: 14 and 299).  The
variables differ only in the frame counters (`D_801F8538`,
`D_801F853C`) and the timestamps the loading stored from them, all by the
same number of frames (0x10 in us, 0x16 in eu), the pad's previous
buttons and timestamp, and the movie player's own variables (its stream
is never opened: `D_801F88F4`..`D_801F8900`, `D_801F8C28`, and in eu its
two environments `D_80102EE4`, which it sets again whenever a movie
starts).  `rand()` is seeded once (`srand(0x17)`, frame 1) and not called
again before the first mission in either run, so the sequence is the
same.

### Draw distance

`--draw-distance N` (a multiplier from 1, the game's and the default, or
`max`) draws the world N times as far, with the fog pushed out to match.
It changes only the picture: the simulation's state is the game's
(below).

**What decides what is drawn.**  259C4's `func_80037164` draws a view:
the land's cells in a fan from the camera out to 0xC00 (`func_80036720`,
`func_80035BA8`: 45 degrees on each side, 25 rows at most), each cell's
fog from its distance (`func_800352C0`: a CLUT step 0-15 and a fade, from
`map->unk44` percent of the far distance to all of it at 0xC00), 53F38's
patches from those cells, the units (34B68's `func_80049128`: culled at
0xC00), the things, wrecks and objects (34B68, five tests at 0xC00 with
the same fog), 5DD08's lines and the sky.  The fog is CLUT-based: each
cell or model takes one of 16 darker CLUTs and a fade by its distance,
none of it baked into the textures, so scaling the far distance scales
the fog with it.  Two players' split screen uses 0x733.

**Why not just widen it.**  Drawing keeps state the simulation reads: a
unit within 0xC00 gets its points and wheels from its model
(`func_8004B3CC`), one farther away an estimate (`func_8004B018`); the
projected positions the lock-on reads; the cells' flags and fog; 5DD08
draws random numbers; the primitive pools' cursors (the radar returns
early when its pool is full); the land's blocks come from free lists
that grow from the heap.  Widening any test in place would change those.

**How.**  `func_80037164` asks `port_far_view()` first (port/host/
distance.c).  It runs `func_80037164` as the game does, so the game's
state after it is the game's own.  It then takes the game's whole
state: every variable the game's C defines (`port/tools/game_vars.py`
writes their table from the C through clang's AST, about 1.7 MB in 335
variables, port/host/gamevars.c), the scratchpad, the GTE's registers
and `rand()`'s seed.  Then it runs a second pass of the same drawing
calls, the far distance N times 0xC00 (the models' tests through 34B68's
`DRAW_FAR`, `port_far_dist()`), with these changes:

- into the host's own ordering table of 0x800 places;
- into the host's own primitive pools (eight times the game's, set up
  as `func_8001C088` sets up the game's);
- with the host's own blocks for the land's ten free lists (grown when
  they run out), and the heap made full, so nothing comes from the
  game's memory;
- with its own land rows: the fan out to the far distance, at least 60
  degrees on each side for wide pictures, up to the map's 64 rows.

The timing meter and the image loads between the calls are left out.
The library calls the pass makes (the sky dome's `LoadImage` and
`DrawSync`, the same image to the same place again) are kept out of
`--timing` and the state digest (timing.c's `host_timing_quiet`).
Afterwards every variable is given back.  When DrawOTag sends the game's
table, libgpu's walk hook sends, in each of its 0x800 places, the pass's
primitives in place of those the game's run put there.  What was put in
the place before the view and after it (the HUD) is sent as before.  A
primitive the pass put outside the host's memory would be copied out
before the state is given back.  Over mission1 there are none.

**The proof.**  Over mission1 (`setarch -R`, the PORT_STATE_SECTIONS
build), `--state-log` is identical for `--draw-distance` 1, 2 and max:
us 7200 frames, eu 7000.  `PORT_FAR_CHECK=1` compares every variable
after each frame's pass with what it took, and stops at the first that
differs: none over mission1 at max.  With `--timing` (port-check's trace)
at max, the summary is the same as without the option: 970659 calls
followed, `rand()` the emulator's throughout.  `make port-check` runs
without the option and is unchanged.  The wasm build draws the same
pictures (frame 4300's hash at max).  The shots are in
`scratch/distance/shots4x/` (4x, 16:9, 1, 2 and max).

**The limits.**

- **The ordering table.**  The game sorts by a quarter of the depth into
  0x800 places, and tests for an OTZ under 0x800 throughout, so nothing
  past a depth of about 0x2000 can be sorted.  `max` is 2.5 (0x1E00).
  Going further would mean changing those tests and the Z shift in the
  game's drawing code for the pass.
- **The land is all there.**  The map is 64 by 64 cells, all loaded,
  and the rows are clamped to it, so the edge of the level shows where
  the game never let it.
- **Two players.**  The split screen keeps the game's 0x733.  A
  player's own view ("Multiplayer") is one player's drawing, and gets the
  pass inside it (below).
- **The cost.**  Each frame's view is drawn twice, and the pass's
  primitives (18 million over mission1 at max) replace the game's.
  Headless with the software renderer, mission1's 7200 frames take 14.6 s
  at max against 10.5 s without: under a millisecond a frame.
- **The sky's backdrop.**  The skyline drawn into the sky's ring now
  meets real land in front of it.

**Inside a player's own view.**  views.c's pass ("Multiplayer") draws
the local player's view as one player's game would, so its
`func_80037164` asks `port_far_view()` like any one-player view.  The
two passes nest:

1. The view's pass takes the game's state.
2. The view's `func_80037164` runs once, into the view's own table.
3. The far pass takes the state again (its own buffer) and runs with
   the far distance.
4. It gives that state back.
5. The view's pass gives back its own.

Each pass has its own memory (distance.c's `Pass`): an ordering table,
pools, land blocks and copies, so the far pass doesn't reuse the view's
table under it.  `host_timing_quiet` is restored to what it was, still
1 inside the view's pass.  libgpu's walk hooks chain the same way:
views.c's walk puts the view's table where the game's split tables
start, and distance.c's walk, under it, puts the far primitives into
that table's places.  The proof: over the versus scripts' 6000 frames
(`setarch -R`, the PORT_STATE_SECTIONS build), `--state-log` is the same
for the split screen, `--view 1 --draw-distance 2` and `--view 2
--draw-distance max`.  `PORT_FAR_CHECK=1 PORT_VIEW_CHECK=1` finds every
variable given back by both passes, every frame.  Player 1's view at max
shows the cranes and pylons beyond the game's 0xC00 (frame 2400 in the
main checkout's `scratch/mp2/shots/v1d/`, against `v1/`).

### Resource packs

A resource pack replaces the game's textures and pictures with the
player's own, at any whole multiple of their size, in the GL renderer
above scale 1. It changes only pictures (the proof is below). The idea,
the zip reader and the YAML parser are DozerEncore's and Fuse64's
(NOTICES.md); the textures' names are this port's own.

**A pack** is a `.zip` (stored or deflated) or a directory, with a
`pack.yaml` at its root:

```yaml
format: 1
name: my pack                 # optional
textures:                     # optional: NAME: path in the pack
  t15-0123456789abcdef: menus/main.png
  t4-fedcba9876543210: {file: land/a.png, ref: land/a.ref.png}
```

A texture not listed is looked for as `textures/NAME.png` (and its
reference image, below, as `textures/NAME.ref.png`). Each PNG is
k times the original's width and height for a whole k (any other size
is refused with a message). Its alpha is coverage: 0 is transparent (the
GPU's texel 0x0000), 255 opaque, anything between blended over what is
there. With several packs the later ones win: first the packs in the
user's data directory's `packs/` (`$XDG_DATA_HOME/futuretanksr/packs`,
`%APPDATA%\FutureTankSR\packs`; zips and directories in name order; a
window's run only, never a headless one, and `--no-user-packs` leaves
them out), then each `--pack PATH` in order. The page takes one pack
("Load resource pack", kept in IndexedDB beside the memory card,
`/save/pack.zip`).

**The names.** A texture is named by its content, not by where a level
put it in VRAM. Every upload (LoadImage: whole texture pages of 64x256
halfwords for 4-bit textures or 128x256 for 8-bit ones, TIMs, the
512x240 full-screen pictures, 4x4 halfwords and up) is a record of its
rectangle and an FNV-1a 64 hash of its halfwords (low byte first, row by
row, seeded with its width and height). A record lasts until an upload,
a fill or a copy covers it; one over part of it (the game writes the
fog's CLUTs into a texture page's spare rows every frame), or a primitive
drawn into part of it, leaves the rest of its texels the record's (up to
16 boxes of changed texels a record, merged where that adds least). A
textured polygon whose texels (its texture page's corner plus the range
of its u, v) lie inside one record and outside its changed boxes is that
record's texture:

- `t4-<texels>-<clut>` and `t8-<texels>-<clut>`: a 4-bit or 8-bit
  texture under one CLUT (the CLUT's 16 or 256 entries hashed as they
  are when the polygon is drawn);
- `t4-<texels>` and `t8-<texels>`: the same image under any CLUT
  (looked for after the CLUT's own name; below, "Under any CLUT");
- `t15-<texels>`: a 15-bit image. A `t15` picture uploaded where it is
  shown (the menus' backgrounds) is drawn from its replacement as it is
  uploaded.

A polygon sampling part of a texture page samples the same part of the
page's replacement: the polygon's (u, v) is the record's texel at the
page's offset in the record. The semi-transparency bit is the original
texel's (or all set, or all clear, when the original's are so under
that CLUT), so blending and the mask stay the game's.

**Under any CLUT: the fog, the lighting, animated CLUTs.** The game draws
one texture under many CLUTs: the land's pages under 16 to 49 each (the
fog's 16 steps toward the fog's colour, the lighting's shades), the
CLUT at 544,360 changes 6003 times in mission1, and one 4-bit page holds
several pictures, each with CLUTs of its own. A `t4-<texels>` replacement
drawn the same under all of them would lose all of that, so an any-CLUT
replacement may come with its **reference image**, `NAME.ref.png`: the
texture as the replacement was painted against, the original's size
(the dump's picture, below, which `make_pack.py` puts beside each). Under
a CLUT that colours the polygon's texels otherwise, each of the
replacement's pixels is drawn as the texel under it changed: the GPU's
texel now (its CLUT's colour) plus a gain times the replacement's
difference from the reference, `cur + gain (hd - ref)`. The gain is one
for the three channels, fitted by least squares over the polygon's
texels (the first polygon's under that CLUT; clamped to 0..2), and is
exactly the fog's and the light's map (`cur = gain ref + bias`): there the
pixel is `gain hd + bias`, the replacement fogged and shaded as the game
shades its texture. Where the map doesn't hold (an animated CLUT's step,
a page's other picture) the pixel is the texel's own colour now with the
replacement's detail on top. A texel transparent now is transparent; one
opaque now where the reference's is transparent is the GPU's texel. The
four replacement pixels around the sample are mapped each by its own
texel, then blended as the bilinear filter would, so texel edges match.
Under the reference's own colours the replacement is drawn as it is. In
the renderer (`gl_pack.c`, `rel_make`) each pair of a replacement and a
CLUT is a row of a small RGBA32F texture (the gain, both images' places in
the atlas; 181 rows over mission1), the reference image another atlas
entry; the vertex's `rk.w` carries the row. Without a reference image an
any-CLUT replacement is drawn the same under every CLUT, as before.

**Dumping and making packs.** `--dump-textures DIR` writes, at exit,
every texture a polygon was seen to sample, as `DIR/NAME.png` (the texels
sampled, through the CLUT; the rest transparent), and every picture
uploaded into a display area (`t15`). Under the any-CLUT name each texel
is drawn as the CLUT with the most contrast over the texels of a polygon
that sampled it drew it (the variance of their colours: the least fog,
the most light), and that picture is what a replacement is painted
against. Mission1's run dumps 262: the menus' pictures, the land's,
units' and HUD's texture pages and their CLUTs. It also counts the
textured polygons no upload names, by cause (VRAM drawn into, across two
uploads, under an upload under 4x4, texels changed since otherwise,
outside every upload): below, "The limits".
`port/tools/make_pack.py DUMP OUT.zip` makes a pack of a dump, every
texture upscaled (`--scale 4`, Scale4x by default, `--filter nearest`;
`--tint R,G,B,A` for a test pack; `--only t15` for some), each any-CLUT
texture with its reference image (`textures/NAME.ref.png`, the dump's
picture as it is) and without its per-CLUT dumps: one replacement for
each texture (14 any-CLUT textures and 5 pictures for mission1, against
262 files with one for each CLUT). `--per-clut` keeps the per-CLUT ones
(drawn as they are, before the any-CLUT one), `--any-clut-plain` leaves
the reference images out. `make_pack.py DUMP... OUT.zip` makes one pack
of several dumps (us's and eu's: below). A dump and what is made of it
are the game's art: they belong in the player's own directories, never
in the repository (`scratch/` is ignored).

**What it costs.** The renderer's batches are unchanged (a polygon with
part-transparent texels is batched as a semi-transparent one, as glyphs
are). Mission1's 7800 frames at scale 4, headless, take 4.75 s of CPU
with the Scale4x pack (19 replacements and their reference images, 4.4
million triangles and 263 uploads drawn from them) against 4.3 s
without, and 6.8 s with the per-CLUT pack (248 replacements: the PNGs'
decoding); the pack's PNGs are decoded once, when first needed. An
any-CLUT replacement under another CLUT samples four replacement pixels,
four texels and four reference texels a pixel.

**us and eu.** The names are the uploads' content, so a texture both
versions upload alike has one name. eu's mission1 (`mission1.eu.txt`,
7800 frames) dumps 218 names, 181 of them in us's mission1 dump; of its 21
textures (one name each: any-CLUT and `t15`), 17 are us's: all 8 4-bit
ones, 4 of the 7 8-bit ones and 5 of the 6 pictures. The others are
PIRACY.TIM (eu's own) and three 8-bit pages from level files eu changed
(79 of the disc's files differ: every level's `.LVL`, `.AI`, `.TUN` and
`.MNU`, V00, V01, V02, V04, V05 and V07.LVL), the same art as us's (the
tank's page with its number decal) but other bytes elsewhere in the
upload. A pack of us's mission1 dump draws 3.8 of the 4.5 million
triangles eu's replacements draw there, and 41 of its 43 uploads;
`make_pack.py US-DUMP EU-DUMP both.zip` makes one pack for both.

**The proof.** The renderer draws from the packs; nothing goes back to
the game. Over mission1 (us, 7800 frames, `setarch -R`, the
PORT_STATE_SECTIONS build) `--state-log` is identical for the software
renderer and for GL at scale 4 with `--2d-filter` nearest, sharp and
xbr, with a Scale4x pack, and with the pack, xbr, 16:9 and
`--dump-textures` together. `make VERSION=us port-pack-check`
(tools/port_pack_check.py) does it from scratch: it dumps the textures,
makes a pack of them tinted magenta (one any-CLUT replacement for each
texture, with its reference image), and runs the port with and without
it; the pack's replacements must be drawn, the sound and the dump run's
pictures must be unchanged, and so must `--state-log` (with the pack,
and with xbr). Every changed pixel in 26 shots must move toward magenta
(10,144,697 of 10,144,883 do; the rest, under one in 10,000, are texel
edges further off). That the fog and the lighting are kept it checks with
three identity packs (the dump as it is, twice the size): one
replacement for each CLUT, one for each texture with its reference image,
and the same without the reference images. Against the first the second
is 0.19 off (the mean of |r|+|g|+|b| over the 26 shots), the third 1.95:
the far land unfogged, the shading gone (shots in
`build/us/port-pack-check/shots-id-*`). With
no pack the GL renderer's pictures at scale 1 are the software
renderer's (the same 7800 hashes), and `make gl-check`, `make
port-check` and `make port-determinism` are unchanged.

**The limits.**

- **Under another CLUT** the replacement follows the game's colours as
  an affine map of the reference's (one gain): a CLUT that recolours a
  texture otherwise (an animation's step, a page's other picture) gives
  the texel's own colour plus the replacement's detail, not a repainted
  replacement; one for that CLUT's name (`--per-clut`) is drawn as it is.
- **What no upload names.** Over four scripts (mission1, missions,
  twoplayer, saveload: 39,600 frames) every textured polygon but 4826 is
  named. Those 4826 (missions) sample texels a fill changed after their
  page's upload, which keep the original texels. None samples VRAM the
  game drew into (the game draws no texture into VRAM), none spans two
  uploads (so nothing merges uploads into one record), and none samples
  an upload under 4x4 (those are CLUTs: 16x1, 256x1 and a few shorter
  rows, never sampled as a texture).
- **eu's** replacements for the three pages its level files changed have
  names of their own (above, "us and eu").

**At scale 1 and in the software renderer** a replacement stands in for
the texels it replaces, one for one: there are no more pixels than
texels to show its detail, so each texel takes the average of its k x k
pixels (`psxpack_avg`, kept beside the replacement), and the rest is the
GPU's.  The texel is the one the GPU samples (u, v as its rasterizer
steps them), its alpha cut at half (a texel is drawn or not; the
semi-transparency bit stays the original texel's), its colour, under
its coverage, rounded to 5 bits; an any-CLUT replacement with a
reference image goes through the relation as above (the same gain), and
then the texel is modulated by the polygon's colour, blended and
dithered as the GPU's is.  A `t15` upload with a replacement is drawn
from the averages (over black, VRAM's semi-transparency bits kept): the
software renderer writes them over the upload in its own VRAM, so a
later copy or read of it sees them too (the game reads no texture back).
The GL renderer does the same in its draw program at scale 1 (its
integer path), and both draw the same frames: with the magenta pack,
mission1's 7800 hashes are the same in both.  The names, records,
entries and gains are one piece of code (port/gpu/texpack.c, nothing of
GL) both renderers use; the software renderer takes it through hooks
(`psxsoft_set_pack`), so without a pack nothing of it runs and its
pictures are as they were (`make port-check`).  `make port-pack-check`
checks it at scale 1 as above (drawn, 7474 of 7800 frames
changed, every changed pixel toward magenta, GL's frames the software
renderer's), and `--state-log` with the pack in the software renderer
and in GL at scale 1 is the other runs'.  `--dump-textures` works in the
software renderer too (the same names).

### The 2D art

`--2d-filter nearest|sharp|xbr` (GL above scale 1; the default `sharp`)
scales the game's 2D art: a textured quad square to the screen, its u
along x and its v along y, with no precise GTE hint (so not a polygon of
the world) and no texture window. In mission1 that is the HUD, the menus,
the pictures and the movies (the game draws its 2D as POLY_FT4, never as
sprites). Pictures drawn straight into VRAM by upload (the menus'
backgrounds, the movies' strips) are scaled with it.

- `nearest`: the GPU's texel for each pixel. At 4x a picture stretched
  from 256 to 320 pixels has columns 4 and 8 pixels wide unevenly.
- `sharp`: sharp bilinear. Each texel's run of whole pixels is kept, and
  the bilinear weight is squeezed into the run's last pixel:
  `(f - 0.5) * floor(S / texels a pixel) + 0.5`, clamped. A texel that is
  a native pixel (the HUD, the menus' text) is exactly the GPU's nearest
  texel, and a stretched picture has even columns with a one-pixel blend
  between them. Uploads at a whole scale are as `nearest`.
- `xbr`: xBR level 1. Each texel's corner nearest the sample is cut
  along a diagonal where the edge rule finds one (the 4x4 neighbourhood's
  weighted colour distances); transparent texels are weighted out. It
  rounds the diagonals of the menus' tiles and the HUD's line art (which
  gets a little bolder) and smooths the pictures.

A quad samples only its own texels (GlExtra's `uvb`), so no filter
reaches into a neighbour on the texture page. A replacement from a pack
is sampled bilinearly, within the polygon's own texels too. Shots at 4x of the menus, the
HUD and the mission with each filter, with and without the sample pack,
are in `scratch/packs/shots/`.

### The HUD's line art

`--hd-hud` (GL above scale 1, on by default; `--no-hd-hud` for the
GPU's pixels) draws the HUD's green line art at the target's
resolution instead of as the 320x240 picture's pixels made bigger.  The
game draws it two ways, and each is drawn again its own way:

- **Lines and flat polygons**: the radar's box (four `LINE_G2`), its
  dots and marks, the gauges (`POLY_F4`, `POLY_G3`).  The host's
  `hdhud.c` hints every untextured primitive the HUD's code takes from
  the pools (wide.c's ranges, the ones `--hud` already knows) as a
  shape; the renderer draws the polygon, or a line's quad, at its
  vertices' places, grown by a pixel, with each pixel's coverage at its
  centre from its distance to the edges, blended in pass 2.  The edges
  are smooth at any scale; where they lie on native pixels' edges (the
  box, the gauges) the picture is the GPU's but for the edge pixels.
- **Images**: the radar's ring, frame (the compass's N, E, S and W
  round it and their marks: mission1's image 303, 64x64 texels of the
  texture page at (960, 0), drawn stretched twice as wide), arrow and
  shields, the sight in the middle of the screen, the lock-on box, the weapons' and the
  tank's outlines and the radar's arrows are the level's HUD images
  (D_800D8DE8's `unkBE`..`unkC8`, `unkDA`, `unk146`, each an entry of
  D_801F85A4: its tpage, CLUTs and four u, v), and the game draws each
  as one `POLY_FT4` or `POLY_GT4` with exactly those, turned or not.
  `hdhud.c` recognizes such a quad by them (as `hdtext.c` recognizes a
  character by its font's image and cell) and hints its texels'
  rectangle.  The renderer reads those texels and the CLUT (from a copy
  of VRAM kept on the CPU, a serial per 16x16 block telling when it
  changed) and traces the image once (port/gpu/hud_trace.c): each
  colour's texels, and all the opaque ones together, along their edges
  into closed paths, the paths' staircases straightened (a step of a
  diagonal replaced by its edges' midpoints; corners, a run's ends and
  the outlines' right angles kept), two passes of Chaikin's corner
  cutting between the corners, and filled with exact area coverage at k
  pixels a texel (k the quad's texture map at the scale, 1 to 16).  The
  atlas keeps, for each pixel, the CLUT entry it shows and the
  outline's coverage; the quad samples it in place of the texels, the
  colour from the CLUT as the frame has it, modulated by the quad's
  colours as the GPU would (the shields' quad is Gouraud-shaded).  So
  the quad's place, turn, colours, semi-transparency and blinking (the
  game drawing it or not, or with another of the image's three CLUTs,
  each traced once) are the game's, every frame; an image is traced
  again only when its texels or CLUT change in VRAM.  The images drawn
  square to the screen (the compass, the sight, the lock-on box, the
  outlines) are the 2D art's too: the trace is taken before the 2D art's
  filter (the filter used to take them first, so only the turned ones,
  the arrow, the ring and the shields, were traced).
- **Pictures inside images**: an image of more than four colours may
  hold a picture (the radar's arrow's inside: a grey picture of the
  tank's view in seven colours; the shields' glow; the ring's dish).
  `psxhud_picture` (hud_trace.c) tells the picture's colours from the
  line art's: a colour is the line art's if most of its texels touch a
  transparent texel or the image's edge (the outline), or, a round
  later, a texel of the line art's (a colour drawn along the outline);
  the colours left are the picture's.  They aren't traced (each texel of
  picture noise would become a rounded blob): where a pixel of the
  outline lies in a picture's texel the atlas says so (its third
  channel, less where a line art's shape covers it), and the shader
  samples the texels there as the 2D art's sharp bilinear filter does
  (each texel's run of whole pixels kept, a pixel's blend between, along
  u and v however the quad is turned), within the image's texels and
  inside the traced outline's coverage.  In mission1 that is 7 of the
  arrow's 16 colours and the inner shades of the shields and the ring;
  the compass, the sight, the lock-on box and the outlines are line art
  throughout.

What is not vectorized, and why:

- the map's picture under the radar (`unkBC`): a picture, not line art,
  sampled turned with the tank; the 2D art's filter has it;
- the game's text: `--hd-text`'s;
- the pictures inside images (above): their texels, filtered as the 2D
  art is, inside the vector outline;
- the compass's letters are traced as the rest of the line art: they
  are pixel letters of two colours (a green and a grey, 4 or 5 texels by
  6), not glyphs of the game's fonts (those are a grey ramp under the
  fonts' CLUTs, and 9 lines and up), so `--hd-text`'s outline glyphs
  have nothing to fit them to; fitting Rajdhani's capitals to their
  6 texels by area told N from H by 2% and didn't recognize the W, so
  the trace's straightened steps and rounded corners are what they get;
- at scale 1 and in the software renderer, nothing: the hints are
  ignored, and `make gl-check` and `make port-check` see the GPU's
  pixels.

A resource pack's replacement for one of the images wins over its trace.
Widescreen moves the HUD with the hints in place (the hint is
on the primitive, the side `wide.c`'s), `--interpolate`'s in-between
frames keep it (interp.c's recorded primitives carry the hint), and the
colours, blinking and semi-transparency come from the game's primitives
as they are.  The simulation is untouched: hdhud.c only reads the
game's tables, and the PORT_STATE_SECTIONS build's `--state-log` over
mission1's 7800 frames is the same with `--hd-hud`, `--no-hd-hud` (GL,
scale 4, 16:9) and the software renderer, for us and for eu.  mission1
traces 12 images (the arrow's again for each k the turning arrow takes);
headless at scale 4 its 7800 frames take 4.85 s with `--hd-hud`, 4.61 s
without.  Shots of us's and eu's mission1 at 4x with and without, and at
16:9, are in `scratch/hd-hud/`.

### Multiplayer

Steel Reign's two-player game is a split screen on one PlayStation.
The port keeps that screen by default, and adds two things:

- `--view N`: player N's own full view of the same game.
- `--windows 2`: two players at one machine, each with their own full
  view in a window of their own, from one simulation.
- `--netplay`: an online match, in which each player's instance shows
  its own player's view.  docs/NETPLAY.md covers it.

```
futuretanksr --input2 tools/inputs/versus2.us.txt --input tools/inputs/versus.us.txt DISC.cue  # the split screen
futuretanksr --view 1 DISC.cue      # player 1's view, the whole window (controller 1 and 2 as usual)
futuretanksr --view 2 DISC.cue      # player 2's
futuretanksr --windows 2 DISC.cue   # both: player 1's window and player 2's
futuretanksr --netplay host DISC.cue / --netplay join CODE DISC.cue
```

**The game's two-player mode.**

- **The menus.**  `D_801F8578` is the number of players.  The main
  menu's state 7, option 1 (New game, two players), leads to state 0xA:
  the prototype selection (form 0x15) with two cursors, controller 1's
  and controller 2's.  State 0xB is the arena selection.  Both pads are
  always plugged in (port/psyq/libapi.c), and controller 1 drives tank 0,
  controller 2 tank 1.
- **The split.**  The split's type is `D_80085CA0[level]`, set to 2 for
  the arenas and changeable in the pause menu's options (form 0x34,
  item 0x17).  B9E8 has a pair of functions per type, one for each
  player's part of the screen:
  - Type 0: top and bottom halves (`func_8001B468`, `func_8001B4EC`).
  - Type 1: side by side (`func_8001B570`, `func_8001B5F4`).
  - Type 2: four parts.  Each player's view takes one quarter
    (`func_8001B678`, `func_8001B6FC`), and that player's map, radar and
    weapons the quarter beside it (`func_8001B780`, `func_8001B804`, with
    ordering tables of their own).

  Each function sets a drawing environment, the GTE's offset, the
  part's height and width (`D_801F85D8`, `D_801F85DC`) and the
  projection's scale (`D_8008EE2C`).  `func_8001B888` and `func_8001B930`
  link the parts' tables behind their DR_ENVs.
- **The mission loop.**  In 3370's `func_800130C8`, the two-player
  branch draws each player's view (259C4's `func_80037164`) and HUD
  (34B68's `func_800547B8`, `func_80055514`) into that player's part.
  The one-player branch draws player 0 with the whole screen's scale.
- **The camera.**  33060's `func_80043310` follows each tank lower and
  flatter with two players (height -0x80 and pitch 0x71, against one
  player's -0xE0 and 0xAA).  The default camera with two players is the
  cockpit's.
- **What else two players change.**  The land's draw distance (259C4:
  0x733 instead of the level's), the culling of far objects (34B68:
  one player only), the radar (one player's shows the mission's targets,
  two players' the other tank) and the messages.
- **The sound** isn't panned per player: `func_8005A1CC` ignores its pan
  arguments, and the volumes are fixed.  Each player's view therefore
  plays the game's own mix.

**Each player's own view** (`port/host/views.c`, hooked after the
two-player branch's drawing in 3370.c):

1. The split screen is drawn as the game draws it.  The drawing keeps
   state the simulation reads (the projected points the lock-on takes,
   the pools, the land's blocks, rand()), so it can't be skipped.
2. `port_own_view()` saves the whole game's state (gamevars.c, as "Draw
   distance" does).
3. It draws the local player's view again as one player's game would.
   `D_801F8578` is set to 1, with the whole screen's size, scale and GTE
   offset.  `func_80043310` makes the camera again with one player's
   height and pitch, unless the player chose the cockpit (camera mode
   4).  Then `func_80037164` and the HUD draw as the one-player branch
   calls them, into the host's own ordering table, pools and land blocks
   (distance.c's pass set-up).
4. Everything is given back: the state, the random seed, and the GPU's
   commands out of the timing log.
5. The ordering table's walk then sends the pass's table instead of the
   game's linked tables.

The picture is one player's full view, with the one-player HUD and
camera.  The simulation goes on from the split screen's state, the same
whichever view an instance shows.

The radar is the one exception that keeps the two-player game's
contents: it shows the other tank, where one player's game marks its
targets (34B68's `RADAR_PLAYERS`).

**The proof.**

- **Same state.**  `tools/inputs/versus.us.txt` (controller 1) and
  `versus2.us.txt` (controller 2) go through the menus to a match on
  Ramp Romp, where the two tanks drive at each other, fire and change
  weapons and cameras for 6000 frames.  With the state build
  (`PORT_STATE_SECTIONS`, `setarch -R`), `--view split`, `--view 1` and
  `--view 2` give the same `--state-log`, byte for byte.
- **Nothing kept.**  With `PORT_VIEW_CHECK=1`, every frame compares the
  state given back with the state saved before the pass.
- **Online.**  In a match (docs/NETPLAY.md), each player's state log is
  the split screen's replaying the match's pads.
- **The cost.**  Headless, the 6000 frames take 9.8 s with a player's
  view against 7.6 s for the split screen: about half a millisecond for
  each of the match's 4274 frames.

Pictures of both players' views and of the split screen are in the main
checkout's `scratch/mp/` (not in git).

**The wide picture's HUD in a player's view.**  wide.c keeps the HUD's
ranges in the pools (eight at most) to move the HUD to the wide
picture's edges.  The split screen's ranges used to fill them before the
view's own, so player 2's right-hand HUD stayed where the game puts it
(16:9, frame 3900 of the versus scripts).  Each view's pass now starts
with the wide picture's ranges and sky columns cleared
(`host_wide_slot_clear`).  The split screen's primitives aren't drawn in
a player's view, so nothing needs its ranges.

**Two windows** (`--windows 2`): player 1's view in the first window,
player 2's in a second, both from the one simulation, for two players at
one machine.

1. **Two passes.**  `port_own_view` runs views.c's pass twice: player
   1's into slot 0 and player 2's into slot 1.  Each slot has its own
   memory (distance.c's `Pass`: table, pools, land blocks; and its own
   draw distance pass with its own walk).  Each pass gives the state
   back, so the simulation is the split screen's.
2. **The second window's drawing.**  At the start of the frame's
   DrawOTag, libgpu's otag hook (`libgpu_port_set_otag_hook`) finds the
   list that reaches the game's tables.  It draws that list once more,
   slot 1's table in place of the game's (`libgpu_port_draw_alt`), then
   DrawOTag draws slot 0's into VRAM as `--view 1` does.  The second
   drawing goes into another target: a copy of VRAM for the software
   renderer, the GL renderer's twin (the in-between images'), never
   VRAM itself.  GP0's state is given back after it, and it is neither
   recorded (`--gpulog`) nor watched.
3. **What each window's drawing needs of its own.**
   - The wide picture's HUD ranges and sky columns (wide.c's
     `host_wide_slot_save`/`load`).
   - The precise path's tables (`host_precise_sets`): each view's
     projections go into its window's set, the rest into both.  Each
     window's corners are then found as one view alone would find them.
4. **The picture.**  It is taken from the target when that drawing ends,
   one for each buffer the game flips.  The software renderer keeps it
   in memory; GL draws it at the second window's size into a
   framebuffer of its own.  At the vertical blank, the second window
   shows the picture of the buffer on display, if one was drawn into it
   in the last two frames.  Otherwise (the menus, one player's game) it
   shows the first window's picture.
5. **The windows.**  The second window shares the GL context (made
   current for its present, swap interval 0, so the first window
   paces).  The software renderer gives it its own SDL renderer.
   Closing either window ends the run.  `--shots` writes the second
   window's picture beside the first's (`NNNNNN-2.bmp`).  In-between
   images are off with two windows: the twin draws the second window.

The proof (us, the versus scripts, 6000 frames):

- **The state.**  With the state build (`setarch -R`, `PORT_VIEW_CHECK=1
  PORT_FAR_CHECK=1`), `--windows 2` and `--windows 2 --draw-distance
  max` give the split screen's `--state-log`.
- **The pictures.**  Every 300 frames from 1500, the first window's
  picture is `--view 1`'s and the second's is `--view 2`'s, byte for
  byte.  Checked with the software renderer and draw distance 2, and with
  GL at 2x, 16:9 and draw distance 2 (`AMD_DEBUG=nodcc,nooptvariant`).
- **The windows.**  With SDL's offscreen video driver, 2500 frames ran
  with both windows, GL and soft.

The shots are in the main checkout's `scratch/mp2/shots/` (`w2g/`
against `v1g/`, `v2g/`).

**Limits.**

- **The lock-on** aims from the split screen's projections, which is
  the game's own behaviour, not the full view's.
- **Two windows natively only.**  The page has one canvas.  And two
  windows have no in-between images.
- **Little checked on eu.**  eu's versus scripts (versus.eu.txt,
  versus2.eu.txt) pass `make VERSION=eu port-net-check`; the views
  themselves weren't looked at on eu.  Its screen is 0x100 lines high, and
  views.c takes that into account.

## Performance

The budget is the PlayStation's: 60 vertical blanks a second, 16.7 ms
each, into which the game's C, libgpu's walk of the ordering table, the
renderer, the enhancements (the wide picture, draw distance's second
pass, the in-between images' recorder and replay, the precise path's
tables), the sound and presenting must fit, and in the page Asyncify
and the browser's own work too.

### Measuring

`--bench` (port/gpu/prof.c, prof.h) times each frame by part, each
moment counted once (a part's time leaves out the parts it calls):
`game C` (what is left: the game's code and the libraries'), `libgpu
walk` (the ordering table sent, gp0/gp1), `soft renderer`, `gl: prims`
(the GL renderer's primitives into batches), `gl: draws` (a batch's GL
calls), `gl: vram` (transfers, VRAM brought down), `gl: wide` (the wide
picture's own primitives and batches), `hints` (the precise path's and
the HD text's per-primitive hints), `interp: record` and `interp:
images` (the in-between images' recorder and their replay), `far: pass`
and `far: state` (draw distance's second pass, its state's save and
restore), `audio` (the vertical blank's sound and CD), `present`.  At
the end it prints the mean of each, the total's median, 95th and 99th
percentile and maximum, the GPU's time (a `GL_TIME_ELAPSED` query a
frame, desktop GL only: it is the time the GPU took from the frame's
first command to its last, so it includes the GPU's waits on the CPU),
and per frame the draw calls, batches, primitives, in-between images and
why each batch ended (an overlap, a change of state, a texture, a VRAM
operation, full).  `--bench-from N` starts counting at frame N,
`--bench-csv` writes every frame's.

`make port-bench` (port/tools/bench.py) runs mission1 headless from
frame 2200 (the mission, past the menus and briefing) to 7800 in five
configurations, each `PORT_BENCH_RUNS` times (3), and keeps the best:

- `soft`: the software renderer;
- `gl 1x`: GL at the PlayStation's resolution;
- `gl 3x 16:9`: three times, the wide picture;
- `gl 3x 16:9 all`: and every enhancement the page turns on (in-between
  images at `--fps 120`, HD text and the precise path by default, draw
  distance 2);
- `gl 4x heavy`: four times with 4x MSAA, 21:9, draw distance max,
  `--fps 144`.

In the page, port/tools/web_check.mts passes `--bench` with
`--args "--bench --bench-from 2200 --frames 7800"`, and `--cpu-profile F`
takes Chromium's sampling profiler over the run (`--profile-from S`,
seconds after Play): F.cpuprofile for DevTools, and each function's own
time printed (the web build keeps the functions' names,
`--profiling-funcs`).  `--throttle N` is CDP's CPU throttling, for a
laptop's slower CPU; without `--gpu` Chromium draws WebGL with
SwiftShader on the CPU, and the page then picks the software renderer.
`perf` can't run on the machine these numbers come from (no
`perf_event_open`); the native parts are `--bench`'s.

The machine: a Ryzen 9 9950X3D with a Radeon RX 7900 XTX (radeonsi,
`AMD_DEBUG=nodcc,nooptvariant`), headless Chromium 158 with ANGLE on
Vulkan, mission1's script.  The best of three runs; the page's numbers
are A/B runs of the two builds side by side, 100 s each (from 5 s).

### What was slow

Before (`61b65f6`, `--bench` itself), natively, CPU ms a frame:

| configuration | total | p95 | gl: draws | gl: wide | GPU | draws | batches | end: overlap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| soft | 1.917 | 3.472 |  |  |  |  |  |  |
| gl 1x | 0.742 | 0.876 | 0.060 |  | 0.398 | 94.8 | 45.9 | 41.8 |
| gl 3x 16:9 | 1.163 | 2.007 | 0.060 | 0.155 | 1.058 | 203.2 | 99.7 | 91.7 |
| gl 3x 16:9 all | 6.478 | 11.316 | 0.798 | 1.296 | 5.871 | 1248.4 | 619.4 | 595.2 |
| gl 4x heavy | 10.950 | 18.532 | 1.598 | 2.988 | 10.560 | 1821.2 | 905.2 | 876.8 |

(`total` is the frame's CPU time, `p95` its 95th percentile; `GPU` the
timer query's milliseconds; `draws`, `batches` and the batches ended by
an overlap are per frame.  The base predates the CD drive's seek times
("Sound and movies"), so its frames are a few off the "after" runs':
the means compare, single frames don't.)

- **Batches ended at every overlap of semi-transparent primitives.**
  The GL renderer draws a batch in two passes (port/gpu/README.md):
  the opaque pixels, then the semi-transparent ones blended in the
  shader against a copy of the target taken between them.  A primitive
  whose box overlapped an earlier semi-transparent one's box ended the
  batch, since its pixels had to be drawn after them.  The land's
  semi-transparent triangles (the water, the shadows) overlap their
  neighbours' boxes all the time: at 3x 16:9 with everything on, 595 of
  619 batches a frame ended so, each a copy of the target and two draws
  (1248 draw calls a frame).  The wide picture's own batches double
  that in the 3D view.
- **A quad ended its own batch**: a polygon's second triangle overlaps
  its first's box.
- **The in-between images' recorder ran with nothing to show.**  With a
  window on a 60 Hz display (and in the page on one) no in-between image
  is drawn, but every projection was still watched and every
  primitive's corners looked up: in Chromium's profile of the page
  (16:9, draw distance 2) `new_vtx`, `w_store` and `find_vertices` were
  the largest functions after the idle time, about a fifth of the game's
  thread.
- **The precise path's table of addresses** took a cache miss for each
  corner stored and each looked up, and a second lookup in its table of
  values for a count only `--precise-stats` prints.
- **The software renderer's spans** tested the primitive's kind and the
  texture's depth at every pixel and read the drawing state again after
  each store into VRAM (a `uint16_t` store may alias the state's fields).

What wasn't slow: draw distance's save and restore of the game's
1.7 MB (`far: state`, 0.05 ms natively, 0.05 ms in the page); its
second pass is the drawing itself.  The wide picture's cost is its
second set of primitives (`gl: wide`), not its batches, once those
don't break.

### What changed

- **Round 1: the drawing order in a depth buffer** (gpu_gl.c).  Each
  primitive gets a depth from a counter (`GlVtx.z`, 2^21 of them before
  the buffers are cleared).  Pass 1 writes it with the opaque pixels;
  pass 2 tests GREATER without writing, so a semi-transparent pixel is
  blended only where nothing later was drawn over it in pass 1.  A batch
  then needs to end only when a semi-transparent primitive overlaps an
  earlier semi-transparent one (two blends in one copy would read the
  same background); those are tested as triangles (a grid of 32x32-pixel
  cells to find the candidates, separating axes with a 1/64-pixel margin,
  an exactly shared edge counted apart), not as boxes.  A polygon's
  second triangle no longer ends its batch (`495dac8`), but a quad that
  folds over itself still does.  The copy between the passes covers the
  semi-transparent primitives' union only.  At 1x what still ends a
  batch is the HUD's text: semi-transparent glyph quads that really
  overlap.
- **Round 2: the recorder only when it can be used** (interp.c,
  `port_gtewatch_remove`): on with `--fps` headless, or on a display
  faster than 61 Hz (the page's measured rate); what it had is dropped
  when it turns on or off, so a frame is recorded whole or not at all.
- **Round 3: the precise path's tables** (precise.c): a primitive's 64
  bytes hash to neighbouring slots, and the value table is read only
  when the address misses.
- **Round 4: the soft renderer's spans** (gpu_soft.c): one always-inline
  span body, instantiated for each kind of primitive (shaded or textured,
  raw, semi-transparent, 4-, 8- or 15-bit texture) with the state in
  locals.
- **Tried, not kept: `-msimd128`** for the web build: clang's
  autovectorizing gave the soft renderer 1% under 4x throttling; the
  rounds above are worth more.  The web build stays at `-O3` (Release)
  with wasm-opt `-O2`.

### After

Natively, CPU ms a frame (the parts that changed; `make port-bench`):

| configuration | soft renderer | gl: prims | gl: draws | gl: wide | interp: record | interp: images | far: pass | total | p95 | GPU | draws | batches |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| soft | 1.528 -> 1.298 |  |  |  |  |  |  | 1.917 -> 1.687 | 3.472 -> 2.888 |  |  |  |
| gl 1x |  | 0.088 -> 0.087 | 0.060 -> 0.038 |  |  |  |  | 0.742 -> 0.766 | 0.876 -> 1.414 | 0.398 -> 0.220 | 94.8 -> 34.1 | 45.9 -> 15.7 |
| gl 3x 16:9 |  | 0.130 -> 0.128 | 0.060 -> 0.049 | 0.155 -> 0.134 |  |  |  | 1.163 -> 0.986 | 2.007 -> 1.604 | 1.058 -> 0.637 | 203.2 -> 69.4 | 99.7 -> 33.0 |
| gl 3x 16:9 all |  | 0.838 -> 0.808 | 0.798 -> 0.243 | 1.296 -> 0.849 | 0.254 -> 0.228 | 0.614 -> 0.559 | 0.955 -> 0.827 | 6.478 -> 4.700 | 11.316 -> 6.255 | 5.871 -> 3.141 | 1248.4 -> 351.8 | 619.4 -> 171.3 |
| gl 4x heavy |  | 1.222 -> 1.141 | 1.598 -> 0.407 | 2.988 -> 1.370 | 0.351 -> 0.292 | 0.922 -> 0.792 | 1.283 -> 1.058 | 10.950 -> 6.781 | 18.532 -> 11.331 | 10.560 -> 6.136 | 1821.2 -> 484.6 | 905.2 -> 237.1 |

The time a frame with every enhancement on fell from 6.5 to 4.7 ms, the
heaviest from 11.0 to 6.8; the draws a frame to a third or less.  At 1x
and in the plain wide picture there is little left to take natively; the
gain is in the page.  `game C` in these runs also fell (0.96 -> 0.50 ms
with everything on): it is the time between the parts, and the driver's
work for the fewer draws lands there too.

In the page (16:9, draw distance 2, the page's other defaults: HD text,
the precise path, in-between images where the display allows):

| the page | before | after |
| --- | --- | --- |
| GPU, frames/s; the game's thread a frame | 59.9; 5.1 ms | 59.9; 3.2 ms |
| batches (WebGL draws) a frame | 162 (330) | 55 (115) |
| GPU, CPU throttled 6x, frames/s; thread a frame | 34-41; 20-24 ms | 58.8; 13.7 ms |
| GPU, throttled 6x, a 120 Hz display (`--raf-hz 120`) | 37.8 frames/s | 42.9 frames/s |
| SwiftShader (soft renderer), frames/s; thread a frame | 59.9; 3.9 ms | 59.9; 3.9 ms |
| SwiftShader, throttled 4x: frames/s; soft renderer a frame | 58.7; 9.6 ms | 59.3; 8.7 ms |

(Before's throttled runs gave 34.4 and 41.3 frames/s on two days: the
machine's other load moves them.)  Every check holds after each round:
`make gl-check` 7800/7800 exact (GL 3.3 and ES; 119521 batches over the
log against 179000 before), the GL renderer's 1x pictures the software
renderer's and node's (`--hash`), 3x 16:9 with `--fps 120 --draw-distance
2` the same 20482 pictures as before, `make port-check` and
`port-determinism`, and `--state-log` the same for the software renderer
and for GL with everything on.

Left: the targets are met on this machine but for a 120 Hz display with
the CPU throttled 6x, where the game's frames themselves fall to about 43
a second: recording each frame and replaying it costs more than the
frame has left.  The next candidates, measured: the game's thread in the
page is then the libgpu walk with the hints (2.1 ms unthrottled), draw
distance's second pass (1.4-1.6 ms), the GL renderer's primitives (1.0
ms) and the wide picture (0.8 ms); the sound's `psxspu_tick` is the
largest single function.  The soft renderer's time is its spans' pixels
(`draw_span`, 10% of the thread in the profile); a modulation table or
SIMD by hand would be next.  The GPU's time on a laptop's GPU, and a real
display above 60 Hz, weren't measured.

**120 Hz with the CPU throttled: the ceiling.**  Measured again on
2026-12-12 (web_check.mts `--gpu --raf-hz 120`, mission1, 16:9,
`--draw-distance 2`, seconds 45-60 of the run, the machine shared with
other builds), the game's own frames and the in-between images a second:

| CPU throttled | frames/s | the game's thread a frame | animation frames/s | in-between images/s |
| --- | --- | --- | --- | --- |
| 1x | 59.8-60.0 | 8.4-9.3 ms | 120 | 2.8-10.1 |
| 2x | 59.8-60.0 | 10.4-12.1 ms | 114-120 | 0 |
| 3x | 52.3-57.8 | 17.1-18.7 ms | 70-75 | 0-0.6 |
| 4x | 44.2-53.5 | 18.2-22.1 ms | 61-72 | 0-1.0 |
| 6x (no draw distance) | 59.8-60.0 | 13.9-15.4 ms | 85-104 | 0-0.2 |
| 6x, `--no-interpolate` | 59.9-60.0 | 12.4-14.0 ms | 108-118 | 0 |

Natively (`--bench`, gl 3x 16:9, mission1's frames 2301-4000, CPU
ms a frame), `--fps 120` against none:

| | none | `--fps 120` |
| --- | --- | --- |
| game C (with the driver's time) | 0.39 | 0.82 |
| gl: prims, draws, wide | 0.15, 0.06, 0.15 | 0.45, 0.28, 0.56 |
| interp: record, images | | 0.11, 0.22 |
| total | 1.13 | 2.87 |

So an in-between image costs about 0.87 ms of the CPU natively, three
quarters of a whole frame of the game's: the recorder is 0.11 ms, but the
image is the frame's primitives drawn again through the GL renderer
(batches, hints, the wide picture), plus the corners' projections.  In
the page at 6x that is about 5 ms, where the frame has 3 ms left (16.7
ms less 13.7 ms of the game's own).  And it isn't the in-between's cost
alone: the page has one thread, and the browser shows a picture only
when the thread gives it back.  Two pictures a game frame (its own and
an in-between, 120 a second) need the thread back twice in 16.7 ms, the
in-between drawn with more than half a refresh (4.2 ms) before the next
vertical blank; with 13.7 ms of the game's own a frame (6x), even a free
in-between can't be shown, and the animation frames themselves fall to
85-104 a second.  The ceiling at 6x is the game's own 60 pictures a
second, which it keeps.  To pass it:

- the game's own frame under about 8 ms at 6x (about 1.3 ms unthrottled,
  against the 3.2 ms the last round measured without draw distance); or
- the game's frame cut in two by a turn of the browser (an Asyncify
  unwind inside it, at its DrawOTag), with the in-between drawn in the
  other half; or
- the game in a Worker (an OffscreenCanvas for the GL renderer), the
  page's thread left to present: its waits would be Atomics.wait on a
  SharedArrayBuffer, which needs the COOP/COEP headers GitHub Pages can't
  send.

A cheaper in-between itself would be the frame's batches kept on the GPU
with both positions of each corner and drawn again with t as a uniform
(the draw calls only, about 0.1 ms): it would help a display above 60 Hz
on a mid machine (1-2x, where 3-10 a second are drawn now), not 6x.
None of it is done.

Measured again on 2026-12-13 with web_check's `--cpu-profile` (the page
of the rollback build CI ships, `--gpu --raf-hz 120`, 16:9, draw
distance 1, seconds 40-60, the time under each function counted from
the profile's samples): at 1x the game's thread drew 18-44 in-between
images a second, `host_interp_image` taking 345 ms of the 20 s for
about 580 of them, 0.6 ms an image (the replay 0.45 ms of it, the
vertices' moves 0.14 ms); at 6x the game's own frame, `sr_main` with
everything it calls, takes 11.6 ms of the 16.7 (its DrawOTag, the GL
renderer's share, 3.8 ms; the SPU's ticks with `--hq-audio`, 2.0 ms;
`func_80046B68`, 1.5 ms), and the thread is busy 14-16 ms a frame in
all, 82-90 animation frames a second of the 120, 0-0.6 in-between images
a second (`--fps 120` the same).  An image at 6x would cost about 3.6
ms where 1-2.5 ms are left, and it could be shown only at a browser
turn inside the game's frame, which the page doesn't have (its one turn
a frame comes after the frame).  So an in-between at 6x needs all
three: the frame's own work cut by a millisecond or more (the SPU's high
quality voices and the recorder are the largest parts the port owns),
the image under about 1 ms at 6x (the GPU-kept batches above), and a
turn inside the frame (an Asyncify wait at DrawOTag).  Not done this
round: the ceiling stays the game's own 60 pictures a second at 6x.

**The fifth round: turns inside the frame** (2026-12-13).  The page now
gives the browser two turns a game frame when the display is above 61
Hz.  The game's frame is shown from inside its work, at a *frame point*:
the end of DrawOTag (`libgpu_port_set_after_otag`), or every 32 of the
recorder's GTE projections, once the next refresh is due (main.c's
`host_frame_point`); it is the display after the flip, so nothing waits
on the rest of the frame.  The in-between image (the frame before to
this one) is drawn at the vertical blank, where both records are still
whole, and shown at the turn after it.  A turn is the animation frame
followed by a MessageChannel message: the game resumed inside the
animation frame's callback would hold back that frame's picture.  The
display's rate is the 10th percentile of the last 120 animation frames'
spacings (the median read 60 Hz whenever the thread was busy, which
turned the in-between images off, and with them the turns that measured
it).  And the in-between images wait while the game's vertical blanks
come more than 5% slower than the PlayStation's (over about 16), coming
back 2 s after it keeps its pace: the game's own speed first (the
pictures between are only pictures).  None of it is native: the window's
loop presents between refreshes already.

The frame's own cost, natively and in the page, every picture the same
(`--fps 120 --draw-distance 2 --hash`: the same 20482 lines) and the
sound the same (`--wav`, with `--hq-audio` and without):

- the SPU: a voice whose envelope is at 0 isn't interpolated (its sample
  times 0); the hardware's Gaussian called straight, not through the
  pointer; the high quality voices' sinc read from a table of all 4096
  phases (the same floats `hq_voice` made between two of 256), from the
  ring directly when it doesn't wrap.  The voices' loop 21% faster, the
  high quality voices 18% (rdtsc, mission1's 4000 frames);
- the GL renderer: the integer slopes `tri` overwrote with the precise
  path's left out; the vertex made in place; and in the in-between
  image's twin, when the wide picture is the one shown, the 4:3 target
  isn't drawn;
- the recorder: its maps' slots key, value and stamp side by side; the
  addresses' maps (where a corner was stored, the vertices' names) laid
  out so a model's neighbouring words fall in neighbouring slots; the
  GTE's matrices and offsets converted once while they stay the same.

At 6x (seconds 40-60, the page and the one before it run side by side,
the machine shared with other agents):

| | before | after |
| --- | --- | --- |
| frames/s | 46.6-47.7 | 53.2 |
| in-between images/s | 0.4-0.5 | 0 (the game behind: they wait) |
| without the wait for the pace: frames/s; in-between images/s | | 44.3; 23.8 |
| one run alone (load 3.8): frames/s; in-between images/s | | 56.1; 36.0, 59.8 and 59.8 for seconds 50-60 |
| `psxspu_tick`, `tri`, `find_vertices` a frame (profile) | 2.70, 1.37, 0.67 ms | 2.09, 1.15, 0.45 ms |
| at 1x: in-between images/s | 21.5 | 36.6 |

So the goal is met only where the game's own frame fits: 120 pictures a
second for stretches of mission1 at 6x when the machine is quiet, but
not throughout; each in-between costs about 2.5 ms at 6x
(`host_interp_image`, its replay 1.5 ms and the vertices' moves 0.9), so
with in-between images the game falls to 44-50 frames a second in the
mission's heavy parts, and the wait for the pace turns them off there
instead.  What is left a frame at 6x, by the profile: the SPU's ticks
2.1 ms, the GL renderer's `tri` 1.1, the vertices' moves 0.9, the
precise path's projections and hints (`rtp`, `host_precise_hint`,
`w_store_1248`, `psx_gte_project`) 2.1, the recorder's (`w_store`,
`find_vertices`, `new_vtx`) 1.1.  The precise path and the recorder each
watch the GTE's stores: one watcher for both would save about a
millisecond, and the GPU-kept image (above) most of the in-between's 2.5.
Natively the round is small: `make port-bench` gave 4.67 ms a frame with
every enhancement (`gl 3x 16:9 all`; 4.7 the round before), 0.94 for
`gl 3x 16:9` and 1.67 for the soft renderer, the machine's other load
moving each by more than the change (two builds run side by side
disturb each other's GPU, and one after the other the load changed);
the SPU's share, measured by rdtsc above, is the part that shows.

**The sixth round: one watcher, the kept frame** (2026-12-13).  The
recorder is the precise path's watcher too while it records ("The precise
GTE path"): each vertex transformed once, one call an event.  And the
in-between image is drawn from the frame's batches kept on the GPU, the
corners moved in the vertex shader ("Frame rate", "The kept frames"),
not the frame's primitives replayed through the renderer: a few draw
calls and a texture of moves, where the replay planned every triangle
again.  The in-between hashes with `--interp-replay` are the same 20482
lines as before, the game's own frames' too (and now the same as without
in-between images); the kept pictures differ from the replayed ones by
the tolerance given there.  The page's recorder now runs only while the
in-between images aren't waiting for the pace.

Natively (gl 3x 16:9, `--fps 120 --draw-distance 2`, frames 2200-5000,
`--bench`): 5.32 ms a frame before, 4.77 after; the renderer's triangles
0.55 ms to 0.45, the wide picture's 0.99 to 0.59 (the in-between's half
of both gone), its draws 0.09 to 0.18, the in-between images' share
0.84 to 0.77 (the moves, `move_vertices`, now most of it).  `make
port-bench`: 3.87 ms a frame with every enhancement (`gl 3x 16:9 all`;
4.67 the round before), 0.99 for `gl 3x 16:9` and 1.72 for the soft
renderer (0.94 and 1.67: the machine's load).  In the page
(seconds 40-60 and the profile of the whole run, the two builds side by
side, the machine shared):

| | before | after |
| --- | --- | --- |
| 6x: frames/s | 59.4 | 59.4 |
| 6x: in-between images/s (5 s on) | 11.1 | 24.2 |
| 6x: in-between images/s, seconds 25-60 by 5 s | 0.2, 0.6, 8.3, 4.3, 16.4, 1.2, 31.5, 59.9 | 17.5, 5.9, 41.7, 16.3, 31.4, 33.3, 60.0, 60.0 |
| 6x: `host_interp_image` an image (profile) | 2.2 ms | 1.0 ms |
| 1x: `host_interp_image` in all (profile) | 442 ms | 255 ms |
| 1x: frames/s; in-between images/s | 60.0; 36.7 | 59.9; 36.6 |

The in-between images at 6x doubled, and stretches of mission1 that had
none have some; still not throughout.  Where it is heavy the game's own
frame takes 14-15 ms at 6x (`DrawOTag` 6.5 s of the run's profile, the
SPU's ticks 2.5), and the wait for the pace turns the in-between images
off whenever it falls behind.  The image's own cost is now the moves
(`move_vertices`, 0.85 s of 1.3 in `host_interp_image`): each recorded
vertex projected again at t on the CPU, which the vertex shader could do
from the two frames' camera-space positions.

**The seventh round: the moves in the vertex shader** (2026-12-14).  The
in-between image's moves are the vertex shader's ("The kept frames"):
what doesn't depend on t is worked out once for the pair of frames,
however many images it has (whether each vertex is moved, where it was,
the cut), into two textures of records, and an image is a uniform t and
the kept batches' draws.  The world held still is mapped in the shader
by the two views where no vertex can have moved too far.  `--hd-text`'s
glyphs have slots, so no frame is replayed any more.  The GTE's divider
counts its leading zeros with the compiler's builtin and has its table
made by the compiler.  `--interp-replay`'s hashes, the game's frames,
`--state-log` and `--wav` are the same; the kept pictures are as near
the replayed ones as before ("Frame rate").

| | before | after |
| --- | --- | --- |
| natively, `--bench`: a frame | 3.92 ms | 3.57 ms |
| natively: `interp: images` | 0.66 ms | 0.35 ms |
| natively: in-between images replayed | 84 of 12682 | 0 |
| `make port-bench`: `gl 3x 16:9 all` | 3.67 ms | 3.30 ms |
| `make port-bench`: `gl 4x heavy` | 5.18 ms | 4.54 ms |
| `make port-bench`: `gl 3x 16:9`, `gl 1x`, soft | 1.21, 0.94, 1.69 ms | 1.20, 0.92, 1.66 ms |
| page 1x: frames/s; in-between images/s | 60.0; 33.9 | 59.9; 36.5 |
| page 1x: `host_interp_image` an image (profile) | 0.23 ms | 0.23 ms |
| page 6x: frames/s; in-between images/s | 59.4; 28.7 | 59.4; 27.3 |
| page 6x: `host_interp_image` an image (profile) | 1.38 ms | 1.34 ms |

Natively (gl 3x 16:9, `--fps 120 --draw-distance 2`, frames 2200-5000)
a frame has two in-between images, and an image's CPU time halves.  The
page at 120 Hz has one an animation frame, so the pair's work is all of
it.  That work is what the old image's moves cost: each vertex checked as
projected, named, held in the world, and the cut.  So in the page an image
costs what it did, and the in-between images a second are the machine's
noise.  The rules need that pass on the CPU: a vertex's name decides
where it was.  What is left of an image is the pair's pass over the
vertices (`pair_prep`) and the records' upload (`keep_records`, about a
fifth of it).

**The eighth round: the pair's pass** (2026-12-14).  In the page's
profile (6x, seconds 40-60) the pair's pass was 0.88 ms of an image's
1.3: a map of every vertex of the frame before made for the names (0.3),
every stored position projected again for the check, a look in the
sprites' map for each vertex.  Now ("The kept frames") the names are the
recorder's own, kept with the frame, and looked for first as far along
the frame before as the last one found, which is where they mostly are
(the game draws its models in the same order frame after frame); the
check compares the stored position with the one the GTE made (the
watcher's new `rtp_done`: over mission1 the two agree on all 70 million);
the pass goes over the stored vertices only, a filter keeps most of them
out of the sprites' map, the clamps are checked without a divide where
the screen's edges are plainly away, and only the corners' vertices get
a record.  The kept batches set only the GL state that changes between
them (in the page, each GL call is a call out of WebAssembly).  The
recorder does a little more (the lists, the links, the GTE's positions).
`--interp-replay`'s hashes, the kept in-between hashes, `--state-log`
and `--wav` are the same; the pictures as near the replayed ones (0.78%
and 0.53%, 0.0027% and 0.0012% by more than 32), none replayed (12682
images us, 14360 eu).

| | before | after |
| --- | --- | --- |
| natively, `--bench`: a frame | 4.16 ms | 3.95 ms |
| natively: `interp: images`; `interp: record` | 0.44; 0.34 ms | 0.27; 0.39 ms |
| `make port-bench`: `gl 3x 16:9 all` | 3.88 ms | 3.26 ms |
| `make port-bench`: `gl 4x heavy` | 5.19 ms | 4.73 ms |
| `make port-bench`: `gl 3x 16:9`, `gl 1x`, soft | 1.22, 0.98, 1.70 ms | 1.19, 0.97, 1.71 ms |
| page 1x: frames/s; in-between images/s | 59.9; 34.3 | 59.9; 33.9 |
| page 1x: `host_interp_image` an image (profile) | 0.23 ms | 0.15 ms |
| page 6x: frames/s; in-between images/s (two runs) | 59.4; 19.4, 22.1 | 59.4; 21.6, 21.0 |
| page 6x: `host_interp_image` an image (profile) | 1.31, 1.30 ms | 0.92, 0.96 ms |
| page 6x: `pair_prep` an image | 0.90, 0.87 ms | 0.49, 0.52 ms |

The natives were measured on a busy machine (two runs each, alternated;
the seventh round's were 0.4 ms a frame quicker).  An image's CPU time in
the page falls by about 0.35 ms at 6x and a third at 1x, but the
in-between images a second don't follow: at 120 Hz the page shows one at
most each game frame, in a turn of the browser's that falls between two
of them, and which turns are free is decided by the game's frame (10.4 ms
of its 16.7 at 6x, the page 62% busy; at 1x 13%), not by the image's
millisecond.  Five seconds' count goes from 3 to 60 a second with the
mission (its 2D screens have none), and two runs of one build differ by
more than the two builds do.  What is left of an image
at 6x is the pair's pass (0.5 ms: the names a third of it, the clamps'
check, the records), the records' upload and the slots (`keep_records`,
0.19), and the GL calls (0.25 in the calls out of WebAssembly).


## WebAssembly

The same build for wasm32 with emscripten (after DozerEncore's and
Fuse64's docs/PORT.md, "WebAssembly" and "The page"): headless under node,
for the tests, or a page that plays in a browser.

```
# emsdk anywhere (git clone https://github.com/emscripten-core/emsdk;
# ./emsdk install latest && ./emsdk activate latest), then in its shell,
# (from the snapshot, or after the extract and build: above):
emcmake cmake -S port -B build/port-wasm -G Ninja
cmake --build build/port-wasm
node build/port-wasm/futuretanksr.js --headless --frames 7800 --hash \
    --input tools/inputs/mission1.us.txt "disc/us/Steel Reign (USA).cue"

# the page needs the TypeScript compiler (its script, port/web/*.ts, and
# the --js-libraries host/web_lib.ts, audio_lib.ts and net/web/rtc_web.ts):
# once, in the repository's root
npm ci
emcmake cmake -S port -B build/port-web -G Ninja -DPORT_WASM_TARGET=web
cmake --build build/port-web   # futuretanksr-us.html, .js, .wasm: serve the three

# the page for either disc, as CI deploys it: both versions' modules, one page
for v in us eu; do
    emcmake cmake -S port -B build/web-$v -G Ninja -DPORT_WASM_TARGET=web -DPORT_VERSION=$v
    cmake --build build/web-$v
done
mkdir -p build/site && cp build/web-us/futuretanksr-us.{js,wasm} build/web-eu/futuretanksr-eu.{js,wasm} build/site/
cp build/web-us/futuretanksr-us.html build/site/index.html
```

**The build.**  CMake's `EMSCRIPTEN` branch (`port/CMakeLists.txt`)
changes only what the host can't choose for emcc: `PORT_WASM_TARGET`
`node` (the default: node's files through `-sNODERAWFS`, no SDL, the
software renderer) or `web` (SDL2 from emscripten's port, WebGL 2 with
`-sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2`, the shell page); a Release
build by default (DWARF limits what wasm-opt does) linked at `-O2`; no
`-msse2` (emscripten calls itself x86); an 8 MB stack, as Linux's; the GL
renderer (`port/gpu`) without libepoxy, on emscripten's GLES3 headers.
The page's own JavaScript is TypeScript, compiled by tsc (`npm ci` in the
repository's root installs it; node's build doesn't need it): its script
(`port/web/*.ts`, global scripts in `port/web/tsconfig.json`'s order),
which `port/web/inline_script.cmake` puts into `shell.html`'s `<script>`
before emcc gets the page, and the `--js-library`s: the page's side of
`port/host/web.c` and `audio.c` (`port/host/web_lib.ts`, `audio_lib.ts`:
the disc's reads, the browser's turns, the cards' sync, the display's
rate, the on-screen buttons, the sound's AudioContext and worklet) and
the WebRTC binding (`port/net/web/rtc_web.ts`).  There is no JavaScript
inside the C (no `EM_JS` or `EM_ASM`; CI's web job fails on one): a C
file declares the page's functions without a body and the library
defines them (`addToLibrary`, with `__sig`, `__deps`, and `__async` for
the two that wait, which Asyncify then unwinds for).  The node tools
(`port/tools/web_check.mts`) run as they are (node strips the types);
`npm run typecheck` checks all four projects.
exe_data.py's probes of the port's C run through emcc, so the host's
layout is wasm32's (4-byte pointers, 8-aligned `double` and `long long`).
The page's module is 2.1 MB (with SDL, the renderer and Asyncify), node's
0.55 MB.

**A 32-bit host.**  The port was written for LP64 first; wasm32 is its
first 32-bit host, and nothing needed changing: the 8-byte words of
D_8008EBC4's stack (`StackWord`) and the `OTTag { void *addr; uintptr_t
len; }` tags are 8 bytes there too, exe_data.py lays every structure out
from the target's own AST, and the one call through a mismatched type
that WebAssembly traps on hasn't come up in mission1's 7800 frames.  What
did break was a test's: port/gpu's `test_gpu` holds a 1.3 MB picture on
its stack, which overran emscripten's 64 KiB default into the data (its
link takes an 8 MB stack now).

**The loop.**  The game is one blocking loop: `VSync()` returns after the
next vertical blank (port/host/main.c's `port_host_vblank`), and the
movie player and the CD waits spin.  In the page that loop is kept as it
is and Asyncify (`-sASYNCIFY`, `PORT_ASYNCIFY`, on for `web`) unwinds it
at its waits, so neither fibers nor a frame callback are needed: one
thread, no `SharedArrayBuffer`, no COOP/COEP headers, the page is plain
files.  Binaryen's inlining of one-caller functions is capped as in
DozerEncore (an unwind walks every frame on the stack).  The
instrumentation costs about 5% (node, 7800 frames: 16.3 s with it, 15.5
without, native 13.2), so there is no remove list.  Under node nothing
waits, and Asyncify is left out, but in a `PORT_ROLLBACK` build, whose
game runs on Emscripten's fibers (docs/NETPLAY.md, "Rollback").

**The page's waits** (`port/host/web.c`): main.c's pace is the browser's
turns, each the next animation frame (a timer while the page is hidden),
as long as the next vertical blank is more than 5 ms away, so the
pictures are shown on the display's beat (59.94 Hz on a 60 Hz display:
one picture shown twice every few seconds); a game that is behind gets a
turn at least every 50 ms anyway.  With `--interpolate` (on by default,
as with a window) an in-between image is drawn after each turn, as the
native loop does between refreshes, when the display is faster than 61 Hz
(its rate the 10th percentile of the animation frames' last 120
spacings: SDL can't tell in a browser); `--fps N` caps them as natively
("Frame rate").  There the game's frame is shown from inside its work,
at DrawOTag's end or its projections, at a turn of its own, and the
in-between image at the vertical blank; a turn is the animation frame
then a MessageChannel message, and the in-between images wait while the
game is behind its pace ("Performance", the fifth round).

**The sound in the page** is an `AudioWorklet` of the port's own
(`port/host/audio.c`, the worklet itself in `audio_lib.ts`: Fuse64's,
after DozerEncore's, NOTICES.md), not
SDL's WebAudio, whose deprecated `ScriptProcessorNode` runs its callback
on the page's one thread, which the game holds between its turns.  Each
vertical blank's samples (735 or 882 at 44100 Hz, the same deterministic
ones `--wav` writes) are posted to the worklet, the buffer transferred
rather than shared: no `SharedArrayBuffer`, so no COOP/COEP headers,
which GitHub Pages can't send.  The worklet plays them from a ring of its
own on the browser's audio thread, steering the queue's low points to 30
ms (up to 0.5% faster or slower, Catmull-Rom, while they are more than 5
ms off) against the drift between the page's clock and the device's.
The target rises when the game keeps the page about as long as the
queue lasts (to the wait plus 10 ms; 20 ms more each time it runs dry),
up to 150 ms, and falls back by 1 ms a second of playing, so a slow
device or a load keeps more queued and a fast one keeps the latency
low.  Run dry, it fades to silence from the last sample (no click) until
the target and 10 ms are queued again, and past 250 ms (a hidden page)
it drops all but that.  Measured with web_check.mts over mission1 (the
loads included; CPU throttled by Chromium's DevTools): unthrottled no
underruns either way, the target settling at 32-42 ms; at 3x 32
underruns before, 4 now; at 4x, where the game itself falls to 48
frames a second through the mission's load, 130 before, 11 now.  With
`--hq-audio` the buffers are at the AudioContext's own rate, resampled
by audio.c.  A `GainNode` after it is the
settings' volume.  The browser's autoplay rules may start the context
suspended: the page resumes it on any key, click or touch.  Without
`AudioWorklet` (no secure context: plain HTTP from another host than
localhost) the sound goes through SDL as before (`?env=PORT_AUDIO_SDL=1`
forces that).

**The disc in the page.**  disc.c opens and reads the .bin files through
`bin_open` and `bin_read`; in the page those are the player's files, kept
in the browser's storage as Blobs and never copied whole into memory:
`web.c` reads them in 1 MiB pieces into a cache of 64, a missing piece
read from its Blob asynchronously (Asyncify again), so a mission's load
waits for a few reads and the movie's streaming for one every few
seconds.  The cue sheet is a file in the program's memory (`/disc`).

**The page** (`port/web/shell.html` and its script, `port/web/*.ts`; after DozerEncore's): a clear
"Nothing of the game is in this page: bring your own disc" note; the disc
picked once, as a .cue with its .bin files (selected together), a single
.bin of the data track (no CD music then), or the Redump .zip (its
central directory read by the page, each entry inflated by the browser's
`DecompressionStream` into 32 MB parts as it is kept: about 2 s for the
664 MB of us's); its files kept in IndexedDB (`futuretanksr-disc`), so
the next visit only needs "Play" ("Forget the disc" clears it); the
memory card `card1.mcd` in IDBFS at `/save`, synced to IndexedDB half a
second after the game writes it (`port_card_flush` tells web.c), one
card for both versions as a real one is.  `?args=` adds options
(`?args=--renderer%20soft`), `?env=` environment.  The canvas fills the
page above its panel; SDL makes its pixels the display's for that size,
and the page passes any change of its stage (the panel, full screen) on
as a resize.  A Full screen button.  The build output has nothing of the
game: the page, the two modules and the player's disc.

**Either disc.**  The page reads the disc's version before it loads any
of the game, as disc.c does (the data track's ISO 9660 volume, the root
directory's SYSTEM.CNF, its BOOT line: SCUS_949.02 us, SCES_010.23 eu;
a disc of another game is refused before it is kept), and loads that
version's module, `futuretanksr-us.js` or `futuretanksr-eu.js` (and its
.wasm), which CMake names after `PORT_VERSION` in a web build; another
disc of the other version reloads the page.  emcc's `{{{ SCRIPT }}}` tag
is left inert in a `<template>`.  Two modules rather than one that
carries both versions: the version is the C's `VERSION_US`/`VERSION_EU`
(`#if`s in the game's C and the host's, the executable's data filled per
version, PAL's 50 Hz), so one module would mean compiling the game twice
into one link under different names or turning every `#if` into a
branch, for no gain to the player, who downloads only their disc's
module (2.2 MB, as before); the page's file is the same for both.

**The settings** (the Settings button, a dialog; kept in
`localStorage`; each the default a window has, so every enhancement on
but the draw distance; they take effect when the game starts, but for
the volume and the touch controls):

- *Display*: the renderer (automatic, accelerated or software), the
  resolution (`--scale`: the window's, 1-4), the shape (`--aspect`: the
  window's, 4:3, 16:9, 21:9), the HUD (`--hud`), anti-aliasing
  (`--msaa`), dithering, in-between frames (`--interpolate`) and the
  frames a second at most (`--fps`: the display's refresh, 90, 120,
  144);
- *Enhancements*: high-resolution text (`--hd-text`), the HUD's line
  art as vectors (`--hd-hud`), sub-pixel
  vertices (`--subpixel`), perspective-correct textures
  (`--perspective`), texture filtering (`--filter`), true colour
  (`--true-color`), the draw distance (`--draw-distance`: the game's,
  1.5, 2, 2.5), skipping the logos and the intro (`--skip-intro`), the
  2D art (`--2d-filter`: sharp, nearest, xBR), a resource pack (`--pack`:
  "Load resource pack", one, kept in IDBFS as `/save/pack.zip` beside
  the card; "Resource packs", above);
- *Sound*: on or off (`--no-sound`), the volume (the worklet's gain,
  changed as the slider moves), better sound (`--hq-audio`, on;
  `--no-hq-audio`);
- *Controls*: the keyboard's mapping, each button's keys set or added
  by pressing them (written as `--key BUTTON=KEY`, the DOM's key code
  turned into SDL's name for it; a key is one button's), back to the
  defaults with one button; the gamepads (SDL's game controllers, pads 1
  and 2, standard layout) explained and listed once the browser shows
  them; the gamepads' sticks (`--analog`: the DualShock's analog mode,
  the analog joystick's, or none); the on-screen buttons (on touch
  screens, always or never) and their pads (one, pad 1 or 2 by its 1|2
  button, or two side by side).

The options of the accelerated renderer are greyed out with the
software one.  The panel's line under the picture shows the current
keys.

**The renderer by itself.**  At load the page asks for a WebGL 2
context twice, once with `failIfMajorPerformanceCaveat` (which the
browser refuses where it would draw on the CPU), and reads its
renderer's name (`WEBGL_debug_renderer_info`'s unmasked renderer, else
`RENDERER`): no WebGL 2, a name that says the CPU draws it (SwiftShader,
llvmpipe, softpipe, lavapipe, Microsoft Basic Render, "software"), or a
context refused for its performance, and "automatic" is the software
renderer (`--renderer soft`: the PlayStation's picture through SDL's 2D
renderer, which falls back to a canvas without WebGL), with a note on
the page saying why and that the setting chooses the accelerated one
anyway.  SwiftShader's WebGL 2 managed 13 frames/s in the prototype
selection at the window's scale; the software renderer keeps 60.

**Touch.**  On a touch screen (`(pointer: coarse)`, or always or never
as the settings say) the page lays a pad's buttons over the picture: a
d-pad, the four face buttons, L1 L2 R1 R2, Select and Start, held by
any number of fingers and followed as a finger slides from one to the
next (pointer events, the touch's capture let go).  They are pad 1's;
their 1|2 button (top middle) makes them pad 2's and back, and pad 2 is
then connected until the page is reloaded (the game's two-player modes
see it, as a second gamepad), so one player can set up the second's
side.  The settings' "On-screen pads: two side by side" splits the
picture between pad 1's buttons on the left half and pad 2's on the
right, each half's labelled, for two people at one tablet in landscape,
pad 2 connected while they show.  The buttons shrink to fit a narrow or
short picture.  web.c reads their bits (`Module.touchButtons`,
`touchButtons2`, and `touchPad2` for pad 2's presence) at each vertical
blank with the keyboard (input.c), so they are input like any other.
The siblings' pages have no touch controls; these are the page's own.

**How it was checked** (us, 2026-12-12; `port/tools/web_check.mts`
plays the page in headless Chromium through playwright-core, gives it
the disc through its file picker, presses Play, and reports every 5 s the
game's speed, the game's thread's time outside its waits, and the GL
renderer's batches and draws a frame):

- node against native: mission1's 7800 frames, `--hash` and `--wav`
  byte for byte the native build's (x86-64 against wasm32).
- the page against native: the same 7800 picture hashes in Chromium with
  `--renderer soft` and with the GL renderer on WebGL 2 at scale 1, 4:3,
  with dithering (`?args=--hash`, `--input` written into the page's files:
  the disc read from IndexedDB, the loop unwound by Asyncify at every
  frame).
- the page plays from the picker with the .cue and .bin files and with
  the Redump .zip, keeps the disc and the card across visits, and goes
  through the movie, the menus, the prototype selection and the briefing
  into the first mission with the keyboard (screenshots: the main
  checkout's scratch/web/).

And the finished page (P20, 2026-12-12, both versions; Chromium 159;
web_check.mts also prints the sound worklet's counts and the in-between
images a second; screenshots of the settings and of play in the main
checkout's scratch/page/):

- the page against native, both versions: the site (index.html and both
  modules, built from the snapshot) given the us disc's .cue and .bin
  files gives mission1's 7800 picture hashes (`--renderer soft`) equal
  to native's (`setarch -R`, a new card as the page's); given the eu
  disc's, its 6993 equal to native's with `--renderer soft` and with the
  GL renderer on the GPU's WebGL 2 at scale 1, 4:3, with dithering.  The
  page loaded the eu module by itself from the eu disc's SYSTEM.CNF, and
  the eu Redump .zip plays the same way (50 frames/s, the anti-piracy
  screen skipped, into the briefing).
- the sound: the worklet runs (its context `running`, also under
  Chromium's default autoplay rule: pressing Play is the activation),
  plays what the game makes (44100 frames a second written, its loudest
  sample 0.2 in the menus, 0.3-0.4 by the prototype selection, up to 1.0
  in the mission) with 30-80 ms queued, and runs dry 0-3 times in a 40 s run (when the game's
  thread is held: a load), 6 times in 75 s with the thread 50-95% busy
  drawing in-between images as fast as the browser asks.
- the renderer by itself: SwiftShader (web_check's default) is seen as
  the CPU's, and "automatic" runs the software renderer, at 60 frames/s
  over all of mission1 (the game's thread 1.2-4.8 ms a frame), the
  prototype selection included, where SwiftShader's WebGL 2 managed 13;
  with `--disable-webgl2` (no WebGL 2 at all) it does the same and says
  so; on the GPU it is the accelerated renderer.
- the settings: each option reaches the command line (the page logs it),
  a rebound key works and the old one doesn't (`{"CROSS":["K"]}`: X no
  longer selects, K does), a value the select doesn't have falls back to
  its default.
- touch: the on-screen buttons (`--set touchmode=on`, pressed with the
  mouse's pointer as a finger's: `--taps`) set their bits while held,
  and take the menus to the prototype selection.  Then (P34, 2026-12-13,
  `--touch`: Chromium's touch emulation, the page sees a coarse pointer
  and shows them by itself, and the taps are touches, CDP's
  `Input.dispatchTouchEvent`): one finger on START, two on ✕ and ▲ at
  once (pad 1's bits 16400), the 1|2 button and then ✕ (pad 2's 16384,
  pad 2 connected), and side by side (`--set touchpads=two`) pad 1's ✕
  and pad 2's ✕ at once, then three fingers on pad 1's ◀ and pad 2's ▲
  and ○ (128 and 8208), at 1280x800 and at a phone's 844x390.
- in-between frames above 60 Hz: headless Chromium's animation frames
  are 60 a second even with `--disable-gpu-vsync
  --disable-frame-rate-limit` while the page draws nothing between (an
  extra frame comes at once after each, then the next a vertical blank
  later), so two measures: with those flags, once in-between images are
  drawn the browser asks for more, and the page presents 300-650 of them
  a second over the mission while the game keeps 60.0 frames a second;
  with web_check's `--raf-hz N` (the animation frames on a timer's beat of
  N, a display of N Hz), 144 Hz gives 66 in-between images a second and
  240 Hz 60 (each costing about 4 ms of the thread there: WebGL's
  presentation outside the browser's own frames), and `--fps 120` on 240
  Hz exactly 60 in-between images and 60 of the game's.  The simulation
  is untouched either way (its frames 60.0 a second; the hashes above
  have no in-between images, as natively).
- `disc_free_check.py --page` on the site (its five files only) and
  `--disc` with each version's extract (the us and the eu disc's runs):
  none of the disc's bytes in any of them.

**Performance** (headless Chromium 158, the machine's GPU through ANGLE on
Vulkan, a Radeon RX 7900 XTX; mission1's script, 60 s to 130 s):

| the page | frames/s | the game's thread a frame | batches (draws) a frame, mission |
| --- | --- | --- | --- |
| scale 1, 2 or 4, the window's shape (16:10) | 59.9 | 1.2 ms | 100-160 (200-320) |
| scale 2, 4:3 | 59.9 | 1.3 ms | 40-50 (80-100); 22 over the run |
| scale 4, 4:3, the CPU throttled 6 times (CDP) | 58-60 | 5.0 ms | as above |
| the window's scale (3), 16:10, 4x MSAA, high-res text | 59.9 | 1.7 ms | 83 (172) over the run |
| `--renderer soft` | 57.7 | 3.9 ms | (one upload) |

The game's thread's time includes the WebGL calls; the frames are the
browser's animation frames, so 60 is full speed.  A batch is the GL
renderer's (port/gpu/README.md: two draws when it has semi-transparent
primitives); every WebGL draw call of the page is one of those.  At 4:3
the run averages 22 batches a frame, as natively (P7's 23); the wide
picture doubles them in the 3D view (its image gets every primitive too:
"Widescreen").  With the CPU six times slower the thread still has two
thirds of the frame to spare, so an ordinary laptop's CPU keeps up; its
GPU's share (the fill at the window's resolution) wasn't measured here.
SwiftShader (Chromium's CPU WebGL) keeps 60 in the menus but falls to
13 frames/s in the prototype selection at the window's scale: there the
page uses the software renderer by itself ("The renderer by itself").

Left to do: the CPU's and GPU's share on a real laptop, and in-between
frames on a real display above 60 Hz (headless Chromium can't make its
animation frames faster than 60 without drawing: above); the touch
controls on a real phone or tablet (checked with Chromium's touch
emulation only).

## The page and packages

`.github/workflows/build.yml` (after Fuse64's and DozerEncore's), on
every push and pull request, builds every package from the snapshot
alone (no disc, none in any artifact), each for us and eu:

| job | runner | what |
|---|---|---|
| `snapshot` | `ubuntu-24.04` | `snapshot.py --check` (both versions' snapshots current against the C, no disc: "The snapshot") and `disc_free_check.py --snapshot` on each |
| `appimage` | `ubuntu-22.04` (x86-64), `ubuntu-22.04-arm` (aarch64); us and eu | apt.llvm.org's clang 18 and lld (22.04's clang 14 is too old), SDL2 and libepoxy from apt, `PORT_SNAPSHOT=ON`; checked to have SDL and GL and to start (`--version`, and the AppImage's `--help`); port/gpu's, spu's, mdec's and xa's tests (us); `appimage.py`: `futuretanksr-<v>-linux-<arch>.AppImage` ("Packages") |
| `windows` | `windows-latest`, MSYS2 CLANG64; us and eu | `PORT_STATIC` (SDL2 and libepoxy linked in), checked to need no CLANG64 DLL and to start (`--help`, `--version`): `futuretanksr-<v>-windows-x86_64.zip` (the `.exe`, LICENSE, NOTICES.md, `port/res/README.txt` on giving it the disc, and `licenses/`: SDL2's, libepoxy's, winpthreads', Rajdhani's OFL) ("Windows") |
| `macos` | `macos-latest` (arm64); us and eu | SDL2 2.32.10 built from source, static and universal, the port universal (arm64 and x86-64) with OpenGL from the system's framework; the app (`Info.plist`, the icon by `sips` and `iconutil`, the licenses in `Contents/Resources/licenses`), signed ad hoc, checked to hold both architectures, to need only the system's libraries and to start (`--help`, `--version`, x86-64's through Rosetta where the runner has it): `futuretanksr-<v>-macos.dmg` ("macOS") |
| `web` | `ubuntu-24.04`, emsdk `EMSDK_VERSION` (6.0.12) | the page (`PORT_WASM_TARGET=web`), us's and eu's modules: `futuretanksr-web.zip` (the page's files, LICENSE, NOTICES.md, Rajdhani's OFL), and on `main` the Pages artifact (`index.html`, `futuretanksr-us.js`, `.wasm`, `futuretanksr-eu.js`, `.wasm`), checked by `disc_free_check.py --page` to hold only those files |
| `pages` | | on a push to `main`, once `snapshot` and `web` pass: deploys the page to GitHub Pages (`actions/deploy-pages`; the repository's Pages source is GitHub Actions) |
| `release` | | on a `v*` tag, once the others pass: creates the tag's release if there is none (`gh release create --verify-tag --generate-notes`) and uploads every package to it (`--clobber`): the four AppImages, the two Windows zips, the two dmgs and the page's zip |

On a tag every build gets `-DPORT_RELEASE=<tag>` (CMake checks it is a
tag's name), which `--help` and `--version` print (`FutureTankSR v0.1.0
(us), a port of Steel Reign`); other builds say `(no release)`. A
release is a tag: `git tag v0.1.0 && git push origin v0.1.0`.

`ci.yml` (the decompilation's tools and the libraries' WebAssembly tests,
without a disc) is unchanged. The actions are pinned to major versions as
in the siblings (Renovate keeps them current).

### The page

<https://doridian.github.io/FutureTankSR/> is `main`'s page: the five
files of the `web` job, served as they are (one thread, no special
headers: "WebAssembly"). The player brings their own disc, US
(SCUS-94902) or European (SCES-01023), as the page asks; it is kept in
the browser's storage, never uploaded, and the page loads the module of
its version.  Its "Online match" section plays the two-player game
against another page or a native build (docs/NETPLAY.md); CI's page has
the browser's WebRTC built in (a `web` build's `PORT_NETPLAY` is the
browser's unless `OFF`).  Its settings' "Memory card and mods" download
the memory card (`futuretanksr-card1.mcd`, the raw image emulators read),
load one in its place (a .mcd, .mcr, .srm, .gme, .mem or .vgs image; while
playing it goes in as a new card, port/host/web.c's `web_card_reload`),
and add mods (zips, kept in the browser's storage with the card: "Mods");
while playing, its buttons take slot 1's or slot 2's card out and put it
back and swap the two, as the window's card menu does (port/host/web.c's
`web_card_toggle`; slot 2's card is the browser's second, `/save/card2.mcd`,
kept with the first; F8 opens that menu on the page too).
`web_check.mts --mod ZIP --card FILE --card-in S:FILE --card-out FILE` does
each through the page (checked: a mod read, a card loaded before Play and
another put in while running, the download the card put in), and
`--clicks "S:cardswap,S:card1toggle"` the slots' buttons (checked: with
card2.mcd put in by the menu, the swap, then slot 1's card out).
CI has no disc to scan the page's files for its bytes, so it checks the
site's files are only the page's (no emscripten preload package, no file
of the disc's names, nothing larger than the module could be); the scan
itself (`disc_free_check.py --disc`) is run locally with the extract, on
the page built from the snapshot ("The snapshot": nothing found).

### Packages

Each package plays one version (its name says which), carries none of
the disc's bytes, and asks for the player's disc the first time:

- **Linux**: an AppImage, x86-64 and arm64 (`futuretanksr-<v>-linux-<arch>.AppImage`).
- **Windows**: a zip with one `futuretanksr.exe` (x86-64), the licenses
  and a README on giving it the disc (`futuretanksr-<v>-windows-x86_64.zip`).
- **macOS**: the app in a dmg, universal: arm64 and x86-64
  (`futuretanksr-<v>-macos.dmg`).
- **The page**: its three files in a zip (`futuretanksr-web.zip`, us's),
  to serve anywhere ("The page").

**Online matches in the packages.**  Each native package carries the
transport (docs/NETPLAY.md, "The transport"), and the page has the
browser's WebRTC.  CI configures with `-DPORT_NETPLAY=FETCH
-DOPENSSL_USE_STATIC_LIBS=TRUE`: libdatachannel (with libjuice, usrsctp
and plog) is fetched at `PORT_LIBDATACHANNEL_TAG` and built into the
executable.

- **OpenSSL** (libdatachannel's DTLS) is linked statically: Ubuntu's
  `libssl-dev`, MSYS2's `mingw-w64-clang-x86_64-openssl`, and on macOS
  OpenSSL built in the job for arm64 and x86-64 and joined by `lipo`
  (Homebrew's is one architecture's), cached by version.
- **The C++ runtime** is static too: `-static-libstdc++` on Linux,
  `-static` with libc++ on Windows; macOS has the system's libc++.  A
  package needs nothing new of the system.
- **The licenses**: the fetched build copies its parts' licenses into
  `BUILD/licenses` (CMake).  CI adds OpenSSL's, and each package
  carries them: the AppImage in `usr/share/doc/futuretanksr`, the zip in
  `licenses/`, the dmg in `Resources/licenses`.
- **The checks.**  `--version` says what the build has (`online matches
  (--netplay): WebRTC data channels (libdatachannel)`, or `none in this
  build`), and every job checks it.  `--net-selftest` joins two peer
  connections in the process directly (no signaling server, host
  candidates only), opens a data channel and sends a message each way.
  That runs ICE, DTLS through the static OpenSSL, and SCTP.  The Linux
  job runs it on the build and appimage.py on the AppImage, the Windows
  job on the .exe, and the macOS job on the app (and under Rosetta where
  the runner has it).  The Linux job also checks with `ldd` that neither
  libssl, libcrypto nor libstdc++ is needed of the system.
- **Rollback** (docs/NETPLAY.md, "Rollback"): every package and the page
  are built with `-DPORT_ROLLBACK=ON`, and each job runs
  `--rollback-selftest` on its build (the page's: node's build of the
  same module): the switch to the game's fiber and back (ucontext on
  Linux, `port/host/rb_ctx.c`'s own on Windows and macOS, Emscripten's
  fibers in WebAssembly), a stack and context taken and put back as a
  snapshot does, and the libraries' sections holding their variables.

Checked here (2026-12-12): the appimage job's steps in its container
(`port/tools/ci/linux.Containerfile`, now with `libssl-dev` and `git`),
x86-64.  libdatachannel v0.24.1 fetched and built, `ldd` clean,
`--net-selftest` passing in 1.0 s, the 8.1 MB AppImage's `--version` and
`--net-selftest` passing, and the five licenses in its doc directory.
The workflow passes actionlint 1.7.12.  The Windows and macOS jobs
weren't run here: no Windows or Mac, and no OpenSSL for zig's MinGW
target here.

**The disc** (`port/host/discfind.c`, Fuse64's `romfind.c`): a package
is started from its icon, with no arguments. With no disc on the command
line and a window to come, the port takes the disc it was given before
(`disc-path.<v>.txt` in the data directory: `~/.local/share/futuretanksr`,
`%APPDATA%\FutureTankSR`, `~/Library/Application Support/FutureTankSR`),
or asks with the system's file dialog (Windows' open dialog, osascript's
`choose file` on macOS, zenity or kdialog on Linux), or, with none of
those, a window of its own that takes the `.cue` dropped on it (what it
wants in its title). A disc is taken only if it is Steel Reign's of the
build's version (disc.c's `host_disc_try`: the cue sheet, its bins,
SYSTEM.CNF's executable); another is refused with a message box and it
asks again. With a window, a fatal error is also shown in a message box.
Headless runs, and runs given a disc, are as before. Checked on Linux
with a scripted zenity (the disc taken and kept, the next run taking it
without a dialog, the card in the same directory) and on Windows under
wine (a kept path with backslashes: the cue's bins found beside it, the
card created in `%APPDATA%\FutureTankSR`).

`port/res/README.txt` (in the Windows zip, the dmg and the AppImage's
`usr/share/doc/futuretanksr`) tells the player what to give it: the
Redump image's `.cue` and its `.bin` files, of the package's version.

**The AppImage** (`port/tools/appimage.py BUILD`, after Fuse64's):
linuxdeploy makes the AppDir from the executable,
`port/res/futuretanksr.desktop` and `futuretanksr.png` (the port's own
icon, drawn by `port/tools/make_icon.py`), with LICENSE, NOTICES.md,
Rajdhani's `OFL.txt` and the README in `usr/share/doc/futuretanksr`;
SDL2 and libepoxy and what they link go in, libGL and the system's base
libraries stay the host's (linuxdeploy's exclude list; where SDL2 is
sdl2-compat, `libSDL3.so.0` is added by hand). The script refuses a
cross, headless, GL-less, sanitized or `PORT_STATE_SECTIONS` build;
where the extract is, it runs `disc_free_check.py --disc` on the
executable before linuxdeploy and on the AppDir's copy after it (its
patchelf and strip rewrite the file), then runs the AppImage, extracted,
with `--help` and, given `--disc`, 600 frames headless. linuxdeploy is
`--linuxdeploy`, `$LINUXDEPLOY`, the PATH's, or its continuous release
fetched once into `~/.cache/futuretanksr`; it runs extracted
(`APPIMAGE_EXTRACT_AND_RUN`), so building needs no FUSE. Where the
kernel hands AppImages to a runner that isn't there (a container on a
host with appimage-run), the script runs a copy without the magic bytes.
The AppImage needs the glibc it was built against or a newer one, so
CI builds it on Ubuntu 22.04; `port/tools/ci/linux.Containerfile` is
that job's environment, for trying it here:

```
podman build -t futuretanksr-ci-linux -f port/tools/ci/linux.Containerfile port/tools/ci
podman run --rm -v $PWD:$PWD -w $PWD -e APPIMAGE_EXTRACT_AND_RUN=1 futuretanksr-ci-linux sh -c \
    'cmake -S port -B build/ci -G Ninja -DPORT_SNAPSHOT=ON -DCMAKE_C_COMPILER=clang \
         -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld && cmake --build build/ci &&
     python3 port/tools/appimage.py build/ci --disc "disc/us/Steel Reign (USA).cue"'
# (with the transport, as CI: add -DCMAKE_CXX_COMPILER=clang++ -DPORT_NETPLAY=FETCH
#  -DOPENSSL_USE_STATIC_LIBS=TRUE, and copy /usr/share/doc/libssl-dev/copyright
#  to build/ci/licenses/OpenSSL-copyright)
```

(`podman build --arch arm64` for arm64's, run under qemu-user through
binfmt_misc.)

Checked here (2026-12-12, us): both AppImages built in the container
(x86-64, and arm64 under qemu: clang 18, Ubuntu 22.04), 5.1 MB and 4.9
MB with SDL2, libepoxy and their libraries inside; `disc_free_check.py
--disc` nothing in either executable before and after linuxdeploy, in
the AppDirs or in the AppImage files; the x86-64 AppImage on this
machine's newer glibc and the arm64 AppDir in its container both play
mission1's 7800 frames (`--hash`) the same as the native build.

### Windows

```
cmake -S port -B build/port-win64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-win64.cmake
cmake --build build/port-win64
wine build/port-win64/futuretanksr.exe --headless --hash --frames 7800 \
    --input tools/inputs/mission1.us.txt "disc/us/Steel Reign (USA).cue"
```

CI's package is built on Windows itself, in MSYS2's CLANG64 environment
(clang, lld, MSYS2's python for exe_data.py, its SDL2 and libepoxy):
`PORT_STATIC`, on by default on Windows, links SDL2's static library
(`SDL2::SDL2-static`) and libepoxy's (`libepoxy.a`, its declarations
`EPOXY_PUBLIC=extern`), the link is `-static` with winpthreads'
`clock_gettime` and `nanosleep` linked in and no timestamp, so the
`.exe` is one file that needs only Windows' own DLLs (the UCRT's
`api-ms-win-crt-*` among them: Windows 10 and later have it).
What Windows changes in the port:

- `port/host/win32.c`: the console. The `.exe` is a console program, so
  that `--help`, the log and `--hash` reach a terminal; started from
  Explorer it gets a console of its own, which it lets go
  (`FreeConsole`) once it has a window to play in. A memory card's
  write is synced (`_commit`) and renamed over the card in one step
  (`MoveFileEx`, `MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH`):
  Windows' `rename` doesn't replace a file.
- The data directory is `%APPDATA%\FutureTankSR` (cards.c's
  `host_data_dir`), the dialog Windows' open dialog (comdlg32), and a
  `.cue`'s bins are found beside it whichever separator its path has.
- Names: Psy-Q's `EnterCriticalSection` and `ExitCriticalSection` are
  kernel32's too, so on the port they are `port_bios_*`
  (include/psyq/libapi.h, as the BIOS's `open`, `read`... already
  were); MinGW has no `bzero` (include/psyq/libc.h: `memset`).
- LLP64 (`long` 4 bytes, pointers 8) changes nothing: the game's C
  holds no pointer in an integer (`-Werror=pointer-to-int-cast`), and the
  generated C is the same as Linux's.
- exe_data.py writes its `#include`s with forward slashes (Windows'
  backslashes are escapes in a C string).
- Paths are the ANSI code page's (SDL's `main` isn't used:
  `SDL_MAIN_HANDLED`): a disc in a folder whose name the code page can't
  spell isn't found.

`port/tools/cross-win64.cmake` builds the same C with zig cc
(`x86_64-windows-gnu`, MinGW-w64's runtime as zig carries it) from
Linux: headless by default (no SDL), or with MSYS2's own SDL2 and
libepoxy, unpacked from their packages, as CI links them:

```
# mingw-w64-clang-x86_64-SDL2-*.pkg.tar.zst and -libepoxy-*, from mirror.msys2.org/mingw/clang64,
# unpacked into $R (tar --zstd -xf ... -C $R)
env -u PKG_CONFIG_PATH PKG_CONFIG_LIBDIR=$R/clang64/lib/pkgconfig PKG_CONFIG_SYSROOT_DIR=$R \
    cmake -S port -B build/port-win64-sdl -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-win64.cmake \
    -DPORT_TARGET_ROOT=$R/clang64 -DSDL2_DIR=$R/clang64/lib/cmake/SDL2 -DPORT_SDL=ON -DPORT_GL=ON
cmake --build build/port-win64-sdl
```

Checked here (2026-12-12) under nixpkgs' 64-bit wine 11 (the system's is
32-bit: `nix-shell -p wineWow64Packages.stable`): the headless zig build
plays mission1's 7800 frames with the same `--hash` as Linux x86-64, us
and eu; the SDL2 and libepoxy build (4.4 MB, one file, only Windows'
DLLs) the same headless, and in a window (Xvfb) the same frames as
Linux's window with the software renderer. wine here gives no OpenGL
context (its EGL can't start in the nix shell), so the GL renderer on
Windows is CI's build's and not seen running; the port fell back to the
software renderer as it should. `disc_free_check.py --disc` finds
nothing in either `.exe`. Not tried: the dialog itself (wine's open
dialog in Xvfb, with no one to click), Windows proper.

### macOS

CI's `macos` job makes `FutureTankSR.app` in a dmg, as DozerEncore's and
Fuse64's: `port/res/Info.plist` (`@VERSION@` the tag's, macOS 11 or
later), the icon made from `futuretanksr.png` by `sips` and `iconutil`,
SDL2 built from source and linked in (`PORT_STATIC`; Homebrew's `sdl2`
is sdl2-compat, which loads SDL3 at run time, and one architecture's),
the licenses in `Contents/Resources/licenses`, signed ad hoc, not
notarized (Gatekeeper asks the first time: right-click, Open). The
executable is universal (`CMAKE_OSX_ARCHITECTURES=arm64;x86_64`) and
needs nothing but the system's libraries and frameworks: there is no
dylib to bundle. What macOS changes in the port:

- **OpenGL** (`port/gpu/gl_api.h`): the framework's own functions, not
  libepoxy's. macOS's core profile is 4.1: the window asks for 3.3 core,
  forward-compatible (video_gl.c), which macOS answers with 4.1, and
  the renderer's `#version 330 core` shaders and every function it calls
  (OpenGL 3.3's at most) are in it; gl_api.h gives `epoxy_gl_version()`
  from `GL_VERSION`. No headless GL (macOS has no EGL): headless is the
  software renderer.
- **Names**: Mach-O's symbols begin with an underscore, so game/pad.h's
  asm label is `ASM_NAME("D_8008E6AC")` (include/common.h: the host's
  `__USER_LABEL_PREFIX__`), exe_data.py takes `_D_...` as the variable's
  own mangled name, and a variable whose data goes past its type takes
  its name by an asm label (Mach-O has no aliases).
- `--state-log`'s sections (`__start_sr_data`...) aren't there: Mach-O
  has no weak undefined symbols (state.c).
- exe_data.py's PlayStation layouts are i386's (`--target=i386-unknown-linux-gnu
  -m32 -malign-double`) whatever the host: `-m32` alone is armv4t's for
  Apple's clang on arm64 (and armv7's on arm64 Linux: CI's arm64
  AppImage). CMake gives exe_data.py's clang the SDK (`SDKROOT`) when
  `CMAKE_OSX_SYSROOT` names one.
- The data directory is `~/Library/Application Support/FutureTankSR`, the
  dialog osascript's `choose file`; Finder's `-psn_...` argument (an app
  opened the first time after a download) is ignored.

**Not run on a Mac yet.** Checked from Linux (2026-12-12) with zig 0.17
(`port/tools/cross-macos.cmake`: zig carries macOS's libc headers and
libSystem's stubs): the headless build links for `aarch64-macos` and
`x86_64-macos` (`-DPORT_ZIG_TARGET=x86_64-macos.11.0`), its generated C
the same as Linux's, and `disc_free_check.py --disc` finds nothing in
either Mach-O; with SDL2's headers and an `OpenGL/gl3.h` standing in for
the framework's (Khronos' `glcorearb.h` with its prototypes), every host
and renderer file compiles for `aarch64-macos` with `PORT_HAVE_SDL` and
`PORT_HAVE_GL`. Not checked: Apple's clang running exe_data.py, ld64, the
app, its window, GL context, sound and dialog: CI's job is the first
build on a Mac, and its `--help` and `--version` the first run.

```
cmake -S port -B build/port-macos -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/tools/cross-macos.cmake
cmake --build build/port-macos
```

### Cross builds

`port/tools/cross-<target>.cmake` (`win64`, `aarch64`, `macos`, and
`s390x` and `i386`: "Big-endian and 32-bit hosts" below) build
the port with zig cc (Fuse64's `cross-zig.cmake`; zig is `$ZIG`, the
PATH's, or `~/.local/opt/zig/zig`): static, headless executables
(`aarch64-linux-musl` for arm64 Linux) that wine and qemu-aarch64 run
here. exe_data.py and game_vars.py read the C with the host's clang
(`PORT_AST_CLANG`: zig cc is two words to CMake), as the host's C: the
generated C (`gen/tu`, `gen/exe_fill.c`) is the same for each of these
targets as for Linux x86-64, byte for byte (LP64's layouts are theirs,
and the game's C has none that Windows' 4-byte `long` changes);
`PORT_AST_TARGET` passes a triple where a target's headers are at hand.
No library or pkg-config file of the host's is looked at (libm is in
zig's libc).

**Determinism across hosts** (2026-12-12): mission1's 7800 frames
(`--headless --hash`, `tools/inputs/mission1.<v>.txt`) give the same
picture hashes, every frame, on Linux x86-64 (clang 21), Windows x86-64
(zig, under wine; and the SDL2 build), Linux aarch64 (zig's musl build
under qemu-aarch64, and CI's AppImage build: clang 18 on Ubuntu 22.04
arm64, run in its container under qemu) and the x86-64 AppImage (clang
18, Ubuntu 22.04): us's hash file sha1 `85e914c8...`; eu's `a622d6fb...`
(native, wine and zig's aarch64).  (The hashes now are port/ref/mission1.<v>.txt's, `make port-ref-check`, made with the port's default timing: loads at once.)
CI has no disc, so there its packages only start (`--help`,
`--version`).

### Big-endian and 32-bit hosts

```
make VERSION=us port-hosts-check                    # build/port-s390x, build/port-i386; build/us/port-hosts/
make VERSION=us port-hosts-check PORT_HOSTS=i386
```

builds the port for each of `PORT_HOSTS` with zig cc
(`port/tools/cross-s390x.cmake`: big-endian 64-bit Linux, run under
qemu-s390x; `cross-i386.cmake`: 32-bit x86 Linux, run here), runs it and
this host's port over mission1 headless with the software renderer, and
compares every frame's picture hash, the digest of the game's variables
(`--digest-log`, "References" above) and the sound (`--wav`): they must
be the same files (tools/port_hosts_check.sh).  The s390x run takes about
a minute under qemu.  For s390x exe_data.py and game_vars.py read the C
with zig's own clang and headers (`PORT_AST_ZIG`: cross-zig.cmake writes
`zig-ast-cc`, a wrapper with zig's include paths), since the host's
glibc headers don't parse for it.

It holds, us and eu, mission1's 7800 frames (2026-12-12): s390x and i386
give x86-64's picture hashes, digests and sound (`port/ref/mission1.<v>.txt`).  Big-endian
aarch64 was tried first and dropped: zig's clang vectorises the MDEC's
IDCT table setup into NEON loads that come out wrong there (the tables
were zeros, under qemu-aarch64_be at least).

**The byte order.**  As DozerEncore decided, the game's memory holds every
value in the host's order, at its PlayStation offset: the C reads and
writes its fields as it does on the PlayStation, and data is put in the
host's order where it arrives from the disc, by its type:

- the executable's data (exe_fill, "The executable's data"): each run of
  a variable's scalars is swapped by its width as it is copied (unit 2, 4
  or 8 in gen/exe_fill.c; bytes, padding and pointers aren't), a run of
  bitfields by the word it is in, and data the C doesn't declare that a
  pointer points at the start of by the pointer's type (the pads'
  button tables, 3370's);
- what the game reads from files: `port_le_var(&var)` after a typed read
  (a table exe_data.py generates per variable from its type,
  gen/byteorder.c), `port_le_array(p, n, Type)` for arrays on the heap,
  `port_le16`/`port_le32` for runs of halfwords or words (images, CLUTs,
  scripts' code), and the readers that take a word at a time from a
  stream (28D28's level chunks, 4B16C's forms, 49BA0's blocks) read
  little-endian bytes; all under `TARGET_PC`, no-ops on a little-endian
  host;
- a structure with bitfields that comes from the disc (4B16C's
  `UnkStruct_8005C79C.unk20`) has them declared the other way round on a
  big-endian host, which allocates bitfields from the word's top, so
  that the word's value is the PlayStation's;
- the libraries convert at their edges: libgpu assembles each GPU
  command's words from the primitive's fields by the command's kind
  (colours as bytes, vertices as two halfwords: `prim_words_be`) and
  writes its log little-endian, LoadImage and StoreImage move halfwords,
  ReadTIM converts a TIM in place; libpress writes the MDEC's output as
  halfwords; the GTE stores SXY as two halfwords; libspu's DMA and I/O
  writes take SPU RAM's halfwords from bytes; libsnd converts a VAB's
  header in place; the CD's sectors and XA audio are bytes.

What changed: about 50 lines in 8 of the game's files (`TARGET_PC`
blocks, most a `port_le` call after a read; 3370's pad word built by
value), the edges of libgpu, libpress, libspu, libsnd and the GTE, and
exe_data.py's units and tables (port/host/exefill.c, byteorder.c).

**32-bit.**  The port was LP64 first; i386 needed nothing more than
wasm32 did ("WebAssembly"): the layouts exe_data.py probes are the
host's, and the pointer-sized heap words (game/heap.h's `HEAP_WORDS`,
twice the PlayStation's) are room enough for either.

## Planned

### Renderers

The GL renderer's resource packs keep the fog's and the lighting's CLUT
shades now, and the game draws no texture into VRAM ("Resource packs");
what is left is beyond packs: models, not textures.

### Enhancements

Each on by default with a window, each with its `--no-` option, none of
them changing the simulation, all of them in the GL renderer (the
higher resolution and HD text are written; docs/ROADMAP.md, Phase 6, has
them in full):

- `--interpolate` (`--no-interpolate`): rendering interpolated between
  the simulation's frames up to the display's refresh (written: "Frame
  rate", above);
- `--aspect window` (and `--aspect W:H`): a wider
  picture to the window's shape, the HUD at the edges, full-screen
  pictures pillarboxed (written: "Widescreen", above);
- higher resolution: the renderer at the window's, with multisampling
  (written: `--scale`, `--msaa`, above);
- `--hd-text [FONT]` (`--no-hd-text`): the game's text from an outline
  font fitted to its bitmap fonts' metrics (written, above; the debug
  menus' text too, `--debug-menu`);
- `--hd-hud` (`--no-hd-hud`): the HUD's line art as vectors (written:
  "The HUD's line art", above);
- the PlayStation's artefacts optional: sub-pixel vertices, perspective-
  correct texturing, filtering, true colour, dithering (written: "The
  precise GTE path", above; filtering off by default);
- the 2D art scaled cleanly, `--2d-filter` (written: "The 2D art",
  above; sharp bilinear by default), and resource packs (written:
  `--pack`, "Resource packs", above);
- `--draw-distance N` (written: "Draw distance", above; off by default,
  up to 2.5) and `--skip-intro` (written: "Skipping the logos and the
  introductions", above);
- `--hq-audio` (`--no-hq-audio`): better sound (written: "Better
  sound", above).

## Left to do

- **Sound and movies**: `--drive-timing`'s mechanics, a pause's own time
  and refusal during a seek and the sector buffer's overruns included,
  are DuckStation's model, not measured on a console (with it the boot is
  about 12 frames off the emulator's, whose BIOS and timing are its own;
  by default the port loads at once, as decided).  Decided, as it is:
  LEVELS.XA's 18900 Hz channels follow Mednafen's drop rule, which the
  disc can't tell from the others (every such sector is silence:
  port/xa/README.md).
- **Memory cards**: checked against PCSX-ReARMed's HLE BIOS only (a real
  BIOS's `_card_load` on an unformatted card, the BIOS's FCREAT on a file
  that exists, a 20-character name's NUL); `--card-timing`'s frame a
  vertical blank is the kernel's pace from psx-spx, not measured on a
  console.  The card menu (F8) on a real gamepad's buttons (checked with
  the keyboard).
- **The frames that still differ from the emulator's** (`make
  port-check`): none of us's or eu's over mission1, but for the 599
  pixels of eu's tracers the emulator's GPU plugin draws wrong (Mednafen's
  GPU draws them as the port: `port/tools/emu_exceptions/mission1.eu.txt`).
  The other scripts (above, "Other scripts"): us's and eu's saveload,
  twoplayer, missions and versus pass, with their exception files
  (port/tools/emu_exceptions/: the emulator's GPU plugin's wrong pixels,
  which Mednafen's GPU draws as the port, and twoplayer's `.timing.txt`,
  the second player's terrain light that the vertical blank's interrupt
  changes inside 53F38's loop in the emulator).
- **Determinism**: the game's variables against the emulator's RAM
  (`make port-ram-check`) agree in every script of us's and eu's but for
  the allow list's entries (the looping sounds' voices, libsnd's choice
  by the SPU's envelopes: the emulator's ENVX is dfsound's late one,
  "References" above, so it stays; the level's heap measures, in even
  words on the port).
- **Performance**: in-between images with the CPU throttled 6x come at
  120 Hz in mission1's lighter stretches, not where the game's own frame
  is heavy (14-15 ms at 6x); good enough, as decided (2026-12-13), and not
  cut further.  Planned (docs/ROADMAP.md): the vertices' moves in the
  vertex shader from the two frames' positions, and `--hd-text`'s glyphs
  moved in the kept frame (such a frame is replayed now).

Only the user can check these (they need a console, a machine or a
service this one hasn't):

- the drive's timing (`--drive-timing`) and `--card-timing`'s pace
  against a console, and a real BIOS's card functions (above);
- the CPU's and GPU's share on a real laptop, in-between frames on a
  real display above 60 Hz, the touch controls (one pad or two side by
  side) on a real phone or tablet ("WebAssembly"), the card menu with a
  real gamepad;
- CI's first run of the Windows and macOS jobs (with rollback's
  self-test there), the app on a real Mac, the GL renderer on Windows
  (wine gives no GL context here);
- a match between two networks across the internet, and the page in
  Safari (docs/NETPLAY.md).

Not done, by decision: notarization of the macOS app.
