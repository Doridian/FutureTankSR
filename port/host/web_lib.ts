// The page's side of port/host/web.c (docs/PORT.md, "WebAssembly"): the
// disc's files from the browser's storage, the browser's turns, the cards'
// sync, the display's rate and the on-screen buttons.  An emcc
// --js-library (addToLibrary), compiled by tsc into the build folder
// (port/CMakeLists.txt); web.c declares these functions extern.  Their
// state is kept on Module (FutureTankModule, port/web/emscripten.d.ts).
addToLibrary({
  /* the page's file `path` (Module.discFiles, from shell.html): its handle
     (from 1) and size, 0 if the page has no such file */
  web_file_open__deps: ['$UTF8ToString'],
  web_file_open__sig: 'ipp',
  web_file_open: function (path: number, size: number): number {
    const name = UTF8ToString(path);
    const files = Module.discFiles || {};
    const key = files[name] ? name : Object.keys(files).find(function (k) {
      return k.toLowerCase() === name.toLowerCase();
    });
    if (!key)
      return 0;
    const handles = Module.discHandles = Module.discHandles || [null];
    handles.push(files[key]);
    HEAPF64[size >> 3] = files[key].size;
    return handles.length - 1;
  },

  /* `n` bytes at `off` of file `h` from the cache of 1 MiB pieces: 1, or 0
     when a piece isn't there */
  web_read_cached__sig: 'iidpi',
  web_read_cached: function (h: number, off: number, buf: number, n: number): number {
    const P = 1 << 20, c = Module.discCache;
    if (!c)
      return 0;
    const end = off + n;
    let dst = buf;
    for (let o = off; o < end;) {
      const k = Math.floor(o / P), piece = c.get(h + ':' + k);
      if (!piece)
        return 0;
      const s = o - k * P, e = Math.min(end - k * P, piece.length);
      if (e <= s)
        return 0;
      HEAPU8.set(piece.subarray(s, e), dst);
      dst += e - s;
      o += e - s;
    }
    return 1;
  },

  /* the pieces that hold `n` bytes at `off` of file `h`, read from its Blob
     into the cache (the oldest pieces dropped past 64 MiB).  Asynchronous:
     Asyncify unwinds the game's loop meanwhile */
  web_read_fetch__async: 'auto',
  web_read_fetch__sig: 'iidi',
  web_read_fetch: async function (h: number, off: number, n: number): Promise<number> {
    const P = 1 << 20, MAX = 64;
    const f = Module.discHandles![h]!;
    const c = Module.discCache = Module.discCache || new Map<string, Uint8Array>();
    for (let k = Math.floor(off / P); k * P < off + n; k++) {
      const key = h + ':' + k;
      if (c.has(key))
        continue;
      try {
        const b = await f.blob.slice(k * P, Math.min((k + 1) * P, f.size)).arrayBuffer();
        c.set(key, new Uint8Array(b));
      } catch (e) {
        console.error('disc: reading', f.name, e);
        return 0;
      }
      while (c.size > MAX)
        c.delete(c.keys().next().value!);
    }
    return 1;
  },

  /* the browser's turn until about `ms` from now: the next animation frame,
     or a timer while the page is hidden (no animation frames then).  The
     game goes on in a task of its own after the frame's callbacks: resumed
     inside one, it would hold the frame (its picture is the canvas as the
     thread gives it back) until its next wait, and draw over the picture
     that was to be shown in it */
  web_wait__async: 'auto',
  web_wait__sig: 'vd',
  web_wait: async function (ms: number): Promise<void> {
    await new Promise<void>(function (r) {
      if (document.hidden)
        setTimeout(r, Math.max(0, ms));
      else
        requestAnimationFrame(function (ts) {
          /* (the spacing of consecutive frames: the display's rate) */
          const d = Module.__rafDt = Module.__rafDt || [];
          if (Module.__rafLast && ts - Module.__rafLast < 40) {
            d.push(ts - Module.__rafLast);
            if (d.length > 120)
              d.shift();
            if (d.length >= 31 && (d.length < 120 || (Module.__rafN = (Module.__rafN ?? 0) + 1) % 8 == 0)) {
              const q = d.slice().sort(function (a, b) { return a - b; });
              Module.__rafHz = Math.round(1000 / q[Math.floor(q.length / 10)]);
            }
          }
          Module.__rafLast = ts;
          r();
        });
    });
    if (!document.hidden)
      await new Promise<void>(function (r) {
        /* (a message, not a timer: no clamp to 4 ms) */
        let c = Module.__turnChan;
        if (!c) {
          c = Module.__turnChan = new MessageChannel();
          c.port1.onmessage = function () {
            const f = Module.__turnNext;
            Module.__turnNext = null;
            if (f)
              f();
          };
        }
        Module.__turnNext = r;
        c.port2.postMessage(0);
      });
  },

  /* the game wrote a memory card: to IndexedDB (shell.html, once the burst
     of writes is over) */
  web_cards_written__sig: 'v',
  web_cards_written: function (): void {
    if (Module.syncSave)
      Module.syncSave();
  },

  /* the display's refresh rate, from the animation frames' spacing (web.c's
     host_web_display_hz), 0 while unknown */
  web_display_hz__sig: 'i',
  web_display_hz: function (): number {
    return (Module.__rafHz ?? 0) | 0;
  },

  /* the page's on-screen buttons held (pad bits, active high), pad 1's or
     pad 2's; and whether they have connected pad 2 */
  web_touch_buttons__sig: 'ii',
  web_touch_buttons: function (pad: number): number {
    return (pad ? Module.touchButtons2 : Module.touchButtons) | 0;
  },
  web_touch_pad2__sig: 'i',
  web_touch_pad2: function (): number {
    return Module.touchPad2 | 0;
  },
});
