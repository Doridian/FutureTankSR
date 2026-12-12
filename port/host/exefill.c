/* FutureTankSR: the executable's data from the player's disc (docs/PORT.md,
   "The executable's data").  The variables the game's C declares and the
   asm still defines are zeros in the port's executable (gen/tu/, from
   port/tools/exe_data.py); before the game starts, this reads the disc's
   executable (SYSTEM.CNF's, port/host/disc.c) and copies each one's bytes
   in, after checking they are this version's (their checksum).  A variable
   that holds pointers is wider on a 64-bit host and can't be copied as
   bytes: it stays zeros, and the log says so (each needs its own
   conversion, docs/PORT.md "Left to do"). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "exefill.h"
#include "host.h"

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
    for (i = 0; i < port_exe_fill_count; i++) {
        const PortExeFill *e = &port_exe_fill[i];

        if (*port_exe_fill_host_size[i] == e->psx_size) {
            memcpy(e->dst, exe + e->exe_off, e->psx_size);
            filled++;
        } else {
            port_log("exe data: %s is %lu bytes on the host, %u in the executable (pointers): left zeros\n",
                     e->name, *port_exe_fill_host_size[i], e->psx_size);
            left++;
        }
    }
    free(exe);
    port_log("exe data: %d variables from %s, %d left\n", filled, name, left);
}
