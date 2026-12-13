/* FutureTankSR: resource packs and --dump-textures, the host's side
   (docs/PORT.md, "Resource packs"; the renderers' side is port/gpu/texpack.c,
   drawn by gl_pack.c and gpu_soft.c).

   A pack is a directory or a zip with a pack.yaml at its root:

     format: 1                  (required)
     name: My textures          (optional, for the log)
     textures:                  (optional: a texture's PNG elsewhere than
       t4-0123456789abcdef-...: menus/title.png      textures/NAME.png,
       t4-fedcba9876543210: {file: land/a.png, ref: land/a.ref.png})

   and the PNGs, textures/NAME.png, NAME a texture's name as texpack.c
   makes it from what the game uploaded (t4-<texels>-<clut>, t4-<texels>,
   t8-..., t15-<texels>).  A PNG is the texture k times as wide and high
   (any whole k), RGBA (or anything stb_image reads as such); alpha is
   coverage, 0 transparent.  An any-CLUT texture's (t4-<texels>, t8-...)
   may have its reference image beside it, textures/NAME.ref.png (or the
   manifest's ref:): the texture as the replacement was painted against,
   the original's size (the dump's picture); the replacement is then drawn
   relative to the colours each polygon's CLUT gives the texels (the fog,
   the lighting, animated CLUTs: texpack.c's rel_gain).  --dump-textures
   DIR writes every texture the game is seen to use there under those
   names, the size of the original:
   the starting point for a pack (port/tools/make_pack.py makes one of a
   dump).

   Packs: those in the user's data directory's packs/ (a window's run
   only, unless --no-user-packs; in name order), then each --pack in
   order; a texture is taken from the last pack that has it.  Headless runs
   take only --pack's, so a test never depends on what the user has
   installed (as with the memory cards).

   The packs change pictures only: the renderer draws from them, the game
   is never told (docs/PORT.md, "Resource packs", has the proof). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#else
#include <dirent.h>
#endif

#include "host.h"
#include "pack.h"
#include "gpu_soft.h"
#include "texpack.h"

#include "../third_party/stb/stb_image.h"
#include "../third_party/stb/stb_image_write.h"

#define MAX_PACKS 32

static const char *opt_packs[MAX_PACKS];
static int nopt_packs;
static int user_packs = 1;
static const char *dump_dir;
static int filter2d = -1;      /* --2d-filter (-1: the default, sharp) */

typedef struct {
    char *path;
    pack_files *f;
    ynode *yaml;
    ynode *textures;           /* the manifest's map, or NULL */
} Pack;

static Pack packs[MAX_PACKS];
static int npacks;

typedef struct {
    char *name;
    uint8_t *rgba;
    int k;
} Img;

static Img *imgs;
static int nimgs, cap_imgs;

int host_pack_option(int argc, char **argv, int *i) {
    const char *a = argv[*i];

    if (strcmp(a, "--pack") == 0 && *i + 1 < argc) {
        if (nopt_packs < MAX_PACKS)
            opt_packs[nopt_packs++] = argv[*i + 1];
        else
            port_log("pack: more than %d packs: %s left out\n", MAX_PACKS, argv[*i + 1]);
        ++*i;
        return 1;
    }
    if (strcmp(a, "--no-user-packs") == 0) {
        user_packs = 0;
        return 1;
    }
    if (strcmp(a, "--dump-textures") == 0 && *i + 1 < argc) {
        dump_dir = argv[++*i];
        return 1;
    }
    if (strcmp(a, "--2d-filter") == 0 && *i + 1 < argc) {
        const char *v = argv[++*i];
        filter2d = !strcmp(v, "nearest") ? 0 : !strcmp(v, "sharp") ? 1 : !strcmp(v, "xbr") ? 2 : -2;
        if (filter2d == -2)
            port_fatal("--2d-filter %s: nearest, sharp or xbr\n", v);
        return 1;
    }
    return 0;
}

/* ---- the packs ------------------------------------------------------------ */

static void open_pack(const char *path) {
    char err[256];
    pack_files *f;
    uint8_t *y;
    size_t len;
    ynode *doc;
    long long fmt = 0;

    if (npacks == MAX_PACKS) {
        port_log("pack: more than %d packs: %s left out\n", MAX_PACKS, path);
        return;
    }
    f = pack_open(path, err, sizeof err);
    if (!f) {
        port_log("pack: %s\n", err);
        return;
    }
    y = pack_read(f, "pack.yaml", &len);
    doc = y ? yaml_parse((const char *) y, len, err, sizeof err) : NULL;
    free(y);
    if (!doc) {
        port_log("pack: %s: pack.yaml: %s\n", path, y ? err : "can't read it");
        pack_close(f);
        return;
    }
    if (!yint(ymap(doc, "format"), &fmt) || fmt != 1) {
        port_log("pack: %s: not a FutureTankSR resource pack of format 1 (pack.yaml's format)\n", path);
        yaml_free(doc);
        pack_close(f);
        return;
    }
    packs[npacks].path = strdup(path);
    packs[npacks].f = f;
    packs[npacks].yaml = doc;
    packs[npacks].textures = ymap(doc, "textures");
    if (packs[npacks].textures && packs[npacks].textures->type != Y_MAP)
        packs[npacks].textures = NULL;
    {
        ynode *n = ymap(doc, "name");
        port_log("pack: %s%s%s%s\n", path, n && n->type == Y_SCALAR ? " (" : "",
                 n && n->type == Y_SCALAR ? n->str : "", n && n->type == Y_SCALAR ? ")" : "");
    }
    npacks++;
}

/* the user's data directory (cards.c's), with sub appended */
static int data_path(char *out, size_t n, const char *sub) {
    const char *base = NULL;
    char buf[1024];

#ifdef _WIN32
    base = getenv("APPDATA");
    if (!base)
        return 0;
    snprintf(out, n, "%s\\FutureTankSR\\%s", base, sub);
    (void) buf;
    return 1;
#else
    const char *xdg = getenv("XDG_DATA_HOME");
    const char *home = getenv("HOME");

    if (xdg && *xdg) {
        base = xdg;
    } else if (home && *home) {
        snprintf(buf, sizeof(buf), "%s/.local/share", home);
        base = buf;
    }
    if (!base)
        return 0;
    snprintf(out, n, "%s/futuretanksr/%s", base, sub);
    return 1;
#endif
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(char *const *) a, *(char *const *) b);
}

/* the packs in the user's packs directory: its zips and its directories
   (with a pack.yaml), in name order */
static void open_user_packs(void) {
    char dir[1100];
    char *names[MAX_PACKS];
    int n = 0;

    if (!data_path(dir, sizeof dir, "packs"))
        return;
#ifdef _WIN32
    {
        char pat[1200];
        struct _finddata_t fd;
        intptr_t h;

        snprintf(pat, sizeof pat, "%s\\*", dir);
        h = _findfirst(pat, &fd);
        if (h == -1)
            return;
        do {
            if (fd.name[0] != '.' && n < MAX_PACKS)
                names[n++] = strdup(fd.name);
        } while (_findnext(h, &fd) == 0);
        _findclose(h);
    }
#else
    {
        DIR *d = opendir(dir);
        struct dirent *e;

        if (!d)
            return;
        while ((e = readdir(d)) != NULL)
            if (e->d_name[0] != '.' && n < MAX_PACKS)
                names[n++] = strdup(e->d_name);
        closedir(d);
    }
#endif
    qsort(names, (size_t) n, sizeof names[0], cmp_str);
    for (int i = 0; i < n; i++) {
        char path[1400];
        size_t l = strlen(names[i]);
        FILE *f;

        snprintf(path, sizeof path, "%s/%s/pack.yaml", dir, names[i]);
        f = fopen(path, "rb");
        if (f) {
            fclose(f);
            snprintf(path, sizeof path, "%s/%s", dir, names[i]);
            open_pack(path);
        } else if (l > 4 && (!strcmp(names[i] + l - 4, ".zip") || !strcmp(names[i] + l - 4, ".ZIP"))) {
            snprintf(path, sizeof path, "%s/%s", dir, names[i]);
            open_pack(path);
        }
        free(names[i]);
    }
}

/* ---- the renderer's callbacks ---------------------------------------------- */

/* the file of NAME's `what` (NULL: its PNG, else "ref") in pack i: the
   manifest's (NAME: FILE, or NAME: {file: FILE, ref: FILE}), else
   textures/NAME.png or textures/NAME.ref.png */
static void file_of(int i, const char *name, const char *what, char *file, size_t n) {
    ynode *m = ymap(packs[i].textures, name);

    if (m && m->type == Y_MAP)
        m = ymap(m, what ? what : "file");
    else if (what)
        m = NULL;
    if (m && m->type == Y_SCALAR)
        snprintf(file, n, "%s", m->str);
    else
        snprintf(file, n, "textures/%s%s%s.png", name, what ? "." : "", what ? what : "");
}

static const uint8_t *find(void *ctx, const char *name, int w, int h, int *k) {
    char file[300];

    (void) ctx;
    for (int i = 0; i < nimgs; i++)
        if (imgs[i].name && !strcmp(imgs[i].name, name)) {
            *k = imgs[i].k;
            return imgs[i].rgba;
        }
    for (int i = npacks - 1; i >= 0; i--) {
        size_t len;
        uint8_t *png;
        int pw, ph, comp;
        uint8_t *rgba;

        file_of(i, name, NULL, file, sizeof file);
        png = pack_read(packs[i].f, file, &len);
        if (!png)
            continue;
        rgba = stbi_load_from_memory(png, (int) len, &pw, &ph, &comp, 4);
        free(png);
        if (!rgba) {
            port_log("pack: %s: %s isn't a PNG it can read\n", packs[i].path, file);
            continue;
        }
        if (pw < w || pw % w || ph % h || pw / w != ph / h) {
            port_log("pack: %s: %s is %dx%d, not a whole multiple of the texture's %dx%d\n", packs[i].path, file, pw,
                     ph, w, h);
            stbi_image_free(rgba);
            continue;
        }
        if (nimgs == cap_imgs) {
            cap_imgs = cap_imgs ? 2 * cap_imgs : 64;
            imgs = realloc(imgs, (size_t) cap_imgs * sizeof *imgs);
        }
        imgs[nimgs].name = strdup(name);
        imgs[nimgs].rgba = rgba;
        imgs[nimgs].k = pw / w;
        *k = pw / w;
        return imgs[nimgs++].rgba;
    }
    return NULL;
}

/* an any-CLUT replacement's reference image: from the pack that has its
   PNG (the last one), NAME.ref.png beside it (or the manifest's ref:), the
   original's size: the texture as the replacement was painted against
   (the dump's picture) */
static const uint8_t *find_ref(void *ctx, const char *name, int w, int h) {
    char file[300];

    (void) ctx;
    for (int i = npacks - 1; i >= 0; i--) {
        size_t len;
        uint8_t *png, *rgba;
        int pw, ph, comp;

        file_of(i, name, NULL, file, sizeof file);
        if (!pack_has(packs[i].f, file))
            continue;
        file_of(i, name, "ref", file, sizeof file);
        png = pack_read(packs[i].f, file, &len);
        if (!png)
            return NULL;
        rgba = stbi_load_from_memory(png, (int) len, &pw, &ph, &comp, 4);
        free(png);
        if (!rgba || pw != w || ph != h) {
            port_log("pack: %s: %s isn't the texture's reference image (%dx%d)\n", packs[i].path, file, w, h);
            if (rgba)
                stbi_image_free(rgba);
            return NULL;
        }
        if (nimgs == cap_imgs) {
            cap_imgs = cap_imgs ? 2 * cap_imgs : 64;
            imgs = realloc(imgs, (size_t) cap_imgs * sizeof *imgs);
        }
        imgs[nimgs].name = NULL; /* (not a replacement find() returns) */
        imgs[nimgs].rgba = rgba;
        imgs[nimgs].k = 1;
        return imgs[nimgs++].rgba;
    }
    return NULL;
}

static void write_cb(void *ctx, void *data, int size) {
    fwrite(data, 1, (size_t) size, (FILE *) ctx);
}

static void make_dir(const char *path) {
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0777);
#endif
}

static int ndumped;

static void dump(void *ctx, const char *name, int w, int h, const uint8_t *rgba) {
    char path[1400];
    FILE *f;

    (void) ctx;
    snprintf(path, sizeof path, "%s/%s.png", dump_dir, name);
    f = fopen(path, "wb");
    if (!f) {
        port_log("dump-textures: can't write %s\n", path);
        return;
    }
    stbi_write_png_to_func(write_cb, f, w, h, 4, rgba, w * 4);
    fclose(f);
    ndumped++;
}

static const PsxPackHost pack_host = {NULL, find, dump, find_ref};

/* the packs opened (once), the dump's directory made: whether there is
   anything to do */
static int open_all(void) {
    static int opened;

    if (!opened) {
        opened = 1;
        if (user_packs && !host_headless)
            open_user_packs();
        for (int i = 0; i < nopt_packs; i++)
            open_pack(opt_packs[i]);
        if (dump_dir)
            make_dir(dump_dir);
    }
    return npacks || dump_dir;
}

static void log_unnamed(const uint64_t *u) {
    port_log("dump-textures: textured polygons named by no upload: %llu over VRAM drawn into, %llu across "
             "uploads, %llu under uploads under 4x4, %llu inside uploads changed since, %llu outside them\n",
             (unsigned long long) u[0], (unsigned long long) u[1], (unsigned long long) u[2],
             (unsigned long long) u[3], (unsigned long long) u[4]);
}

/* the software renderer's pack (texpack.c's, through its hooks: psxpack_soft) */
static PsxPack *soft_pack;
static PsxSoft *soft_r;

static void soft_at_exit(void) {
    if (npacks)
        port_log("pack: %d replacements loaded, %llu polygons and %llu uploads drawn from them (the software "
                 "renderer)\n",
                 (int) psxpack_loaded(soft_pack), (unsigned long long) soft_r->repl_prims,
                 (unsigned long long) psxpack_soft_uploads(soft_pack));
    if (dump_dir) {
        ndumped = 0;
        psxpack_dump(soft_pack);
        port_log("dump-textures: %d textures written to %s\n", ndumped, dump_dir);
        log_unnamed(psxpack_soft_unnamed(soft_pack));
    }
}

void host_pack_attach_soft(PsxSoft *s) {
    if (!s || soft_pack || !open_all())
        return;
    soft_pack = psxpack_new();
    if (!soft_pack)
        return;
    /* (no atlas: an entry as large as its replacement) */
    psxpack_set(soft_pack, &pack_host, npacks > 0, dump_dir != NULL, s->vram, 1 << 14);
    soft_r = s;
    psxsoft_set_pack(s, psxpack_soft(soft_pack));
    atexit(soft_at_exit);
}

#ifdef PORT_HAVE_GL
#include "gpu_gl.h"

static struct PsxGl *pack_gl;

static void pack_at_exit(void) {
    const PsxGlStats *s = psxgl_stats(pack_gl);

    if (npacks)
        port_log("pack: %d replacements loaded, %llu triangles and %llu uploads drawn from them (%llu batches, "
                 "%llu CLUT relations)\n",
                 (int) s->pack_textures, (unsigned long long) s->pack_tris, (unsigned long long) s->pack_uploads,
                 (unsigned long long) s->batches, (unsigned long long) s->pack_rels);
    if (dump_dir) {
        ndumped = 0;
        psxgl_pack_dump(pack_gl);
        port_log("dump-textures: %d textures written to %s\n", ndumped, dump_dir);
        log_unnamed(s->pack_unnamed);
    }
}

void host_pack_attach(struct PsxGl *gl) {
    psxgl_set_2d_filter(gl, filter2d >= 0 ? filter2d : PSXGL_2D_SHARP);
    if (!open_all())
        return;
    pack_gl = gl;
    atexit(pack_at_exit);
    psxgl_pack_set(gl, &pack_host, npacks > 0, dump_dir != NULL);
}
#else
void host_pack_attach(struct PsxGl *gl) {
    (void) gl;
}
#endif
