/* SPDX-License-Identifier: GPL-3.0-only */
/* SHIFT: A frequency shifter: slow phasing without end, or metal */
#include "module_sdk.h"
/* Two all-pass chains a quarter turn apart (O. Niemitalo's coefficients), a sine and a cosine; the left side moved up, the right down
 * (SPREAD 0: both up). HZ in the middle: still; the scale is cubic, +- 1 kHz */
typedef struct { uint32_t ph; int32_t x[8][2], y[8][2], d, fb; } shift_t;
static int32_t shift_ap(shift_t *s, uint32_t k, int32_t x)
{
    static const int32_t A[8] = {15711, 28707, 32024, 32692, 5294, 23007, 30843, 32440};      /* a^2, Q15 */
    int32_t y = clamp(fx_mul(x + s->y[k][1], A[k]) - s->x[k][1], -600000, 600000);
    s->x[k][1] = s->x[k][0], s->x[k][0] = x;
    s->y[k][1] = s->y[k][0], s->y[k][0] = y;
    return y;
}
static void shift_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    shift_t *s = st;
    int32_t v = fx_p(p[0]) - 64, inc = v * v * v * 372, fb = fx_p(p[1]) * 200, sp = fx_p(p[2]) * 258;
    uint32_t i, k;
    (void)in;
    for (i = 0; i < n; i++) {
        int32_t x = ((fx_in(l[i]) + fx_in(r[i])) >> 1) + fx_mul(s->fb, fb), a = fx_soft(x), b = a, sn, cs, u, d;
        for (k = 0; k < 4u; k++)
            a = shift_ap(s, k, a), b = shift_ap(s, k + 4u, b);
        u = s->d, s->d = a, a = u;                            /* (one chain a sample later) */
        sn = osc_sine(s->ph), cs = osc_sine(s->ph + 0x40000000u);
        s->ph += (uint32_t)inc;
        u = fx_mul(a, cs) - fx_mul(b, sn), d = fx_mul(a, cs) + fx_mul(b, sn);
        s->fb = u;
        l[i] = u, r[i] = u + fx_mul(d - u, sp);
    }
}
const mod_fx_t mod_desc_shift = {
    "SHIFT", {{"SHIFT", F_PCT, 0, 127, 70, 0, 0}, {"FDBK", F_PCT, 0, 127, 30, 0, 0}, {"SPREAD", F_PCT, 0, 127, 127, 0, 0}}, 0, shift_run, 0,
};
MODULE(MODK_STEREO, 35, sizeof(shift_t), 1, "SHIFT", mod_desc_shift)
