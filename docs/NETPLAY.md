# Online matches

FutureTankSR (a port of Steel Reign) plays Steel Reign's two-player game
between two machines: `--netplay host|join CODE` natively, or the page's
"Online match".  Each player runs the whole game, and only the
controllers' buttons cross the network.  Each player sees their own
tank's full view (docs/PORT.md, "Multiplayer").  The design is Fuse64's
(its docs/NETPLAY.md), and so are the session, the transport and the
signaling server (NOTICES.md).  What is particular to this game is
in `port/host/netplay.c`.

```
futuretanksr --netplay host DISC.cue           # prints "netplay: room CODE"
futuretanksr --netplay join CODE DISC.cue      # on the other machine
```

They meet at `netplay.doridian.net` (FoxDen's, which the author's other
ports use too).  For a server of one's own, `python3
port/tools/signal_server.py` or a matchbox server, both give
`--net-server`.

Both players then choose New game, two players, as at one PlayStation.
Player 1 (the host) has the first prototype cursor and controller 1's
place, and player 2 the second.

| Option | |
| --- | --- |
| `--netplay host [CODE]` | host a room, as player 1 (CODE made up if not given: six letters) |
| `--netplay join CODE` | join the host's room, as player 2 |
| `--net-server URL` | the signaling server, `ws://` or `wss://` (default `wss://netplay.doridian.net/futuretanksr`); the room is `URL/futuretanksr-<version>-<CODE>` |
| `--net-delay N` | the input delay, in frames (default 3); both players' must be the same |
| `--net-ice URL` | a STUN or TURN server, repeatable (default `stun:netplay.doridian.net:3478`; `none`: host candidates only); a TURN server is `turn:USER:PASS@HOST:PORT` (or `turns:`) |
| `--net-relay` | only relayed candidates, through the TURN server given with `--net-ice` (neither player's address is given to the other) |
| `--net-log FILE` | each frame's two pads and digest (`frame pad1 pad2 digest analog1 analog2`: the buttons in hex, then each pad's kind and sticks as `KKRRYYLLYY`, `0080808080` a digital pad) |
| `--net-rtc-log` | libdatachannel's own log |
| `--pads FILE` | no match: both pads replayed from a match's `--net-log` |
| `--view N` / `--view split` | a match shows the local player's view by default; `split` shows the game's split screen |

## Deterministic

The port's simulation is the same on every machine given the same pads
(docs/PORT.md, "Determinism": `make port-determinism`, `--state-log`).
A match also needs what each instance reads from outside the pads to be
the same:

- **The clock.**  The game counts vertical blanks (VSync).  The port's
  vertical blanks are its own, at 60 a second (us) or 50 (eu), and the
  CD drive's timing is reckoned on the same clock (docs/PORT.md, "Sound
  and movies": the seek times and the CD audio on the drive's clock).
  None of it reads the host's time, so a paced window, a headless run
  and the page all play the same frames.
- **The sound.**  The sound doesn't change the simulation: the page,
  with its sound on, played 3000 frames against a native peer started
  with `--no-sound` without a desync.
- **The memory cards.**  A match plays with blank cards on both sides
  (the page leaves its card out).  The hello compares the cards' digest
  anyway.
- **The options that change the game.**  `--skip-intro`, `--drive-timing`
  (the CD drive's seeks and reads in the console's time, off by default:
  when a load ends moves the frames) and the mods
  (`--mod`: docs/PORT.md, "Mods"; the page's too) do, and the hello
  compares them (the mods' digest: each replaced file's path, size and
  bytes; 0 without mods, as an older hello's spare bytes).  The views, renderers, `--draw-distance` and
  enhancements don't change the simulation (each one's docs/PORT.md
  section has its proof).
- **The random numbers** are rand() from the game's seed, the same on
  both sides.

## The session

Delay-based lockstep (Fuse64's `port/net/session.c`):

- At the end of each vertical blank (`host_input_poll`, before the game
  reads its pads), the local pad goes into the session for the frame
  `--net-delay` frames ahead.
- The frame starts once both players' pads for it are in.  Pad 1 is the
  host's and pad 2 the joiner's, on both instances.
- A pad is its buttons, its kind (the digital pad, the DualShock's
  analog mode or the analog joystick: input.c's `--analog`, a
  controller, a script's sticks) and its four sticks, so a player's
  DualShock is analog for both instances (the protocol's version 2).
- The packets are unreliable (an unordered data channel with no
  retransmits). Each one carries every pad the other peer hasn't
  acknowledged yet, so a lost packet costs nothing but a wait.

With a delay of 3 frames (50 ms at 60 Hz), a round trip under about
50 ms never waits.

That is lockstep, the default.  Rollback is the other way to play
("Rollback" below), in a build with `-DPORT_ROLLBACK=ON` (CI's packages
and the page are), natively and on the page ("Rollback (frames)" in its
form).

## Rollback

`--net-rollback W` (1 to 16 frames; 0 is lockstep) plays a frame as soon
as it is due even when the other player's pad for it hasn't come: that
pad is predicted (the last one known, `ns_predict`), up to W frames past
the last frame whose pads are all in.  Past that the frame waits, as in
lockstep.  When the real pads come and one differs from the prediction,
the state before that frame is put back and the frames from there to the
present are played again with the pads now known, inside one host frame,
not shown and not heard.  The model is Fuse64's (its docs/NETPLAY.md and
port/host/rollback.c), after GGPO.

**The game on a fiber.**  The game's loop owns the stack it runs on: its
VSync() is the frame, deep inside the mission loop and the menus, and
never returns to the host.  In a `PORT_ROLLBACK` build main.c runs the
game's main on a fiber of its own (a 32 MB stack; 8 MB in WebAssembly),
and each vertical blank switches back to the host's loop before
anything of it (port/host/rollback.c).  The switch is ucontext on Linux;
on Windows and macOS a switch of the port's own (`port/host/rb_ctx.c`,
Fuse64's `fiber_ctx.c`: the callee-saved registers pushed on the stack,
the stack pointer kept in a variable, Windows' stack bounds in its TEB
switched too), since a Windows fiber's registers are in a block of the
system's that a snapshot can't put back, and macOS has deprecated
ucontext; in WebAssembly Emscripten's fibers on Asyncify.  There,
between two frames, the game is suspended, and its whole state is:

- the game's variables, the scratchpad and the GTE (gamevars.c's, as the
  draw distance's pass takes them);
- the libraries' variables (port/psyq, port/gte, libgpu.c, port/spu,
  port/mdec, port/xa), which the build puts in sections of their own
  (`sr_ldata`, `sr_lbss`: port/include/lib_sections.h), and what they
  allocate, which comes from an arena of theirs
  (port/psyq/lib_heap.c), taken as far as it is used;
- the SPU (a struct on the heap whose pointers are set once);
- the host's few the next frames read: the vertical blanks so far,
  audio.c's fraction of a sample, state.c's digests of the frame's rand()
  calls;
- the fiber's context and its stack from where it was suspended to its
  top: the game's and the libraries' locals, VSync's callers; in
  WebAssembly also its Asyncify buffer as far as it is filled (the wasm
  frames' locals, which aren't in linear memory).

The libraries' sections are found by the object format: ELF's and
WebAssembly's linkers give `__start_` and `__stop_` symbols, Mach-O's
`section$start$` and `section$end$`, and COFF's linkers sort a
section's parts named `sr_lbss$a`, `$m` and `$z` and merge them, so the
variables go in the `$m` parts, between markers of rollback.c's.
clang's WebAssembly backend ignores `#pragma clang section`, so in that
build `port/tools/wasm_sections.py`, the libraries' compiler launcher,
has the compiler write LLVM's IR, gives each variable the pragma marked
its section explicitly (zero ones the bss's, as ELF's backend chooses),
and compiles the IR to the object.  What a library allocates for the
host rather than the game (the output's resampler, `--hq-audio` at
the device's rate, whose history moves only in frames that are heard)
comes from the system's heap, not the arena.

**On the page** a wait for the browser (the next animation frame, a
piece of the disc's file) unwinds the stack to the browser's event loop
and rewinds it after; Emscripten does that only from the loop's own
context, not a fiber's (the rewind starts again from the export that
was running).  So the game's two waits go to the loop
(`host_rb_on_loop`, web.c): the fiber switches to the loop with the
call, the loop makes it and switches back.
Not in it: what is only drawn or heard (the renderers, VRAM, the sound
played), the input sources, the files written.  The game uploads to
VRAM and draws into it but never reads it back, so a frame played again
draws the same into it.  A snapshot is about 4.6 MB plus the stack's
used part, and one is kept for each frame of the window.

**The match.**  At each frame's boundary (netplay.c's `net_boundary`) the
host takes the state's digest, checks the pads that have come against
those each frame was played with, rolls back at the first that differs,
and keeps the state before the next frame.  Only confirmed frames (every
pad real and checked) are digested into the session and written to
`--net-log`: the log and the digests are lockstep's, whichever way each
peer plays, so a rollback peer can play a lockstep one.  The run's last
frame waits for every pad, so both logs end alike.  The sound of a frame
is heard when it is first played: a frame played again isn't heard
twice, so a misprediction costs a few frames of sound that the real pads
would have made a little different.

**`--rollback-selftest`** checks a build without the disc (CI runs it on
every package): a "game" with ten doubles and a hash live across its
yields runs on the fiber, its stack and context are taken after 40
steps, 40 more run, the stack below the snapshot is scribbled over, the
snapshot is put back and the 40 steps played again, which must give the
same values; and one of the libraries' variables must be inside their
section.

**`--rollback-check D`** proves the snapshots whole without the network:
after every frame from the D-th, the state D frames back is restored and
the D frames are played again, each one's state compared with the first
time's (every byte of the parts above but the stack); the first that
differs stops the run with its part and offset.  Frames played again
write nothing, so `--hash` and `--state-log` must be the same files as a
run without it.

**Tested** (2026-12-12, us, x86-64; `make port-rollback-check` is the
first):

- mission1's 7800 frames with `--rollback-check 8`: 7791 rollbacks,
  62328 frames played again, each the same as the first time; `--hash`
  and `--state-log` (the PORT_STATE_SECTIONS build, `setarch -R`) the
  same files as without.
- net_check.py with `--net-rollback 8` on both peers (6000 frames,
  unpaced, so the faster peer keeps running ahead): 59-68 rollbacks a
  peer, up to 9 frames deep, the two `--net-log`s the same, and in the
  state build the two players' `--state-log`s and the split screen's
  replaying the pads the same; the desync and the refusal checks as in
  lockstep.  A rollback host against a lockstep joiner: the logs the
  same.
- A snapshot copies about 4.6 MB a frame: the 6000-frame match took 16
  s against lockstep's 4, headless and unpaced (on a machine shared with
  other builds).  A paced match's cost a frame wasn't measured: copying
  4.6 MB should take some 0.3-0.5 ms of the 16.7.

Tested again on 2026-12-13 (us) with the switches and formats of the
other systems:

- `make port-rollback-check`, and the same with `-DPORT_RB_CTX` (the
  port's own switch on Linux): 7800 frames, each played again 4 times,
  `--hash` and `--state-log` the same files as without.
- WebAssembly under node (`emcmake cmake ... -DPORT_ROLLBACK=ON`: the
  game on Emscripten's fibers): mission1's 7800 frames with
  `--rollback-check 4`, 31180 frames played again, each the same, and
  `--hash` the native build's file.
- Windows (the zig build, `port/tools/cross-win64.cmake`, under wine):
  the same 7800 frames with `--rollback-check 4`, each the same and
  `--hash` the native build's (the Win64 switch, COFF's sections).
- macOS (the zig build for arm64): links, the libraries' sections where
  they should be (zerofill, `section$start$`); it can't run here, so CI's
  macOS job runs `--rollback-selftest`.
- `--rollback-selftest` passes with ucontext, the port's own switch on
  Linux and Windows, and Emscripten's fibers under node.
- The page (headless Chromium, SwiftShader, `--args "--rollback-check
  4"`): 8428 frames of mission1's script, each played again 4 times and
  the same as the first time, the pictures the page's own without it.
  This found the output's resampler in the libraries' arena (above).
- A match between the page (joining, `--set netrollback=8`) and a native
  peer hosting with `--net-rollback 8`, both paced, 3000 frames: 2999
  digests compared without a desync, the native peer 110 rollbacks and
  990 frames played again, up to 9 deep.

## Desyncs

- **The digest.**  Each frame has a digest of the state the two
  instances must share (`host_state_net_digest` in state.c, plus
  `frame_digest` in netplay.c): the frame's rand() calls and their
  results, the GTE's registers, and both tanks (position, angles,
  armour, shields, state) and the match's counters.  It is written as
  little-endian bytes and holds no pointers, so it is the same on every
  host: 64-bit or 32-bit, x86-64 or wasm32.
- **The check.**  The session sends each digest with the pads and
  compares the other player's digests as they arrive.  On a difference,
  both players log `netplay: DESYNC: frame N's digest differs`, and a
  headless run stops with exit status 4.  A window plays on.
- **The hello.**  Before the match, the two peers exchange a hello:
  the protocol, the player, the input delay, `--skip-intro`, `--drive-timing`, the version,
  and a digest of the disc's executable, of both memory cards and of the
  mods.  A
  peer that differs in any of these, or a second host, is refused: both
  log the reason and exit with status 1.

## The transport

- **Natively**: WebRTC data channels through libdatachannel (with
  libnice, or libjuice when fetched).  CMake's option is `PORT_NETPLAY`:
  - `AUTO` (the default): linked if CMake finds libdatachannel.
  - `ON`: required.
  - `FETCH`: fetched and built at `PORT_LIBDATACHANNEL_TAG`.
  - `OFF`: none.

  Without the transport, `--netplay` says so and stops.  `--version`
  says whether a build has it, and `--net-selftest` checks it without
  the network: two peer connections in the process, a data channel, a
  message each way.
- **The packages** (CI's AppImages, Windows .exe and macOS app) are
  built with `PORT_NETPLAY=FETCH`, OpenSSL and the C++ runtime linked
  statically, the licenses carried (docs/PORT.md, "Packages").
- **On the page**: the browser's own `RTCPeerConnection`, behind the
  same C API (Fuse64's `port/net/web`).  The page's waits are Asyncify's
  turns, as for the frame pacing.
- **Signaling** follows matchbox's protocol: a websocket per room, with
  offers, answers and candidates relayed between the peers.
  `port/tools/signal_server.py` is a stand-in server, enough for a LAN or
  the tests.  A public matchbox server works too.
- **Mixed matches**: a page and a native build can play each other.

The page's "Online match" section has the room code, the server and the
input delay, the STUN/TURN servers (space-separated, as `--net-ice`;
empty is the default STUN server) and "Only through TURN" (`--net-relay`),
and Host and Join buttons.  `?room=CODE&server=URL&ice=...&relay=1` in
the address fills it in, and the page shows that address for player 2
once it hosts.  A page served over https needs a `wss://` server.

## Internet play

Each peer gathers its candidates (ICE): its own addresses ("host"), the
address a STUN server sees it at ("srflx", the router's outside address),
and with a TURN server an address on that server that relays its packets
("relay").  The peers try the pairs and keep the first that works.

- **STUN by default**: `stun:netplay.doridian.net:3478`,
  unless `--net-ice` names others (each given replaces the default; `none`
  leaves only the host's own addresses, for a LAN).  Two players behind
  ordinary home routers (endpoint-independent mapping) connect directly
  this way.
- **TURN** for what STUN can't cross (symmetric NATs, carrier-grade NAT,
  firewalls that only let a relay through): `--net-ice
  turn:USER:PASS@HOST:PORT`, alongside the STUN server or alone.  The
  port has no TURN server of its own on the internet: a player runs one
  (coturn, eturnal, or libjuice's) or uses a service's.  The log names
  each ICE server, a TURN server's password left out.
- **`--net-relay`**: only relayed candidates are given to the other peer,
  so neither learns the other's address (the browser's
  `iceTransportPolicy: "relay"`, libdatachannel's
  `RTC_TRANSPORT_POLICY_RELAY`).  Without a TURN server it stops.
- `port/tools/turn_server.c` (`futuretanksr_turn`, built on request in a
  `PORT_NETPLAY=FETCH` build: `cmake --build BUILD --target
  futuretanksr_turn`) is libjuice's own STUN and TURN server, for trying
  these here; not for the internet.

**Tested** (2026-12-12, us, x86-64; libdatachannel 0.24.1 fetched, with
libjuice; Firefox 151 from Playwright):

- Native against native with the default STUN server: each peer gathered
  its host candidates and one server-reflexive candidate from Google's
  server, and the 900-frame match's two `--net-log`s were the same.
- Native against native relayed only through `futuretanksr_turn` on
  127.0.0.1 (`make port-net-check PORT_NET_TURN=...`'s "through TURN
  only"): each peer gave the other relayed candidates only, and the
  1500-frame match's two `--net-log`s were the same.
- The page in Firefox (`web_check.mts --browser firefox`, the software
  renderer: headless Firefox has no WebGL here) joining a native host:
  1500 frames, every digest compared, no desync, with the default STUN
  server, and again relayed only on both sides through
  `futuretanksr_turn` on the machine's LAN address (Firefox leaves out
  loopback addresses, so a TURN server on 127.0.0.1 can't be reached
  from it).

**Not tested**: two machines on different networks across the
internet (only one machine here: the STUN server's answer was real,
but both peers were behind the same NAT), a public TURN service, and
Safari: Playwright's WebKit (WPE) can't open an EGL display on this
machine, and WebKit on Linux isn't Safari anyway.  Safari has had
`RTCPeerConnection` and data channels since 11, and the page uses
nothing beyond them.

## The checks

`make VERSION=us port-net-check` (or `VERSION=eu`) runs `port/tools/net_check.py`.  It
builds the port with the transport (`build/port-net`, plus
`build/port-net-state` with `PORT_STATE_SECTIONS`). `PORT_NET_CMAKE_FLAGS`
tells CMake where libdatachannel is, e.g. `-DCMAKE_PREFIX_PATH=...` or
`-DPORT_NETPLAY=FETCH`.  The check runs, over 127.0.0.1 through
signal_server.py:

| Check | What must hold |
| --- | --- |
| match | the host plays `tools/inputs/versus.<v>.txt` and the joiner `versus2.<v>.txt`, 3000 frames, headless and unpaced, each showing its own view: both exit 0 without a desync, and the two `--net-log`s are the same file |
| match, state | the same match with the state build under `setarch -R`: both players' `--state-log`s and the split screen's (a third run replaying the match's pads with `--pads`) are the same, line for line |
| desync | `PORT_NET_TEST_DESYNC=400` on the host makes its digest of frame 400 wrong: both peers report frame 400 and stop (exit status 4) |
| refusal | a joiner with another `--net-delay`: both refuse the match (exit status 1, the reason in their logs); a joiner with `--drive-timing`; and a joiner with a mod (the disc's own BG.TIM, from the extract): both refuse it too |
| through TURN only | with `PORT_NET_TURN=BUILD/futuretanksr_turn`: a 1500-frame match with `--net-relay` through it on 127.0.0.1; each peer gives the other relayed candidates only, and the two `--net-log`s are the same |

Run on 2026-12-12 (us, x86-64, libdatachannel 0.25.0 with libnice):

- Every check passed.
- The 3000-frame match took 4 s, with each peer waiting 0.2 s in all.
- 2999 digests were compared on each side.
- A 6000-frame match with screenshots had identical logs.
- eu (`make VERSION=eu port-net-check`, versus.eu.txt and versus2.eu.txt):
  every check passed, 2999 digests compared on each side, each peer
  waiting 0.1-0.2 s.

Pictures of each player's own view are in the main checkout's
`scratch/mp/` (not in git).

**The page.**  The page and a native build were played against each
other in headless Chromium:

- `port/tools/web_check.mts` joined, with `--args "--netplay join ..."`
  and then through the form (`--play netjoin --set
  netroom=...,netserver=...`).
- The native peer hosted, with `--net-log`.
- Over 3000 and 1500 frames, the native peer compared every frame's
  digest with the page's and found no desync.
- The page ran at its own pace (60 frames a second, the software
  renderer on SwiftShader), and the native peer waited for it.

## Limits

- **Two players only**, as the game has.  No spectators, and no
  lobby beyond the room's code.
- **Lockstep by default**: the game waits for the slower or farther
  player.  Rollback (`--net-rollback`, the page's "Rollback (frames)") is
  in `-DPORT_ROLLBACK=ON` builds, which CI's packages and the page are;
  the macOS build's switch has run only in CI's self-test.  Neither side
  slows down for the other (GGPO's time sync): a peer that runs ahead
  predicts until the window is full, then waits.  A player who leaves leaves a
  blank pad: their tank stands still, and the match goes on.
- **Not tested**: a match between two
  networks across the internet, Safari ("Internet play"), Windows and
  macOS builds with the transport on their own systems (CI runs their
  `--net-selftest`).
