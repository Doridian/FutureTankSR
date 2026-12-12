/* FutureTankSR: included before every file of the game (port/CMakeLists.txt,
   with gen/port_aliases.h).  The game's variables go in sections of their
   own, sr_data (with a value) and sr_bss (zeros), so that the host can take
   the game's whole state between frames (port/host/state.c, --state-log:
   a digest of every variable of the game's, each frame), and nothing of
   the host's or the libraries' is in it. */
#pragma clang section data = "sr_data" bss = "sr_bss"
