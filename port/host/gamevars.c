/* FutureTankSR: the game's whole state, taken and given back (for
 * --draw-distance's pass, distance.c).
 *
 * The game's state is its variables (port/tools/game_vars.py's tables:
 * every variable its C defines, wherever the linker put it), the
 * scratchpad (D_8008EBC4's stack, the port's array) and the GTE's
 * registers.  The libraries' own state (rand()'s seed, libgpu, the CD, the
 * SPU) isn't in it: what takes the state must not call into them, or keep
 * them itself (distance.c keeps rand()'s seed).
 */
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "game_vars.h"
#include "gte.h"
#include "gte_macros.h"

extern int64_t port_scratchpad[0x100];

static size_t vars_bytes;
static size_t vars_count;

static void count(void) {
    const PortGameVar *const *t;
    const PortGameVar *v;

    if (vars_bytes) {
        return;
    }
    for (t = port_game_var_tables; *t; t++) {
        for (v = *t; v->addr; v++) {
            vars_bytes += v->size;
            vars_count++;
        }
    }
    port_log("game state: %zu variables, %zu bytes\n", vars_count, vars_bytes);
}

size_t host_game_state_size(void) {
    count();
    return vars_bytes + sizeof port_scratchpad + sizeof(PsxGte);
}

void host_game_state_save(void *buf) {
    const PortGameVar *const *t;
    const PortGameVar *v;
    char *p = buf;

    count();
    for (t = port_game_var_tables; *t; t++) {
        for (v = *t; v->addr; v++) {
            memcpy(p, v->addr, v->size);
            p += v->size;
        }
    }
    memcpy(p, port_scratchpad, sizeof port_scratchpad);
    p += sizeof port_scratchpad;
    memcpy(p, port_gte(), sizeof(PsxGte));
}

void host_game_state_restore(const void *buf) {
    const PortGameVar *const *t;
    const PortGameVar *v;
    const char *p = buf;

    for (t = port_game_var_tables; *t; t++) {
        for (v = *t; v->addr; v++) {
            memcpy(v->addr, p, v->size);
            p += v->size;
        }
    }
    memcpy(port_scratchpad, p, sizeof port_scratchpad);
    p += sizeof port_scratchpad;
    memcpy(port_gte(), p, sizeof(PsxGte));
}

/* the first variable whose bytes differ from buf's, NULL if none (a check) */
const char *host_game_state_differs(const void *buf) {
    const PortGameVar *const *t;
    const PortGameVar *v;
    const char *p = buf;

    for (t = port_game_var_tables; *t; t++) {
        for (v = *t; v->addr; v++) {
            if (memcmp(v->addr, p, v->size) != 0) {
                return v->name;
            }
            p += v->size;
        }
    }
    if (memcmp(port_scratchpad, p, sizeof port_scratchpad) != 0) {
        return "port_scratchpad";
    }
    p += sizeof port_scratchpad;
    if (memcmp(port_gte(), p, sizeof(PsxGte)) != 0) {
        return "the GTE";
    }
    return NULL;
}
