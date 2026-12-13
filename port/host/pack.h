/*
 * Resource packs (docs/PORT.md, "Resource packs"): replacement textures for
 * the GL renderer, named by what the game uploads (port/gpu/gl_pack.c), in
 * a directory or a zip with a pack.yaml (pack.c), read through the zip
 * reader (pack_zip.c) and the YAML parser (pack_yaml.c), the PNGs through
 * stb_image and written through stb_image_write (pack_stb.c).
 *
 * pack_zip.c's and pack_yaml.c's interfaces are DozerEncore's and Fuse64's
 * port/host/pack.h (the same author's, AGPL-3.0).
 */
#ifndef PORT_PACK_H
#define PORT_PACK_H

#include <stddef.h>
#include <stdint.h>

/* ---- pack.c ---------------------------------------------------------------- */

/* the options (main.c): --pack PATH (each one later overrides the earlier
   ones, and the user's packs directory's), --no-user-packs, --dump-textures
   DIR, --2d-filter nearest|sharp|xbr (1 when argv[*i] is one of them, *i
   moved past its value) */
int host_pack_option(int argc, char **argv, int *i);
/* the GL renderer made (video_gl.c): the packs opened, the renderer told */
struct PsxGl;
void host_pack_attach(struct PsxGl *gl);
/* the software renderer made (video.c): the packs opened, its hooks set */
struct PsxSoft;
void host_pack_attach_soft(struct PsxSoft *s);

/* ---- pack_zip.c ------------------------------------------------------------ */

typedef struct pack_files pack_files;
pack_files *pack_open(const char *path, char *err, size_t errlen);   /* zip or directory */
/* the same with another file marking the root (mods.c's mod.yaml) */
pack_files *pack_open_marker(const char *path, const char *marker, char *err, size_t errlen);
/* a file's contents (malloc'd, NUL-terminated past *len), or NULL if absent */
uint8_t *pack_read(pack_files *f, const char *name, size_t *len);
int pack_has(pack_files *f, const char *name);
void pack_close(pack_files *f);
uint32_t pack_crc32(const uint8_t *p, size_t n);

/* ---- pack_yaml.c ----------------------------------------------------------- */

enum { Y_NULL, Y_SCALAR, Y_SEQ, Y_MAP };
typedef struct ynode ynode;
struct ynode {
    int type;
    int line;
    int quoted;         /* a scalar written in quotes (never a number or null) */
    char *str;          /* Y_SCALAR */
    int n;              /* Y_SEQ, Y_MAP: items */
    ynode **items;
    char **keys;        /* Y_MAP */
    void *arena;        /* the root's: everything the document allocated */
};
/* the document in text[0..len); NULL with a message in err */
ynode *yaml_parse(const char *text, size_t len, char *err, size_t errlen);
void yaml_free(ynode *n);
ynode *ymap(const ynode *m, const char *key);   /* NULL if m isn't a map or lacks it */
int yint(const ynode *n, long long *out);       /* YAML 1.1's integers; 0 if it isn't one */
int ynull(const ynode *n);                      /* absent, or ~/null/empty */

#endif
