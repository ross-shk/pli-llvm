/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* rt_fiber_asm.c — the RISC-V fiber context switch, as module assembly (ADR-234). */

#if defined(__APPLE__)
#define RT_FIBER_SYM(name) "_" name
#else
#define RT_FIBER_SYM(name) name
#endif

/* RISC-V (LP64) callee-saved registers: s0-s11 (x8-x9, x18-x27) and ra (x1).
 *
 * Frame layout at [S-112, S), where S is the switch's entry stack pointer
 * (always 16-byte aligned per the RISC-V ABI):
 *
 *     [S-112, S-104)  s0   (x8)
 *     [S-104, S-96)   s1   (x9)
 *     [S-96,  S-88)   s2   (x18)
 *     [S-88,  S-80)   s3   (x19)
 *     [S-80,  S-72)   s4   (x20)
 *     [S-72,  S-64)   s5   (x21)
 *     [S-64,  S-56)   s6   (x22)
 *     [S-56,  S-48)   s7   (x23)
 *     [S-48,  S-40)   s8   (x24)
 *     [S-40,  S-32)   s9   (x25)
 *     [S-32,  S-24)   s10  (x26)
 *     [S-24,  S-16)   s11  (x27)
 *     [S-16,  S-8)    ra   (x1)   — the resume address
 *     [S-8,   S)      padding (keeps the frame 16-byte aligned)
 *
 * x1 (ra) holds the resume address: the return address of the
 * pli_fiber_switch call in the suspended code. The restore ends with `ret`,
 * after moving sp back to S: the resumed code then sees the stack pointer
 * it had at the call site. */

__asm__(
    ".text\n"
    ".globl " RT_FIBER_SYM("pli_fiber_switch") "\n"
    RT_FIBER_SYM("pli_fiber_switch") ":\n"
    "    addi    sp, sp, -112\n"     /* allocate 112-byte frame at S-112 */
    "    sd      x8, 0(sp)\n"        /* save s0 */
    "    sd      x9, 8(sp)\n"        /* save s1 */
    "    sd      x18, 16(sp)\n"      /* save s2 */
    "    sd      x19, 24(sp)\n"      /* save s3 */
    "    sd      x20, 32(sp)\n"      /* save s4 */
    "    sd      x21, 40(sp)\n"      /* save s5 */
    "    sd      x22, 48(sp)\n"      /* save s6 */
    "    sd      x23, 56(sp)\n"      /* save s7 */
    "    sd      x24, 64(sp)\n"      /* save s8 */
    "    sd      x25, 72(sp)\n"      /* save s9 */
    "    sd      x26, 80(sp)\n"      /* save s10 */
    "    sd      x27, 88(sp)\n"      /* save s11 */
    "    sd      x1, 96(sp)\n"       /* save ra (resume address) */
    "    sd      sp, 0(a0)\n"        /* from->sp = frame base (S-112) */
    "    ld      t0, 0(a1)\n"        /* t0 = to->sp = target's frame base */
    "    mv      sp, t0\n"
    "    ld      x1, 96(sp)\n"       /* restore ra */
    "    ld      x27, 88(sp)\n"      /* restore s11 */
    "    ld      x26, 80(sp)\n"      /* restore s10 */
    "    ld      x25, 72(sp)\n"      /* restore s9 */
    "    ld      x24, 64(sp)\n"      /* restore s8 */
    "    ld      x23, 56(sp)\n"      /* restore s7 */
    "    ld      x22, 48(sp)\n"      /* restore s6 */
    "    ld      x21, 40(sp)\n"      /* restore s5 */
    "    ld      x20, 32(sp)\n"      /* restore s4 */
    "    ld      x19, 24(sp)\n"      /* restore s3 */
    "    ld      x18, 16(sp)\n"      /* restore s2 */
    "    ld      x9, 8(sp)\n"        /* restore s1 */
    "    ld      x8, 0(sp)\n"        /* restore s0 */
    "    addi    sp, sp, 112\n"      /* sp = target's entry sp */
    "    ret\n"                      /* jump to restored ra */
    ".globl " RT_FIBER_SYM("pli_fiber_start") "\n"
    RT_FIBER_SYM("pli_fiber_start") ":\n"
    "    mv      t0, a1\n"           /* t0 = stack's top */
    "    addi    t0, t0, -16\n"
    "    and     t0, t0, -16\n"      /* t0 = S: 16-aligned frame top */
    "    addi    t1, t0, -112\n"     /* t1 = frame base = S - 112 */
    "    mv      t2, t1\n"           /* t2 = clear cursor (starts at frame base) */
    "    li      t3, 14\n"           /* 14 slots to clear (s0-s11 + ra) */
    "    mv      t4, zero\n"
    "1:  sd      t4, 0(t2)\n"        /* clear slot */
    "    addi    t2, t2, 8\n"
    "    addi    t3, t3, -1\n"
    "    bnez    t3, 1b\n"           /* t2 ends at S (frame top) */
    "    sd      a2, 96(t1)\n"       /* ra = entry point: the restore's ret jumps here */
    "    sd      t1, 0(a0)\n"        /* f->sp = frame base */
    "    sd      a2, 8(a0)\n"        /* f->pc = entry point */
    "    ret\n");
