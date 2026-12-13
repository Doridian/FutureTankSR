/* FutureTankSR: rollback's own context switch (rb_ctx.c), where it has
   the assembly (not on WebAssembly) */
#ifndef RB_CTX_H
#define RB_CTX_H

#include <stddef.h>

#if !defined(__EMSCRIPTEN__) && (defined(__x86_64__) || defined(__i386__) || defined(__aarch64__))
#define PORT_RB_HAVE_CTX 1
/* a new context on [stack, stack + size) that will run entry(arg): its
   stack pointer, for port_ctx_swap */
void *port_ctx_make(void *stack, size_t size, void (*entry)(void *), void *arg);
/* the running context suspended, its stack pointer stored in *from, and
   the one at *to resumed (until something swaps back to *from) */
void port_ctx_swap(void **from, void *const *to);
#endif

#endif
