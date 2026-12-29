/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* The two inner loops of the simulated strings (src/eng_modal.c MD_PUSH, MD_RING2) by hand, bit for bit what the C does (the simulator:
 * tests/module_test.py). A taken jump costs 7.5 to 10 cycles here, a product 3, a load 2; so: few jumps, the velocities stay where the
 * products land, and a load or a store goes along with a product (#, one packet; r0 .. r7 only).
 *   FM1_MODAL_RING(x, v, k, d, x2, v2, k2, d2, w, q4)   two modes ringing, q4 x 4 samples added to w: ~9 cycles a mode and sample (C: 23)
 *   FM1_MODAL_PUSH(m, c, f, at, o)   one sample of 2 c modes under the hammer: ~23 cycles a mode (C: 48). A mode: x, v, k, d (32 bits),
 *                                    in, g (16), 20 bytes; at += x in, o += x g (64 bits) */
#ifndef FM1_MODAL_H
#define FM1_MODAL_H
#if defined(__pi32v2__) || defined(__PI32V2__)
#define FM1_MODAL_ASM
#define FM1_MR_2ND \
    "r1_r0 >>= 29\n\t%[x] += r0\n\t" \
    "r3_r2 = r2 * %[d2] (s)\n\tr3_r2 -= %[x2] * %[k2] (s)\n\tr3_r2 >>= 29\n\t%[x2] += r2\n\t" \
    "r4 += %[x]\n\tr4 += %[x2]\n\t"
#define FM1_MR_S(PUT, GET) \
    "r1_r0 = r0 * %[d] (s)  #\n\t" PUT "\n\tr1_r0 -= %[x] * %[k] (s)  #\n\t" GET "\n\t" FM1_MR_2ND
#define FM1_MODAL_RING(X, V, K, D, X2, V2, K2, D2, W, Q4) do { \
    register int32_t v_ __asm__("r0") = (V); \
    register int32_t v2_ __asm__("r2") = (V2); \
    register int32_t t_ __asm__("r4"); \
    register int32_t *w_ __asm__("r5") = (W); \
    __asm__ volatile( \
        "1:\n\t" \
        "r1_r0 = r0 * %[d] (s)  #\n\tr4 = [r5+0]\n\tr1_r0 -= %[x] * %[k] (s)\n\t" FM1_MR_2ND \
        FM1_MR_S("[r5+0] = r4", "r4 = [r5+4]") \
        FM1_MR_S("[r5+4] = r4", "r4 = [r5+8]") \
        FM1_MR_S("[r5+8] = r4", "r4 = [r5+12]") \
        "[r5+12] = r4\n\tr5 += 16\n\tif (--%[q] != 0) goto 1b" \
        : "+r"(v_), "+r"(v2_), "=&r"(t_), "+r"(w_), [x] "+r"(X), [x2] "+r"(X2), [q] "+r"(Q4) \
        : [k] "r"(K), [k2] "r"(K2), [d] "r"(D), [d2] "r"(D2) \
        : "r1", "r3", "memory"); \
    (V) = v_, (V2) = v2_; \
} while (0)
#define FM1_MP_M(X, V, K, I, G) \
    "r7 = [r6+" K "]\n\t%[in] = h[r6+" I "] (s)\n\t%[g] = h[r6+" G "] (s)\n\t" \
    "r0 = %[in] << 15  #\n\tr4 = [r6+" X "]\n\t" \
    "r1_r0 = %[f] * r0 (s)  #\n\tr5 = [r6+" V "]\n\t" \
    "r1_r0 -= r4 * r7 (s)\n\tr1_r0 >>= 29\n\tr5 += r0\n\tr4 += r5\n\t" \
    "%[at] += r4 * %[in] (s)  #\n\t[r6+" V "] = r5\n\t" \
    "%[o] += r4 * %[g] (s)  #\n\t[r6+" X "] = r4\n\t"
#define FM1_MODAL_PUSH(M, C, F, AT, O) do { \
    register void *m_ __asm__("r6") = (M); \
    uint32_t c_ = (C); \
    int32_t in_, g_; \
    __asm__ volatile( \
        "1:\n\t" \
        FM1_MP_M("0", "4", "8", "16", "18") \
        FM1_MP_M("20", "24", "28", "36", "38") \
        "r6 += 40\n\tif (--%[c] != 0) goto 1b" \
        : "+r"(m_), [at] "+&r"(AT), [o] "+&r"(O), [c] "+&r"(c_), [in] "=&r"(in_), [g] "=&r"(g_) \
        : [f] "r"(F) \
        : "r0", "r1", "r4", "r5", "r7", "memory"); \
} while (0)
#endif
#endif
