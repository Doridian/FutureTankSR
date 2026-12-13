/* FutureTankSR: the GL renderer's side of the host (--renderer gl): the
   window's OpenGL 3.3 core context (SDL), or headless an offscreen one
   (SDL's offscreen video driver: EGL, no display), and port/gpu's GL
   renderer (gpu_gl.h) attached to libgpu.  The window's shape and the
   picture's 4:3 follow DozerEncore's port/host (the same author, AGPL-3.0:
   NOTICES.md).  docs/PORT.md, "The GL renderer". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "hdhud.h"
#include "hdtext.h"
#include "precise.h"
#include "interp.h"
#include "pack.h"
#include "libgpu_port.h"
#include "prof.h"

#if defined(PORT_HAVE_SDL) && defined(PORT_HAVE_GL)
#include <SDL.h>
#include "gl_api.h" /* (libepoxy, macOS's framework, WebGL 2) */

#include "gpu_gl.h"

static SDL_Window *win;
static SDL_Window *win2;       /* --windows 2: the second player's (the same context) */
static SDL_GLContext ctx;
static PsxGl *gl;
static double aspect_opt;   /* --aspect's: 0 4:3, -1 the window's (wide.c) */

/* the window's shape, as an aspect for the wide picture (narrower than 4:3:
   4:3, letterboxed) */
static double window_aspect(void) {
    int dw = 0, dh = 0;
    SDL_GL_GetDrawableSize(win, &dw, &dh);
    if (dw <= 0 || dh <= 0)
        return 0;
    return (double) dw / dh;
}

/* the scale --scale window asks for: the window's height over the
   picture's (a 240-line picture in a 720-line window: 3) */
static int window_scale(void) {
    int dw = 0, dh = 0, w = 0, h = 0;
    if (!win)
        return 1;
    SDL_GL_GetDrawableSize(win, &dw, &dh);
    psxgpu_display_size(&libgpu_port_gpu()->disp, &w, &h);
    if (h < 200)
        h = 240;
    int s = (dh + h - 1) / h;
    return s < 1 ? 1 : s;
}

int host_gl_init(void) {
    if (host_headless)
        SDL_setenv("SDL_VIDEODRIVER", "offscreen", 1);
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        port_log("gl: SDL: %s: the software renderer\n", SDL_GetError());
        return 0;
    }
#ifdef __EMSCRIPTEN__
    /* the canvas's WebGL 2 context */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    int scale = host_gl_scale > 0 ? host_gl_scale : 3;
    int ww = 320 * (scale > 3 ? scale : 3), wh = 240 * (scale > 3 ? scale : 3);
    if (ww > 1920)
        ww = 1280, wh = 960;
    win = SDL_CreateWindow("FutureTankSR", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, host_headless ? 64 : ww,
                           host_headless ? 64 : wh,
                           SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI |
                               (host_headless ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE));
    ctx = win ? SDL_GL_CreateContext(win) : NULL;
    if (!ctx) {
        port_log("gl: no OpenGL 3.3 context (%s): the software renderer\n", SDL_GetError());
        if (win)
            SDL_DestroyWindow(win);
        win = NULL;
        return 0;
    }
    if (host_windows == 2 && !host_headless) {
        int x, y;
        SDL_SetWindowTitle(win, "FutureTankSR: player 1");
        SDL_GetWindowPosition(win, &x, &y);
        win2 = SDL_CreateWindow("FutureTankSR: player 2", x + 40, y + 40, ww, wh,
                                SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE);
        if (!win2)
            port_fatal("--windows 2: no second window (%s)\n", SDL_GetError());
        /* (no wait for the second window's swap: the first's paces) */
        SDL_GL_MakeCurrent(win2, ctx);
        SDL_GL_SetSwapInterval(0);
    }
    SDL_GL_MakeCurrent(win, ctx);
#ifndef __EMSCRIPTEN__
    /* (the page's frames are the browser's: web.c) */
    SDL_GL_SetSwapInterval(host_no_pace ? 0 : 1);
#endif
    PsxGlOptions o = { host_gl_scale > 0 ? host_gl_scale : (host_headless ? 1 : window_scale()), host_gl_msaa,
                       host_gl_dither };
    gl = psxgl_create(&o);
    if (!gl) {
        port_log("gl: the renderer can't run here: the software renderer\n");
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        win = NULL;
        return 0;
    }
    port_log("gl: %s, %s; scale %d%s, msaa %d\n", (const char *) glGetString(GL_RENDERER),
             (const char *) glGetString(GL_VERSION), psxgl_scale(gl), host_gl_scale > 0 ? "" : host_headless ? " (headless: --scale N for more)" : " (the window's)",
             host_gl_msaa);
    /* --hd-text: the game's three fonts from the outline font (hdtext.c
       recognizes their characters; the renderer draws them above scale 1) */
    if (hdtext_on < 0)
        hdtext_on = 1;
    if (hdtext_on) {
        const unsigned char *ttf = hdtext_font();
        int ok = 1;
        for (int i = 0; i < HDTEXT_FONTS; i++) {
            PsxGlTextShadow sh = {0, 0, 0};
            hdtext_shadow(i, &sh.dx, &sh.dy, &sh.level);
            ok &= psxgl_text_set(gl, i, ttf, &sh);
        }
        if (!ok) {
            port_log("hd-text: not a font the renderer can read: the game's text as it is\n");
            for (int i = 0; i < HDTEXT_FONTS; i++)
                psxgl_text_set(gl, i, NULL, NULL);
            hdtext_on = 0;
        }
    }
    /* --hd-hud: the HUD's images traced and its shapes anti-aliased
       (hdhud.c recognizes them; the renderer draws them above scale 1) */
    if (hdhud_on < 0)
        hdhud_on = 1;
    psxgl_set_hud(gl, hdhud_on);
    /* resource packs, --dump-textures, --2d-filter (pack.c) */
    host_pack_attach(gl);
    PsxRenderer r = psxgl_renderer(gl);
    /* --interpolate: each frame's primitives recorded for the in-between
       images (interp.c) */
    if (interp_on)
        r = host_interp_wrap(r, gl);
    libgpu_port_init(&r);
    /* the precise GTE path's options, its watcher and hints (precise.c) */
    host_precise_attach(gl);
    host_hints_attach();
    aspect_opt = host_aspect_parse(host_aspect ? host_aspect : host_headless ? "4:3" : "window");
    if (aspect_opt < 0 && host_headless)
        aspect_opt = 0; /* (no window to follow) */
    if (aspect_opt != 0) {
        psxgl_set_aspect(gl, aspect_opt > 0 ? aspect_opt : window_aspect());
        host_wide_attach(gl);
        port_log("gl: widescreen, %s\n", aspect_opt > 0 ? host_aspect : "the window's shape");
    }
    return 1;
}

#ifdef __EMSCRIPTEN__
/* the renderer's counts, for the page's scripts (web.c) */
const PsxGlStats *host_gl_stats(void) {
    return gl ? psxgl_stats(gl) : NULL;
}
#endif

/* --bench: the renderer's counts since the last call, and the GPU's time
   of each frame by a timer query (GL_TIME_ELAPSED, desktop GL only), read
   NQ frames later so as not to wait for it */
double host_gl_bench(void) {
    static PsxGlStats last;
    double ms = -1;
    if (!gl)
        return -1;
    const PsxGlStats *s = psxgl_stats(gl);
    prof_count(PROF_C_DRAWS, (double) (s->draws - last.draws));
    prof_count(PROF_C_BATCHES, (double) (s->batches - last.batches));
    prof_count(PROF_C_PRIMS, (double) (s->prims - last.prims));
    prof_count(PROF_C_OVERLAP, (double) (s->flush_overlap - last.flush_overlap));
    prof_count(PROF_C_STATE, (double) (s->flush_state - last.flush_state));
    prof_count(PROF_C_TEXTURE, (double) (s->flush_texture - last.flush_texture));
    prof_count(PROF_C_VRAM, (double) (s->flush_vram - last.flush_vram));
    prof_count(PROF_C_FULL, (double) (s->flush_full - last.flush_full));
    last = *s;
#if !defined(__EMSCRIPTEN__) && !defined(__APPLE__)
#define NQ 4
    static GLuint q[NQ];
    static int next, pending, ok = -1;
    if (ok < 0)
        ok = epoxy_is_desktop_gl() && epoxy_gl_version() >= 33;
    if (!ok)
        return -1;
    if (!q[0])
        glGenQueries(NQ, q);
    if (pending)
        glEndQuery(GL_TIME_ELAPSED);
    if (pending == NQ) {
        GLuint64 ns = 0;
        glGetQueryObjectui64v(q[next], GL_QUERY_RESULT, &ns);
        ms = ns / 1e6;
        pending--;
    }
    glBeginQuery(GL_TIME_ELAPSED, q[next]);
    next = (next + 1) % NQ;
    pending++;
#endif
    return ms;
}

/* the window's display's refresh rate (0: not known, or headless) */
int host_gl_display_hz(void) {
    SDL_DisplayMode m;
    if (!win || host_headless || SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(win), &m) != 0)
        return 0;
    return m.refresh_rate;
}

/* the picture at the internal resolution, RGBA bytes */
const uint32_t *host_gl_picture(int *w, int *h) {
    return psxgl_display_rgba(gl, w, h);
}

/* the picture to the window, at its aspect (4:3, or the wide picture's) in
   the middle */
void host_gl_present(void) {
    int dw, dh;
    if (host_headless) {
        psxgl_flush(gl);
        return;
    }
    if (host_gl_scale <= 0 && !psxgl_twin_active(gl)) /* (not while an in-between image is up) */
        psxgl_set_scale(gl, window_scale());
    if (aspect_opt < 0)
        psxgl_set_aspect(gl, window_aspect());
    SDL_GL_GetDrawableSize(win, &dw, &dh);
    double a = psxgl_aspect(gl);
    int w = dw, h = (int) (dw / a + 0.5);
    if (h > dh) {
        h = dh;
        w = (int) (dh * a + 0.5);
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, dw, dh);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    psxgl_present(gl, 0, (dw - w) / 2, (dh - h) / 2, w, h);
    host_menu_draw_gl(dw, dh); /* (the card menu, when it is open: menu.c) */
    SDL_GL_SwapWindow(win);
}

/* ---- two windows (--windows 2, video.c): each picture slot's (one for
   each buffer the game flips) second-window image, drawn from the twin at
   the second window's size, kept in a framebuffer of its own until the
   vertical blank shows it ---- */
static GLuint alt_fbo[2], alt_tex[2];
static int alt_fw[2], alt_fh[2];

/* the picture's place in a drawable of dw x dh: its aspect, in the middle */
static void fit(int dw, int dh, int *x, int *y, int *w, int *h) {
    double a = psxgl_aspect(gl);
    *w = dw, *h = (int) (dw / a + 0.5);
    if (*h > dh) {
        *h = dh;
        *w = (int) (dh * a + 0.5);
    }
    *x = (dw - *w) / 2;
    *y = (dh - *h) / 2;
}

int host_gl_alt_begin(int slot, int x, int y, int w, int h) {
    (void) slot;
    if (!gl || psxgl_twin_active(gl))
        return 0;
    psxgl_twin_begin(gl, x, y, w, h, x, y);
    return 1;
}

const uint32_t *host_gl_alt_end(int slot, int want_rgba, int *w, int *h) {
    const uint32_t *rgba = NULL;
    if (win2) {
        int dw, dh, px, py, pw, ph;
        SDL_GL_GetDrawableSize(win2, &dw, &dh);
        if (!alt_fbo[slot] || alt_fw[slot] != dw || alt_fh[slot] != dh) {
            if (!alt_fbo[slot]) {
                glGenFramebuffers(1, &alt_fbo[slot]);
                glGenTextures(1, &alt_tex[slot]);
            }
            glBindTexture(GL_TEXTURE_2D, alt_tex[slot]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, dw, dh, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
            glBindFramebuffer(GL_FRAMEBUFFER, alt_fbo[slot]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, alt_tex[slot], 0);
            alt_fw[slot] = dw;
            alt_fh[slot] = dh;
        }
        fit(dw, dh, &px, &py, &pw, &ph);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, alt_fbo[slot]);
        glDisable(GL_SCISSOR_TEST);
        glViewport(0, 0, dw, dh);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        psxgl_present(gl, alt_fbo[slot], px, py, pw, ph);
    }
    if (want_rgba)
        rgba = psxgl_display_rgba(gl, w, h);
    psxgl_twin_end(gl);
    return rgba;
}

void host_gl_present2(int slot) {
    int dw, dh, px, py, pw, ph;
    if (!win2)
        return;
    SDL_GL_MakeCurrent(win2, ctx);
    SDL_GL_GetDrawableSize(win2, &dw, &dh);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, dw, dh);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    if (slot >= 0 && alt_fbo[slot]) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, alt_fbo[slot]);
        glBlitFramebuffer(0, 0, alt_fw[slot], alt_fh[slot], 0, 0, dw, dh, GL_COLOR_BUFFER_BIT,
                          alt_fw[slot] == dw && alt_fh[slot] == dh ? GL_NEAREST : GL_LINEAR);
    } else {
        fit(dw, dh, &px, &py, &pw, &ph);
        psxgl_present(gl, 0, px, py, pw, ph);
    }
    SDL_GL_SwapWindow(win2);
    SDL_GL_MakeCurrent(win, ctx);
}

#else

int host_gl_alt_begin(int slot, int x, int y, int w, int h) {
    (void) slot, (void) x, (void) y, (void) w, (void) h;
    return 0;
}

const uint32_t *host_gl_alt_end(int slot, int want_rgba, int *w, int *h) {
    (void) slot, (void) want_rgba;
    *w = *h = 0;
    return NULL;
}

void host_gl_present2(int slot) { (void) slot; }

int host_gl_init(void) {
    port_log("gl: this build has no OpenGL (PORT_GL, PORT_SDL): the software renderer\n");
    return 0;
}

const uint32_t *host_gl_picture(int *w, int *h) {
    *w = *h = 0;
    return NULL;
}

void host_gl_present(void) {}

int host_gl_display_hz(void) { return 0; }

double host_gl_bench(void) { return -1; }

#endif
