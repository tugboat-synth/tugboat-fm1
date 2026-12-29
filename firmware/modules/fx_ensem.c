/* SPDX-License-Identifier: GPL-3.0-only */
/* ENSEM: The triple chorus of the seventies string machines */
#include "module_sdk.h"
/* One line, three taps a third of a turn apart, moved by a slow and a fast wave at once */
typedef struct { uint32_t w, a, b; int32_t lp[3]; int16_t q[1024]; } ensem_t;
static void ensem_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    ensem_t *s = st;
    uint32_t i, j, ia = 40000u + (uint32_t)fx_p(p[0]) * 420u, d[3];
    int32_t dp = fx_p(p[1]), k = 9000 + fx_p(p[2]) * 160, dd[3], t[3];
    (void)in;
    for (j = 0; j < 3u; j++) {
        uint32_t o = j * 0x55555555u;
        int32_t v0 = osc_sine(s->a + o) * 5 + osc_sine(s->b + o), v1 = osc_sine(s->a + ia * n + o) * 5 + osc_sine(s->b + ia * n * 9u + o);
        d[j] = (uint32_t)((66000 << 6) + (int32_t)(((int64_t)v0 * dp) >> 3));         /* 5.8 ms +- 4 */
        dd[j] = (int32_t)(((int64_t)(v1 - v0) * dp) >> 3) / (int32_t)n;
    }
    s->a += ia * n, s->b += ia * n * 9u;
    for (i = 0; i < n; i++) {
        s->q[s->w++ & 1023u] = fx_q((fx_in(l[i]) + fx_in(r[i])) >> 1);
        for (j = 0; j < 3u; j++) {
            t[j] = fx_lp(&s->lp[j], fx_tap(s->q, s->w, d[j] >> 6, 1023u), k);
            d[j] += (uint32_t)dd[j];
        }
        l[i] = fx_mul(t[0], 26000) + (t[1] >> 1), r[i] = fx_mul(t[2], 26000) + (t[1] >> 1);
    }
}
const mod_fx_t mod_desc_ensem = {
    "ENSEM", {{"RATE", F_PCT, 0, 127, 50, 0, 0}, {"DEPTH", F_PCT, 0, 127, 70, 0, 0}, {"TONE", F_PCT, 0, 127, 90, 0, 0}}, 0, ensem_run, 0,
};
MODULE(MODK_STEREO, 32, sizeof(ensem_t), 1, "ENSEM", mod_desc_ensem)
