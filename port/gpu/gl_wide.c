/* FutureTankSR: the GL renderer's wide picture (widescreen; gpu_gl.h, "the
 * wide picture", and port/gpu/README.md, "The wide picture").
 *
 * The game keeps drawing its 4:3 frame: VRAM and the GL renderer's target
 * stay exactly what they are without this.  Each screen (a drawing area as
 * wide and as high as the display, at the display's column: the game's
 * two buffers) has besides an image of its own, off native columns wider on
 * each side, into which everything drawn into the screen is drawn again,
 * moved off columns right: the primitives (through gpu_gl.c's batching,
 * each image a batch of its own), the fills, and what uploads and copies
 * put there (copied from the target).  In a draw call of the game's 3D view
 * (psxgl_wide_begin's world) a primitive drawn with the whole screen as its
 * drawing area is clipped at the wide image's edges instead of the 4:3
 * ones, so the game's own projection, whose screen positions already run
 * past the screen's edges, goes on into the sides; a primitive the host
 * marks as the HUD at a side (a PsxGlWideHint) moves off columns towards
 * that side; a 2D rectangle spanning the screen from edge to edge (a fade)
 * spans the wide image.  The display shows a screen's wide image when its
 * last draw call was a world one, else the 4:3 picture in the middle with
 * black sides (menus, movies, pictures: pillarboxed).
 *
 * The approach is DozerEncore's port/host/gfx.c's (the same author,
 * AGPL-3.0: NOTICES.md): the game's frame in the middle of a wider one,
 * its draws let past the 4:3 edges, the HUD moved to the sides; the code
 * is this renderer's own.
 */
#include "gpu_gl_int.h"
#include "prof.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SCREENS 4

typedef struct {
    int used;
    int x, y, w, h;               /* the screen in VRAM, native */
    int off, iw;                  /* columns each side; the image's width, w + 2 off */
    GLuint tex, fbo;              /* the image, (iw S) x (h S) RGB10_A2 like the target */
    GLuint copy_tex, copy_fbo;    /* pass 2's copy */
    GLuint ms_rb, ms_fbo;         /* with --msaa: what is drawn into */
    int ms_dirty;
    GlBatch b;
    int live;                     /* its last draw call was a world one */
    int drawn;                    /* drawn into in this draw call */
    unsigned used_at;
    unsigned serial;              /* when it was made (psxgl__wide_screen_of) */
    /* --interpolate's twin (psxgl__wide_twin): drawn into in place of the
       image while twinned, its handles swapped with the image's */
    int twinned;
    GLuint tw_tex, tw_fbo, tw_ms_rb, tw_ms_fbo;
    int tw_ms_dirty;
    int tw_live, tw_drawn;
    unsigned tw_used_at;
} Screen;

struct GlWide {
    Screen s[MAX_SCREENS];
    int world;                    /* in a draw call of the 3D view */
    unsigned tick;
    GLuint prog_copy, prog_disp, prog_fill;
    GLint u_copy_delta, u_disp_size, u_fill_c;
    const PsxDrawState *last_st;  /* the last primitive's screen, for the next */
    PsxDrawState last_clip;
    Screen *last;
    int twin;                     /* in psxgl__wide_twin: screens neither made nor freed */
    int tw_world, tw_only;
    unsigned tw_tick;
};

/* hi's pixels into the image: the image's pixel p is hi's p + u_delta */
static const char *FS_WCOPY =
    "uniform highp sampler2D u_src;\n"
    "uniform ivec2 u_delta;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() { o_col = texelFetch(u_src, ivec2(gl_FragCoord.xy) + u_delta, 0); }\n";

/* the image to the display (out): out's top row is the image's first */
static const char *FS_WDISP =
    "uniform highp sampler2D u_img;\n"
    "uniform ivec2 u_size;\n"
    "uniform int u_true;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() {\n"
    "    vec4 h = texelFetch(u_img, ivec2(int(gl_FragCoord.x), u_size.y - 1 - int(gl_FragCoord.y)), 0);\n"
    "    uvec3 c5 = uvec3(h.rgb * 1023.0 + 0.5) >> 5;\n"
    /* (the true colour's 8 bits rounded here, not by the export: gpu_gl.c's FS_DRAW) */
    "    uvec3 k = min((uvec3(h.rgb * 1023.0 + 0.5) * 33u + 64u) >> 7, 255u);\n"
    "    o_col = vec4(vec3(u_true != 0 ? k : (c5 << 3) | (c5 >> 2)) / 255.0, 1.0);\n"
    "}\n";

static const char *FS_WFILL =
    "uniform vec4 u_c;\n"
    "layout(location = 0) out vec4 o_col;\n"
    "void main() { o_col = u_c; }\n";

/* ------------------------------------------------------------------ */

void psxgl_wide_only(PsxGl *gl, int on) { gl->wide_only = on && gl->wide; }

void psxgl_wide_state(const PsxGl *gl, int *world, int *only) {
    *world = gl->wide ? gl->wide->world : 0;
    *only = gl->wide_only;
}

int psxgl_wide_off(const PsxGl *gl, int w) {
    if (!gl->wide || gl->aspect <= 4.0 / 3.0)
        return 0;
    return (int)(w * (gl->aspect * 3.0 / 4.0 - 1.0) / 2.0 + 0.5);
}

static void screen_free(Screen *s) {
    psxgl__delete_fbo(&s->fbo);
    psxgl__delete_fbo(&s->tw_fbo);
    psxgl__free_target(&s->tex, &s->fbo);
    psxgl__free_target(&s->tw_tex, &s->tw_fbo);
    if (s->tw_ms_fbo)
        psxgl__delete_fbo(&s->tw_ms_fbo);
    if (s->tw_ms_rb)
        glDeleteRenderbuffers(1, &s->tw_ms_rb);
    psxgl__free_target(&s->copy_tex, &s->copy_fbo);
    if (s->ms_fbo)
        psxgl__delete_fbo(&s->ms_fbo);
    if (s->ms_rb)
        glDeleteRenderbuffers(1, &s->ms_rb);
    s->ms_fbo = s->ms_rb = 0;
    psxgl__batch_free(&s->b);
    memset(s, 0, sizeof *s);
}

static void screens_free(PsxGl *gl) {
    GlWide *w = gl->wide;
    for (int i = 0; i < MAX_SCREENS; i++)
        if (w->s[i].used)
            screen_free(&w->s[i]);
    w->last = NULL;
    w->last_st = NULL;
}

void psxgl__wide_free(PsxGl *gl) {
    GlWide *w = gl->wide;
    if (!w)
        return;
    screens_free(gl);
    glDeleteProgram(w->prog_copy);
    glDeleteProgram(w->prog_disp);
    glDeleteProgram(w->prog_fill);
    free(w);
    gl->wide = NULL;
}

void psxgl_set_aspect(PsxGl *gl, double aspect) {
    if (aspect > 32.0 / 9.0)
        aspect = 32.0 / 9.0;
    if (!(aspect > 4.0 / 3.0 + 1e-6)) {
        if (gl->wide) {
            psxgl_flush(gl);
            psxgl__wide_free(gl);
        }
        gl->aspect = 0;
        return;
    }
    if (gl->wide && aspect - gl->aspect < 1e-9 && gl->aspect - aspect < 1e-9)
        return;
    psxgl_flush(gl);
    if (!gl->wide) {
        GlWide *w = calloc(1, sizeof *w);
        if (!w)
            return;
        w->prog_copy = psxgl__link(gl, psxgl__vs_quad, FS_WCOPY);
        w->prog_disp = psxgl__link(gl, psxgl__vs_quad, FS_WDISP);
        w->prog_fill = psxgl__link(gl, psxgl__vs_quad, FS_WFILL);
        if (!w->prog_copy || !w->prog_disp || !w->prog_fill) {
            fprintf(stderr, "gpu_gl: no wide picture\n");
            free(w);
            return;
        }
        glUseProgram(w->prog_copy);
        glUniform1i(glGetUniformLocation(w->prog_copy, "u_src"), 1);
        w->u_copy_delta = glGetUniformLocation(w->prog_copy, "u_delta");
        glUseProgram(w->prog_disp);
        glUniform1i(glGetUniformLocation(w->prog_disp, "u_img"), 1);
        w->u_disp_size = glGetUniformLocation(w->prog_disp, "u_size");
        w->u_fill_c = glGetUniformLocation(w->prog_fill, "u_c");
        gl->wide = w;
    } else {
        screens_free(gl); /* made again at the new width */
    }
    gl->aspect = aspect;
}

double psxgl_aspect(const PsxGl *gl) { return gl->wide ? gl->aspect : 4.0 / 3.0; }

void psxgl__wide_rescale(PsxGl *gl) { screens_free(gl); }

/* ------------------------------------------------------------------ */
/* the screens */

static int screen_make(PsxGl *gl, Screen *s, int x, int y, int w, int h) {
    static unsigned serials;
    memset(s, 0, sizeof *s);
    s->serial = ++serials;
    if (!psxgl__batch_init(&s->b))
        return 0;
    s->used = 1;
    s->x = x, s->y = y, s->w = w, s->h = h;
    s->off = psxgl_wide_off(gl, w);
    s->iw = w + 2 * s->off;
    int S = gl->scale;
    psxgl__make_target(&s->tex, &s->fbo, GL_RGB10_A2, s->iw * S, h * S);
    psxgl__make_target(&s->copy_tex, &s->copy_fbo, GL_RGB10_A2, s->iw * S, h * S);
    psxgl__make_ms(&s->ms_rb, &s->ms_fbo, gl->msaa, s->iw * S, h * S);
    float black[4] = {0, 0, 0, 0};
    glBindFramebuffer(GL_FRAMEBUFFER, s->fbo);
    glClearBufferfv(GL_COLOR, 0, black);
    if (s->ms_fbo) {
        glBindFramebuffer(GL_FRAMEBUFFER, s->ms_fbo);
        glClearBufferfv(GL_COLOR, 0, black);
    }
    /* what the target has there already */
    psxgl__wide_mirror(gl, x, y, w, h, 0);
    return 1;
}

static void screen_resolve(Screen *s, int S) {
    if (!s->ms_fbo || !s->ms_dirty)
        return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, s->ms_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s->fbo);
    glDisable(GL_SCISSOR_TEST);
    glBlitFramebuffer(0, 0, s->iw * S, s->h * S, 0, 0, s->iw * S, s->h * S, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    s->ms_dirty = 0;
}

/* the screen whose rectangle holds the drawing area; a new one for a
   drawing area that is a whole screen (the display's size, at its column) */
static Screen *screen_for(PsxGl *gl, const PsxDrawState *st) {
    GlWide *w = gl->wide;
    if (w->last_st && !memcmp(&w->last_clip.clip_x0, &st->clip_x0, 4 * sizeof st->clip_x0))
        return w->last;
    Screen *found = NULL;
    for (int i = 0; i < MAX_SCREENS; i++) {
        Screen *s = &w->s[i];
        if (s->used && st->clip_x0 >= s->x && st->clip_x1 < s->x + s->w && st->clip_y0 >= s->y &&
            st->clip_y1 < s->y + s->h) {
            found = s;
            break;
        }
    }
    if (w->twin && found && !found->twinned)
        found = NULL;
    if (!found && !w->twin) {
        int dw, dh;
        psxgpu_display_size(&gl->disp, &dw, &dh);
        if (dw > 0 && dh > 0 && !((gl->disp.mode >> 4) & 1) && st->clip_x0 == gl->disp.x &&
            st->clip_x1 - st->clip_x0 + 1 == dw && st->clip_y1 - st->clip_y0 + 1 == dh) {
            Screen *s = &w->s[0];
            for (int i = 0; i < MAX_SCREENS; i++) {
                if (!w->s[i].used) {
                    s = &w->s[i];
                    break;
                }
                if (w->s[i].used_at < s->used_at)
                    s = &w->s[i];
            }
            if (s->used) {
                psxgl_flush(gl);
                screen_free(s);
            }
            if (screen_make(gl, s, st->clip_x0, st->clip_y0, dw, dh))
                found = s;
        }
    }
    w->last_st = st;
    w->last_clip = *st;
    w->last = found;
    return found;
}

void psxgl_wide_begin(PsxGl *gl, int world) {
    GlWide *w = gl->wide;
    if (!w)
        return;
    w->world = world;
    for (int i = 0; i < MAX_SCREENS; i++)
        w->s[i].drawn = 0;
}

void psxgl_wide_end(PsxGl *gl) {
    GlWide *w = gl->wide;
    if (!w)
        return;
    for (int i = 0; i < MAX_SCREENS; i++)
        if (w->s[i].used && w->s[i].drawn)
            w->s[i].live = w->world;
    w->world = 0;
}

static int in_screen(const Screen *s, int x, int y, int w, int h, Box *b);

/* the twin (--interpolate's in-between images, psxgl_twin_begin) */
static void screen_swap(Screen *s) {
    GLuint t;
    int d;
    t = s->tex, s->tex = s->tw_tex, s->tw_tex = t;
    t = s->fbo, s->fbo = s->tw_fbo, s->tw_fbo = t;
    t = s->ms_rb, s->ms_rb = s->tw_ms_rb, s->tw_ms_rb = t;
    t = s->ms_fbo, s->ms_fbo = s->tw_ms_fbo, s->tw_ms_fbo = t;
    d = s->ms_dirty, s->ms_dirty = s->tw_ms_dirty, s->tw_ms_dirty = d;
}

int psxgl__wide_twin(PsxGl *gl, int begin, int x, int y, int w, int h) {
    GlWide *wd = gl->wide;
    int S = gl->scale, shown = 0;
    if (begin) {
        wd->twin = 1;
        wd->tw_world = wd->world, wd->tw_only = gl->wide_only, wd->tw_tick = wd->tick;
        for (int i = 0; i < MAX_SCREENS; i++) {
            Screen *s = &wd->s[i];
            Box b;
            if (!s->used || !in_screen(s, x, y, w, h, &b))
                continue;
            int pw = s->iw * S, ph = s->h * S;
            if (!s->tw_fbo) {
                psxgl__make_target(&s->tw_tex, &s->tw_fbo, GL_RGB10_A2, pw, ph);
                if (s->ms_fbo)
                    psxgl__make_ms(&s->tw_ms_rb, &s->tw_ms_fbo, gl->msaa, pw, ph);
            }
            screen_resolve(s, S);
            glDisable(GL_SCISSOR_TEST);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, s->fbo);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s->tw_fbo);
            glBlitFramebuffer(0, 0, pw, ph, 0, 0, pw, ph, GL_COLOR_BUFFER_BIT, GL_NEAREST);
            if (s->tw_ms_fbo) {
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s->tw_ms_fbo);
                glBlitFramebuffer(0, 0, pw, ph, 0, 0, pw, ph, GL_COLOR_BUFFER_BIT, GL_NEAREST);
            }
            s->tw_ms_dirty = 0;
            s->tw_live = s->live, s->tw_drawn = s->drawn, s->tw_used_at = s->used_at;
            screen_swap(s);
            s->twinned = 1;
            if (s->live && s->x == x && s->y == y && s->w == w && s->h == h && !((gl->disp.mode >> 4) & 1) &&
                !gl->disp.off)
                shown = 1; /* (the area's whole screen, live: display_pad's) */
        }
    } else {
        for (int i = 0; i < MAX_SCREENS; i++) {
            Screen *s = &wd->s[i];
            if (!s->twinned)
                continue;
            screen_swap(s);
            s->twinned = 0;
            s->live = s->tw_live, s->drawn = s->tw_drawn, s->used_at = s->tw_used_at;
        }
        wd->twin = 0;
        wd->world = wd->tw_world, gl->wide_only = wd->tw_only, wd->tick = wd->tw_tick;
    }
    wd->last_st = NULL; /* (the primitives' draw states it points to are gone) */
    wd->last = NULL;
    return shown;
}

/* ------------------------------------------------------------------ */
/* drawing */

/* a polygon of the 2D that spans the screen from edge to edge (its corners
   on two columns at or past the screen's sides, and two rows): a fade, a
   background */
static int spans_screen(const PsxPrim *p, const Screen *s) {
    int xl = p->v[0].x, xr = xl, yt = p->v[0].y, yb = yt;
    for (int i = 1; i < p->nverts; i++) {
        int x = p->v[i].x, y = p->v[i].y;
        if (x != xl && x != xr) {
            if (xl != xr)
                return 0;
            if (x < xl) xl = x; else xr = x;
        }
        if (y != yt && y != yb) {
            if (yt != yb)
                return 0;
            if (y < yt) yt = y; else yb = y;
        }
    }
    return p->nverts == 4 && xl <= s->x && xr >= s->x + s->w - 1 && yt != yb;
}

static void psxgl__wide_prim_(PsxGl *gl, const PsxPrim *p, int kind);
void psxgl__wide_prim(PsxGl *gl, const PsxPrim *p, int kind) {
    prof_enter(PROF_WIDE);
    psxgl__wide_prim_(gl, p, kind);
    prof_leave();
}
static void psxgl__wide_prim_(PsxGl *gl, const PsxPrim *p, int kind) {
    GlWide *w = gl->wide;
    Screen *s = screen_for(gl, &p->st);
    if (!s)
        return;
    s->drawn = 1;
    s->used_at = ++w->tick;
    const PsxDrawState *st = &p->st;
    int whole = st->clip_x0 == s->x && st->clip_x1 == s->x + s->w - 1 && st->clip_y0 == s->y &&
                st->clip_y1 == s->y + s->h - 1;
    int open = w->world && whole;
    int dx = s->off - s->x, dy = -s->y;
    const PsxGlWideHint *hint = open ? psxhint_find(p->hint, PSXGL_WIDE_MAGIC) : NULL;
    int shift = hint ? hint->side * s->off : 0;
    PsxPrim q = *p;
    int widen = open && !hint && kind == 0 && spans_screen(p, s);
    for (int i = 0; i < p->nverts; i++) {
        int x = p->v[i].x;
        if (widen)
            x += x <= s->x ? -s->off : s->off;
        q.v[i].x = x + dx + shift;
        q.v[i].y = p->v[i].y + dy;
    }
    if (open) {
        q.st.clip_x0 = 0;
        q.st.clip_x1 = (int16_t)(s->iw - 1);
    } else {
        q.st.clip_x0 = (int16_t)(st->clip_x0 + dx);
        q.st.clip_x1 = (int16_t)(st->clip_x1 + dx);
    }
    q.st.clip_y0 = (int16_t)(st->clip_y0 + dy);
    q.st.clip_y1 = (int16_t)(st->clip_y1 + dy);
    if (kind == 0)
        psxgl__poly_into(gl, &s->b, &q);
    else if (kind == 1)
        psxgl__line_into(gl, &s->b, &q);
    else
        psxgl__rect_into(gl, &s->b, &q);
}

void psxgl__wide_flush(PsxGl *gl) {
    GlWide *w = gl->wide;
    int S = gl->scale;
    for (int i = 0; i < MAX_SCREENS; i++) {
        Screen *s = &w->s[i];
        if (!s->used || !s->b.nv) {
            s->b.open = 0;
            continue;
        }
        GlDest d = {s->ms_fbo ? s->ms_fbo : s->fbo, s->ms_fbo ? 0 : s->tex, s->copy_fbo, s->copy_tex, s->iw * S,
                    s->h * S, s->x - s->off, s->y, s->ms_fbo ? &s->ms_dirty : NULL};
        psxgl__flush_batch(gl, &s->b, &d);
    }
}

int psxgl__wide_screen_of(const PsxGl *gl, const GlBatch *b, unsigned *serial) {
    for (int i = 0; gl->wide && i < MAX_SCREENS; i++)
        if (gl->wide->s[i].used && b == &gl->wide->s[i].b) {
            *serial = gl->wide->s[i].serial;
            return i;
        }
    return -1;
}

/* (-1: past the last screen; 2: gone, or made again since; serial 0: any) */
int psxgl__wide_dest(PsxGl *gl, int i, unsigned serial, GlDest *d) {
    if (!gl->wide || i >= MAX_SCREENS)
        return -1;
    Screen *s = &gl->wide->s[i];
    if (!s->used || (serial && s->serial != serial))
        return 2;
    if (!s->twinned)
        return 0;
    int S = gl->scale;
    GlDest r = {s->ms_fbo ? s->ms_fbo : s->fbo, s->ms_fbo ? 0 : s->tex, s->copy_fbo, s->copy_tex, s->iw * S, s->h * S, s->x - s->off,
                s->y, s->ms_fbo ? &s->ms_dirty : NULL};
    *d = r;
    return 1;
}

/* the part of x, y, w, h (VRAM) in screen s, moved to its image; 0 if none */
static int in_screen(const Screen *s, int x, int y, int w, int h, Box *b) {
    b->x0 = x > s->x ? x : s->x;
    b->y0 = y > s->y ? y : s->y;
    b->x1 = (x + w < s->x + s->w ? x + w : s->x + s->w) - 1;
    b->y1 = (y + h < s->y + s->h ? y + h : s->y + s->h) - 1;
    return b->x0 <= b->x1 && b->y0 <= b->y1;
}

/* the image's native rectangle (image coordinates) to colour c, or from hi */
static void image_quad(PsxGl *gl, Screen *s, GLuint prog, float x0, float y0, float x1, float y1) {
    int S = gl->scale;
    static Quads q;
    glBindFramebuffer(GL_FRAMEBUFFER, s->ms_fbo ? s->ms_fbo : s->fbo);
    glViewport(0, 0, s->iw * S, s->h * S);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glUseProgram(prog);
    psxgl__set_vsize(prog, (float)s->iw, (float)s->h);
    psxgl__quad_add(&q, x0, y0, x1, y1);
    psxgl__quads_draw(gl, &q);
    if (s->ms_fbo)
        s->ms_dirty = 1;
}

static void image_fill(PsxGl *gl, Screen *s, float r, float g, float b, float a, float x0, float y0, float x1,
                       float y1) {
    GlWide *w = gl->wide;
    glUseProgram(w->prog_fill);
    glUniform4f(w->u_fill_c, r, g, b, a);
    image_quad(gl, s, w->prog_fill, x0, y0, x1, y1);
}

static void psxgl__wide_fill_(PsxGl *gl, int x, int y, int w, int h, uint16_t color);
void psxgl__wide_fill(PsxGl *gl, int x, int y, int w, int h, uint16_t color) {
    prof_enter(PROF_WIDE);
    psxgl__wide_fill_(gl, x, y, w, h, color);
    prof_leave();
}
static void psxgl__wide_fill_(PsxGl *gl, int x, int y, int w, int h, uint16_t color) {
    GlWide *wd = gl->wide;
    for (int i = 0; i < MAX_SCREENS; i++) {
        Screen *s = &wd->s[i];
        Box b;
        if (!s->used || !in_screen(s, x, y, w, h, &b))
            continue;
        float x0 = (float)(b.x0 - s->x + s->off), x1 = (float)(b.x1 + 1 - s->x + s->off);
        if (x <= s->x && x + w >= s->x + s->w) /* as wide as the screen: its sides too */
            x0 = 0, x1 = (float)s->iw;
        image_fill(gl, s, (color & 31) * 32 / 1023.0f, ((color >> 5) & 31) * 32 / 1023.0f,
                   ((color >> 10) & 31) * 32 / 1023.0f, (float)(color >> 15), x0, (float)(b.y0 - s->y), x1,
                   (float)(b.y1 + 1 - s->y));
    }
}

static void psxgl__wide_mirror_(PsxGl *gl, int x, int y, int w, int h, int upload);
void psxgl__wide_mirror(PsxGl *gl, int x, int y, int w, int h, int upload) {
    prof_enter(PROF_WIDE);
    psxgl__wide_mirror_(gl, x, y, w, h, upload);
    prof_leave();
}
static void psxgl__wide_mirror_(PsxGl *gl, int x, int y, int w, int h, int upload) {
    GlWide *wd = gl->wide;
    int S = gl->scale;
    int resolved = 0;
    for (int i = 0; i < MAX_SCREENS; i++) {
        Screen *s = &wd->s[i];
        Box b;
        if (!s->used || !in_screen(s, x, y, w, h, &b))
            continue;
        if (!resolved) {
            psxgl__resolve(gl);
            resolved = 1;
        }
        glUseProgram(wd->prog_copy);
        glUniform2i(wd->u_copy_delta, (s->x - s->off) * S, s->y * S);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, gl->hi_tex);
        float y0 = (float)(b.y0 - s->y), y1 = (float)(b.y1 + 1 - s->y);
        image_quad(gl, s, wd->prog_copy, (float)(b.x0 - s->x + s->off), y0, (float)(b.x1 + 1 - s->x + s->off), y1);
        /* a picture at the screen's edge: the side beyond it black */
        if (upload && b.x0 == s->x)
            image_fill(gl, s, 0, 0, 0, 0, 0, y0, (float)s->off, y1);
        if (upload && b.x1 == s->x + s->w - 1)
            image_fill(gl, s, 0, 0, 0, 0, (float)(s->iw - s->off), y0, (float)s->iw, y1);
    }
}

/* ------------------------------------------------------------------ */
/* the display */

/* the display's sides, in out's pixels; *s the live screen it shows, or NULL */
static int display_pad(const PsxGl *gl, Screen **live) {
    int nw, nh;
    psxgpu_display_size(&gl->disp, &nw, &nh);
    if (nw > 640)
        nw = 640;
    int off = psxgl_wide_off(gl, nw);
    int native = ((gl->disp.mode >> 4) & 1) || gl->disp.off;
    *live = NULL;
    if (!native) {
        for (int i = 0; i < MAX_SCREENS; i++) {
            Screen *s = &gl->wide->s[i];
            if (s->used && s->live && s->x == gl->disp.x && s->y == gl->disp.y && s->w == nw && s->h == nh &&
                s->off == off)
                *live = s;
        }
    }
    return native ? off : off * gl->scale;
}

int psxgl__wide_display_size(const PsxGl *gl, int *w, int *h) {
    Screen *s;
    int pad = display_pad(gl, &s);
    psxgpu_display_size(&gl->disp, w, h);
    if (*w > 640)
        *w = 640;
    if (*h > 512)
        *h = 512;
    if (!*w || !*h)
        return 0;
    if (!((gl->disp.mode >> 4) & 1) && !gl->disp.off) {
        *w *= gl->scale;
        *h *= gl->scale;
    }
    *w += 2 * pad;
    return 1;
}

int psxgl__wide_display(PsxGl *gl, int *wp, int *hp) {
    GlWide *wd = gl->wide;
    Screen *s;
    int pad = display_pad(gl, &s);
    if (!s)
        return psxgl__display_into(gl, pad, wp, hp);
    int S = gl->scale;
    psxgl_flush(gl);
    screen_resolve(s, S);
    int w = s->iw * S, h = s->h * S;
    psxgl__out_begin(gl, w, h);
    glDisable(GL_BLEND);
    glUseProgram(wd->prog_disp);
    psxgl__set_vsize(wd->prog_disp, (float)w, (float)h);
    glUniform2i(wd->u_disp_size, w, h);
    glUniform1i(glGetUniformLocation(wd->prog_disp, "u_true"), psxgl__true_color(gl));
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    static Quads q;
    psxgl__quad_add(&q, 0, 0, (float)w, (float)h);
    psxgl__quads_draw(gl, &q);
    *wp = w, *hp = h;
    return 1;
}
