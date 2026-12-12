/* FutureTankSR: --hd-text's side in the host (docs/FONTS.md).  Which of the
 * primitives libgpu sends are the game's characters, read from the game's
 * own font tables; port/gpu/gl_text.c draws them from an outline font.
 *
 * The game draws every string with 4B16C's func_800628CC: one POLY_FT4 a
 * character, its clut and tpage those of the font's image (D_801F85A4[
 * font->unk8]), its u, v the image's corner plus the character's cell
 * (font->unk4[c - font->unk0]), the cell's width and the font's height.
 * So a POLY_FT4 whose clut, tpage and texture rectangle are exactly one
 * cell of one of the three fonts (D_80085CDC, D_80085CD0, D_80085CC4, set
 * up by 28D28's func_80038D54) is that character; nothing in src/ changes,
 * the game's variables are only read.  The hint libgpu attaches to the
 * primitive (libgpu_port_set_prim_hint) is a PsxGlGlyph of a static table,
 * valid for as long as the renderer keeps it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "game/globals.h"
#include "game/text.h"
#include "psyq/libgpu.h"

#include "hdtext.h"
#include "host.h"
#include "libgpu_port.h"
#include "gpu_gl.h"

int hdtext_on = -1;
const char *hdtext_font_path;

/* the built-in font (CMake embeds port/fonts/Rajdhani-Bold.ttf) */
extern const unsigned char hdtext_builtin_ttf[];
extern const unsigned int hdtext_builtin_ttf_len;

/* the fonts, in docs/FONTS.md's order: 0 the large, 1 the medium, 2 the small */
static UnkStruct_80085CC4 *const fonts[HDTEXT_FONTS] = {&D_80085CDC, &D_80085CD0, &D_80085CC4};

#define CHARS 128
static PsxGlGlyph glyphs[HDTEXT_FONTS][CHARS];

/* the character of font f whose cell is at u, v (from the image's corner),
   w wide; -1 if none.  Lower case has the capitals' cells: the capital. */
static int find_char(const UnkStruct_80085CC4 *f, int u, int v, int w) {
    int c;

    for (c = f->unk0; c < CHARS; c++) {
        const UnkStruct_80085CC4_4 *cell = &f->unk4[c - f->unk0];
        if (cell->unk2 == w && cell->unk0 == u && cell->unk1 == v)
            return c;
        if (c == 'z')       /* (the tables end there) */
            break;
    }
    return -1;
}

static const void *hint(const void *prim) {
    const POLY_FT4 *p = prim;
    int k;

    if ((p->code & 0xFC) != 0x2C || p->tag.len != 9 || D_801F85A4 == NULL)
        return NULL;
    for (k = 0; k < HDTEXT_FONTS; k++) {
        const UnkStruct_80085CC4 *f = fonts[k];
        const UnkStruct_801F85A4 *img;
        int c, w;

        if (f->unk4 == NULL || f->unk8 < 0)
            continue;
        img = &D_801F85A4[f->unk8];
        if (p->clut != img->unk0[0] || p->tpage != img->unk20)
            continue;
        w = p->u1 - p->u0 + 1;
        if (p->u2 != p->u0 || p->u3 != p->u1 || p->v1 != p->v0 || p->v3 != p->v2 || p->v2 - p->v0 != f->unk1)
            continue;
        c = find_char(f, p->u0 - img->unk24[0], p->v0 - img->unk24[1], w);
        if (c < 0)
            continue;
        if (!glyphs[k][c].magic) {
            glyphs[k][c].magic = PSXGL_GLYPH_MAGIC;
            glyphs[k][c].font = (uint8_t)k;
            glyphs[k][c].ch = (uint8_t)c;
            glyphs[k][c].cell_w = (uint8_t)w;
            glyphs[k][c].cell_h = f->unk1;
        }
        return &glyphs[k][c];
    }
    return NULL;
}


/* The small font's glyphs (font 2, D_80085CC4) have a drop shadow drawn
   into them: below and right of the ink, a texel of intensity 3 of the
   CLUT's 15 (the image's grey ramp: 0x3DEF the brightest), where the large
   and the medium fonts have only their anti-aliased edges. */
void hdtext_shadow(int f, int *dx, int *dy, int *level) {
    *dx = *dy = *level = 0;
    if (f == 2) {
        *dx = 1;
        *dy = 1;
        *level = 3;
    }
}

const unsigned char *hdtext_font(void) {
    static unsigned char *data;
    static int tried;
    FILE *f;
    long n = -1;

    if (!hdtext_font_path)
        return hdtext_builtin_ttf;
    if (!tried) {
        tried = 1;
        f = fopen(hdtext_font_path, "rb");
        if (f && !fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET)) {
            data = malloc((size_t) n);
            if (data && fread(data, 1, (size_t) n, f) != (size_t) n) {
                free(data);
                data = NULL;
            }
        }
        if (f)
            fclose(f);
        if (!data)
            port_log("hd-text: can't read %s: the built-in font\n", hdtext_font_path);
    }
    return data ? data : hdtext_builtin_ttf;
}

void hdtext_attach(void) {
    libgpu_port_set_prim_hint(hdtext_on == 1 ? hint : NULL);
}
