/* SPDX-License-Identifier: GPL-3.0-only */
/* LOFI: An old record: it wobbles, crackles and has lost its top */
#include "module_sdk.h"
typedef struct { uint32_t w, a, b, nz; int32_t hp[2], l1[2], l2[2], pop, plp; int16_t q[2][512]; } lofi_t;
static void lofi_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    lofi_t *s = st;
    int32_t age = fx_p(p[0]), wow = fx_p(p[1]), du = fx_p(p[2]), k = 24000 - age * 165, h = 200 + age * 14, d0, d1, d;
    uint32_t i, c;
    (void)in;
    d0 = 57000 + (int32_t)(((int64_t)(osc_sine(s->a) * 3 + osc_sine(s->b)) * wow) >> 9);
    s->a += 53600u * 32u, s->b += 390000u * 32u;               /* 33 1/3 turns a minute, and a flutter at 4 Hz */
    d1 = 57000 + (int32_t)(((int64_t)(osc_sine(s->a) * 3 + osc_sine(s->b)) * wow) >> 9);
    for (i = 0; i < n; i++) {
        int32_t v[2], y;
        uint32_t z = fx_noise(&s->nz);
        s->q[0][s->w & 511u] = fx_q(l[i]), s->q[1][s->w & 511u] = fx_q(r[i]);
        s->w++;
        d = d0 + (d1 - d0) * (int32_t)i / (int32_t)n;
        if (du && (z >> 7) < (uint32_t)du * 24u)               /* a crackle, now and then */
            s->pop = (int32_t)(fx_noise(&s->nz) >> 17) - 16384;
        s->pop -= s->pop >> 3;
        y = fx_lp(&s->plp, s->pop * 2 + ((int32_t)(z >> 16) - 32768) / 40, 14000);
        y = (int32_t)(((int64_t)y * du) >> 8);
        for (c = 0; c < 2u; c++) {
            v[c] = fx_tap(s->q[c], s->w, (uint32_t)clamp(d, 300, 500 << 8), 511u);
            v[c] = fx_lp(&s->l2[c], fx_lp(&s->l1[c], v[c], k), k);
            v[c] -= fx_lp(&s->hp[c], v[c], h);
        }
        l[i] = v[0] + y, r[i] = v[1] + y;
    }
}
const mod_fx_t mod_desc_lofi = {
    "LOFI", {{"AGE", F_PCT, 0, 127, 70, 0, 0}, {"WOW", F_PCT, 0, 127, 40, 0, 0}, {"DUST", F_PCT, 0, 127, 40, 0, 0}}, 0, lofi_run, 0,
};
MODULE(MODK_STEREO, 45, sizeof(lofi_t), 1, "LOFI", mod_desc_lofi)
