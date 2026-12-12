/* FutureTankSR: the host's side of port/mdec/libpress.c. */
#ifndef PORT_LIBPRESS_PORT_H
#define PORT_LIBPRESS_PORT_H

#include "mdec.h"

/* the MDEC libpress drives (its tables, its state) */
PsxMdec *libpress_port_mdec(void);
/* everything freed and forgotten (tests; a new game) */
void libpress_port_shutdown(void);

#endif /* PORT_LIBPRESS_PORT_H */
