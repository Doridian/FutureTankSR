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
#include "libgpu_port.h"

#ifdef PORT_HAVE_SDL
#include <SDL.h>
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static int tex_w, tex_h;
#endif

static int quit;
static int use_gl;             /* --renderer gl is running */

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

/* the picture as a 24-bit BMP */
void host_frame_shot(const char *path) {
    uint8_t hdr[54] = { 'B', 'M' };
    uint32_t row;
    FILE *f;
    int x, y;

    make_picture();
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
        if (ev.type == SDL_QUIT) {
            quit = 1;
        }
        host_input_event(&ev);
    }
    if (use_gl) {
        host_gl_present();
        return;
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
    SDL_RenderPresent(ren);
#endif
}
