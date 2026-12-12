/* FutureTankSR: the picture.  The display area of VRAM (port/gpu's, through
   port/include/psx_gpu_host.h) as 32-bit pixels, to a window (SDL) or,
   headless, to BMP screenshots and a hash of each frame.  The window's
   events go to input.c.  Adapted from Fuse64's port/host/video.c (the same
   author, AGPL-3.0: NOTICES.md): its window, its BMP writer and its hash;
   the OpenGL path (--renderer gl) is planned, not written. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "psx_gpu_host.h"

#ifdef PORT_HAVE_SDL
#include <SDL.h>
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static int tex_w, tex_h;
#endif

static int quit;

/* the picture: at most 640 x 512, the display area's pixels as 0x00RRGGBB */
static uint32_t pic[640 * 512];
static int pic_w = 320, pic_h = 240;

int host_quit_requested(void) {
    return quit;
}

/* 15-bit colour (5 bits each, red lowest) to 8 bits each, as the PlayStation
   puts it on the screen (the low bits a copy of the high ones) */
static uint32_t rgb15(uint16_t c) {
    uint32_t r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;

    r = (r << 3) | (r >> 2);
    g = (g << 3) | (g >> 2);
    b = (b << 3) | (b >> 2);
    return (r << 16) | (g << 8) | b;
}

/* the display area of VRAM into pic: black while the display is off */
static void make_picture(void) {
    const uint16_t *vram = port_gpu_vram();
    PortGpuDisplay d;
    int x, y;

    port_gpu_display(&d);
    pic_w = d.w > 0 && d.w <= 640 ? d.w : 320;
    pic_h = d.h > 0 && d.h <= 512 ? d.h : 240;
    for (y = 0; y < pic_h; y++) {
        for (x = 0; x < pic_w; x++) {
            uint32_t c = 0;

            if (d.enabled) {
                if (d.rgb24) {
                    /* three bytes a pixel from the halfwords at x * 1.5 */
                    const uint8_t *row = (const uint8_t *) &vram[((d.y + y) & 511) * 1024];
                    int bx = (d.x * 2 + x * 3) & 2047;

                    c = ((uint32_t) row[bx] << 16) | ((uint32_t) row[(bx + 1) & 2047] << 8) | row[(bx + 2) & 2047];
                } else {
                    c = rgb15(vram[((d.y + y) & 511) * 1024 + ((d.x + x) & 1023)]);
                }
            }
            pic[y * pic_w + x] = c;
        }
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
    uint32_t row = (uint32_t) ((pic_w * 3 + 3) & ~3);
    FILE *f;
    int x, y;

    make_picture();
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
        uint8_t line[640 * 3 + 3] = { 0 };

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

void host_video_frame(void) {
#ifdef PORT_HAVE_SDL
    SDL_Event ev;

    if (host_headless) {
        return;
    }
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            quit = 1;
        }
        host_input_event(&ev);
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
