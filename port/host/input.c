/* FutureTankSR: the two pads, as the digital pad sends its buttons (active
   low; bit 0 SELECT, 3 START, 4-7 UP RIGHT DOWN LEFT, 8-11 L2 R2 L1 R1,
   12-15 TRIANGLE CIRCLE CROSS SQUARE), from the keyboard and SDL's game
   controllers, and from --input's script (tools/src/psx_run.c's format,
   as tools/inputs/ has them: controller 1).  The keys after
   Fuse64's port/host/input.c (the same author: NOTICES.md). */
#include <stdio.h>
#include <stdlib.h>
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

/* --input: from FRAME on, BUTTON... held, and the ones after `every N`
   pressed for the last 4 of every N frames, until the next line */
#define TAP_FRAMES 4
static struct step {
    unsigned frame, held, tap, every;
} *steps;
static int nsteps;

static const struct {
    const char *name;
    uint16_t bit;
} button_names[] = {
    { "CROSS", PAD_CROSS }, { "CIRCLE", PAD_CIRCLE }, { "SQUARE", PAD_SQUARE }, { "TRIANGLE", PAD_TRIANGLE },
    { "START", PAD_START }, { "SELECT", PAD_SELECT }, { "UP", PAD_UP },         { "DOWN", PAD_DOWN },
    { "LEFT", PAD_LEFT },   { "RIGHT", PAD_RIGHT },   { "L1", PAD_L1 },         { "R1", PAD_R1 },
    { "L2", PAD_L2 },       { "R2", PAD_R2 },
};

void host_input_script(const char *path) {
    FILE *f = fopen(path, "r");
    char line[512];
    int lineno = 0;

    if (!f) {
        port_fatal("can't read %s\n", path);
    }
    while (fgets(line, sizeof(line), f)) {
        char *tok, *hash = strchr(line, '#');
        struct step st = { 0, 0, 0, 0 };
        unsigned *b = &st.held;

        lineno++;
        if (hash) {
            *hash = 0;
        }
        tok = strtok(line, " \t\r\n");
        if (!tok) {
            continue;
        }
        st.frame = (unsigned) strtoul(tok, NULL, 0);
        while ((tok = strtok(NULL, " \t\r\n")) != NULL) {
            size_t k;

            if (strcmp(tok, "-") == 0) {
                continue;
            }
            if (strcmp(tok, "every") == 0) {
                tok = strtok(NULL, " \t\r\n");
                st.every = tok ? (unsigned) strtoul(tok, NULL, 0) : 0;
                if (st.every < 2 * TAP_FRAMES) {
                    port_fatal("%s:%d: bad 'every'\n", path, lineno);
                }
                b = &st.tap;
                continue;
            }
            for (k = 0; k < sizeof(button_names) / sizeof(button_names[0]); k++) {
                if (strcmp(tok, button_names[k].name) == 0) {
                    *b |= button_names[k].bit;
                    break;
                }
            }
            if (k == sizeof(button_names) / sizeof(button_names[0])) {
                port_fatal("%s:%d: no button %s\n", path, lineno, tok);
            }
        }
        steps = realloc(steps, sizeof(*steps) * (size_t) (nsteps + 1));
        steps[nsteps++] = st;
    }
    fclose(f);
}

/* the script's buttons for the frame the vertical blank starts (psx_run's frame
   F: the BIOS reads the pads in the blank at its start) */
static uint16_t script_buttons(void) {
    unsigned frame = port_vblanks + 1;
    const struct step *s = NULL;
    uint16_t b;
    int i;

    for (i = 0; i < nsteps && steps[i].frame <= frame; i++) {
        s = &steps[i];
    }
    if (!s) {
        return 0;
    }
    b = (uint16_t) s->held;
    if (s->every && (frame - s->frame) % s->every >= s->every - TAP_FRAMES) {
        b |= (uint16_t) s->tap;
    }
    return b;
}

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
#endif

    down[0] = nsteps ? script_buttons() : 0;
    down[1] = 0;
#ifdef PORT_HAVE_SDL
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
    down[0] |= b;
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
