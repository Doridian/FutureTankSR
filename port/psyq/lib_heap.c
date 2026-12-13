/* FutureTankSR: the libraries' heap in a -DPORT_ROLLBACK=ON build
   (port/include/lib_sections.h): an arena in their own sections, first fit
   with a free list, so that a snapshot (port/host/rollback.c) has what
   they allocated, at the addresses their pointers hold.  Deterministic:
   the same calls give the same addresses.  Not in the default build. */
#ifdef PORT_ROLLBACK
#define PORT_LIB_HEAP_IMPL
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/lib_sections.h"

#define ARENA (8u << 20)
#define ALIGN 16

typedef struct Block {
    size_t size;        /* the block's bytes, this header included */
    struct Block *next; /* (free ones: the next free) */
} Block;

static _Alignas(ALIGN) unsigned char arena[ARENA] PORT_LIB_OTHER_SECTION("pn_heap");
static size_t top;      /* the arena used so far */
static Block *free_list;

static size_t round_up(size_t n) {
    return (n + sizeof(Block) + ALIGN - 1) & ~(size_t) (ALIGN - 1);
}

void *port_lib_malloc(size_t n) {
    size_t need = round_up(n ? n : 1);
    Block **pp, *b;

    for (pp = &free_list; (b = *pp) != NULL; pp = &b->next) {
        if (b->size >= need) {
            *pp = b->next;
            return b + 1;
        }
    }
    if (top + need > ARENA) {
        fprintf(stderr, "the libraries' heap (rollback's arena) is full: %zu bytes asked for\n", n);
        abort();
    }
    b = (Block *) (arena + top);
    top += need;
    b->size = need;
    return b + 1;
}

/* one of the libraries' variables (rollback.c's self-test: in sr_lbss) */
const char *port_lib_heap_var(void) {
    return (const char *) &top;
}

unsigned char *port_lib_heap(size_t *used) {
    *used = top;
    return arena;
}

void *port_lib_calloc(size_t n, size_t size) {
    void *p = port_lib_malloc(n * size);
    memset(p, 0, n * size);
    return p;
}

void port_lib_free(void *p) {
    Block *b;
    if (!p) {
        return;
    }
    b = (Block *) p - 1;
    b->next = free_list;
    free_list = b;
}

void *port_lib_realloc(void *p, size_t n) {
    void *q;
    size_t have;
    if (!p) {
        return port_lib_malloc(n);
    }
    have = ((Block *) p - 1)->size - sizeof(Block);
    if (have >= n) {
        return p;
    }
    q = port_lib_malloc(n);
    memcpy(q, p, have);
    port_lib_free(p);
    return q;
}
#endif
