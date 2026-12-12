/* FutureTankSR: the game's variables, every one (port/tools/game_vars.py's
   tables, at the end of each of the game's files: gen/vars/<object>.c),
   for the host to take and give back (port/host/gamevars.c). */
#ifndef PORT_GAME_VARS_H
#define PORT_GAME_VARS_H

#include <stddef.h>

typedef struct PortGameVar {
    void *addr;
    size_t size;
    const char *name;
} PortGameVar;

/* each of the game's files' table, each ending with a 0 address; the list
   ends with NULL */
extern const PortGameVar *const port_game_var_tables[];

#endif /* PORT_GAME_VARS_H */
