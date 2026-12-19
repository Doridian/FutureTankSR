/* FutureTankSR: the WebAssembly build's host (docs/PORT.md, "WebAssembly").

   Under node (PORT_WASM_TARGET=node) there is nothing here: the files are
   node's (NODERAWFS) and nothing waits.  In the page (PORT_WASM_WEB,
   port/web/shell.html):

   - the disc's .bin files are the ones the player gave, kept in the
     browser's storage (IndexedDB) as Blobs, never copied whole into memory:
     disc.c opens them by name (host_web_file_open) and reads sectors from a
     cache of 1 MiB pieces, a piece the cache doesn't hold read from the Blob
     (asynchronously: Asyncify unwinds the game's loop meanwhile);
   - the frame's wait (main.c's pace) is the browser's turn: the next
     animation frame while the next vertical blank is more than a third of
     a display frame away, so the picture is shown on the display's beat;
   - the memory cards are files in IDBFS (/save), synced to IndexedDB after
     the game writes one (cards.c's port_card_flush);
   - the page's on-screen buttons (touch) are pad 1's or pad 2's too
     (input.c), and the page's card buttons are the window's card menu's
     (cards.c's host_card_toggle);
   - the sound is audio.c's AudioWorklet. */
#include "host.h"

#ifdef PORT_WASM_WEB
#include <emscripten.h>
#include <time.h>

/* the page's file `path` (Module.discFiles, from shell.html): its handle
   (from 1) and size, 0 if the page has no such file */
EM_JS(int, web_file_open, (const char *path, double *size), {
    var name = UTF8ToString(path);
    var files = Module.discFiles || {};
    var key = files[name] ? name : Object.keys(files).find(function (k) {
        return k.toLowerCase() === name.toLowerCase();
    });
    if (!key)
        return 0;
    Module.discHandles = Module.discHandles || [null];
    Module.discHandles.push(files[key]);
    HEAPF64[size >> 3] = files[key].size;
    return Module.discHandles.length - 1;
});

/* `n` bytes at `off` of file `h` from the cache of 1 MiB pieces: 1, or 0
   when a piece isn't there */
EM_JS(int, web_read_cached, (int h, double off, void *buf, int n), {
    var P = 1 << 20, c = Module.discCache;
    if (!c)
        return 0;
    var end = off + n, dst = buf;
    for (var o = off; o < end;) {
        var k = Math.floor(o / P), piece = c.get(h + ':' + k);
        if (!piece)
            return 0;
        var s = o - k * P, e = Math.min(end - k * P, piece.length);
        if (e <= s)
            return 0;
        HEAPU8.set(piece.subarray(s, e), dst);
        dst += e - s;
        o += e - s;
    }
    return 1;
});

/* the pieces that hold `n` bytes at `off` of file `h`, read from its Blob
   into the cache (the oldest pieces dropped past 64 MiB) */
EM_ASYNC_JS(int, web_read_fetch, (int h, double off, int n), {
    var P = 1 << 20, MAX = 64;
    var f = Module.discHandles[h];
    if (!Module.discCache)
        Module.discCache = new Map();
    var c = Module.discCache;
    for (var k = Math.floor(off / P); k * P < off + n; k++) {
        var key = h + ':' + k;
        if (c.has(key))
            continue;
        try {
            var b = await f.blob.slice(k * P, Math.min((k + 1) * P, f.size)).arrayBuffer();
            c.set(key, new Uint8Array(b));
        } catch (e) {
            console.error('disc: reading', f.name, e);
            return 0;
        }
        while (c.size > MAX)
            c.delete(c.keys().next().value);
    }
    return 1;
});

/* the browser's turn until about `ms` from now: the next animation frame,
   or a timer while the page is hidden (no animation frames then).  The
   game goes on in a task of its own after the frame's callbacks: resumed
   inside one, it would hold the frame (its picture is the canvas as the
   thread gives it back) until its next wait, and draw over the picture
   that was to be shown in it */
EM_ASYNC_JS(void, web_wait, (double ms), {
    await new Promise(function (r) {
        if (document.hidden)
            setTimeout(r, Math.max(0, ms));
        else
            requestAnimationFrame(function (ts) {
                /* (the spacing of consecutive frames: the display's rate) */
                var d = Module.__rafDt = Module.__rafDt || [];
                if (Module.__rafLast && ts - Module.__rafLast < 40) {
                    d.push(ts - Module.__rafLast);
                    if (d.length > 120)
                        d.shift();
                    if (d.length >= 31 && (d.length < 120 || (Module.__rafN = (Module.__rafN | 0) + 1) % 8 == 0)) {
                        var q = d.slice().sort(function (a, b) { return a - b; });
                        Module.__rafHz = Math.round(1000 / q[Math.floor(q.length / 10)]);
                    }
                }
                Module.__rafLast = ts;
                r();
            });
    });
    if (!document.hidden)
        await new Promise(function (r) {
            /* (a message, not a timer: no clamp to 4 ms) */
            var c = Module.__turnChan;
            if (!c) {
                c = Module.__turnChan = new MessageChannel();
                c.port1.onmessage = function () {
                    var f = Module.__turnNext;
                    Module.__turnNext = null;
                    if (f)
                        f();
                };
            }
            Module.__turnNext = r;
            c.port2.postMessage(0);
        });
});

/* the game wrote a memory card: to IndexedDB (shell.html, once the burst
   of writes is over) */
EM_JS(void, web_cards_written, (void), {
    if (Module.syncSave)
        Module.syncSave();
});

int host_web_file_open(const char *path, double *size) {
    return web_file_open(path, size);
}

/* the waits on the host's loop: in rollback's build the game runs on a
   fiber, and Emscripten unwinds to the browser only from the loop's
   context (rollback.c's host_rb_on_loop; a plain call otherwise) */
typedef struct {
    int h, n, ok;
    double off;
} WebFetch;

static void fetch_on_loop(void *p) {
    WebFetch *f = p;

    f->ok = web_read_fetch(f->h, f->off, f->n);
}

static void wait_on_loop(void *p) {
    web_wait(*(double *) p);
}

static void web_wait_loop(double ms) {
    host_rb_on_loop(wait_on_loop, &ms);
}

int host_web_file_read(int h, long off, void *buf, int n) {
    WebFetch f = { h, n, 0, (double) off };

    if (web_read_cached(h, (double) off, buf, n)) {
        return 1;
    }
    host_rb_on_loop(fetch_on_loop, &f);
    return f.ok && web_read_cached(h, (double) off, buf, n);
}

static double now_s(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* main.c's pace: until the next vertical blank at `next` (its clock), the
   browser's turns; a frame behind, a turn at least every 50 ms anyway, so a
   slow machine doesn't hold the page */
static double waited; /* the time in the browser's turns, s */

/* one of the browser's turns while the next vertical blank (`next`) is more
   than 5 ms away: 1, and main.c may draw an in-between image (--interpolate)
   before the next; else 0, after a turn anyway if the last was 50 ms ago */
static double last_turn; /* when the last turn came (a display refresh) */

int host_web_turn(double next) {
    double t = now_s(), t0 = t;
    int more = 0;

    if (t < next - 0.005) {
        web_wait_loop((next - t) * 1000);
        last_turn = t = now_s();
        more = 1;
    } else if (t - last_turn > 0.05) {
        web_wait_loop(0);
        last_turn = t = now_s();
    }
    waited += t - t0;
    return more;
}

/* one of the browser's turns, now: the picture drawn since the last is
   shown at the next display refresh (main.c's in-between images in the
   game's frame, "Frame rate") */
void host_web_turn_once(void) {
    double t0 = now_s();

    web_wait_loop(0);
    last_turn = now_s();
    waited += last_turn - t0;
}

/* when the last of the browser's turns came, on main.c's clock */
double host_web_turn_time(void) {
    return last_turn;
}

/* the display's refresh rate, from the animation frames' spacing (SDL
   can't tell in a browser), 0 while unknown: the tenth percentile of the
   last 120, not the median, since a busy thread misses refreshes (the
   spacing then a multiple of the refresh) and a median would take a 120 Hz
   display for 60 Hz when the game is slow, turning the in-between images
   off just when the turns inside the frame keep two refreshes a frame */
EM_JS(int, web_display_hz, (void), {
    return Module.__rafHz | 0;
});

int host_web_display_hz(void) {
    return web_display_hz();
}

/* for the page's scripts (port/tools/web_check.mts): the vertical blanks
   so far, and the time the game's thread has spent waiting (ms) */
EMSCRIPTEN_KEEPALIVE uint32_t web_frames(void) {
    return port_vblanks;
}

EMSCRIPTEN_KEEPALIVE double web_waited_ms(void) {
    return waited * 1000;
}

/* and the in-between images presented (--interpolate, main.c) */
static uint32_t inbetweens;

void host_web_inbetween_shown(void) {
    inbetweens++;
}

EMSCRIPTEN_KEEPALIVE uint32_t web_inbetweens(void) {
    return inbetweens;
}

/* the GL renderer's batches and draws so far (gpu_gl.h's PsxGlStats) */
#ifdef PORT_HAVE_GL
#include "gpu_gl.h"
const PsxGlStats *host_gl_stats(void);
#endif

EMSCRIPTEN_KEEPALIVE double web_gl_batches(void) {
#ifdef PORT_HAVE_GL
    const PsxGlStats *s = host_gl_stats();

    return s ? (double) s->batches : 0;
#else
    return 0;
#endif
}

EMSCRIPTEN_KEEPALIVE double web_gl_draws(void) {
#ifdef PORT_HAVE_GL
    const PsxGlStats *s = host_gl_stats();

    return s ? (double) s->draws : 0;
#else
    return 0;
#endif
}

void host_web_cards_written(void) {
    web_cards_written();
}

/* the page's settings imported a card into slot 1's file (shell.html):
   put in again at the next frame, read from the file, the new-card flag
   set (cards.c) */
EMSCRIPTEN_KEEPALIVE void web_card_reload(void) {
    host_card_change(0, "out");
    host_card_change(0, "in");
}

/* the page's on-screen buttons held (shell.html's touch controls: pad bits,
   active high), pad 1's or pad 2's, read at each vertical blank as the
   keyboard is; and whether they have connected pad 2 (its 1|2 button, or
   two pads side by side) */
EM_JS(int, web_touch_buttons, (int pad), {
    return (pad ? Module.touchButtons2 : Module.touchButtons) | 0;
});

EM_JS(int, web_touch_pad2, (void), {
    return Module.touchPad2 | 0;
});

uint16_t host_web_touch_buttons(int pad) {
    return (uint16_t) web_touch_buttons(pad);
}

int host_web_touch_pad2(void) {
    return web_touch_pad2();
}

/* the page's card buttons (shell.html, "Memory card and mods"): slot 0 or
   1 taken out or put in, or (slot -1) the two swapped, at the next frame
   as the window's menu does them (cards.c); and whether a slot has a card */
EMSCRIPTEN_KEEPALIVE void web_card_toggle(int slot) {
    if (slot < 0) {
        host_card_change(-1, NULL);
    } else {
        host_card_toggle(slot);
    }
}

EMSCRIPTEN_KEEPALIVE int web_card_present(int slot) {
    return host_card_present(slot);
}

#endif /* PORT_WASM_WEB */
