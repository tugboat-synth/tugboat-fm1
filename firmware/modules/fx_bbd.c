/* SPDX-License-Identifier: GPL-3.0-only */
/* BBD: The dark analog echo pedal, its repeats blurred and moving */
#include "module_sdk.h"
#define BBD_N 30000u
typedef struct { uint32_t w, ph; int32_t t8, l1, l2, l3, hp; int16_t q[BBD_N]; } bbd_t;
static void bbd_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    bbd_t *s = st;
    int32_t v = fx_p(p[0]), to = (900 + v * v * 14 / 8 + v * 5) << 8, fb = fx_p(p[1]) * 275, m = fx_p(p[2]), d, e, dd, de, k;      /* 20 .. 675 ms */
    uint32_t i, j;
    if (!s->t8)
        s->t8 = to;
    k = clamp(17000 - (s->t8 >> 8) / 3, 7000, 17000);          /* (a longer time: a slower clock, darker) */
    d = clamp(s->t8 + (osc_sine(s->ph) * m >> 6), 512, (int32_t)(BBD_N - 4u) << 8);
    e = clamp(s->t8 - (osc_sine(s->ph) * m >> 6), 512, (int32_t)(BBD_N - 4u) << 8);
    s->ph += 60000u * 32u, s->t8 += (to - s->t8) >> 7;
    dd = clamp(s->t8 + (osc_sine(s->ph) * m >> 6), 512, (int32_t)(BBD_N - 4u) << 8) - d;
    de = clamp(s->t8 - (osc_sine(s->ph) * m >> 6), 512, (int32_t)(BBD_N - 4u) << 8) - e;
    for (i = 0; i < n; i++) {
        int32_t y[2];
        for (j = 0; j < 2u; j++) {
            int32_t z = j ? e + de * (int32_t)i / (int32_t)CTL : d + dd * (int32_t)i / (int32_t)CTL, at = (int32_t)s->w - 1 - (z >> 8), a, b;
            if (at < 0)
                at += (int32_t)BBD_N;
            a = s->q[at], b = s->q[at ? at - 1 : (int32_t)BBD_N - 1];
            y[j] = (a << 2) + (((b - a) * (z & 255)) >> 6);
        }
        l[i] = y[0], r[i] = y[1];
        y[0] = fx_lp(&s->l2, fx_lp(&s->l1, in[i] + fx_mul((y[0] + y[1]) >> 1, fb), k), k);
        y[0] -= fx_lp(&s->hp, y[0], 380);
        s->q[s->w] = fx_q(fx_soft(y[0]));
        s->w = s->w + 1u >= BBD_N ? 0u : s->w + 1u;
    }
}
const mod_fx_t mod_desc_bbd = {
    "BBD", {{"TIME", F_PCT, 0, 127, 80, 0, 0}, {"FDBK", F_PCT, 0, 127, 50, 0, 0}, {"MOD", F_PCT, 0, 127, 40, 0, 0}}, 5000, bbd_run, 0,
};
MODULE(MODK_SEND, 39, sizeof(bbd_t), 1, "BBD", mod_desc_bbd)
