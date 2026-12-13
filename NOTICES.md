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
| Fuse64's rollback (port/host/rollback.c, state.c, fiber_ucontext.c, fiber_asyncify.c): the game on a fiber, snapshots at the frames' boundaries, predicted pads and frames played again, the Asyncify buffer in the snapshot; and its context switch (fiber_ctx.c: x86-64 SysV and Win64, i386, aarch64) | adapted in `port/host/rollback.c` and `port/host/netplay.c`; the switch copied in `port/host/rb_ctx.c` | AGPL-3.0, same author |
| DozerEncore's OpenGL renderer (`port/host/gfx_gl.c`): its structure (an OpenGL 3.3 core context from SDL, or SDL's offscreen driver headless; GLSL that is also GLSL ES 3.00; the window's picture with its aspect kept) | the idea and the context code, in `port/gpu/gpu_gl.c`, `port/host/video_gl.c` | AGPL-3.0, same author |
| DozerEncore's widescreen (its docs/PORT.md, "Widescreen" and "The HUD at the sides"): the approach (the game's projection left as it is and drawn past the 4:3 edges, the HUD's primitives marked by the game's C and moved to the edges, everything else pillarboxed) | the idea, in `port/gpu/gl_wide.c`, `port/host/wide.c` | AGPL-3.0, same author |
| DozerEncore's `--interpolate` (its docs/PORT.md, "Frame rate"): the approach (the game's frames left as they are, pictures between the displayed frame and the next drawn by moving each vertex part of the way, cuts detected and skipped, the simulation's state proved the same) | the idea, in `port/host/interp.c` (the code is the port's own) | AGPL-3.0, same author |
| DozerEncore's `--hd-text` (`port/host/hdtext.c`): an outline font's glyph fitted to a bitmap glyph (its distance field stretched to the glyph's ink box, its outline moved to the same ink area), and `port/tools/embed.cmake` | adapted in `port/gpu/text_fit.c`; `port/tools/embed.cmake` copied | AGPL-3.0, same author |
| DozerEncore's and Fuse64's WebAssembly builds: the Emscripten branch of the CMake build (node or web, `-O2` at the link, Binaryen's one-caller inlining capped, the asyncify list), the page (`port/web/shell.html`: the player's own file kept in IndexedDB, the card in IDBFS, the canvas filling the stage, resize and full screen, the sound resumed on input), and the headless Chromium script (Fuse64's `port/tools/web_audio.mjs`) | adapted in `port/CMakeLists.txt`, `port/web/shell.html`, `port/tools/web_check.mjs` | AGPL-3.0, same author |
| DozerEncore's and Fuse64's resource packs (their docs/PORT.md, "Resource packs"): a zip or a directory with a `pack.yaml` (the zip reader, `pack_zip.c`, and the YAML parser, `pack_yaml.c`, as Fuse64 carries them), PNGs through stb_image, a higher-resolution picture drawn by the GL renderer in place of a texture it recognizes by content, `make_pack.py` making a pack from the player's own copy | `port/host/pack_zip.c` and `port/host/pack_yaml.c` copied; the idea in `port/host/pack.c`, `port/gpu/gl_pack.c`, `port/tools/make_pack.py` (the code is the port's own) | AGPL-3.0, same author |
| Fuse64's page sound (`port/host/audio.c`, after DozerEncore's): the AudioWorklet that plays the game's samples from a ring of its own, posted to it a frame at a time, its queue steered to the device's clock | copied, with a volume after it, in `port/host/audio.c` | AGPL-3.0, same author |
| Fuse64's and DozerEncore's packages: `appimage.py` (linuxdeploy, the AppDir, the checks), `romfind.c` (the file dialogs, the drop window, the kept path), the zig cross toolchains (`cross-zig.cmake` and its targets), the Ubuntu 22.04 Containerfile, `PORT_STATIC`, the Windows (MSYS2 CLANG64) and macOS (SDL2 from source, the app in a dmg, `Info.plist`) jobs of `build.yml`, the release job | adapted in `port/tools/appimage.py`, `port/host/discfind.c`, `port/tools/cross-*.cmake`, `port/tools/ci/linux.Containerfile`, `port/res/Info.plist`, `port/CMakeLists.txt`, `.github/workflows/build.yml` | AGPL-3.0, same author |
| Fuse64's netplay (its docs/NETPLAY.md): the session (inputs exchanged frame by frame over an unreliable link, delay-based lockstep, the peers' digests compared), the WebRTC transport over libdatachannel natively and its binding to the browser's WebRTC on the page, the fix for libnice's detach, the stand-in signaling server speaking matchbox's protocol | `port/net/session.c`, `session.h`, `rtc.c`, `rtc.h`, `json.c`, `json.h`, `nice_detach.c`, `port/net/web/` and `port/tools/signal_server.py` copied (the data channel's label renamed, the host's log function); the CMake option `PORT_NETPLAY` adapted; the match itself (`port/host/netplay.c`) is the port's own | AGPL-3.0, same author |
| The port's icon (`port/res/futuretanksr.png`) | drawn by `port/tools/make_icon.py`, this project's own | AGPL-3.0 |
| stb_truetype 1.26 | `port/third_party/stb/stb_truetype.h` (DozerEncore's copy, with its marked change to the distance field's search) | public domain |
| stb_image 2.30, stb_image_write 1.19 | `port/third_party/stb/stb_image.h` (DozerEncore's copy, unmodified), `port/third_party/stb/stb_image_write.h` (unmodified, from nothings/stb): resource packs' PNGs and zips, `--dump-textures`' PNGs | public domain |
| Rajdhani Bold | `port/fonts/Rajdhani-Bold.ttf` (`--hd-text`'s built-in font, docs/FONTS.md) | SIL Open Font License 1.1 |
| libdatachannel (Paul-Louis Ageneau), with libjuice, usrsctp and plog | the native build's online match's transport (`port/net/rtc.c`), linked when CMake finds it or `PORT_NETPLAY=FETCH` fetches and builds it; nothing of its code in the repository. The page's binding (`port/net/web`, Fuse64's) implements the part of its C API that rtc.c uses over the browser's WebRTC, with its names and meanings (datachannel-wasm, the same author's, MPL-2.0, was its reference; none of its code) | MPL-2.0 (libdatachannel, libjuice), BSD-3-Clause (usrsctp), MIT (plog); see below |
| OpenSSL | libdatachannel's DTLS (as libdatachannel) | Apache-2.0 |
| matchbox (Johan Helsing): its signaling protocol | spoken by `port/net/rtc.c` and `port/tools/signal_server.py`, written from the protocol (no code of matchbox's) | matchbox is MIT or Apache-2.0 |
| SDL2 | the native build links it when `PORT_SDL` is on (the default): statically in the Windows and macOS packages (`PORT_STATIC`), inside the AppImage | zlib |
| libepoxy | the native build links it when `PORT_GL` is on (the default), for OpenGL's functions (not on macOS, whose OpenGL framework has them: `port/gpu/gl_api.h`): statically in the Windows package, inside the AppImage | MIT |
| MinGW-w64 runtime, winpthreads | the Windows package links them statically (its zip's `licenses` has their texts) | ZPL 2.1 and public domain (runtime), MIT (winpthreads) |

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

## libdatachannel

[libdatachannel](https://github.com/paullouisageneau/libdatachannel),
Copyright (c) Paul-Louis Ageneau, and
[libjuice](https://github.com/paullouisageneau/libjuice), the same
author's, are under the Mozilla Public License 2.0:

```
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
```

A build linked with them uses them unmodified; their source is at the
URLs above (the tag a fetched build uses is `PORT_LIBDATACHANNEL_TAG` in
`port/CMakeLists.txt`).  libdatachannel's SCTP is
[usrsctp](https://github.com/sctplab/usrsctp) (BSD-3-Clause, Copyright
(c) the usrsctp authors, the University of Delaware and others: its
LICENSE.md) and its logging [plog](https://github.com/SergiusTheBest/plog)
(MIT, Copyright (c) 2016 Sergey Podobry): their texts are in their
repositories.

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
