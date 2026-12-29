/* SPDX-License-Identifier: GPL-3.0-only */
/* AIR: Adds sparkle on top and weight below that were not there */
#include "module_sdk.h"
/* An exciter: new harmonics made from what is over FREQ (AIR) and from the bass (BODY: so small speakers let it be heard) */
typedef struct { fx_z2_t h; int32_t b1, b2, dc, o; } air_t;
static void air_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    air_t *s = st;
    int32_t a = fx_p(p[0]) * 258, b = fx_p(p[1]) * 200;
    fx_svf_t f;
    uint32_t i;
    (void)in, (void)r;
    fx_svf(&f, FXHZ(790) + fx_p(p[2]) * 72, 5793);
    for (i = 0; i < n; i++) {
        int32_t x = fx_in(l[i]), lp, bp, h, y, u;
        fx_svf_tick(&f, &s->h, x, &lp, &bp);
        h = fx_svf_hp(&f, x, lp, bp);
        y = fx_soft(h * 6 + (fx_abs(h) << 1)) >> 2;
        u = fx_lp(&s->b2, fx_lp(&s->b1, x, 700), 700);
        u = fx_soft(u * 3 + fx_abs(u));
        u -= fx_lp(&s->dc, u, 300);
        l[i] = x + fx_mul(y - fx_lp(&s->o, y, 11391), a) + fx_mul(u, b);
    }
}
const mod_fx_t mod_desc_air = {
    "AIR", {{"AIR", F_PCT, 0, 127, 60, 0, 0}, {"BODY", F_PCT, 0, 127, 30, 0, 0}, {"FREQ", F_PCT, 0, 127, 64, 0, 0}}, 0, air_run, 0,
};
MODULE(MODK_INSERT, 28, sizeof(air_t), 1, "AIR", mod_desc_air)
