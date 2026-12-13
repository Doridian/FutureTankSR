/* FutureTankSR: the player's disc image (a .cue and its .bin files, or a
   single .bin of the data track), read as the PlayStation's CD drive would:
   sectors by their absolute position (150 = 00:02:00, the first track's
   start), the data track's ISO 9660 tree for files by name (CdSearchFile's,
   port/psyq/libcd.c), SYSTEM.CNF for the executable's name, which says the
   version.  Nothing of the disc is in the port: the player gives it. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "host.h"
#include "port.h"

#define RAW 2352
#define MAX_TRACKS 99

typedef struct Track {
    FILE *f;         /* its .bin */
#ifdef PORT_WASM_WEB
    int web;         /* or the page's file (web.c: in the browser's storage) */
#endif
    long base;       /* its INDEX 01 in the .bin, in bytes */
    uint32_t start;  /* its INDEX 01, an absolute sector */
    uint32_t count;  /* sectors from INDEX 01 to the .bin's end */
    int audio;
    int mode1;       /* MODE1/2352 (data at 16), else MODE2/2352 (form 1: at 24) */
} Track;

static Track tracks[MAX_TRACKS + 1];
static int ntracks;
static char exe_name[32];
static char version[4];
static char disc_err[2400]; /* why host_disc_try refused the image */

static uint32_t msf(const char *s) {
    unsigned m = 0, sec = 0, f = 0;

    sscanf(s, "%u:%u:%u", &m, &sec, &f);
    return (m * 60 + sec) * 75 + f;
}

static long file_size(FILE *f) {
    long n;

    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    return n;
}

/* a .bin: a file, or in the page one of the files the player gave, which
   stay in the browser's storage (web.c); its size in sectors, 0 if it
   can't be opened */
static long bin_open(Track *tr, const char *path) {
#ifdef PORT_WASM_WEB
    double size;

    tr->web = host_web_file_open(path, &size);
    if (tr->web > 0) {
        tr->f = NULL;
        return (long) (size / RAW);
    }
#endif
    tr->f = fopen(path, "rb");
    return tr->f ? file_size(tr->f) / RAW : -1;
}

static int bin_read(const Track *tr, long off, void *buf) {
#ifdef PORT_WASM_WEB
    if (tr->web > 0) {
        return host_web_file_read(tr->web, off, buf, RAW);
    }
#endif
    return tr->f && fseek(tr->f, off, SEEK_SET) == 0 && fread(buf, 1, RAW, tr->f) == RAW;
}

/* a .cue: each FILE its .bin (relative to the .cue), each TRACK's INDEX 01;
   with one .bin per track (Redump's), each track starts where the ones
   before it end, pregaps (INDEX 00) included */
static int load_cue(const char *path) {
    FILE *cue = fopen(path, "r");
    char line[1024];
    char dir[1024];
    const char *slash;
    Track cur = { 0 };
    int have = 0;
    long cur_sectors = 0;
    uint32_t file_start = 150; /* the current .bin's first sector */
    int t = 0;

    if (!cue) {
        return 0;
    }
    slash = strrchr(path, '/');
#ifdef _WIN32
    if (strrchr(path, '\\') > slash) {
        slash = strrchr(path, '\\');
    }
#endif
    snprintf(dir, sizeof(dir), "%.*s", slash ? (int) (slash - path + 1) : 0, path);
    while (fgets(line, sizeof(line), cue)) {
        char *p = line;

        while (isspace((unsigned char) *p)) {
            p++;
        }
        if (strncmp(p, "FILE", 4) == 0) {
            char *q = strchr(p, '"');
            char *e = q ? strchr(q + 1, '"') : NULL;
            char full[2048];

            if (!q || !e) {
                snprintf(disc_err, sizeof(disc_err), "%s: a FILE line without a quoted name\n", path);
                break;
            }
            *e = '\0';
            if (have) {
                file_start += (uint32_t) cur_sectors;
            }
            snprintf(full, sizeof(full), "%s%s", dir, q + 1);
            cur_sectors = bin_open(&cur, full);
            if (cur_sectors < 0) {
                snprintf(disc_err, sizeof(disc_err), "can't open %s (the .cue's)\n", full);
                break;
            }
            have = 1;
        } else if (strncmp(p, "TRACK", 5) == 0) {
            t = atoi(p + 5);
            if (t < 1 || t > MAX_TRACKS || !have) {
                snprintf(disc_err, sizeof(disc_err), "%s: track %d\n", path, t);
                break;
            }
            tracks[t] = cur;
            tracks[t].audio = strstr(p, "AUDIO") != NULL;
            tracks[t].mode1 = strstr(p, "MODE1") != NULL;
            if (t > ntracks) {
                ntracks = t;
            }
        } else if (strncmp(p, "INDEX 01", 8) == 0 && t > 0) {
            uint32_t idx = msf(p + 9);

            tracks[t].base = (long) idx * RAW;
            tracks[t].start = file_start + idx;
            tracks[t].count = (uint32_t) cur_sectors - idx;
        }
    }
    fclose(cue);
    if (*disc_err) {
        return 0;
    }
    if (ntracks == 0) {
        snprintf(disc_err, sizeof(disc_err), "%s: not a disc's .cue\n", path);
    }
    return ntracks > 0;
}

/* sector `lba` (absolute), raw: the track it is in */
static Track *track_of(uint32_t lba, long *off) {
    int t;

    for (t = 1; t <= ntracks; t++) {
        Track *tr = &tracks[t];

        if (tr->count && lba >= tr->start && lba < tr->start + tr->count) {
            *off = tr->base + (long) (lba - tr->start) * RAW;
            return tr;
        }
    }
    return NULL;
}

int port_disc_read_raw(uint32_t lba, void *buf, uint32_t n) {
    uint8_t *dst = buf;
    uint32_t i;

    for (i = 0; i < n; i++) {
        long off;
        Track *tr;
        const uint8_t *m = host_mods_sector(lba + i);

        if (m) {
            /* (a mod's file: mods.c) */
            memcpy(dst, m, RAW);
            dst += RAW;
            continue;
        }
        tr = track_of(lba + i, &off);
        if (!tr || !bin_read(tr, off, dst)) {
            return 0;
        }
        dst += RAW;
    }
    return 1;
}

int port_disc_read(uint32_t lba, void *buf, uint32_t n) {
    uint8_t raw[RAW];
    uint8_t *dst = buf;
    uint32_t i;

    for (i = 0; i < n; i++) {
        long off;
        Track *tr = track_of(lba + i, &off);
        const uint8_t *m = host_mods_sector(lba + i);

        if (m) {
            memcpy(dst, m + (m[15] == 1 ? 16 : 24), 2048);
            dst += 2048;
            continue;
        }
        if (!tr || tr->audio || !port_disc_read_raw(lba + i, raw, 1)) {
            return 0;
        }
        memcpy(dst, raw + (tr->mode1 ? 16 : 24), 2048);
        dst += 2048;
    }
    return 1;
}

int port_disc_tracks(void) {
    return ntracks;
}

uint32_t port_disc_track_start(int track) {
    return track >= 1 && track <= ntracks ? tracks[track].start : 0;
}

uint32_t port_disc_track_end(int track) {
    return track >= 1 && track <= ntracks ? tracks[track].start + tracks[track].count : 0;
}

int port_disc_track_audio(int track) {
    return track >= 1 && track <= ntracks && tracks[track].audio;
}

/* ---- ISO 9660 (the first track's) ---- */

static uint32_t le32(const uint8_t *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}

/* the entry `name` (up to `len` characters, ";1" or not, any case) in the
   directory at `extent` of `size` bytes */
static int dir_find(uint32_t extent, uint32_t size, const char *name, size_t len, uint32_t *out_extent,
                    uint32_t *out_size) {
    uint8_t sec[2048];
    uint32_t s;

    for (s = 0; s < (size + 2047) / 2048; s++) {
        uint32_t o = 0;

        if (!port_disc_read(tracks[1].start + extent + s, sec, 1)) {
            return 0;
        }
        while (o < 2048 && sec[o] != 0) {
            const uint8_t *r = &sec[o];
            size_t nl = r[32];
            const char *n = (const char *) &r[33];
            int same;

            /* "FOO.BIN;1" against "FOO.BIN" too */
            if (memchr(name, ';', len) == NULL) {
                const char *semi = memchr(n, ';', nl);

                if (semi) {
                    nl = (size_t) (semi - n);
                }
            }
            same = nl == len && strncasecmp(n, name, len) == 0;
            if (same) {
                *out_extent = le32(&r[2]);
                *out_size = le32(&r[10]);
                return 1;
            }
            o += r[0];
        }
    }
    return 0;
}

int port_disc_find(const char *name, uint32_t *lba, uint32_t *size) {
    uint8_t pvd[2048];
    uint32_t extent;
    uint32_t sz;
    const char *p = name;

    if (!port_disc_read(tracks[1].start + 16, pvd, 1) || memcmp(pvd + 1, "CD001", 5) != 0) {
        return 0;
    }
    extent = le32(&pvd[156 + 2]);
    sz = le32(&pvd[156 + 10]);
    if (strncmp(p, "cdrom:", 6) == 0) {
        p += 6;
    }
    while (*p) {
        const char *e;

        while (*p == '\\' || *p == '/') {
            p++;
        }
        e = p;
        while (*e && *e != '\\' && *e != '/') {
            e++;
        }
        if (e == p) {
            break;
        }
        if (!dir_find(extent, sz, p, (size_t) (e - p), &extent, &sz)) {
            return 0;
        }
        p = e;
    }
    *lba = tracks[1].start + extent;
    *size = sz;
    host_mods_file(lba, size); /* (a mod's in its place: mods.c) */
    return 1;
}

/* the whole of a file, malloc'd; NULL if it isn't there */
uint8_t *host_disc_load(const char *name, uint32_t *size) {
    uint32_t lba;
    uint8_t *buf;

    if (!port_disc_find(name, &lba, size)) {
        return NULL;
    }
    buf = malloc(((*size + 2047) & ~2047u) + 1);
    if (!buf || !port_disc_read(lba, buf, (*size + 2047) / 2048)) {
        free(buf);
        return NULL;
    }
    return buf;
}

const char *port_disc_exe_name(void) {
    return exe_name;
}

const char *port_disc_version(void) {
    return version;
}

/* the image's files closed, nothing open */
static void disc_close(void) {
    int t;

    for (t = 0; t <= MAX_TRACKS; t++) {
        /* (a .bin shared by several tracks closed once) */
        if (tracks[t].f) {
            int u;

            fclose(tracks[t].f);
            for (u = t + 1; u <= MAX_TRACKS; u++) {
                if (tracks[u].f == tracks[t].f) {
                    tracks[u].f = NULL;
                }
            }
        }
    }
    memset(tracks, 0, sizeof(tracks));
    ntracks = 0;
    exe_name[0] = version[0] = '\0';
}

/* the image (a .cue, or one .bin of the data track), then SYSTEM.CNF's BOOT
   line: SCUS_949.02 is us, SCES_010.23 eu.  1 when it is Steel Reign's
   disc, of either version; else 0, nothing kept open, and
   host_disc_error() says why */
int host_disc_try(const char *path) {
    size_t n = strlen(path);
    uint8_t *cnf;
    uint32_t size;
    const char *boot;

    disc_close();
    disc_err[0] = '\0';
    if (n > 4 && (strcmp(path + n - 4, ".cue") == 0 || strcmp(path + n - 4, ".CUE") == 0)) {
        if (!load_cue(path)) {
            if (!*disc_err) {
                snprintf(disc_err, sizeof(disc_err), "%s: not a disc's .cue\n", path);
            }
            disc_close();
            return 0;
        }
    } else {
        long sectors = bin_open(&tracks[1], path);

        if (sectors < 0) {
            snprintf(disc_err, sizeof(disc_err), "can't open %s\n", path);
            disc_close();
            return 0;
        }
        tracks[1].start = 150;
        tracks[1].count = (uint32_t) sectors;
        ntracks = 1;
    }
    cnf = host_disc_load("SYSTEM.CNF;1", &size);
    if (!cnf) {
        snprintf(disc_err, sizeof(disc_err), "%s: no SYSTEM.CNF: not a PlayStation disc's data track\n", path);
        disc_close();
        return 0;
    }
    cnf[size] = '\0';
    boot = strstr((char *) cnf, "BOOT");
    if (boot) {
        const char *s = strchr(boot, '\\');
        const char *e = s ? strchr(s, ';') : NULL;

        if (s && e && e - s - 1 < (long) sizeof(exe_name)) {
            snprintf(exe_name, sizeof(exe_name), "%.*s", (int) (e - s - 1), s + 1);
        }
    }
    free(cnf);
    if (strcmp(exe_name, "SCUS_949.02") == 0) {
        strcpy(version, "us");
    } else if (strcmp(exe_name, "SCES_010.23") == 0) {
        strcpy(version, "eu");
    } else {
        snprintf(disc_err, sizeof(disc_err),
                 "%s: its executable is \"%s\": not Steel Reign's (SCUS_949.02, SCES_010.23)\n", path, exe_name);
        disc_close();
        return 0;
    }
    return 1;
}

const char *host_disc_error(void) {
    return disc_err;
}

void host_disc_open(const char *path) {
    if (!host_disc_try(path)) {
        port_fatal("%s", disc_err);
    }
}
