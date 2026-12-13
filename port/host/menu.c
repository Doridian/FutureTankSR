/* FutureTankSR: the memory cards' menu on the window (docs/PORT.md, "Memory
   cards").  F8 (on a gamepad its touchpad or misc button, or both sticks
   pressed together) opens it over the picture: each slot's card taken out
   or put in, the two swapped (cards.c's host_card_toggle and
   host_card_change, as F9, F10 and F11 do them), with the keyboard's
   arrows and Enter or a gamepad's d-pad and A; Escape, F8 or B close it.

   It is the host's alone: the game goes on meanwhile, without the local
   buttons (input.c holds them until each is let go after the menu closes),
   and nothing it draws reaches the game's picture, its hashes or its
   shots.  The text is the built-in font (Rajdhani, --hd-text's) through
   port/gpu/text_fit.c's stb_truetype, into an image of its own that goes
   over the picture: with the GL renderer a framebuffer blit (no shader, no
   state of the renderer's changed), with the software one a texture of
   SDL's renderer.  Not in an online match (its cards must be the same on
   both sides) and not headless. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "text_fit.h"

int host_menu_open;

#ifdef PORT_HAVE_SDL
#include <SDL.h>

extern const unsigned char hdtext_builtin_ttf[];

enum { ITEM_SLOT1, ITEM_SLOT2, ITEM_SWAP, ITEM_CLOSE, ITEMS };

static int sel;
static int stick_was;          /* the left stick's last direction (-1, 0, 1) */
static PsxTextFont *font;

/* the menu's image: RGBA bytes, rows top first */
static uint8_t *img;
static int img_w, img_h;
static char img_key[2048];     /* what it shows, to draw it again only when that changes */
static unsigned img_gen;       /* bumped at each new image */

static const char *base_name(const char *p) {
    const char *s = strrchr(p, '/');
#ifdef _WIN32
    const char *b = strrchr(p, '\\');
    if (b && (!s || b > s)) {
        s = b;
    }
#endif
    return s ? s + 1 : p;
}

static int file_exists(const char *p) {
    FILE *f = fopen(p, "rb");

    if (f) {
        fclose(f);
    }
    return f != NULL;
}

/* the slot's line: what is in it, and what choosing it does */
static void slot_text(int slot, char *what, size_t wn, char *act, size_t an) {
    const char *path = host_card_path(slot);

    if (host_card_present(slot)) {
        if (path) {
            snprintf(what, wn, "Slot %d: %s", slot + 1, base_name(path));
        } else {
            snprintf(what, wn, "Slot %d: a blank card (not kept)", slot + 1);
        }
        snprintf(act, an, "Take out");
    } else if (path) {
        snprintf(what, wn, "Slot %d: empty (%s out)", slot + 1, base_name(path));
        snprintf(act, an, "Put back in");
    } else {
        char *np = host_card_new_path(slot);

        snprintf(what, wn, "Slot %d: empty", slot + 1);
        if (np) {
            snprintf(act, an, "Put in %s%s", base_name(np), file_exists(np) ? "" : " (new)");
        } else {
            snprintf(act, an, "Put in a blank card");
        }
        free(np);
    }
}

static void choose(void) {
    switch (sel) {
    case ITEM_SLOT1:
    case ITEM_SLOT2:
        host_card_toggle(sel - ITEM_SLOT1);
        break;
    case ITEM_SWAP:
        host_card_change(-1, NULL);
        break;
    default:
        host_menu_open = 0;
        break;
    }
}

static void open_close(void) {
    if (!host_menu_open && host_net_on) {
        port_log("cards: no card menu in an online match (both sides' cards must be the same)\n");
        return;
    }
    host_menu_open = !host_menu_open;
    sel = ITEM_SLOT1;
}

static void move(int d) {
    sel = (sel + d + ITEMS) % ITEMS;
}

int host_menu_event(const void *sdl_event) {
    const SDL_Event *ev = sdl_event;

    if (host_headless) {
        return 0;
    }
    switch (ev->type) {
    case SDL_KEYDOWN:
        if (ev->key.keysym.scancode == SDL_SCANCODE_F8) {
            if (!ev->key.repeat) {
                open_close();
            }
            return 1;
        }
        if (!host_menu_open) {
            return 0;
        }
        switch (ev->key.keysym.scancode) {
        case SDL_SCANCODE_UP:
            move(-1);
            break;
        case SDL_SCANCODE_DOWN:
        case SDL_SCANCODE_TAB:
            move(1);
            break;
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_KP_ENTER:
        case SDL_SCANCODE_SPACE:
            if (!ev->key.repeat) {
                choose();
            }
            break;
        case SDL_SCANCODE_ESCAPE:
        case SDL_SCANCODE_BACKSPACE:
            host_menu_open = 0;
            break;
        default:
            break;
        }
        return 1;
    case SDL_KEYUP:
        return host_menu_open;
    case SDL_CONTROLLERBUTTONDOWN: {
        SDL_GameController *c = SDL_GameControllerFromInstanceID(ev->cbutton.which);
        int b = ev->cbutton.button;

        if (b == SDL_CONTROLLER_BUTTON_TOUCHPAD || b == SDL_CONTROLLER_BUTTON_MISC1 ||
            (c && ((b == SDL_CONTROLLER_BUTTON_LEFTSTICK &&
                    SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_RIGHTSTICK)) ||
                   (b == SDL_CONTROLLER_BUTTON_RIGHTSTICK &&
                    SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_LEFTSTICK))))) {
            open_close();
            return 1;
        }
        if (!host_menu_open) {
            return 0;
        }
        if (b == SDL_CONTROLLER_BUTTON_DPAD_UP) {
            move(-1);
        } else if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) {
            move(1);
        } else if (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START) {
            choose();
        } else if (b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_BACK) {
            host_menu_open = 0;
        }
        return 1;
    }
    case SDL_CONTROLLERBUTTONUP:
        return host_menu_open;
    case SDL_CONTROLLERAXISMOTION:
        if (!host_menu_open) {
            return 0;
        }
        if (ev->caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
            int d = ev->caxis.value < -16384 ? -1 : ev->caxis.value > 16384 ? 1 : 0;

            if (d && d != stick_was) {
                move(d);
            }
            stick_was = d;
        }
        return 1;
    default:
        return 0;
    }
}

/* ---- the image ---- */

typedef struct {
    uint8_t r, g, b;
} Rgb;

static const Rgb C_BG = {24, 24, 24}, C_EDGE = {111, 176, 232}, C_FG = {232, 232, 232}, C_DIM = {150, 150, 150},
                 C_SEL = {44, 72, 102}, C_TITLE = {111, 176, 232}, C_ACT = {232, 200, 111};

static void fill(int x, int y, int w, int h, Rgb c) {
    for (int j = y; j < y + h && j < img_h; j++) {
        for (int i = x; i < x + w && i < img_w; i++) {
            uint8_t *p = &img[((size_t) j * (size_t) img_w + (size_t) i) * 4];
            p[0] = c.r, p[1] = c.g, p[2] = c.b, p[3] = 255;
        }
    }
}

static uint8_t *cov;           /* one line's coverage, the image's size */

static void text(const char *s, float px, int x, int y, Rgb c) {
    memset(cov, 0, (size_t) img_w * (size_t) img_h);
    psxtext_line(font, s, px, cov, img_w, img_h, x, y);
    for (size_t k = 0; k < (size_t) img_w * (size_t) img_h; k++) {
        if (cov[k]) {
            uint8_t *p = &img[k * 4];
            int a = cov[k];
            p[0] = (uint8_t) ((p[0] * (255 - a) + c.r * a + 127) / 255);
            p[1] = (uint8_t) ((p[1] * (255 - a) + c.g * a + 127) / 255);
            p[2] = (uint8_t) ((p[2] * (255 - a) + c.b * a + 127) / 255);
        }
    }
}

static int width(const char *s, float px) {
    return psxtext_line(font, s, px, NULL, 0, 0, 0, 0);
}

/* the image for a drawable dw x dh (its pixels: the text drawn at their
   size, the menu as big at any resolution as at 640x480's) */
static void make_image(int dw, int dh) {
    static const char *const hints[] = {
        "Up and Down, Enter: choose (a gamepad: d-pad, A).  Escape or F8: back (B).",
        "A card file dropped on the window goes in slot 1 (with Shift, slot 2).",
        "The game goes on meanwhile; a card put in is a new card to it.",
    };
    char what[2][512], act[2][512], key[sizeof(img_key)];
    float s = dw / 640.0f < dh / 480.0f ? dw / 640.0f : dh / 480.0f;
    const char *rows[ITEMS], *acts[ITEMS];

    if (s < 1) {
        s = 1;
    }
    for (int i = 0; i < 2; i++) {
        slot_text(i, what[i], sizeof(what[i]), act[i], sizeof(act[i]));
        rows[i] = what[i];
        acts[i] = act[i];
    }
    rows[ITEM_SWAP] = "Swap the two slots' cards";
    acts[ITEM_SWAP] = "";
    rows[ITEM_CLOSE] = "Back to the game";
    acts[ITEM_CLOSE] = "";
    snprintf(key, sizeof(key), "%dx%d %d|%s|%s|%s|%s", dw, dh, sel, what[0], act[0], what[1], act[1]);
    if (img && strcmp(key, img_key) == 0) {
        return;
    }
    strcpy(img_key, key);

    /* (measured at the picture's scale, then smaller if the drawable is
       too small for it: a phone's) */
    float px = 0, hp = 0;
    int pad = 0, row = 0, gap = 0, hrow = 0, in = 0, nw = 0, nh = 0;
    for (int pass = 0; pass < 2; pass++) {
        px = 22 * s, hp = 15 * s;
        pad = (int) (18 * s), row = (int) (px * 1.45f), gap = (int) (24 * s), hrow = (int) (hp * 1.35f);
        in = pad + (int) (16 * s); /* (the rows' text, right of the mark) */
        int w = width("Memory cards", px * 1.1f);
        for (int i = 0; i < ITEMS; i++) {
            int rw = in - pad + width(rows[i], px) + gap + width(acts[i], px);
            w = rw > w ? rw : w;
        }
        for (size_t i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
            int hw = width(hints[i], hp);
            w = hw > w ? hw : w;
        }
        nw = w + 2 * pad;
        nh = pad + (int) (px * 1.6f) + ITEMS * row + pad / 2 + (int) (sizeof(hints) / sizeof(hints[0])) * hrow + pad;
        if (nw <= dw && nh <= dh) {
            break;
        }
        float f = (float) dw / (float) nw < (float) dh / (float) nh ? (float) dw / (float) nw : (float) dh / (float) nh;
        s *= f * 0.98f;
    }
    if (nw > dw) {
        nw = dw;
    }
    if (nh > dh) {
        nh = dh;
    }
    if (nw != img_w || nh != img_h || !img) {
        free(img);
        free(cov);
        img_w = nw;
        img_h = nh;
        img = malloc((size_t) nw * (size_t) nh * 4);
        cov = malloc((size_t) nw * (size_t) nh);
        if (!img || !cov) {
            port_fatal("the card menu: out of memory\n");
        }
    }
    int edge = s >= 2 ? (int) s : 1;
    fill(0, 0, img_w, img_h, C_EDGE);
    fill(edge, edge, img_w - 2 * edge, img_h - 2 * edge, C_BG);
    int y = pad;
    text("Memory cards", px * 1.1f, pad, y, C_TITLE);
    y += (int) (px * 1.6f);
    for (int i = 0; i < ITEMS; i++) {
        if (i == sel) {
            fill(pad / 2, y - (row - (int) px) / 2, img_w - pad, row, C_SEL);
            text(">", px, pad, y, C_ACT);
        }
        text(rows[i], px, in, y, C_FG);
        if (*acts[i]) {
            text(acts[i], px, img_w - pad - width(acts[i], px), y, i == sel ? C_ACT : C_DIM);
        }
        y += row;
    }
    y += pad / 2;
    for (size_t i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        text(hints[i], hp, pad, y, C_DIM);
        y += hrow;
    }
    img_gen++;
}

static int ready(int dw, int dh) {
    if (!host_menu_open || host_headless || dw <= 0 || dh <= 0) {
        return 0;
    }
    if (!font) {
        font = psxtext_font_new(hdtext_builtin_ttf);
        if (!font) {
            host_menu_open = 0;
            return 0;
        }
    }
    make_image(dw, dh);
    return 1;
}

void host_menu_draw_sdl(void *sdl_renderer) {
    SDL_Renderer *ren = sdl_renderer;
    static SDL_Texture *tex;
    static int tw, th;
    static unsigned gen;
    int dw, dh, lw, lh;

    if (!host_menu_open || SDL_GetRendererOutputSize(ren, &dw, &dh) != 0 || !ready(dw, dh)) {
        return;
    }
    if (!tex || tw != img_w || th != img_h) {
        if (tex) {
            SDL_DestroyTexture(tex);
        }
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, img_w, img_h);
        tw = img_w;
        th = img_h;
        gen = img_gen - 1;
        if (!tex) {
            return;
        }
    }
    if (gen != img_gen) {
        SDL_UpdateTexture(tex, NULL, img, img_w * 4);
        gen = img_gen;
    }
    /* (in the output's pixels, not the picture's 640x480) */
    SDL_RenderGetLogicalSize(ren, &lw, &lh);
    SDL_RenderSetLogicalSize(ren, 0, 0);
    SDL_RenderSetScale(ren, 1, 1);
    SDL_RenderSetViewport(ren, NULL);
    SDL_Rect r = {(dw - img_w) / 2, (dh - img_h) / 2, img_w, img_h};
    SDL_RenderCopy(ren, tex, NULL, &r);
    SDL_RenderSetLogicalSize(ren, lw, lh);
}

#ifdef PORT_HAVE_GL
#include "gl_api.h"

void host_menu_draw_gl(int dw, int dh) {
    static GLuint tex, fbo;
    static int tw, th;
    static unsigned gen;
    GLint read_fbo, tex_was, align, row_len, unpack_buf;

    if (!ready(dw, dh)) {
        return;
    }
    /* (the renderer's state as it was, after) */
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex_was);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &align);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row_len);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack_buf);
    if (!tex) {
        glGenTextures(1, &tex);
        glGenFramebuffers(1, &fbo);
    }
    glBindTexture(GL_TEXTURE_2D, tex);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if (tw != img_w || th != img_h) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, img_w, img_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, img);
        tw = img_w;
        th = img_h;
        gen = img_gen;
    } else if (gen != img_gen) {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, img_w, img_h, GL_RGBA, GL_UNSIGNED_BYTE, img);
        gen = img_gen;
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    /* (the image's first row its top: the blit turns it over) */
    int x = (dw - img_w) / 2, top = (dh - img_h) / 2;
    glBlitFramebuffer(0, 0, img_w, img_h, x, dh - top, x + img_w, dh - top - img_h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint) read_fbo);
    glBindTexture(GL_TEXTURE_2D, (GLuint) tex_was);
    glPixelStorei(GL_UNPACK_ALIGNMENT, align);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, row_len);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint) unpack_buf);
}
#else
void host_menu_draw_gl(int dw, int dh) {
    (void) dw, (void) dh;
}
#endif

#else /* !PORT_HAVE_SDL */

int host_menu_event(const void *sdl_event) {
    (void) sdl_event;
    return 0;
}

void host_menu_draw_gl(int dw, int dh) {
    (void) dw, (void) dh;
}

void host_menu_draw_sdl(void *sdl_renderer) {
    (void) sdl_renderer;
}

#endif
