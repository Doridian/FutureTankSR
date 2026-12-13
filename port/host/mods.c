/* FutureTankSR: mods, the disc's files replaced (docs/PORT.md, "Mods").

   A mod is a directory or a zip with a mod.yaml at its root:

     format: 1                  (required)
     name: My mod               (optional, for the log)

   and files by their path on the disc, from its root: STEEL/MENU/MENU0.MNU,
   STEEL/LA/LAA1.LVL, STEEL/VAB/BATT.VB, STEEL/XA/LEVELS.XA... (the disc's
   names, upper case, as tools/disc.py ls lists them; lower case is taken
   too).  --mod PATH, again for more: where two have a file the later one's
   is taken.  The page keeps its mods in IndexedDB (/save/mods/).

   The port's libcd finds a file by its name in the disc's ISO 9660 tree
   (CdSearchFile) and reads it by sector from where it starts; a mod's
   file is put in the disc's place: port_disc_find() gives its sector and
   size, port_disc_read() and port_disc_read_raw() its sectors.  A file no
   larger in sectors than the disc's stays where the disc's starts (the
   drive's timing as the disc's); a larger one goes past the disc's end
   (its seeks take longer).  Its sectors are built as the disc's: each
   one's header and subheader the disc file's (the last one's for the
   last), the data after them.  A file of real-time sectors (XA audio, the
   movies: a subheader with the real-time, form 2, audio or video bit) is
   a raw file instead: whole 2352-byte sectors (sync, header, subheader,
   data, as a ripper writes them) or 2336-byte ones (from the subheader on);
   its size on the disc is 2048 bytes a sector, as the disc's directory has
   it.  The CD audio tracks aren't files and aren't replaced, nor are the
   executable and SYSTEM.CNF.

   Mods change the game: an online match's peers must have the same ones
   (netplay.c's hello holds host_mods_digest()), and the checks are run
   without any (tools/port_mod_check.py proves that a mod's file is read,
   and that none changes nothing). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "host.h"
#include "pack.h"

#define MAX_MODS 32
#define RAW 2352

static const char *opt_mods[MAX_MODS];
static int nopt_mods;

typedef struct {
    char *path;            /* on the disc, from its root */
    uint32_t disc_lba;     /* the disc file's first sector (absolute) and size */
    uint32_t disc_size;
    uint32_t lba, nsect;   /* the mod's */
    uint32_t size;
    uint8_t *raw;          /* nsect sectors of 2352 bytes */
} ModFile;

static ModFile *files;
static int nfiles;
static uint32_t next_lba;  /* past the disc's end: where the next larger file goes */
static uint64_t digest;

int host_mods_option(int argc, char **argv, int *i) {
    if (strcmp(argv[*i], "--mod") == 0 && *i + 1 < argc) {
        if (nopt_mods < MAX_MODS)
            opt_mods[nopt_mods++] = argv[*i + 1];
        else
            port_log("mod: more than %d mods: %s left out\n", MAX_MODS, argv[*i + 1]);
        ++*i;
        return 1;
    }
    return 0;
}

static uint64_t fnv(uint64_t h, const void *p, size_t n) {
    const uint8_t *b = p;

    while (n--) {
        h ^= *b++;
        h *= 0x100000001b3ull;
    }
    return h;
}

static uint8_t bcd(uint32_t v) {
    return (uint8_t) ((v / 10) << 4 | (v % 10));
}

/* a sector's header: its address (absolute: 150 is 00:02:00) and mode */
static void header(uint8_t *s, uint32_t lba, uint8_t mode) {
    static const uint8_t sync[12] = {0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0};

    memcpy(s, sync, 12);
    s[12] = bcd(lba / 4500);
    s[13] = bcd(lba / 75 % 60);
    s[14] = bcd(lba % 75);
    s[15] = mode;
}

/* ---- the disc's files ------------------------------------------------------ */

static uint32_t le32(const uint8_t *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}

typedef void (*file_cb)(const char *path, uint32_t lba, uint32_t size, void *ctx);

/* each file of the directory at extent (size bytes), under path */
static void walk(uint32_t base, uint32_t extent, uint32_t size, const char *path, int depth, file_cb cb, void *ctx) {
    uint8_t sec[2048];

    if (depth > 8)
        return;
    for (uint32_t s = 0; s < (size + 2047) / 2048; s++) {
        uint32_t o = 0;

        if (!port_disc_read(base + extent + s, sec, 1))
            return;
        while (o < 2048 && sec[o] != 0) {
            const uint8_t *r = &sec[o];
            size_t nl = r[32];
            char name[300];

            o += r[0];
            if (nl == 1 && (r[33] == 0 || r[33] == 1))
                continue;
            snprintf(name, sizeof name, "%s%s%.*s", path, *path ? "/" : "", (int) nl, (const char *) &r[33]);
            if (r[25] & 2) {
                walk(base, le32(&r[2]), le32(&r[10]), name, depth + 1, cb, ctx);
            } else {
                char *semi = strchr(name, ';');

                if (semi)
                    *semi = 0;
                cb(name, base + le32(&r[2]), le32(&r[10]), ctx);
            }
        }
    }
}

static void walk_disc(file_cb cb, void *ctx) {
    uint8_t pvd[2048];
    uint32_t base = port_disc_track_start(1);

    if (!port_disc_read(base + 16, pvd, 1) || memcmp(pvd + 1, "CD001", 5) != 0)
        return;
    walk(base, le32(&pvd[156 + 2]), le32(&pvd[156 + 10]), "", 0, cb, ctx);
}

/* ---- the mods -------------------------------------------------------------- */

static pack_files *mods[MAX_MODS];
static char *mod_paths[MAX_MODS];
static int nmods;

static void open_mod(const char *path) {
    char err[256];
    pack_files *f = pack_open_marker(path, "mod.yaml", err, sizeof err);
    uint8_t *y;
    size_t len;
    ynode *doc;
    long long fmt = 0;

    if (!f)
        port_fatal("mod: %s\n", err);
    y = pack_read(f, "mod.yaml", &len);
    doc = y ? yaml_parse((const char *) y, len, err, sizeof err) : NULL;
    free(y);
    if (!doc || !yint(ymap(doc, "format"), &fmt) || fmt != 1)
        port_fatal("mod: %s: not a FutureTankSR mod of format 1 (mod.yaml's format)%s%s\n", path, doc ? "" : ": ",
                   doc ? "" : err);
    {
        ynode *n = ymap(doc, "name");

        port_log("mod: %s%s%s%s\n", path, n && n->type == Y_SCALAR ? " (" : "", n && n->type == Y_SCALAR ? n->str : "",
                 n && n->type == Y_SCALAR ? ")" : "");
    }
    yaml_free(doc);
    mods[nmods] = f;
    mod_paths[nmods++] = strdup(path);
}

/* the disc file at lba (size bytes) needs raw sectors: real-time, form 2,
   audio or video in a subheader */
static int raw_file(uint32_t lba, uint32_t size) {
    uint8_t s[RAW];

    for (uint32_t i = 0; i < (size + 2047) / 2048; i++)
        if (port_disc_read_raw(lba + i, s, 1) && s[15] == 2 && (s[18] & 0x66))
            return 1;
    return 0;
}

static void apply(const char *path, uint32_t lba, uint32_t size, void *ctx) {
    char lower[300];
    uint8_t *data = NULL;
    size_t len = 0;
    int m;

    (void) ctx;
    /* the executable and SYSTEM.CNF aren't read through libcd: the port is
       the executable (its data from the disc's: exefill.c) */
    if (strcmp(path, "SYSTEM.CNF") == 0 || strcmp(path, port_disc_exe_name()) == 0)
        return;
    for (size_t i = 0; i <= strlen(path) && i < sizeof lower; i++)
        lower[i] = (char) tolower((unsigned char) path[i]);
    lower[sizeof lower - 1] = 0;
    for (m = nmods - 1; m >= 0; m--) {
        data = pack_read(mods[m], path, &len);
        if (!data)
            data = pack_read(mods[m], lower, &len);
        if (data)
            break;
    }
    if (!data)
        return;

    uint32_t dsect = (size + 2047) / 2048, nsect;
    uint8_t *raw, mode = 2;
    int is_raw = raw_file(lba, size);

    if (is_raw) {
        int full = len % RAW == 0, part = len % 2336 == 0;

        if (!len || (!full && !part))
            port_fatal("mod: %s: %s holds real-time sectors (XA, a movie): a raw file of 2352- or 2336-byte "
                       "sectors, not %zu bytes\n", mod_paths[m], path, len);
        nsect = (uint32_t) (full ? len / RAW : len / 2336);
        raw = calloc(nsect, RAW);
        for (uint32_t i = 0; i < nsect; i++)
            memcpy(raw + (size_t) i * RAW + (full ? 0 : 16), data + (size_t) i * (full ? RAW : 2336),
                   full ? RAW : 2336);
    } else {
        uint8_t first[RAW], last[RAW];

        nsect = len ? (uint32_t) ((len + 2047) / 2048) : 1;
        raw = calloc(nsect, RAW);
        if (!port_disc_read_raw(lba, first, 1) || !port_disc_read_raw(lba + (dsect ? dsect - 1 : 0), last, 1))
            port_fatal("mod: %s: can't read the disc's sectors\n", path);
        mode = first[15] == 1 ? 1 : 2;
        for (uint32_t i = 0; i < nsect; i++) {
            uint8_t *s = raw + (size_t) i * RAW;
            size_t at = (size_t) i * 2048, n = len - at < 2048 ? len - at : 2048;

            /* the subheader (mode 2): the disc file's first sector's, its
               last's for the last (the end of record and of file bits) */
            if (mode == 2)
                memcpy(s + 16, i + 1 == nsect ? last + 16 : first + 16, 8);
            if (at < len)
                memcpy(s + (mode == 2 ? 24 : 16), data + at, n);
        }
    }
    /* where: the disc's place if it fits, else past the disc's end */
    uint32_t at = nsect <= dsect ? lba : next_lba;
    if (at != lba)
        next_lba += nsect;
    for (uint32_t i = 0; i < nsect; i++)
        header(raw + (size_t) i * RAW, at + i, mode);
    files = realloc(files, (size_t) (nfiles + 1) * sizeof *files);
    files[nfiles] = (ModFile){strdup(path), lba, size, at, nsect, is_raw ? nsect * 2048 : (uint32_t) len, raw};
    nfiles++;
    port_log("mod: %s from %s (%zu bytes%s)\n", path, mod_paths[m], len,
             at == lba ? "" : ", past the disc's end: larger than the disc's");
    {
        uint8_t lb[4] = {(uint8_t) len, (uint8_t) (len >> 8), (uint8_t) (len >> 16), (uint8_t) (len >> 24)};

        digest = fnv(digest, path, strlen(path) + 1);
        digest = fnv(digest, lb, 4);
        digest = fnv(digest, data, len);
    }
    free(data);
}

void host_mods_open(void) {
    uint32_t end = 0;

    for (int i = 0; i < nopt_mods; i++)
        open_mod(opt_mods[i]);
    if (!nmods)
        return;
    for (int t = 1; t <= port_disc_tracks(); t++)
        if (port_disc_track_end(t) > end)
            end = port_disc_track_end(t);
    next_lba = end + 150;
    digest = 0xcbf29ce484222325ull;
    walk_disc(apply, NULL);
    if (!nfiles)
        port_log("mod: none of the mods' files is on the disc (paths from the disc's root: STEEL/...)\n");
    if (digest == 0)
        digest = 1;
    for (int i = 0; i < nmods; i++) {
        pack_close(mods[i]);
        free(mod_paths[i]);
    }
    nmods = 0;
}

uint64_t host_mods_digest(void) {
    return nfiles ? digest : 0;
}

/* ---- disc.c's ------------------------------------------------------------- */

const uint8_t *host_mods_sector(uint32_t lba) {
    for (int i = 0; i < nfiles; i++)
        if (lba >= files[i].lba && lba < files[i].lba + files[i].nsect)
            return files[i].raw + (size_t) (lba - files[i].lba) * RAW;
    return NULL;
}

void host_mods_file(uint32_t *lba, uint32_t *size) {
    for (int i = 0; i < nfiles; i++)
        if (*lba == files[i].disc_lba) {
            *lba = files[i].lba;
            *size = files[i].size;
            return;
        }
}
