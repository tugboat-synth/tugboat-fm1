/* SPDX-License-Identifier: GPL-3.0-only */
/* CHAIN: A heavy metal pedal, the Swedish chainsaw: huge gain, bass and bite pushed hard */
#include "module_sdk.h"
/* In the manner of Boss' HM-2: gain, uneven clipping, gain and clipping again (at twice the rate), then two resonant peaks that
 * LOW (87 Hz) and HIGH (1 kHz and up) push or pull */
typedef struct { int32_t hp, a, dc, top, g; fx_z2_t z[3]; fx_x2_t x; } chain_t;
static void chain_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    chain_t *s = st;
    int32_t d = fx_p(p[0]), g = 16384 + d * d * 90, lo = (fx_p(p[1]) - 40) * 420, hi = (fx_p(p[2]) - 30) * 400, u[2 * CTL], y[CTL], b0 = fx_soft(12000) * 3;
    fx_svf_t c;
    uint32_t i, j;
    (void)in, (void)r;
    fx_cut(&s->hp, l, n, 500);
    fx_up2(s->x.u, l, u, n);
    fx_gain(&s->g, g, u, 2u * n, 600000);
    for (i = 0; i < 2u * n; i++)
        u[i] = clamp(fx_lp(&s->a, fx_soft(u[i] + 12000) * 3 - b0, 9000), -44000 - b0, 52000 - b0);
    fx_dn2(s->x.d, u, l, n);
    fx_cut(&s->dc, l, n, 146);
    for (i = 0; i < n; i++)
        y[i] = l[i] >> 1;
    for (j = 0; j < 3u; j++, lo = hi) {
        fx_svf(&c, j ? j > 1u ? FXHZ(790) : FXHZ(700) : FXHZ(216), j ? 3000 : 3600);
        fx_svf_run(&c, &s->z[j], l, u, u + CTL, n);
        for (i = 0; i < n; i++)
            y[i] += fx_mul(u[CTL + i], lo);
    }
    for (i = 0; i < n; i++)
        l[i] = fx_mul(fx_lp(&s->top, clamp(y[i], -400000, 400000), 16500), 11000);
}
const mod_fx_t mod_desc_chain = {
    "CHAIN", {{"DIST", F_PCT, 0, 127, 90, 0, 0}, {"LOW", F_PCT, 0, 127, 90, 0, 0}, {"HIGH", F_PCT, 0, 127, 90, 0, 0}}, 1, chain_run, 0,
};
MODULE(MODK_INSERT, 48, sizeof(chain_t), 1, "CHAIN", mod_desc_chain)
