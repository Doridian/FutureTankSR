/* FutureTankSR: the game's state, digested each frame the same way on
 * every host (--digest-log FILE; docs/PORT.md, "References").
 *
 * The variables are every one the game's C defines and every one of the
 * asm's it reads (gen/digest.c, from port/tools/exe_data.py), each as the
 * PlayStation lays it out: its scalars at their PlayStation offsets,
 * little-endian, its pointers as 1 or 0 (whether they are NULL: their
 * addresses are the host's), and not its padding.  So a 32-bit or
 * big-endian host's digest is x86-64's, and the
 * bytes digested are what the emulator's RAM holds at the same addresses
 * (the link's).  Each frame a line "frame picture digest" goes to the
 * file: the picture's hash (--hash's) and a 64-bit digest of those bytes,
 * in the table's order.  --digest-at N,N,... writes, at those frames,
 * FILE.N.ram: 2 MiB, the bytes at their place in the PlayStation's RAM
 * (zeros elsewhere), and once FILE.mask: 0xFF where a byte of a variable
 * is (port/tools/ram_compare.py compares them with psx_run's dumps).
 * Under --timing the dumps are taken where the game's frame is the same
 * as the emulator's: frame N's at the game's first VSync() call that the
 * emulator made after its frame N ended, once the port has caught up with
 * the emulator's frame there (host_digest_point, from timing.c), as
 * psx_run's $PSX_RUN_RAM_AT=VSync does: at the end of a vertical blank
 * the port has done the frame's work up to its next library call, the
 * emulator only as much as its CPU got through by then.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "digest.h"
#include "game_vars.h"

#define RAM_SIZE 0x200000u

static FILE *dlog;
static const char *dpath;
static long *dump_at;
static int ndump;
static unsigned char **host_addr; /* each variable's, by the game's tables */
static int nvars;
static unsigned char *canon;      /* the frame's bytes, the PlayStation's order */
static size_t canon_size;

static unsigned char *find_host(const char *name, uint32_t need) {
    const PortGameVar *const *t;
    const PortGameVar *v;
    unsigned char *found = NULL;

    for (t = port_game_var_tables; *t; t++) {
        for (v = *t; v->addr; v++) {
            if (strcmp(v->name, name) == 0 && v->size >= need) {
                if (found) {
                    return NULL; /* (a static of the same name in two files) */
                }
                found = v->addr;
            }
        }
    }
    return found;
}

static void resolve(void) {
    const PortDigestRun *r;
    int i;

    for (nvars = 0; port_digest_vars[nvars].name; nvars++) {
    }
    host_addr = calloc((size_t) nvars, sizeof *host_addr);
    for (i = 0; i < nvars; i++) {
        uint32_t need = 0;
        for (r = port_digest_vars[i].runs; r->size; r++) {
            uint32_t end = r->host + (r->unit == 3 ? (uint32_t) sizeof(void *) : r->size);
            if (end > need) {
                need = end;
            }
        }
        host_addr[i] = find_host(port_digest_vars[i].name, need);
        if (!host_addr[i]) {
            port_log("digest: %s isn't one of the game's variables (game_vars.py's), left out\n",
                     port_digest_vars[i].name);
            continue;
        }
        for (r = port_digest_vars[i].runs; r->size; r++) {
            canon_size += r->size;
        }
    }
    canon = malloc(canon_size ? canon_size : 1);
    port_log("digest: %d variables, %zu bytes\n", nvars, canon_size);
}

/* the frame's bytes into canon, little-endian; with ram, also at their
   place there (and mask's bytes set) */
static void gather(unsigned char *ram, unsigned char *mask) {
    unsigned char *c = canon;
    const PortDigestRun *r;
    int i;

    for (i = 0; i < nvars; i++) {
        if (!host_addr[i]) {
            continue;
        }
        for (r = port_digest_vars[i].runs; r->size; r++) {
            if (r->unit == 3) {
                void *ptr;
                memcpy(&ptr, host_addr[i] + r->host, sizeof ptr);
                memset(c, 0, 4);
                c[0] = ptr != NULL;
            } else {
                memcpy(c, host_addr[i] + r->host, r->size);
            }
#if PORT_BIG_ENDIAN
            if (r->unit == 2 || r->unit == 4 || r->unit == 8) {
                uint32_t k, j;
                for (k = 0; k < r->size; k += r->unit) {
                    for (j = 0; j < r->unit / 2; j++) {
                        unsigned char x = c[k + j];
                        c[k + j] = c[k + r->unit - 1 - j];
                        c[k + r->unit - 1 - j] = x;
                    }
                }
            }
#endif
            if (ram) {
                uint32_t a = (port_digest_vars[i].addr & 0x1FFFFFFFu) + r->psx;
                if (a + r->size <= RAM_SIZE) {
                    memcpy(ram + a, c, r->size);
                    if (mask) {
                        memset(mask + a, 0xFF, r->size);
                    }
                }
            }
            c += r->size;
        }
    }
}

/* state.c's digest, its words read little-endian */
static uint64_t hash(const unsigned char *b, size_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    size_t i = 0;

    for (; i + 8 <= n; i += 8) {
        uint64_t w = 0;
        int k;
        for (k = 7; k >= 0; k--) {
            w = w << 8 | b[i + k];
        }
        h = (h ^ w) * 0x100000001b3ull;
        h ^= h >> 29;
    }
    for (; i < n; i++) {
        h = (h ^ b[i]) * 0x100000001b3ull;
    }
    return h;
}

void host_digest_open(const char *path) {
    dpath = path;
    dlog = fopen(path, "w");
    if (!dlog) {
        port_fatal("--digest-log %s: can't write it\n", path);
    }
    resolve();
}

void host_digest_at(const char *list) {
    const char *p = list;

    while (*p) {
        char *end;
        long n = strtol(p, &end, 10);
        if (end == p) {
            port_fatal("--digest-at %s: frame numbers, with commas\n", list);
        }
        dump_at = realloc(dump_at, sizeof *dump_at * (size_t) (ndump + 1));
        dump_at[ndump++] = n;
        p = *end == ',' ? end + 1 : end;
    }
}

static void write_file(const char *path, const void *b, size_t n) {
    FILE *f = fopen(path, "wb");

    if (!f || fwrite(b, 1, n, f) != n || fclose(f) != 0) {
        port_fatal("--digest-at: can't write %s\n", path);
    }
}

int host_digest_on(void) { return dlog != NULL; }

/* frame's RAM image (and the mask, the first time) */
static void dump(uint32_t frame) {
    static int mask_written;
    unsigned char *ram = calloc(RAM_SIZE, 1), *mask = mask_written ? NULL : calloc(RAM_SIZE, 1);
    char path[1024];

    gather(ram, mask);
    snprintf(path, sizeof path, "%s.%u.ram", dpath, frame);
    write_file(path, ram, RAM_SIZE);
    if (mask) {
        snprintf(path, sizeof path, "%s.mask", dpath);
        write_file(path, mask, RAM_SIZE);
        mask_written = 1;
    }
    free(ram);
    free(mask);
}

/* (timing.c) the game's VSync() call that the emulator made in `frame`,
   the port caught up with it: the dumps of the frames before */
void host_digest_point(uint32_t frame) {
    int i;

    if (!dlog) {
        return;
    }
    for (i = 0; i < ndump; i++) {
        if (dump_at[i] > 0 && dump_at[i] < (long) frame) {
            dump((uint32_t) dump_at[i]);
            dump_at[i] = -dump_at[i]; /* (done) */
        }
    }
}

void host_digest_frame(uint32_t frame, uint32_t picture) {
    int i;

    if (!dlog) {
        return;
    }
    for (i = 0; i < ndump && !port_timing_active(); i++) {
        if (dump_at[i] == (long) frame) {
            dump(frame);
        }
    }
    gather(NULL, NULL);
    fprintf(dlog, "%u %08x %016llx\n", frame, picture, (unsigned long long) hash(canon, canon_size));
    fflush(dlog);
}
