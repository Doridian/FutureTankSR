/* FutureTankSR: the GPU's front end (gpu.h): GP0/GP1 words in, decoded
   commands out to the renderer.  Command formats from psx-spx, "GPU". */
#include "gpu.h"

#include <stdlib.h>
#include <string.h>

static inline int sext11(uint32_t v) { return (int)((v & 0x7FF) ^ 0x400) - 0x400; }

void psxgpu_display_size(const PsxDisplay *d, int *w, int *h) {
    static const int widths[4] = {256, 320, 512, 640};
    *w = (d->mode & 0x40) ? 368 : widths[d->mode & 3];
    int hh = d->y2 - d->y1;
    if (hh < 0)
        hh = 0;
    if ((d->mode & 0x24) == 0x24) /* 480 lines, interlaced */
        hh *= 2;
    *h = hh;
}

/* a texture page attribute (E1's bits 0-8 and 11, or a polygon's) */
static void set_tpage(PsxGpu *g, uint32_t tp) {
    g->st.tpage_x = (uint16_t)((tp & 0xF) * 64);
    g->st.tpage_y = (uint16_t)(((tp >> 4) & 1) * 256);
    g->st.abr = (tp >> 5) & 3;
    g->st.tex_depth = (tp >> 7) & 3;
    if (g->st.tex_depth == 3)
        g->st.tex_depth = 2;
    g->e1 = (g->e1 & ~0x9FFu) | (tp & 0x9FF);
    g->status = (g->status & ~0x81FFu) | (tp & 0x1FF) | ((tp & 0x800) << 4);
}

static void set_clut(PsxGpu *g, uint32_t clut) {
    g->st.clut_x = (uint16_t)((clut & 0x3F) * 16);
    g->st.clut_y = (uint16_t)((clut >> 6) & 0x1FF);
}

static void vertex_xy(const PsxGpu *g, PsxVertex *v, uint32_t xy) {
    v->x = sext11(xy) + g->st.ofs_x;
    v->y = sext11(xy >> 16) + g->st.ofs_y;
}

static void vertex_rgb(PsxVertex *v, uint32_t c) {
    v->r = c & 0xFF, v->g = (c >> 8) & 0xFF, v->b = (c >> 16) & 0xFF;
}

static void prim_begin(const PsxGpu *g, PsxPrim *p, uint32_t op) {
    memset(p, 0, sizeof *p);
    p->op = (uint8_t)op;
    p->hint = g->hint;
}

/* GP0(20-3F) */
static void cmd_polygon(PsxGpu *g) {
    uint32_t op = g->cmd[0] >> 24;
    PsxPrim p;
    prim_begin(g, &p, op);
    int shaded = (op >> 4) & 1, textured = (op >> 2) & 1;
    p.flags = (uint8_t)((shaded ? PSXPRIM_SHADED : 0) | (textured ? PSXPRIM_TEXTURED : 0) |
                        (textured && (op & 1) ? PSXPRIM_RAW : 0) | ((op & 2) ? PSXPRIM_SEMI : 0));
    p.nverts = (op & 8) ? 4 : 3;
    const uint32_t *w = g->cmd;
    uint32_t color = w[0];
    int i = 1;
    for (int k = 0; k < p.nverts; k++) {
        if (k > 0 && shaded)
            color = w[i++];
        vertex_rgb(&p.v[k], shaded ? color : w[0]);
        vertex_xy(g, &p.v[k], w[i++]);
        if (textured) {
            p.v[k].u = w[i] & 0xFF;
            p.v[k].v = (w[i] >> 8) & 0xFF;
            if (k == 0)
                set_clut(g, w[i] >> 16);
            else if (k == 1)
                set_tpage(g, w[i] >> 16);
            i++;
        }
    }
    p.st = g->st;
    g->prims++;
    if (g->r.polygon)
        g->r.polygon(g->r.ctx, &p);
}

/* a line segment, GP0(40-5F) */
static void emit_line(PsxGpu *g, uint32_t op, uint32_t c0, uint32_t xy0, uint32_t c1, uint32_t xy1) {
    PsxPrim p;
    prim_begin(g, &p, op);
    p.flags = (uint8_t)(((op & 0x10) ? PSXPRIM_SHADED : 0) | ((op & 2) ? PSXPRIM_SEMI : 0));
    p.nverts = 2;
    vertex_rgb(&p.v[0], c0);
    vertex_xy(g, &p.v[0], xy0);
    vertex_rgb(&p.v[1], (op & 0x10) ? c1 : c0);
    vertex_xy(g, &p.v[1], xy1);
    p.st = g->st;
    g->prims++;
    if (g->r.line)
        g->r.line(g->r.ctx, &p);
}

/* GP0(60-7F) */
static void cmd_rect(PsxGpu *g) {
    uint32_t op = g->cmd[0] >> 24;
    PsxPrim p;
    prim_begin(g, &p, op);
    int textured = (op >> 2) & 1;
    p.flags = (uint8_t)((textured ? PSXPRIM_TEXTURED : 0) | (textured && (op & 1) ? PSXPRIM_RAW : 0) |
                        ((op & 2) ? PSXPRIM_SEMI : 0));
    p.nverts = 1;
    int i = 1;
    uint32_t xy = g->cmd[i++];
    vertex_rgb(&p.v[0], g->cmd[0]);
    /* the offset is added before the 11-bit wrap here */
    p.v[0].x = sext11(xy + (uint32_t)g->st.ofs_x);
    p.v[0].y = sext11((xy >> 16) + (uint32_t)g->st.ofs_y);
    if (textured) {
        uint32_t uvc = g->cmd[i++];
        p.v[0].u = uvc & 0xFF;
        p.v[0].v = (uvc >> 8) & 0xFF;
        set_clut(g, uvc >> 16);
    }
    switch ((op >> 3) & 3) {
    case 0:
        p.w = g->cmd[i] & 0x3FF;
        p.h = (g->cmd[i] >> 16) & 0x1FF;
        break;
    case 1:
        p.w = p.h = 1;
        break;
    case 2:
        p.w = p.h = 8;
        break;
    default:
        p.w = p.h = 16;
        break;
    }
    p.st = g->st;
    g->prims++;
    if (g->r.rect)
        g->r.rect(g->r.ctx, &p);
}

/* GP0(02): ignores the drawing area, offset and mask bit */
static void cmd_fill(PsxGpu *g) {
    uint32_t c = g->cmd[0];
    uint16_t v = (uint16_t)(((c & 0xFF) >> 3) | (((c >> 8) & 0xFF) >> 3) << 5 | (((c >> 16) & 0xFF) >> 3) << 10);
    int x = g->cmd[1] & 0x3F0, y = (g->cmd[1] >> 16) & 0x3FF;
    int w = ((g->cmd[2] & 0x3FF) + 0xF) & ~0xF, h = (g->cmd[2] >> 16) & 0x1FF;
    g->prims++;
    if (w && h && g->r.fill)
        g->r.fill(g->r.ctx, x & 1023, y & 511, w, h, v);
}

static inline int xfer_w(uint32_t v) { return (int)(((v & 0xFFFF) - 1) & 0x3FF) + 1; }
static inline int xfer_h(uint32_t v) { return (int)(((v >> 16) - 1) & 0x1FF) + 1; }

static void cmd_copy(PsxGpu *g) {
    g->prims++;
    if (g->r.vram_copy)
        g->r.vram_copy(g->r.ctx, g->cmd[1] & 0x3FF, (g->cmd[1] >> 16) & 0x1FF, g->cmd[2] & 0x3FF,
                       (g->cmd[2] >> 16) & 0x1FF, xfer_w(g->cmd[3]), xfer_h(g->cmd[3]), g->st.mask_set,
                       g->st.mask_check);
}

static void xfer_start(PsxGpu *g, int kind) {
    g->xfer_x = g->cmd[1] & 0x3FF;
    g->xfer_y = (g->cmd[1] >> 16) & 0x1FF;
    g->xfer_w = xfer_w(g->cmd[2]);
    g->xfer_h = xfer_h(g->cmd[2]);
    g->xfer_size = (size_t)g->xfer_w * g->xfer_h;
    g->xfer_pos = 0;
    if (!g->xfer_buf)
        g->xfer_buf = malloc(PSXGPU_VRAM_W * PSXGPU_VRAM_H * sizeof *g->xfer_buf);
    if (!g->xfer_buf)
        abort();
    g->xfer = kind;
    if (kind == 2) {
        /* the whole rectangle at once: nothing can draw before it is read */
        if (g->r.vram_read)
            g->r.vram_read(g->r.ctx, g->xfer_x, g->xfer_y, g->xfer_w, g->xfer_h, g->xfer_buf);
        else
            memset(g->xfer_buf, 0, g->xfer_size * sizeof *g->xfer_buf);
    }
}

/* a CPU-to-VRAM transfer handed over, whole or as far as it got */
static void xfer_flush(PsxGpu *g) {
    int rows = (int)(g->xfer_pos / (size_t)g->xfer_w);
    if (g->r.vram_write && rows)
        g->r.vram_write(g->r.ctx, g->xfer_x, g->xfer_y, g->xfer_w, rows, g->xfer_buf, g->st.mask_set,
                        g->st.mask_check);
    int part = (int)(g->xfer_pos % (size_t)g->xfer_w);
    if (g->r.vram_write && part)
        g->r.vram_write(g->r.ctx, g->xfer_x, g->xfer_y + rows, part, 1, g->xfer_buf + (size_t)rows * g->xfer_w,
                        g->st.mask_set, g->st.mask_check);
    g->xfer = 0;
}

static void xfer_word(PsxGpu *g, uint32_t w) {
    for (int half = 0; half < 2 && g->xfer_pos < g->xfer_size; half++)
        g->xfer_buf[g->xfer_pos++] = (uint16_t)(w >> (16 * half));
    if (g->xfer_pos == g->xfer_size)
        xfer_flush(g);
}

uint32_t psxgpu_read(PsxGpu *g) {
    if (g->xfer != 2)
        return g->read_latch;
    uint32_t w = 0;
    for (int half = 0; half < 2 && g->xfer_pos < g->xfer_size; half++)
        w |= (uint32_t)g->xfer_buf[g->xfer_pos++] << (16 * half);
    if (g->xfer_pos == g->xfer_size)
        g->xfer = 0;
    g->read_latch = w;
    return w;
}

/* the words a command takes, 0 for a polyline (variable) */
static int cmd_words(uint32_t op) {
    switch (op >> 5) {
    case 1: { /* polygon */
        int n = (op & 8) ? 4 : 3, tex = (op >> 2) & 1, sh = (op >> 4) & 1;
        return 1 + n * (1 + tex) + (sh ? n - 1 : 0);
    }
    case 2: /* line */
        if (op & 8)
            return 0;
        return (op & 0x10) ? 4 : 3;
    case 3: { /* rectangle */
        int n = 2 + ((op >> 2) & 1);
        return ((op >> 3) & 3) == 0 ? n + 1 : n;
    }
    case 4: /* VRAM to VRAM */
        return 4;
    case 5: /* CPU to VRAM */
    case 6: /* VRAM to CPU */
        return 3;
    default:
        return op == 0x02 ? 3 : 1;
    }
}

static void cmd_env(PsxGpu *g, uint32_t w) {
    switch (w >> 24) {
    case 0xE1:
        set_tpage(g, w);
        g->e1 = w & 0x3FFF;
        g->st.dither = (w >> 9) & 1;
        g->st.draw_to_display = (w >> 10) & 1;
        g->st.rect_flip_x = (w >> 12) & 1;
        g->st.rect_flip_y = (w >> 13) & 1;
        g->status = (g->status & ~0x87FFu) | (w & 0x7FF) | ((w & 0x800) << 4);
        break;
    case 0xE2:
        g->e2 = w & 0xFFFFF;
        g->st.tw_mask_x = w & 31;
        g->st.tw_mask_y = (w >> 5) & 31;
        g->st.tw_ofs_x = (w >> 10) & 31;
        g->st.tw_ofs_y = (w >> 15) & 31;
        break;
    case 0xE3:
        g->e3 = w & 0xFFFFF;
        g->st.clip_x0 = w & 0x3FF;
        g->st.clip_y0 = (w >> 10) & 0x3FF;
        break;
    case 0xE4:
        g->e4 = w & 0xFFFFF;
        g->st.clip_x1 = w & 0x3FF;
        g->st.clip_y1 = (w >> 10) & 0x3FF;
        break;
    case 0xE5:
        g->e5 = w & 0x3FFFFF;
        g->st.ofs_x = (int16_t)sext11(w);
        g->st.ofs_y = (int16_t)sext11(w >> 11);
        break;
    case 0xE6:
        g->e6 = w & 3;
        g->st.mask_set = (w & 1) ? 0x8000 : 0;
        g->st.mask_check = (w & 2) ? 0x8000 : 0;
        g->status = (g->status & ~0x1800u) | ((w & 3) << 11);
        break;
    case 0x1F:
        g->status |= 1u << 24;
        break;
    default: /* NOPs, 01 (clear the texture cache) */
        break;
    }
}

static void execute(PsxGpu *g) {
    uint32_t op = g->cmd[0] >> 24;
    switch (op >> 5) {
    case 1:
        cmd_polygon(g);
        break;
    case 2: {
        int sh = (op >> 4) & 1;
        emit_line(g, op, g->cmd[0], g->cmd[1], sh ? g->cmd[2] : g->cmd[0], g->cmd[sh ? 3 : 2]);
        break;
    }
    case 3:
        cmd_rect(g);
        break;
    case 4:
        cmd_copy(g);
        break;
    case 5:
        xfer_start(g, 1);
        break;
    case 6:
        xfer_start(g, 2);
        break;
    default:
        if (op == 0x02)
            cmd_fill(g);
        else
            cmd_env(g, g->cmd[0]);
        break;
    }
}

/* A polyline: cmd[0] the command and the last point's colour, cmd[1] its
   position, cmd[2..] the next point (its colour, if shaded, and its
   position); a segment is drawn as each point completes, until a word with
   (w & 0xF000F000) == 0x50005000 where a point would start, from the third
   point on. */
static void polyline_word(PsxGpu *g, uint32_t w) {
    uint32_t op = g->cmd[0] >> 24;
    int sh = (op >> 4) & 1;
    if (g->poly_line >= 2 && g->cmd_len == 2 && (w & 0xF000F000) == 0x50005000) {
        g->poly_line = 0;
        g->cmd_len = 0;
        return;
    }
    g->cmd[g->cmd_len++] = w;
    if (g->cmd_len == 3 + sh) {
        uint32_t c1 = sh ? g->cmd[2] : g->cmd[0], xy1 = g->cmd[2 + sh];
        emit_line(g, op, g->cmd[0], g->cmd[1], c1, xy1);
        g->cmd[0] = (g->cmd[0] & 0xFF000000) | (c1 & 0xFFFFFF);
        g->cmd[1] = xy1;
        g->cmd_len = 2;
        g->poly_line++;
    }
}

void psxgpu_gp0(PsxGpu *g, uint32_t w) {
    if (g->xfer == 1) {
        xfer_word(g, w);
        return;
    }
    if (g->poly_line) {
        polyline_word(g, w);
        return;
    }
    if (g->cmd_len == 0) {
        int n = cmd_words(w >> 24);
        if (n == 0) {
            g->poly_line = 1;
            g->cmd[0] = w;
            g->cmd_len = 1;
            return;
        }
        g->cmd_need = n;
    }
    g->cmd[g->cmd_len++] = w;
    if (g->cmd_len == g->cmd_need) {
        g->cmd_len = 0;
        execute(g);
    }
}

void psxgpu_gp0_words(PsxGpu *g, const uint32_t *words, size_t n) {
    for (size_t i = 0; i < n; i++)
        psxgpu_gp0(g, words[i]);
}

static void display_changed(PsxGpu *g) {
    if (g->r.display)
        g->r.display(g->r.ctx, &g->disp);
}

static void cmd_reset(PsxGpu *g) {
    if (g->xfer == 1)
        xfer_flush(g);
    g->xfer = 0;
    g->cmd_len = 0;
    g->poly_line = 0;
}

void psxgpu_reset(PsxGpu *g) {
    cmd_reset(g);
    for (uint32_t c = 0xE1; c <= 0xE6; c++)
        cmd_env(g, c << 24);
    g->status = 0x14802000;
    g->disp = (PsxDisplay){0, 0, 0x200, 0xC00, 0x10, 0x100, 0, 1};
    display_changed(g);
}

void psxgpu_init(PsxGpu *g, const PsxRenderer *r) {
    memset(g, 0, sizeof *g);
    if (r)
        g->r = *r;
    /* (the transfers' buffer at once: the same for the whole run, so a
       snapshot of the state that points to it never points elsewhere) */
    g->xfer_buf = malloc(PSXGPU_VRAM_W * PSXGPU_VRAM_H * sizeof *g->xfer_buf);
    psxgpu_reset(g);
}

void psxgpu_free(PsxGpu *g) {
    free(g->xfer_buf);
    g->xfer_buf = NULL;
}

void psxgpu_gp1(PsxGpu *g, uint32_t w) {
    switch ((w >> 24) & 0x3F) {
    case 0x00:
        psxgpu_reset(g);
        break;
    case 0x01:
        cmd_reset(g);
        break;
    case 0x02:
        g->status &= ~(1u << 24);
        break;
    case 0x03:
        g->disp.off = w & 1;
        g->status = (g->status & ~(1u << 23)) | ((w & 1) << 23);
        display_changed(g);
        break;
    case 0x04:
        g->status = (g->status & ~(3u << 29)) | ((w & 3) << 29);
        break;
    case 0x05:
        g->disp.x = w & 0x3FF;
        g->disp.y = (w >> 10) & 0x1FF;
        display_changed(g);
        break;
    case 0x06:
        g->disp.x1 = w & 0xFFF;
        g->disp.x2 = (w >> 12) & 0xFFF;
        display_changed(g);
        break;
    case 0x07:
        g->disp.y1 = w & 0x3FF;
        g->disp.y2 = (w >> 10) & 0x3FF;
        display_changed(g);
        break;
    case 0x08:
        g->disp.mode = w & 0x7F;
        g->status = (g->status & ~0x7F4000u) | ((w & 0x3F) << 17) | ((w & 0x40) << 10);
        display_changed(g);
        break;
    case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17:
    case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E: case 0x1F:
        switch (w & 7) {
        case 2: g->read_latch = g->e2; break;
        case 3: g->read_latch = g->e3; break;
        case 4: g->read_latch = g->e4; break;
        case 5: g->read_latch = g->e5; break;
        case 7: g->read_latch = 2; break;
        default: break;
        }
        break;
    default:
        break;
    }
}

uint32_t psxgpu_status(const PsxGpu *g) {
    uint32_t s = g->status & ~(0xFu << 25);
    s |= 1u << 26 | 1u << 28;     /* ready for a command, for DMA */
    if (g->xfer == 2)
        s |= 1u << 27;            /* ready to send VRAM */
    switch ((s >> 29) & 3) {      /* the DMA request bit */
    case 1: case 2: s |= 1u << 25; break;
    case 3: if (g->xfer == 2) s |= 1u << 25; break;
    default: break;
    }
    return s;
}
