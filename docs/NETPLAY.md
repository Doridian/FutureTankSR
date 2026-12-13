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
python3 port/tools/signal_server.py            # (or a matchbox server) ws://127.0.0.1:3536
futuretanksr --netplay host DISC.cue           # prints "netplay: room CODE"
futuretanksr --netplay join CODE DISC.cue      # on the other machine
```

Both players then choose New game, two players, as at one PlayStation.
Player 1 (the host) has the first prototype cursor and controller 1's
place, and player 2 the second.

| Option | |
| --- | --- |
| `--netplay host [CODE]` | host a room, as player 1 (CODE made up if not given: six letters) |
| `--netplay join CODE` | join the host's room, as player 2 |
| `--net-server URL` | the signaling server, `ws://` or `wss://` (default `ws://127.0.0.1:3536`); the room is `URL/futuretanksr-<version>-<CODE>` |
| `--net-delay N` | the input delay, in frames (default 3); both players' must be the same |
| `--net-ice URL` | a STUN or TURN server, repeatable (default `stun:stun.l.google.com:19302`; `none`: host candidates only) |
| `--net-log FILE` | each frame's two pads and digest (`frame pad1 pad2 digest`) |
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
- **The options that change the game.**  `--skip-intro` and the mods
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
- The packets are unreliable (an unordered data channel with no
  retransmits). Each one carries every pad the other peer hasn't
  acknowledged yet, so a lost packet costs nothing but a wait.

With a delay of 3 frames (50 ms at 60 Hz), a round trip under about
50 ms never waits.

There is no rollback.  It would need the game's state saved at a frame's
boundary and frames played again on demand.  But the game's loop owns the
host's stack: VSync is called deep inside the mission loop and the
menus, and the port has no fibers to save that stack with.
gamevars.c's snapshot covers the game's variables, but not where the
game's code is in its loop.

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
  the protocol, the player, the input delay, `--skip-intro`, the version,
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

  Without the transport, `--netplay` says so and stops.
- **On the page**: the browser's own `RTCPeerConnection`, behind the
  same C API (Fuse64's `port/net/web`).  The page's waits are Asyncify's
  turns, as for the frame pacing.
- **Signaling** follows matchbox's protocol: a websocket per room, with
  offers, answers and candidates relayed between the peers.
  `port/tools/signal_server.py` is a stand-in server, enough for a LAN or
  the tests.  A public matchbox server works too.
- **Mixed matches**: a page and a native build can play each other.

The page's "Online match" section has the room code, the server and the
input delay, and Host and Join buttons.  `?room=CODE&server=URL` in the
address fills it in, and the page shows that address for player 2 once
it hosts.  A page served over https needs a `wss://` server.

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
| refusal | a joiner with another `--net-delay`: both refuse the match (exit status 1, the reason in their logs); and a joiner with a mod (the disc's own BG.TIM, from the extract): both refuse it too |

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

- `port/tools/web_check.mjs` joined, with `--args "--netplay join ..."`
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
- **Lockstep**: the game waits for the slower or farther player.  A
  player who leaves leaves a blank pad: their tank stands still, and
  the match goes on.
- **Not tested**: a match across the
  internet (STUN, TURN), Firefox and Safari, Windows and macOS builds
  with the transport.
