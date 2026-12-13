/* FutureTankSR: the executable's data from the player's disc (docs/PORT.md,
   "The executable's data").  The variables the game's C declares and the
   asm still defines are zeros in the port's executable (gen/tu/, from
   port/tools/exe_data.py); before the game starts, this reads the disc's
   executable (SYSTEM.CNF's, port/host/disc.c) and copies each one's bytes
   in, after checking they are this version's (their checksum): runs of
   bytes from their PlayStation offsets to their host ones, and pointers as
   the host's addresses of what they point into (the generator resolved
   each one to a symbol and an offset).  What can't be converted is logged
   and left zeros. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "exefill.h"
#include "host.h"
#include "libgte_port.h"

static unsigned fnv1a(const uint8_t *p, size_t n, unsigned h) {
    size_t i;

    for (i = 0; i < n; i++) {
        h = (h ^ p[i]) * 0x01000193u;
    }
    return h;
}

void host_exe_fill(void) {
    char name[40];
    uint32_t size;
    uint8_t *exe;
    unsigned h = 0x811C9DC5u;
    int i;
    int filled = 0;
    int left = 0;

    snprintf(name, sizeof(name), "%s;1", port_disc_exe_name());
    exe = host_disc_load(name, &size);
    if (!exe) {
        port_fatal("the disc has no %s\n", name);
    }
    for (i = 0; i < port_exe_fill_count; i++) {
        const PortExeFill *e = &port_exe_fill[i];

        if (e->exe_off + e->psx_size > size) {
            port_fatal("%s is shorter than this version's executable\n", name);
        }
        h = fnv1a(exe + e->exe_off, e->psx_size, h);
    }
    if (h != port_exe_fill_fnv) {
        port_fatal("%s's data isn't this build's version's (%s): a build of the disc's version is needed\n", name,
                   PORT_VERSION_NAME);
    }
    port_exe_targets_init();
    for (i = 0; i < port_exe_fill_count; i++) {
        const PortExeFill *e = &port_exe_fill[i];
        const uint8_t *src = exe + e->exe_off;
        int j;

        for (j = 0; j < e->nleaves; j++) {
            const PortExeLeaf *l = &e->leaves[j];
            char *dst = (char *) e->dst + l->host_off;

            if (l->size == 0) {
                continue;
            }
            if (l->target == -1) {
                memcpy(dst, src + l->psx_off, l->size);
#if PORT_BIG_ENDIAN
                if (l->unit == 2) {
                    port_le16(dst, l->size / 2);
                } else if (l->unit == 4) {
                    port_le32(dst, l->size / 4);
                } else if (l->unit == 8) {
                    unsigned k;

                    for (k = 0; k < l->size; k += 8) {
                        uint64_t v;

                        memcpy(&v, dst + k, 8);
                        v = __builtin_bswap64(v);
                        memcpy(dst + k, &v, 8);
                    }
                }
#endif
            } else if (l->target >= 0 && port_exe_targets[l->target] != NULL) {
                void *ptr = (char *) port_exe_targets[l->target] + l->delta;

                memcpy(dst, &ptr, sizeof(ptr));
            } else {
                port_log("exe data: %s+0x%X: a pointer to %s (0x%08lX), not in the port: left NULL\n", e->name,
                         l->psx_off, l->target >= 0 ? port_exe_target_names[l->target] : "?",
                         l->target >= 0 ? (unsigned long) l->delta : (unsigned long) l->delta);
                left++;
            }
        }
        if (e->problems) {
            port_log("exe data: %s: %d parts not converted (gen/exe_fill.c)\n", e->name, e->problems);
            left++;
        }
        filled++;
    }
    /* LIBGTE's tables (ratan2's) are the executable's too */
    if (port_libgte_load_tables(exe, size) != 0) {
        port_log("exe data: %s has no ratan2 table: an approximation instead\n", name);
    }
    free(exe);
    port_log("exe data: %d variables from %s, %d things left out\n", filled, name, left);
}
