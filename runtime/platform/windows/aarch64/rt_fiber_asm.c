/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* rt_fiber_asm.c - the fiber context switch, as module assembly (ADR-234). */

/* The Windows ARM64 variant.
 *
 * The integer calling convention matches AAPCS64 (arguments in x0-x7,
 * callee-saved x19-x28 and d8-d15, 16-byte stack alignment), so the
 * register frame is identical to the POSIX AArch64 backend: 176 bytes at
 * [S-176, S), where S is the switch's entry stack pointer:
 *
 *     [S-176, S-112)  d8-d15   the low 64 bits of the SIMD callee-saved set
 *     [S-112, S-32)   x19-x28  the general callee-saved registers
 *     [S-32, S-16)    x29, x30 the frame pointer and the link register
 *     [S-16, S)       padding, so the frame stays 16-byte aligned
 *
 * x30 is the resume address, and the saved fiber pointer is the frame
 * base (S-176), exactly as in the POSIX file.
 *
 * Two Windows-specific rules the POSIX file does not have:
 *
 * 1. x18 is reserved: it points to the TEB. The switch never saves,
 *    restores, or modifies it.
 *
 * 2. The TEB carries the running stack's StackBase (offset 0x08) and
 *    StackLimit (offset 0x10), and __chkstk compares its probe target
 *    against StackLimit. A stack switch that left the thread's old
 *    limits in place would make every frame larger than one page on a
 *    fiber stack probe against the wrong limit. So the switch maintains
 *    both fields from the fiber's own description: pli_fiber.stack_base
 *    (offset 16) is the usable low address (the new StackLimit) and
 *    pli_fiber.stack_size (offset 24) the size (StackBase = low + size).
 *
 *    A context with stack_base == NULL is an OS-thread context (a
 *    worker's sched_ctx): its real limits are the ones the TEB already
 *    holds, so the first switch *away* from such a context captures them
 *    into the context's stack_base/stack_size fields, and every later
 *    switch *to* it writes them back. Switching to a still-NULL context
 *    leaves the TEB alone (only possible before the first capture). */

#if defined(__APPLE__)
#error "the Windows ARM64 backend does not build for Darwin"
#endif

#define RT_FIBER_SYM(name) name

__asm__(
    ".text\n"
    ".globl " RT_FIBER_SYM("pli_fiber_switch") "\n"
    RT_FIBER_SYM("pli_fiber_switch") ":\n"
    "    mov     x9, sp\n"           /* S: the entry sp */
    "    sub     sp, sp, #176\n"     /* the register slots land at [S-176, S) */
    "    stp     d8,  d9,  [sp, #0]\n"
    "    stp     d10, d11, [sp, #16]\n"
    "    stp     d12, d13, [sp, #32]\n"
    "    stp     d14, d15, [sp, #48]\n"
    "    stp     x19, x20, [sp, #64]\n"
    "    stp     x21, x22, [sp, #80]\n"
    "    stp     x23, x24, [sp, #96]\n"
    "    stp     x25, x26, [sp, #112]\n"
    "    stp     x27, x28, [sp, #128]\n"
    "    stp     x29, x30, [sp, #144]\n" /* x30 is the resume address */
    "    sub     x11, x9, #176\n"     /* the frame base = S-176 */
    "    str     x11, [x0]\n"         /* from->sp = the frame base */
    /* An OS-thread context (stack_base == NULL) has no recorded limits:
     * capture the thread's real ones from the TEB into its fields. */
    "    ldr     x12, [x0, #16]\n"    /* from->stack_base */
    "    cbnz    x12, 1f\n"           /* a fiber: its fields already describe it */
    "    ldr     x13, [x18, #0x10]\n" /* TEB StackLimit (the usable low address) */
    "    str     x13, [x0, #16]\n"    /* from->stack_base = StackLimit */
    "    ldr     x14, [x18, #0x08]\n" /* TEB StackBase */
    "    sub     x14, x14, x13\n"
    "    str     x14, [x0, #24]\n"    /* from->stack_size = StackBase - StackLimit */
    "1:\n"
    /* Point the TEB at the resumed context's stack, so __chkstk probes
     * against the right limit. A still-NULL context keeps the TEB as is. */
    "    ldr     x12, [x1, #16]\n"    /* to->stack_base */
    "    cbz     x12, 2f\n"
    "    ldr     x13, [x1, #24]\n"    /* to->stack_size */
    "    add     x14, x12, x13\n"     /* StackBase = low + size */
    "    str     x14, [x18, #0x08]\n" /* TEB StackBase */
    "    str     x12, [x18, #0x10]\n" /* TEB StackLimit */
    "2:\n"
    "    ldr     x10, [x1]\n"         /* to->sp = S' */
    "    mov     sp, x10\n"
    "    ldp     d8,  d9,  [sp, #0]\n"
    "    ldp     d10, d11, [sp, #16]\n"
    "    ldp     d12, d13, [sp, #32]\n"
    "    ldp     d14, d15, [sp, #48]\n"
    "    ldp     x19, x20, [sp, #64]\n"
    "    ldp     x21, x22, [sp, #80]\n"
    "    ldp     x23, x24, [sp, #96]\n"
    "    ldp     x25, x26, [sp, #112]\n"
    "    ldp     x27, x28, [sp, #128]\n"
    "    ldp     x29, x30, [sp, #144]\n"
    "    add     sp, sp, #176\n"      /* sp = S', as the resumed code expects */
    "    ret\n"                       /* jump to the restored x30 */
    ".globl " RT_FIBER_SYM("pli_fiber_start") "\n"
    RT_FIBER_SYM("pli_fiber_start") ":\n"
    "    mov     x9, x1\n"            /* the stack's top */
    "    sub     x10, x9, #16\n"
    "    and     x10, x10, #-16\n"    /* S: 16-aligned */
    "    mov     x11, x10\n"
    "    sub     x11, x11, #176\n"    /* the register save area */
    "    mov     x12, #22\n"          /* 176 bytes of callee-saved slots to clear */
    "    mov     x13, xzr\n"
    "3:  str     x13, [x11], #8\n"
    "    sub     x12, x12, #1\n"
    "    cbnz    x12, 3b\n"           /* x11 is its base + 176 = S again */
    "    sub     x11, x11, #176\n"
    "    str     x2, [x11, #152]\n"   /* x30 = the entry point: the restore's ret */
    "    str     x11, [x0]\n"         /* f->sp = the frame base */
    "    str     x2, [x0, #8]\n"      /* f->pc = the entry point */
    "    ret\n");
