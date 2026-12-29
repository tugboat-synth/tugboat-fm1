/* SPDX-License-Identifier: GPL-3.0-only */
/* WIDE: Spreads the sound wide, the bass kept in the middle */
#include "module_sdk.h"
/* A side made out of the middle by two short all-passes: in mono it cancels, nothing is lost */
typedef struct { uint8_t i, j; int32_t hp, sl; int16_t a[113], b[61]; } wide_t;
static void wide_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    wide_t *s = st;
    int32_t w = fx_p(p[0]) * 330, k = 200 + fx_p(p[1]) * 30, t = fx_p(p[2]) * 200 + 6000;
    uint32_t i;
    (void)in;
    for (i = 0; i < n; i++) {
        int32_t m = (fx_in(l[i]) + fx_in(r[i])) >> 1, sd = (l[i] - r[i]) >> 1, x, z, v;
        x = m - fx_lp(&s->hp, m, k);
        z = s->a[s->i] << 2, v = x + (z * 5 >> 3), s->a[s->i] = fx_q(v), x = z - (int32_t)(((int64_t)v * 5) >> 3);
        s->i = (uint8_t)(s->i + 1u >= 113u ? 0u : s->i + 1u);
        z = s->b[s->j] << 2, v = x + (z >> 1), s->b[s->j] = fx_q(v), x = z - (v >> 1);
        s->j = (uint8_t)(s->j + 1u >= 61u ? 0u : s->j + 1u);
        x = fx_mul(fx_lp(&s->sl, x, t), w) + sd;
        l[i] = m + x, r[i] = m - x;
    }
}
const mod_fx_t mod_desc_wide = {
    "WIDE", {{"WIDTH", F_PCT, 0, 127, 70, 0, 0}, {"BASS", F_PCT, 0, 127, 40, 0, 0}, {"TONE", F_PCT, 0, 127, 110, 0, 0}}, 0, wide_run, 0,
};
MODULE(MODK_STEREO, 46, sizeof(wide_t), 1, "WIDE", mod_desc_wide)
