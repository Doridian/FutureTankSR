# Notices

This project's own code is licensed under the GNU Affero General Public
License, version 3 or later: see [LICENSE](LICENSE).

Some of the port's files (FutureTankSR, a port of Steel Reign: `port/`)
are adapted from the author's earlier ports, and a built port links some
third-party libraries.  Each entry says where they come from and on what
terms they are here.  Nothing of the game's data is in the repository or
in a built port: the player gives the port their own disc (docs/PORT.md,
"The executable's data").  Nothing of Sony's is here either: the Psy-Q
libraries the game calls are written from their documented interfaces
and from what the game's own copies of them do (docs/LIBRARIES.md).

| Component | Where it is | Terms |
| --- | --- | --- |
| Fuse64 (a PC port of Bomberman 64): the host's window, its BMP screenshots and frame hash, the keyboard and controller mapping | adapted in `port/host/video.c` and `port/host/input.c` from `../Fuse64/port/host` | AGPL-3.0, same author |
| DozerEncore (a PC port of Blast Corps) and Fuse64: the port's architecture (one CMake build over the decompilation's C, `TARGET_PC`, the host's options and their names, the planned renderers and enhancements) | `port/`, docs/PORT.md | AGPL-3.0, same author |
| Fuse64's `cdata.py`: laying a structure out as the original does with an i386 compile | the idea, in `port/tools/exe_data.py` | AGPL-3.0, same author |
| DozerEncore's OpenGL renderer (`port/host/gfx_gl.c`): its structure (an OpenGL 3.3 core context from SDL, or SDL's offscreen driver headless; GLSL that is also GLSL ES 3.00; the window's picture with its aspect kept) | the idea and the context code, in `port/gpu/gpu_gl.c`, `port/host/video_gl.c` | AGPL-3.0, same author |
| DozerEncore's widescreen (its docs/PORT.md, "Widescreen" and "The HUD at the sides"): the approach (the game's projection left as it is and drawn past the 4:3 edges, the HUD's primitives marked by the game's C and moved to the edges, everything else pillarboxed) | the idea, in `port/gpu/gl_wide.c`, `port/host/wide.c` | AGPL-3.0, same author |
| SDL2 | the native build links it when `PORT_SDL` is on (the default) | zlib |
| libepoxy | the native build links it when `PORT_GL` is on (the default), for OpenGL's functions | MIT |

## SDL2

Simple DirectMedia Layer, Copyright (C) 1997-2024 Sam Lantinga.  This
software is provided 'as-is', without any express or implied warranty.
Permission is granted to anyone to use it for any purpose, including
commercial applications, and to alter it and redistribute it freely,
subject to the zlib license's restrictions (the origin not
misrepresented, altered versions plainly marked, the notice kept in
source distributions).

## libepoxy

libepoxy, Copyright © 2013-2014 Intel Corporation and its contributors,
under the MIT license: permission is granted, free of charge, to deal in
the software without restriction (to use, copy, modify, merge, publish,
distribute, sublicense and sell copies), provided the copyright notice
and the permission notice are included in all copies or substantial
portions; the software is provided "as is", without warranty of any kind.
