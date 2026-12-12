/* FutureTankSR: the two pads, as the digital pad sends its buttons (active
   low; bit 0 SELECT, 3 START, 4-7 UP RIGHT DOWN LEFT, 8-11 L2 R2 L1 R1,
   12-15 TRIANGLE CIRCLE CROSS SQUARE), from the keyboard and SDL's game
   controllers, or from --input's script (planned).  The keys after
   Fuse64's port/host/input.c (the same author: NOTICES.md). */
#include <string.h>

#include "host.h"

#ifdef PORT_HAVE_SDL
#include <SDL.h>
#endif

enum {
    PAD_SELECT = 1 << 0,
    PAD_START = 1 << 3,
    PAD_UP = 1 << 4,
    PAD_RIGHT = 1 << 5,
    PAD_DOWN = 1 << 6,
    PAD_LEFT = 1 << 7,
    PAD_L2 = 1 << 8,
    PAD_R2 = 1 << 9,
    PAD_L1 = 1 << 10,
    PAD_R1 = 1 << 11,
    PAD_TRIANGLE = 1 << 12,
    PAD_CIRCLE = 1 << 13,
    PAD_CROSS = 1 << 14,
    PAD_SQUARE = 1 << 15
};

static uint16_t down[2]; /* the buttons held, active high */

#ifdef PORT_HAVE_SDL
static SDL_GameController *pads[2];
#endif

void host_input_event(const void *sdl_event) {
#ifdef PORT_HAVE_SDL
    const SDL_Event *ev = sdl_event;
    int i;

    if (ev->type == SDL_CONTROLLERDEVICEADDED) {
        for (i = 0; i < 2; i++) {
            if (!pads[i]) {
                pads[i] = SDL_GameControllerOpen(ev->cdevice.which);
                break;
            }
        }
    }
#else
    (void) sdl_event;
#endif
}

void host_input_poll(void) {
#ifdef PORT_HAVE_SDL
    uint16_t b = 0;
    int i;

    if (host_headless) {
        return;
    }
    {
        const uint8_t *k = SDL_GetKeyboardState(NULL);

        if (k[SDL_SCANCODE_UP]) b |= PAD_UP;
        if (k[SDL_SCANCODE_DOWN]) b |= PAD_DOWN;
        if (k[SDL_SCANCODE_LEFT]) b |= PAD_LEFT;
        if (k[SDL_SCANCODE_RIGHT]) b |= PAD_RIGHT;
        if (k[SDL_SCANCODE_X] || k[SDL_SCANCODE_SPACE]) b |= PAD_CROSS;
        if (k[SDL_SCANCODE_C]) b |= PAD_CIRCLE;
        if (k[SDL_SCANCODE_Z]) b |= PAD_SQUARE;
        if (k[SDL_SCANCODE_S]) b |= PAD_TRIANGLE;
        if (k[SDL_SCANCODE_Q]) b |= PAD_L1;
        if (k[SDL_SCANCODE_W]) b |= PAD_R1;
        if (k[SDL_SCANCODE_A]) b |= PAD_L2;
        if (k[SDL_SCANCODE_D]) b |= PAD_R2;
        if (k[SDL_SCANCODE_RETURN]) b |= PAD_START;
        if (k[SDL_SCANCODE_RSHIFT] || k[SDL_SCANCODE_BACKSPACE]) b |= PAD_SELECT;
    }
    down[0] = b;
    down[1] = 0;
    for (i = 0; i < 2; i++) {
        SDL_GameController *c = pads[i];
        uint16_t p = 0;

        if (!c) {
            continue;
        }
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_UP)) p |= PAD_UP;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) p |= PAD_DOWN;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) p |= PAD_LEFT;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) p |= PAD_RIGHT;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_A)) p |= PAD_CROSS;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_B)) p |= PAD_CIRCLE;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_X)) p |= PAD_SQUARE;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_Y)) p |= PAD_TRIANGLE;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) p |= PAD_L1;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) p |= PAD_R1;
        if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16384) p |= PAD_L2;
        if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16384) p |= PAD_R2;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_START)) p |= PAD_START;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_BACK)) p |= PAD_SELECT;
        down[i] |= p;
    }
#endif
}

uint16_t port_pad_buttons(int port) {
    return (uint16_t) ~down[port & 1];
}
