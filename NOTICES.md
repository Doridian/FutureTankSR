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
| DozerEncore's `--interpolate` (its docs/PORT.md, "Frame rate"): the approach (the game's frames left as they are, pictures between the displayed frame and the next drawn by moving each vertex part of the way, cuts detected and skipped, the simulation's state proved the same) | the idea, in `port/host/interp.c` (the code is the port's own) | AGPL-3.0, same author |
| DozerEncore's `--hd-text` (`port/host/hdtext.c`): an outline font's glyph fitted to a bitmap glyph (its distance field stretched to the glyph's ink box, its outline moved to the same ink area), and `port/tools/embed.cmake` | adapted in `port/gpu/text_fit.c`; `port/tools/embed.cmake` copied | AGPL-3.0, same author |
| DozerEncore's and Fuse64's WebAssembly builds: the Emscripten branch of the CMake build (node or web, `-O2` at the link, Binaryen's one-caller inlining capped, the asyncify list), the page (`port/web/shell.html`: the player's own file kept in IndexedDB, the card in IDBFS, the canvas filling the stage, resize and full screen, the sound resumed on input), and the headless Chromium script (Fuse64's `port/tools/web_audio.mjs`) | adapted in `port/CMakeLists.txt`, `port/web/shell.html`, `port/tools/web_check.mjs` | AGPL-3.0, same author |
| DozerEncore's and Fuse64's resource packs (their docs/PORT.md, "Resource packs"): a zip or a directory with a `pack.yaml` (the zip reader, `pack_zip.c`, and the YAML parser, `pack_yaml.c`, as Fuse64 carries them), PNGs through stb_image, a higher-resolution picture drawn by the GL renderer in place of a texture it recognizes by content, `make_pack.py` making a pack from the player's own copy | `port/host/pack_zip.c` and `port/host/pack_yaml.c` copied; the idea in `port/host/pack.c`, `port/gpu/gl_pack.c`, `port/tools/make_pack.py` (the code is the port's own) | AGPL-3.0, same author |
| stb_truetype 1.26 | `port/third_party/stb/stb_truetype.h` (DozerEncore's copy, with its marked change to the distance field's search) | public domain |
| stb_image 2.30, stb_image_write 1.19 | `port/third_party/stb/stb_image.h` (DozerEncore's copy, unmodified), `port/third_party/stb/stb_image_write.h` (unmodified, from nothings/stb): resource packs' PNGs and zips, `--dump-textures`' PNGs | public domain |
| Rajdhani Bold | `port/fonts/Rajdhani-Bold.ttf` (`--hd-text`'s built-in font, docs/FONTS.md) | SIL Open Font License 1.1 |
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

## stb_truetype

`port/third_party/stb/stb_truetype.h` is Sean Barrett's stb_truetype,
v1.26, as DozerEncore carries it (one change, marked "Blast Corps port",
to where the signed distance field's search starts: the same bytes,
faster).  It is public domain (its header says so; it also offers the MIT
license as an alternative).

## stb_image and stb_image_write

`port/third_party/stb/stb_image.h` (v2.30, DozerEncore's copy) and
`port/third_party/stb/stb_image_write.h` (v1.19, from
<https://github.com/nothings/stb>) are Sean Barrett's, unmodified.  Both
are public domain (their headers say so; they also offer the MIT license
as an alternative).

## Rajdhani

`port/fonts/Rajdhani-Bold.ttf`, unmodified, from google/fonts
(`ofl/rajdhani`):

```
Copyright (c) 2014, Indian Type Foundry (info@indiantypefoundry.com).
```

It is licensed under the SIL Open Font License, version 1.1; the full
text is `port/fonts/OFL.txt`.  It has no Reserved Font Name.  The port
embeds the whole file in its executable; a binary release carries
`OFL.txt` with it.
