/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* The two-pole filter over a buffer (src/eng_lib.c nw_svf) by hand, bit for bit what fx_svf_tick does (fm1_modal.h: why, and how a
 * product and a load or store go together). ~29 cycles a sample (C: 46).
 *   FM1_SVF_RUN(a1, a2, a3, a, b, hi, x, lp, bp, q4)   q4 x 4 samples; the state a, b is held within +-hi (a string: a constant) */
#ifndef FM1_SVF_H
#define FM1_SVF_H
#if defined(__pi32v2__) || defined(__PI32V2__)
#define FM1_SVF_ASM
#define FM1_SVF_S(O, HI) \
    "r4 = [r5+" O "]\n\tr4 = r4 - %[b]\n\t" \
    "r1_r0 = %[a1] * %[a] (s)\n\tr1_r0 += %[a2] * r4 (s)\n\tr1_r0 >>= 13\n\t" \
    "r3_r2 = %[a2] * %[a] (s)  #\n\t[r7+" O "] = r0\n\tr3_r2 += %[a3] * r4 (s)\n\tr3_r2 >>= 13\n\tr2 += %[b]\n\t" \
    "r4 = r0 << 1\n\t%[a] = r4 - %[a]\n\t" \
    "r4 = r2 << 1  #\n\t[r6+" O "] = r2\n\t%[b] = r4 - %[b]\n\t" \
    "r4 = " HI "\n\t%[a] = smin(%[a], r4)\n\t%[b] = smin(%[b], r4)\n\tr4 = 0x0 - r4\n\t" \
    "%[a] = smax(%[a], r4)\n\t%[b] = smax(%[b], r4)\n\t"
#define FM1_SVF_RUN(A1, A2, A3, A, B, HI, X, LP, BP, Q4) do { \
    register const int32_t *x_ __asm__("r5") = (X); \
    register int32_t *lp_ __asm__("r6") = (LP); \
    register int32_t *bp_ __asm__("r7") = (BP); \
    uint32_t q_ = (Q4); \
    __asm__ volatile( \
        "1:\n\t" FM1_SVF_S("0", HI) FM1_SVF_S("4", HI) FM1_SVF_S("8", HI) FM1_SVF_S("12", HI) \
        "r5 += 16\n\tr6 += 16\n\tr7 += 16\n\tif (--%[q] != 0) goto 1b" \
        : "+r"(x_), "+r"(lp_), "+r"(bp_), [a] "+r"(A), [b] "+r"(B), [q] "+r"(q_) \
        : [a1] "r"(A1), [a2] "r"(A2), [a3] "r"(A3) \
        : "r0", "r1", "r2", "r3", "r4", "memory"); \
} while (0)
#endif
#endif
