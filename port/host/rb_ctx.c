/* FutureTankSR: rollback's context switch where there is no ucontext
 * (Windows, macOS) or with -DPORT_RB_CTX (port/host/rollback.c).
 * [Fuse64's port/host/fiber_ctx.c, its switch, the same author's (AGPL-3.0):
 * NOTICES.md.]
 *
 * A switch is a function call: port_ctx_swap pushes the registers a call
 * must keep (the ABI's callee-saved ones) on the running stack, stores the
 * stack pointer through its first argument, loads the second and pops the
 * other's.  So a suspended context is its stack from the saved pointer up,
 * registers included, and a snapshot that copies those bytes back and the
 * pointer puts it back (a Windows fiber's registers are in a block of the
 * system's; macOS has deprecated ucontext).  Windows keeps a thread's
 * stack bounds in its TEB, which its exception dispatch checks a frame
 * against (i386 also the SEH chain's head): a switch saves them with the
 * registers and puts the other's back, as SwitchToFiber does.  x86-64
 * (SysV and Win64), i386 and aarch64.
 */
#include <stdint.h>
#include <string.h>

#include "rb_ctx.h"

#ifdef PORT_RB_HAVE_CTX


#if defined(__APPLE__) || (defined(_WIN32) && defined(__i386__))
#define CTX_SYM(n) "_" #n
#else
#define CTX_SYM(n) #n
#endif
#if defined(__ELF__)
#define CTX_FUNC(n) ".globl " CTX_SYM(n) "\n.hidden " CTX_SYM(n) "\n.type " CTX_SYM(n) ",%function\n" CTX_SYM(n) ":\n"
#elif defined(__APPLE__)
#define CTX_FUNC(n) ".globl " CTX_SYM(n) "\n.private_extern " CTX_SYM(n) "\n" CTX_SYM(n) ":\n"
#else
#define CTX_FUNC(n) ".globl " CTX_SYM(n) "\n" CTX_SYM(n) ":\n"
#endif

/* port_ctx_swap(&from, &to): the running context suspended (its stack
   pointer stored in from), to's resumed.  (Both by address: the words
   left on a suspended stack are then the pool's addresses, not another
   stack's pointer: i386 passes them on the stack, where a snapshot has
   them, and the loop's stack pointer at a switch follows the host's
   calls, which differ between two games in the same state.)  port_ctx_start: where a new
   context begins (port_ctx_make's frame): entry(arg), from callee-saved
   registers, on a 16-aligned stack. */
#if defined(__x86_64__) && defined(_WIN32)
/* Win64: rbx, rbp, rdi, rsi, r12-r15 and xmm6-xmm15 kept; the TIB's
   StackBase (gs:0x08), StackLimit (gs:0x10) and DeallocationStack
   (gs:0x1478).  The frame below the eight pushes: xmm6-15 at 0-159, the
   TIB's three words at 160-183. */
#define CTX_WORDS 32
__asm__(".text\n.p2align 4\n" CTX_FUNC(port_ctx_swap)
        "pushq %rbp\n pushq %rbx\n pushq %rdi\n pushq %rsi\n"
        "pushq %r12\n pushq %r13\n pushq %r14\n pushq %r15\n"
        "subq $184, %rsp\n"
        "movups %xmm6, 0(%rsp)\n movups %xmm7, 16(%rsp)\n movups %xmm8, 32(%rsp)\n"
        "movups %xmm9, 48(%rsp)\n movups %xmm10, 64(%rsp)\n movups %xmm11, 80(%rsp)\n"
        "movups %xmm12, 96(%rsp)\n movups %xmm13, 112(%rsp)\n movups %xmm14, 128(%rsp)\n"
        "movups %xmm15, 144(%rsp)\n"
        "movq %gs:0x08, %rax\n movq %rax, 160(%rsp)\n"
        "movq %gs:0x10, %rax\n movq %rax, 168(%rsp)\n"
        "movq %gs:0x1478, %rax\n movq %rax, 176(%rsp)\n"
        "movq %rsp, (%rcx)\n"
        "movq (%rdx), %rsp\n"
        "movq 160(%rsp), %rax\n movq %rax, %gs:0x08\n"
        "movq 168(%rsp), %rax\n movq %rax, %gs:0x10\n"
        "movq 176(%rsp), %rax\n movq %rax, %gs:0x1478\n"
        "movups 0(%rsp), %xmm6\n movups 16(%rsp), %xmm7\n movups 32(%rsp), %xmm8\n"
        "movups 48(%rsp), %xmm9\n movups 64(%rsp), %xmm10\n movups 80(%rsp), %xmm11\n"
        "movups 96(%rsp), %xmm12\n movups 112(%rsp), %xmm13\n movups 128(%rsp), %xmm14\n"
        "movups 144(%rsp), %xmm15\n"
        "addq $184, %rsp\n"
        "popq %r15\n popq %r14\n popq %r13\n popq %r12\n"
        "popq %rsi\n popq %rdi\n popq %rbx\n popq %rbp\n"
        "ret\n"
        ".p2align 4\n" CTX_FUNC(port_ctx_start)
        "movq %r12, %rcx\n xorl %ebp, %ebp\n andq $-16, %rsp\n subq $32, %rsp\n"
        "callq *%rbx\n ud2\n");
#elif defined(__x86_64__)
/* SysV: rbx, rbp, r12-r15 kept */
#define CTX_WORDS 8
__asm__(".text\n.p2align 4\n" CTX_FUNC(port_ctx_swap)
        "pushq %rbp\n pushq %rbx\n pushq %r12\n pushq %r13\n pushq %r14\n pushq %r15\n"
        "movq %rsp, (%rdi)\n"
        "movq (%rsi), %rsp\n"
        "popq %r15\n popq %r14\n popq %r13\n popq %r12\n popq %rbx\n popq %rbp\n"
        "ret\n"
        ".p2align 4\n" CTX_FUNC(port_ctx_start)
        "movq %r12, %rdi\n xorl %ebp, %ebp\n andq $-16, %rsp\n"
        "callq *%rbx\n ud2\n");
#elif defined(__i386__)
/* cdecl: ebx, ebp, esi, edi kept; on Windows the TIB's ExceptionList
   (fs:0), StackBase (fs:4), StackLimit (fs:8) and DeallocationStack
   (fs:0xE0C) */
#define CTX_WORDS 12
#ifdef _WIN32
#define CTX_TIB_SAVE "pushl %fs:0\n pushl %fs:4\n pushl %fs:8\n pushl %fs:0xE0C\n"
#define CTX_TIB_LOAD "popl %fs:0xE0C\n popl %fs:8\n popl %fs:4\n popl %fs:0\n"
#else
#define CTX_TIB_SAVE ""
#define CTX_TIB_LOAD ""
#endif
__asm__(".text\n.p2align 4\n" CTX_FUNC(port_ctx_swap)
        "movl 4(%esp), %eax\n movl 8(%esp), %edx\n"
        "pushl %ebp\n pushl %ebx\n pushl %esi\n pushl %edi\n" CTX_TIB_SAVE
        "movl %esp, (%eax)\n"
        "movl (%edx), %esp\n" CTX_TIB_LOAD
        "popl %edi\n popl %esi\n popl %ebx\n popl %ebp\n"
        "ret\n"
        ".p2align 4\n" CTX_FUNC(port_ctx_start)
        "xorl %ebp, %ebp\n andl $-16, %esp\n subl $12, %esp\n pushl %esi\n"
        "calll *%ebx\n ud2\n");
#elif defined(__aarch64__)
/* AAPCS64: x19-x29, x30 (the return address) and d8-d15 kept (x18 is the
   platform's on macOS and Windows: not touched) */
#define CTX_WORDS 20
__asm__(".text\n.p2align 4\n" CTX_FUNC(port_ctx_swap)
        "sub sp, sp, #160\n"
        "stp x19, x20, [sp, #0]\n stp x21, x22, [sp, #16]\n stp x23, x24, [sp, #32]\n"
        "stp x25, x26, [sp, #48]\n stp x27, x28, [sp, #64]\n stp x29, x30, [sp, #80]\n"
        "stp d8, d9, [sp, #96]\n stp d10, d11, [sp, #112]\n stp d12, d13, [sp, #128]\n"
        "stp d14, d15, [sp, #144]\n"
        "mov x9, sp\n str x9, [x0]\n"
        "ldr x9, [x1]\n mov sp, x9\n"
        "ldp x19, x20, [sp, #0]\n ldp x21, x22, [sp, #16]\n ldp x23, x24, [sp, #32]\n"
        "ldp x25, x26, [sp, #48]\n ldp x27, x28, [sp, #64]\n ldp x29, x30, [sp, #80]\n"
        "ldp d8, d9, [sp, #96]\n ldp d10, d11, [sp, #112]\n ldp d12, d13, [sp, #128]\n"
        "ldp d14, d15, [sp, #144]\n"
        "add sp, sp, #160\n"
        "ret\n"
        ".p2align 4\n" CTX_FUNC(port_ctx_start)
        "mov x0, x20\n mov x29, xzr\n mov x30, xzr\n"
        "blr x19\n brk #0\n");
#endif

void port_ctx_start(void);

/* A new context's frame at the top of [stack, stack + size): what
   port_ctx_swap pops, the callee-saved registers zero but two (the entry
   and its argument), the return address port_ctx_start */
void *port_ctx_make(void *stack, size_t size, void (*entry)(void *), void *arg) {
    uintptr_t top = ((uintptr_t)stack + size) & ~(uintptr_t)15;
    void **sp = (void **)top - CTX_WORDS;
    memset(sp, 0, CTX_WORDS * sizeof *sp);
#if defined(__x86_64__) && defined(_WIN32)
    /* (xmm6-15: words 0-19; the TIB: 20-22; r15 r14 r13 r12 rsi rdi rbx
       rbp: 23-30; the return address: 31) */
    sp[20] = (void *)top;
    sp[21] = stack;
    sp[22] = stack;
    sp[26] = arg;
    sp[29] = (void *)entry;
    sp[31] = (void *)port_ctx_start;
#elif defined(__x86_64__)
    /* (r15 r14 r13 r12 rbx rbp: 0-5; the return address: 6; 7 pads) */
    sp[3] = arg;
    sp[4] = (void *)entry;
    sp[6] = (void *)port_ctx_start;
#elif defined(__i386__)
    /* (Windows: the TIB's DeallocationStack, StackLimit, StackBase and
       ExceptionList (-1: the chain's end): 0-3; edi esi ebx ebp: 4-7;
       the return address: 8) */
#ifdef _WIN32
    sp[0] = stack;
    sp[1] = stack;
    sp[2] = (void *)top;
    sp[3] = (void *)(intptr_t)-1;
    sp[5] = arg;
    sp[6] = (void *)entry;
    sp[8] = (void *)port_ctx_start;
#else
    /* (edi esi ebx ebp: 0-3; the return address: 4) */
    sp[1] = arg;
    sp[2] = (void *)entry;
    sp[4] = (void *)port_ctx_start;
#endif
#elif defined(__aarch64__)
    /* (x19-x30: 0-11; d8-d15: 12-19) */
    sp[0] = (void *)entry;
    sp[1] = arg;
    sp[11] = (void *)port_ctx_start;
#endif
    return sp;
}

#endif
