FutureTankSR
============

FutureTankSR is a PC port of Steel Reign (Chantemar Creations / Sony,
PlayStation, 1997), built from the game's decompilation:
https://github.com/Doridian/FutureTankSR

None of the game is in this package. You need your own copy of the disc,
as an image: the .cue sheet and its .bin files, as a Redump dump has them
(unzip a Redump .zip first). Each package plays one version of the game,
the one in its name:

  us  Steel Reign (USA), SCUS-94902
  eu  Steel Reign (Europe), SCES-01023

Starting it
-----------

Start futuretanksr (futuretanksr.exe on Windows, the app on macOS, the
AppImage on Linux). The first time, it asks for the disc: choose the
.cue file (or drop it on the window it opens where there is no file
dialog). It remembers the disc for next time; if the disc moves, it asks
again. A disc of the other version, or another game's, is refused.

From a terminal, the disc can be given on the command line instead, with
the port's options:

  futuretanksr "Steel Reign (USA).cue"
  futuretanksr --help

Controls: the arrow keys, X or Space (cross), C (circle), Z (square),
S (triangle), Q W A D (L1 R1 L2 R2), Return (start), Right Shift or
Backspace (select), and game controllers.

The memory card
---------------

Saves go to a memory card image, card1.mcd, in the player's data
directory (the format emulators use, so it can be copied to and from
one):

  Windows  %APPDATA%\FutureTankSR
  macOS    ~/Library/Application Support/FutureTankSR
  Linux    ~/.local/share/futuretanksr

The remembered disc is there too (disc-path.us.txt, disc-path.eu.txt).

macOS: the app is signed ad hoc, not notarized; the first time, open it
with right-click, Open (or allow it in System Settings, Privacy &
Security).

Licenses
--------

FutureTankSR is free software under the GNU Affero General Public
License, version 3 or later (LICENSE). NOTICES.md lists what it is
adapted from and the libraries it links (SDL2, libepoxy) and their terms;
their own license texts are beside it.
