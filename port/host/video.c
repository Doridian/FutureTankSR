/* FutureTankSR: the picture.  The display area of VRAM (port/gpu's
   software renderer, psxsoft_display_rgba(), or the GL renderer's at its
   internal resolution: video_gl.c) as 32-bit pixels, to a window (SDL) or,
   headless, to BMP screenshots and a hash of each frame.  The window's
   events go to input.c.  Adapted from Fuse64's port/host/video.c (the same
   author, AGPL-3.0: NOTICES.md): its window, its BMP writer and its hash. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "port.h"
#include "libgpu_port.h"
#include "pack.h"

#ifdef PORT_HAVE_SDL
#include <SDL.h>
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static int tex_w, tex_h;
#endif

static int quit;
static int use_gl;             /* --renderer gl is running */

/* ---- two windows (--windows 2, views.c): the second player's pictures,
   one for each of the buffers the game flips (by the drawing area's
   corner), each from the frame it was drawn in ---- */
typedef struct {
    int used, x, y;
    uint32_t frame;
    uint32_t *rgba;            /* (the software renderer's, and GL's headless: RGBA bytes) */
    int w, h;
} AltPic;
static AltPic altp[2];
static int alt_cur;            /* the one being drawn */
static PsxSoft *alt_soft;      /* the software renderer's copy of VRAM, drawn into */
static PsxRenderer alt_r;
#ifdef PORT_HAVE_SDL
static SDL_Window *win2;
static SDL_Renderer *ren2;
static SDL_Texture *tex2;
static int tex2_w, tex2_h;
#endif

/* the picture: the display area's pixels as 0x00RRGGBB (at most 640 x 512
   from the software renderer, times the scale from the GL one) */
static uint32_t *pic;
static size_t pic_cap;
static int pic_w = 320, pic_h = 240;

static void pic_size(int w, int h) {
    if ((size_t) w * h > pic_cap) {
        free(pic);
        pic_cap = (size_t) w * h;
        pic = malloc(pic_cap * 4);
        if (!pic) {
            port_fatal("out of memory for a %dx%d picture\n", w, h);
        }
    }
    pic_w = w;
    pic_h = h;
}

int host_quit_requested(void) {
    return quit;
}

/* the displayed picture (port/gpu's software renderer) into pic: black
   while the display is off */
static void make_picture(void) {
    static uint32_t soft_rgba[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
    const PsxSoft *soft = libgpu_port_soft();
    const uint32_t *rgba = soft_rgba;
    int w = 0, h = 0;
    int i;

    if (use_gl) {
        rgba = host_gl_picture(&w, &h);
    } else if (soft == NULL || !psxsoft_display_rgba(soft, soft_rgba, &w, &h) || w > 640 || h > 512) {
        rgba = NULL;
    }
    if (rgba == NULL || w <= 0 || h <= 0) {
        pic_size(320, 240);
        memset(pic, 0, (size_t) pic_w * pic_h * 4);
        return;
    }
    pic_size(w, h);
    for (i = 0; i < w * h; i++) {
        const uint8_t *c = (const uint8_t *) &rgba[i];

        pic[i] = ((uint32_t) c[0] << 16) | ((uint32_t) c[1] << 8) | c[2];
    }
}

/* the second window's picture of the displayed buffer, if it has one: drawn
   into the buffer the display shows, at most two frames ago (else the
   game isn't drawing each player's view: the first window's picture) */
static int alt_shown(void) {
    const PsxGpu *g = libgpu_port_gpu();
    int i;

    for (i = 0; i < 2; i++) {
        if (altp[i].used && altp[i].x == g->disp.x && altp[i].y == g->disp.y && port_vblanks - altp[i].frame <= 2) {
            return i;
        }
    }
    return -1;
}

int host_video_alt_begin(const PsxRenderer **r) {
    const PsxGpu *g = libgpu_port_gpu();
    int x = g->st.clip_x0, y = g->st.clip_y0, w = g->st.clip_x1 - x + 1, h = g->st.clip_y1 - y + 1;
    int i;

    if (w <= 0 || h <= 0) {
        return 0;
    }
    alt_cur = -1;
    for (i = 0; i < 2; i++) {
        if (altp[i].used && altp[i].x == x && altp[i].y == y) {
            alt_cur = i;
        }
    }
    if (alt_cur < 0) {
        alt_cur = !altp[0].used ? 0 : !altp[1].used ? 1 : altp[0].frame <= altp[1].frame ? 0 : 1;
    }
    altp[alt_cur].used = 1;
    altp[alt_cur].x = x;
    altp[alt_cur].y = y;
    if (use_gl) {
        *r = NULL;
        return host_gl_alt_begin(alt_cur, x, y, w, h);
    }
    if (!libgpu_port_soft()) {
        return 0;
    }
    if (!alt_soft) {
        alt_soft = malloc(sizeof *alt_soft);
        if (!alt_soft) {
            port_fatal("--windows 2: out of memory\n");
        }
    }
    memcpy(alt_soft, libgpu_port_soft(), sizeof *alt_soft);
    psxsoft_set_pack(alt_soft, NULL); /* (the second window: the GPU's texels) */
    alt_r = psxsoft_renderer(alt_soft);
    *r = &alt_r;
    return 1;
}

void host_video_alt_end(void) {
    AltPic *a = &altp[alt_cur];
    const uint32_t *rgba = NULL;
    int w = 0, h = 0;

    a->frame = port_vblanks;
    if (!a->rgba) {
        a->rgba = malloc(PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H * 4);
        if (!a->rgba) {
            port_fatal("--windows 2: out of memory\n");
        }
    }
    if (use_gl) {
        rgba = host_gl_alt_end(alt_cur, host_headless, &w, &h);
        if (rgba && (size_t) w * h > PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H) {
            free(a->rgba);
            a->rgba = malloc((size_t) w * h * 4);
            if (!a->rgba) {
                port_fatal("--windows 2: out of memory\n");
            }
        }
        if (rgba) {
            memcpy(a->rgba, rgba, (size_t) w * h * 4);
        }
    } else {
        alt_soft->disp.x = a->x;
        alt_soft->disp.y = a->y;
        if (psxsoft_display_rgba(alt_soft, a->rgba, &w, &h) && w <= 640 && h <= 512) {
            rgba = a->rgba;
        }
    }
    a->w = rgba ? w : 0;
    a->h = rgba ? h : 0;
}

/* the second window's picture into pic */
static void make_picture2(void) {
    int i = alt_shown(), k;

    if (i < 0 || altp[i].w <= 0) {
        make_picture();
        return;
    }
    pic_size(altp[i].w, altp[i].h);
    for (k = 0; k < pic_w * pic_h; k++) {
        const uint8_t *c = (const uint8_t *) &altp[i].rgba[k];

        pic[k] = ((uint32_t) c[0] << 16) | ((uint32_t) c[1] << 8) | c[2];
    }
}

/* FNV-1a of the shown picture's pixels */
uint32_t host_frame_hash(void) {
    uint32_t h = 2166136261u;
    size_t i;

    make_picture();
    for (i = 0; i < (size_t) pic_w * pic_h; i++) {
        h = (h ^ (pic[i] & 0xFF)) * 16777619u;
        h = (h ^ ((pic[i] >> 8) & 0xFF)) * 16777619u;
        h = (h ^ ((pic[i] >> 16) & 0xFF)) * 16777619u;
    }
    return h;
}

static void wle32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t) v;
    p[1] = (uint8_t) (v >> 8);
    p[2] = (uint8_t) (v >> 16);
    p[3] = (uint8_t) (v >> 24);
}

static void write_bmp(const char *path);

/* the picture as a 24-bit BMP */
void host_frame_shot(const char *path) {
    make_picture();
    write_bmp(path);
}

void host_frame_shot2(const char *path) {
    make_picture2();
    write_bmp(path);
}

static void write_bmp(const char *path) {
    uint8_t hdr[54] = { 'B', 'M' };
    uint32_t row;
    FILE *f;
    int x, y;

    row = (uint32_t) ((pic_w * 3 + 3) & ~3);
    f = fopen(path, "wb");
    if (!f) {
        port_log("can't write %s\n", path);
        return;
    }
    wle32(hdr + 2, 54 + row * (uint32_t) pic_h);
    wle32(hdr + 10, 54);
    wle32(hdr + 14, 40);
    wle32(hdr + 18, (uint32_t) pic_w);
    wle32(hdr + 22, (uint32_t) pic_h);
    hdr[26] = 1;
    hdr[28] = 24;
    wle32(hdr + 34, row * (uint32_t) pic_h);
    fwrite(hdr, 1, sizeof(hdr), f);
    for (y = pic_h - 1; y >= 0; y--) {
        static uint8_t *line;
        static size_t line_cap;

        if (line_cap < row) {
            free(line);
            line_cap = row;
            line = calloc(1, line_cap);
        }
        for (x = 0; x < pic_w; x++) {
            uint32_t c = pic[y * pic_w + x];

            line[x * 3] = (uint8_t) c;
            line[x * 3 + 1] = (uint8_t) (c >> 8);
            line[x * 3 + 2] = (uint8_t) (c >> 16);
        }
        fwrite(line, 1, row, f);
    }
    fclose(f);
}

void host_video_init(void) {
    if (host_renderer == NULL) {
#if defined(PORT_HAVE_SDL) && defined(PORT_HAVE_GL)
        host_renderer = host_headless ? "soft" : "gl";
#else
        host_renderer = "soft";
#endif
    }
    if (strcmp(host_renderer, "gl") == 0 && host_gl_init()) {
        use_gl = 1;
        return;
    }
    libgpu_port_init(NULL); /* the software renderer */
    host_pack_attach_soft(libgpu_port_soft()); /* (resource packs, --dump-textures: pack.c) */
#ifdef PORT_HAVE_SDL
    if (host_headless) {
        return;
    }
    /* (main is the program's own, not SDL_main) */
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        port_log("SDL: %s: running headless\n", SDL_GetError());
        host_headless = 1;
        return;
    }
    win = SDL_CreateWindow("FutureTankSR", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720,
                           SDL_WINDOW_RESIZABLE);
    if (!win) {
        port_log("SDL: %s: running headless\n", SDL_GetError());
        host_headless = 1;
        return;
    }
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!ren) {
        ren = SDL_CreateRenderer(win, -1, 0);
    }
    /* (the picture at 4:3, letterboxed or pillarboxed in the window) */
    SDL_RenderSetLogicalSize(ren, 640, 480);
    if (host_windows == 2) {
        int x, y;

        SDL_SetWindowTitle(win, "FutureTankSR: player 1");
        SDL_GetWindowPosition(win, &x, &y);
        win2 = SDL_CreateWindow("FutureTankSR: player 2", x + 40, y + 40, 960, 720, SDL_WINDOW_RESIZABLE);
        ren2 = win2 ? SDL_CreateRenderer(win2, -1, 0) : NULL;
        if (!ren2) {
            port_fatal("--windows 2: no second window (%s)\n", SDL_GetError());
        }
        SDL_RenderSetLogicalSize(ren2, 640, 480);
    }
#else
    host_headless = 1;
#endif
}

/* an in-between image (--interpolate): to the window (gl), nothing else */
void host_video_inbetween(void) {
    if (use_gl && !host_headless) {
        host_gl_present();
    }
}

/* the window's events (the picture shown already: main.c's in the game's
   frame, the page's) */
void host_video_events(void) {
#ifdef PORT_HAVE_SDL
    SDL_Event ev;

    if (host_headless) {
        return;
    }
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT ||
            (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_CLOSE)) {
            quit = 1;
        }
        host_input_event(&ev);
    }
#endif
}

void host_video_frame(void) {
#ifdef PORT_HAVE_SDL
    SDL_Event ev;

    if (host_headless) {
        if (use_gl) {
            host_gl_present();
        }
        return;
    }
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT ||
            (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_CLOSE)) {
            quit = 1; /* (either of two windows closed) */
        }
        host_input_event(&ev);
    }
    if (use_gl) {
        host_gl_present();
        if (host_windows == 2) {
            host_gl_present2(alt_shown());
        }
        return;
    }
    if (ren2) {
        make_picture2();
        if (!tex2 || tex2_w != pic_w || tex2_h != pic_h) {
            if (tex2) {
                SDL_DestroyTexture(tex2);
            }
            tex2 = SDL_CreateTexture(ren2, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, pic_w, pic_h);
            tex2_w = pic_w;
            tex2_h = pic_h;
        }
        SDL_UpdateTexture(tex2, NULL, pic, pic_w * 4);
        SDL_RenderClear(ren2);
        SDL_RenderCopy(ren2, tex2, NULL, NULL);
        SDL_RenderPresent(ren2);
    }
    make_picture();
    if (!tex || tex_w != pic_w || tex_h != pic_h) {
        if (tex) {
            SDL_DestroyTexture(tex);
        }
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, pic_w, pic_h);
        tex_w = pic_w;
        tex_h = pic_h;
    }
    SDL_UpdateTexture(tex, NULL, pic, pic_w * 4);
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, NULL, NULL);
    host_menu_draw_sdl(ren); /* (the card menu, when it is open: menu.c) */
    SDL_RenderPresent(ren);
#endif
}
