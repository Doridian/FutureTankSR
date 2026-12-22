/* FutureTankSR: a whole screen copied in VRAM (640x240, as a game with two
   pictures makes its second) with the OpenGL renderer, at every scale: the
   picture shown is the software renderer's, enlarged.  In an offscreen
   context (SDL's offscreen driver: no display); without one, skipped (77). */
#include <stdio.h>
#include <stdlib.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "gl_api.h"
#include "gpu.h"
#include "gpu_gl.h"
#include "gpu_soft.h"

static PsxGpu a, b;

static void gp0(uint32_t w) {
    psxgpu_gp0(&a, w);
    psxgpu_gp0(&b, w);
}

static void gp1(uint32_t w) {
    psxgpu_gp1(&a, w);
    psxgpu_gp1(&b, w);
}

int main(void) {
    static uint32_t want[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
    PsxGlOptions o = {1, 0, 1};
    PsxSoft *soft = calloc(1, sizeof *soft);
    PsxRenderer r;
    SDL_Window *win;
    PsxGl *gl;
    uint32_t seed = 1;
    int failed = 0;

    SDL_SetMainReady();
    SDL_setenv("SDL_VIDEODRIVER", "offscreen", 1); /* (SDL_HINT_VIDEODRIVER is SDL 2.0.22's) */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    if (!soft || SDL_Init(SDL_INIT_VIDEO) != 0 ||
        !(win = SDL_CreateWindow("test", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN)) ||
        !SDL_GL_CreateContext(win) || !(gl = psxgl_create(&o))) {
        printf("skipped: no OpenGL 3.3 without a display here (%s)\n", SDL_GetError());
        return 77;
    }
    printf("%s\n", (const char *)glGetString(GL_RENDERER));
    psxsoft_init(soft);
    r = psxsoft_renderer(soft);
    psxgpu_init(&a, &r);
    r = psxgl_renderer(gl);
    psxgpu_init(&b, &r);
    gp0(0xE6000000);
    gp1(0x03000000);
    gp1(0x05000000 | 256 << 10); /* the display: the copy */
    gp1(0x06000000 | 0x260 | 0xC60 << 12);
    gp1(0x07000000 | 0x10 | 0x100 << 10);
    gp1(0x08000003);
    for (int scale = 1; scale <= 8; scale++) {
        int w = 0, h = 0, gw = 0, gh = 0;
        long n = 0;

        psxgl_set_scale(gl, scale);
        if (psxgl_scale(gl) != scale)
            break; /* (more than this machine can hold) */
        gp0(0xA0000000);
        gp0(0);
        gp0(240 << 16 | 640);
        for (int i = 0; i < 640 * 240 / 2; i++) {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            gp0(seed);
        }
        gp0(0x80000000);
        gp0(0);
        gp0(256 << 16);
        gp0(240 << 16 | 640);
        const uint32_t *px = psxgl_display_rgba(gl, &gw, &gh);
        if (!px || !psxsoft_display_rgba(soft, want, &w, &h) || w != 640 || h != 240 || gw != w * scale ||
            gh != h * scale) {
            printf("FAIL scale %d: the picture is %dx%d, not %dx%d\n", scale, gw, gh, w * scale, h * scale);
            failed = 1;
            continue;
        }
        for (int y = 0; y < gh; y++)
            for (int x = 0; x < gw; x++)
                n += ((px[y * gw + x] ^ want[y / scale * w + x / scale]) & 0xFFFFFF) != 0;
        printf("%s scale %d: %ld pixels differ\n", n ? "FAIL" : "ok  ", scale, n);
        failed |= n != 0;
    }
    psxgl_destroy(gl);
    free(soft);
    return failed;
}
