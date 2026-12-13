/* FutureTankSR: the two pads, as the digital pad sends its buttons (active
   low; bit 0 SELECT, 3 START, 4-7 UP RIGHT DOWN LEFT, 8-11 L2 R2 L1 R1,
   12-15 TRIANGLE CIRCLE CROSS SQUARE), from the keyboard and SDL's game
   controllers, and from --input's script (tools/src/psx_run.c's format,
   as tools/inputs/ has them: controller 1; --input2's, controller 2).
   An online match (netplay.c) then puts in the pads every peer agrees on.  The keys after
   Fuse64's port/host/input.c (the same author: NOTICES.md); --key
   BUTTON=KEY binds others (the page's settings write them). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "game_vars.h"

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
   pressed for the last 4 of every N frames, until the next line; in the
   first player's script, `2:BUTTON` is controller 2's */
#define TAP_FRAMES 4
static struct step {
    unsigned frame, held, tap, every;
} *steps[2];
static int nsteps[2];

static const struct {
    const char *name;
    uint16_t bit;
} button_names[] = {
    { "CROSS", PAD_CROSS }, { "CIRCLE", PAD_CIRCLE }, { "SQUARE", PAD_SQUARE }, { "TRIANGLE", PAD_TRIANGLE },
    { "START", PAD_START }, { "SELECT", PAD_SELECT }, { "UP", PAD_UP },         { "DOWN", PAD_DOWN },
    { "LEFT", PAD_LEFT },   { "RIGHT", PAD_RIGHT },   { "L1", PAD_L1 },         { "R1", PAD_R1 },
    { "L2", PAD_L2 },       { "R2", PAD_R2 },
};

/* a script's "#poke FRAME NAME[+OFFSET] VALUE" lines (a comment to
   psx_run, which takes them as $PSX_RUN_POKE: tools/script_pokes.py): the
   32-bit word at the game's variable NAME (+OFFSET bytes) set to VALUE
   before frame FRAME runs, as psx_run's poke (a test's shortcut: a mission
   won, a level chosen) */
static struct poke {
    unsigned frame, offset;
    int32_t value;
    char name[64];
} *pokes;
static int npokes;

static void parse_poke(const char *path, int lineno, char *line) {
    struct poke k;
    char name[80], *plus;
    long value;

    memset(&k, 0, sizeof(k));
    if (sscanf(line, "#poke %u %79s %li", &k.frame, name, &value) != 3) {
        port_fatal("%s:%d: bad #poke (FRAME NAME[+OFFSET] VALUE)\n", path, lineno);
    }
    if ((plus = strchr(name, '+')) != NULL) {
        *plus = 0;
        k.offset = (unsigned) strtoul(plus + 1, NULL, 0);
    }
    if (strlen(name) >= sizeof(k.name)) {
        port_fatal("%s:%d: #poke: name too long\n", path, lineno);
    }
    strcpy(k.name, name);
    k.value = (int32_t) value;
    pokes = realloc(pokes, sizeof(*pokes) * (size_t) (npokes + 1));
    pokes[npokes++] = k;
}

static void apply_pokes(void) {
    unsigned frame = port_vblanks + 1;
    int i;

    for (i = 0; i < npokes; i++) {
        const PortGameVar *const *t;
        const PortGameVar *v = NULL;

        if (pokes[i].frame != frame) {
            continue;
        }
        for (t = port_game_var_tables; *t && !v; t++) {
            const PortGameVar *w;

            for (w = *t; w->addr; w++) {
                if (strcmp(w->name, pokes[i].name) == 0) {
                    v = w;
                    break;
                }
            }
        }
        if (!v || pokes[i].offset + 4 > v->size) {
            port_fatal("#poke: no variable %s with a word at +%u\n", pokes[i].name, pokes[i].offset);
        }
        memcpy((char *) v->addr + pokes[i].offset, &pokes[i].value, 4);
        port_log("frame %u: %s+%u = %d (#poke)\n", frame, pokes[i].name, pokes[i].offset, pokes[i].value);
    }
}

void host_input_script_pad(const char *path, int pad) {
    FILE *f = fopen(path, "r");
    char line[512];
    int lineno = 0;
    struct step *other = NULL; /* (2:BUTTON's, each line's) */
    int nother = 0, uses_other = 0;

    if (!f) {
        port_fatal("can't read %s\n", path);
    }
    while (fgets(line, sizeof(line), f)) {
        char *tok, *hash = strchr(line, '#');
        struct step st = { 0, 0, 0, 0 }, st2 = { 0, 0, 0, 0 };
        unsigned *b = &st.held, *b2 = &st2.held;

        lineno++;
        if (strncmp(line, "#poke", 5) == 0) {
            parse_poke(path, lineno, line);
            continue;
        }
        if (hash) {
            *hash = 0;
        }
        tok = strtok(line, " \t\r\n");
        if (!tok) {
            continue;
        }
        st.frame = st2.frame = (unsigned) strtoul(tok, NULL, 0);
        while ((tok = strtok(NULL, " \t\r\n")) != NULL) {
            size_t k;
            unsigned *into = b;

            if (strcmp(tok, "-") == 0) {
                continue;
            }
            if (strcmp(tok, "every") == 0) {
                tok = strtok(NULL, " \t\r\n");
                st.every = st2.every = tok ? (unsigned) strtoul(tok, NULL, 0) : 0;
                if (st.every < 2 * TAP_FRAMES) {
                    port_fatal("%s:%d: bad 'every'\n", path, lineno);
                }
                b = &st.tap;
                b2 = &st2.tap;
                continue;
            }
            if (strncmp(tok, "2:", 2) == 0 && pad == 0) {
                tok += 2;
                into = b2;
                uses_other = 1;
            }
            for (k = 0; k < sizeof(button_names) / sizeof(button_names[0]); k++) {
                if (strcmp(tok, button_names[k].name) == 0) {
                    *into |= button_names[k].bit;
                    break;
                }
            }
            if (k == sizeof(button_names) / sizeof(button_names[0])) {
                port_fatal("%s:%d: no button %s\n", path, lineno, tok);
            }
        }
        steps[pad] = realloc(steps[pad], sizeof(*steps[pad]) * (size_t) (nsteps[pad] + 1));
        steps[pad][nsteps[pad]++] = st;
        other = realloc(other, sizeof(*other) * (size_t) (nother + 1));
        other[nother++] = st2;
    }
    fclose(f);
    if (uses_other) {
        free(steps[1]);
        steps[1] = other;
        nsteps[1] = nother;
    } else {
        free(other);
    }
}

void host_input_script(const char *path) {
    host_input_script_pad(path, 0);
}

/* the script's buttons for the frame the vertical blank starts (psx_run's frame
   F: the BIOS reads the pads in the blank at its start) */
static uint16_t script_buttons(int pad) {
    unsigned frame = port_vblanks + 1;
    const struct step *s = NULL;
    uint16_t b;
    int i;

    for (i = 0; i < nsteps[pad] && steps[pad][i].frame <= frame; i++) {
        s = &steps[pad][i];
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

/* the keys of each button (SDL's scancodes, up to 4 a button): the
   defaults, or --key's */
#define KEYS_MAX 4
#ifdef PORT_HAVE_SDL
static struct {
    uint16_t bit;
    int key[KEYS_MAX]; /* SDL_Scancode, 0: none */
    int set;           /* replaced by --key */
} keymap[] = {
    { PAD_UP, { SDL_SCANCODE_UP }, 0 },
    { PAD_DOWN, { SDL_SCANCODE_DOWN }, 0 },
    { PAD_LEFT, { SDL_SCANCODE_LEFT }, 0 },
    { PAD_RIGHT, { SDL_SCANCODE_RIGHT }, 0 },
    { PAD_CROSS, { SDL_SCANCODE_X, SDL_SCANCODE_SPACE }, 0 },
    { PAD_CIRCLE, { SDL_SCANCODE_C }, 0 },
    { PAD_SQUARE, { SDL_SCANCODE_Z }, 0 },
    { PAD_TRIANGLE, { SDL_SCANCODE_S }, 0 },
    { PAD_L1, { SDL_SCANCODE_Q }, 0 },
    { PAD_R1, { SDL_SCANCODE_W }, 0 },
    { PAD_L2, { SDL_SCANCODE_A }, 0 },
    { PAD_R2, { SDL_SCANCODE_D }, 0 },
    { PAD_START, { SDL_SCANCODE_RETURN }, 0 },
    { PAD_SELECT, { SDL_SCANCODE_RSHIFT, SDL_SCANCODE_BACKSPACE }, 0 },
};
#endif

/* --key BUTTON=KEY (CROSS=Space, L1=Left Shift: SDL's key names; none:
   no key): the first for a button replaces its keys, the next ones add to
   them */
void host_input_key(const char *spec) {
    const char *eq = strchr(spec, '=');
    size_t k;

    for (k = 0; eq && k < sizeof(button_names) / sizeof(button_names[0]); k++) {
        if (strlen(button_names[k].name) == (size_t) (eq - spec) &&
            strncmp(spec, button_names[k].name, (size_t) (eq - spec)) == 0) {
            break;
        }
    }
    if (!eq || k == sizeof(button_names) / sizeof(button_names[0])) {
        port_fatal("--key %s: BUTTON=KEY, BUTTON one of CROSS CIRCLE SQUARE TRIANGLE START SELECT UP DOWN LEFT "
                   "RIGHT L1 R1 L2 R2\n", spec);
    }
#ifdef PORT_HAVE_SDL
    {
        int none = strcmp(eq + 1, "none") == 0;
        int sc = none ? 0 : SDL_GetScancodeFromName(eq + 1);
        size_t j;

        if (!none && sc == SDL_SCANCODE_UNKNOWN) {
            port_fatal("--key %s: no key \"%s\" (SDL's names: X, Space, Return, Left Shift, Keypad 8...)\n", spec,
                       eq + 1);
        }
        for (j = 0; j < sizeof(keymap) / sizeof(keymap[0]); j++) {
            int n = 0;

            if (keymap[j].bit != button_names[k].bit) {
                continue;
            }
            if (!keymap[j].set) {
                memset(keymap[j].key, 0, sizeof(keymap[j].key));
                keymap[j].set = 1;
            }
            while (n < KEYS_MAX && keymap[j].key[n]) {
                n++;
            }
            if (!none && n < KEYS_MAX) {
                keymap[j].key[n] = sc;
            }
        }
    }
#endif
}

void host_input_event(const void *sdl_event) {
#ifdef PORT_HAVE_SDL
    const SDL_Event *ev = sdl_event;
    int i;

    if (ev->type == SDL_KEYDOWN && !ev->key.repeat) {
        /* the memory cards (cards.c): F9, F10 slot 1's, slot 2's out and
           back in; F11 the two swapped */
        if (ev->key.keysym.scancode == SDL_SCANCODE_F9 || ev->key.keysym.scancode == SDL_SCANCODE_F10) {
            int slot = ev->key.keysym.scancode == SDL_SCANCODE_F10;

            host_card_change(slot, host_card_present(slot) ? "out" : "in");
        } else if (ev->key.keysym.scancode == SDL_SCANCODE_F11) {
            host_card_change(-1, NULL);
        }
    }
    if (ev->type == SDL_DROPFILE) {
        /* a card file dropped on the window: slot 1's (Shift: slot 2's) */
        host_card_change((SDL_GetModState() & KMOD_SHIFT) ? 1 : 0, ev->drop.file);
        SDL_free(ev->drop.file);
    }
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

/* --pads FILE: both pads, frame by frame, as an online match played them
   (netplay.c's --net-log: "frame pad1 pad2 ..." lines, the pads in hex,
   active high): the poll at the end of vertical blank n takes frame n -
   1's line, as the match's did; past the last line, none */
static uint16_t (*pads_log)[2];
static unsigned pads_n;

void host_input_pads(const char *path) {
    FILE *f = fopen(path, "r");
    char line[256];

    if (!f) {
        port_fatal("can't read %s\n", path);
    }
    while (fgets(line, sizeof(line), f)) {
        unsigned fr, a, b;

        if (sscanf(line, "%u %x %x", &fr, &a, &b) != 3) {
            continue;
        }
        if (fr >= pads_n) {
            unsigned n = fr + 1024;

            pads_log = realloc(pads_log, sizeof(*pads_log) * n);
            memset(pads_log + pads_n, 0, sizeof(*pads_log) * (n - pads_n));
            pads_n = n;
        }
        pads_log[fr][0] = (uint16_t) a;
        pads_log[fr][1] = (uint16_t) b;
    }
    fclose(f);
}

void host_input_poll(void) {
#ifdef PORT_HAVE_SDL
    uint16_t b = 0;
    int i;
#endif

    if (npokes) {
        apply_pokes();
    }
    host_cards_frame(); /* (cards put in or taken out: cards.c) */
    if (pads_log) {
        unsigned fr = port_vblanks - 1;

        down[0] = fr < pads_n ? pads_log[fr][0] : 0;
        down[1] = fr < pads_n ? pads_log[fr][1] : 0;
        return;
    }
    down[0] = nsteps[0] ? script_buttons(0) : 0;
    down[1] = nsteps[1] ? script_buttons(1) : 0;
#ifdef PORT_HAVE_SDL
    if (host_headless) {
        host_net_pads(down);
        return;
    }
    {
        const uint8_t *k = SDL_GetKeyboardState(NULL);
        size_t j;
        int n;

        for (j = 0; j < sizeof(keymap) / sizeof(keymap[0]); j++) {
            for (n = 0; n < KEYS_MAX && keymap[j].key[n]; n++) {
                if (k[keymap[j].key[n]]) {
                    b |= keymap[j].bit;
                }
            }
        }
    }
    down[0] |= b;
#ifdef PORT_WASM_WEB
    /* the page's on-screen buttons (touch: shell.html), as pad 1's */
    down[0] |= host_web_touch_buttons();
#endif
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
    host_net_pads(down);
}

uint16_t port_pad_buttons(int port) {
    return (uint16_t) ~down[port & 1];
}
