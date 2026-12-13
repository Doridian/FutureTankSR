/* FutureTankSR: the disc's little-endian data in the host's byte order
   (include/common.h's port_le16, port_le32, port_le_var; docs/PORT.md,
   "Big-endian and 32-bit hosts").  On a little-endian host each does
   nothing. */
#include <string.h>

#include "byteorder.h"
#include "host.h"

void port_le16(void *p, uintptr_t n) {
#if PORT_BIG_ENDIAN
    unsigned char *b = p;
    uintptr_t i;

    for (i = 0; i < n; i++, b += 2) {
        unsigned char t = b[0];

        b[0] = b[1];
        b[1] = t;
    }
#else
    (void) p;
    (void) n;
#endif
}

void port_le32(void *p, uintptr_t n) {
#if PORT_BIG_ENDIAN
    unsigned char *b = p;
    uintptr_t i;

    for (i = 0; i < n; i++, b += 4) {
        uint32_t v;

        memcpy(&v, b, 4);
        v = __builtin_bswap32(v);
        memcpy(b, &v, 4);
    }
#else
    (void) p;
    (void) n;
#endif
}

#if PORT_BIG_ENDIAN
static void le64(unsigned char *b, unsigned n) {
    unsigned i;

    for (i = 0; i < n; i++, b += 8) {
        uint64_t v;

        memcpy(&v, b, 8);
        v = __builtin_bswap64(v);
        memcpy(b, &v, 8);
    }
}
#endif

/* a variable the game's C names (gen/byteorder.c has its layout); one it
   doesn't is a bug of the build's */
void port_le_var(void *var) {
#if PORT_BIG_ENDIAN
    const PortLeVar *v;

    for (v = port_le_vars; v->name; v++) {
        void *addr = v->addr ? v->addr : *v->alias;
        const PortLeRun *r;

        if (addr != var) {
            continue;
        }
        for (r = v->runs; r->n; r++) {
            unsigned char *b = (unsigned char *) addr + r->off;

            if (r->unit == 2) {
                port_le16(b, r->n);
            } else if (r->unit == 4) {
                port_le32(b, r->n);
            } else {
                le64(b, r->n);
            }
        }
        return;
    }
    port_fatal("port_le_var(%p): not a variable gen/byteorder.c has\n", var);
#else
    (void) var;
#endif
}
