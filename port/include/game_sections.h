/* FutureTankSR: in a build with -DPORT_STATE_SECTIONS=ON, included before
   every file of the game (port/CMakeLists.txt, after gen/port_aliases.h).
   The game's variables go in sections of their own, sr_data (with a value)
   and sr_bss (zeros), so that the host can take the game's whole state
   between frames (port/host/state.c, --state-log: a digest of every
   variable of the game's, each frame), and nothing of the host's or the
   libraries' is in it.  Not in the default build: the variables' layout
   is then another, and a read out of bounds of the game's (docs/PORT.md,
   "Widescreen") finds other neighbours. */
#pragma clang section data = "sr_data" bss = "sr_bss"
