/* SPDX-License-Identifier: GPL-3.0-only */
/* MUFF: A big singing fuzz: two clipping stages, the scooped tone */
#include "module_sdk.h"
/* As the Big Muff's: two stages one after the other, each with its treble held down, then a low and a high path that TONE crosses.
 * The stages at twice the rate */
typedef struct { int32_t hp, a, b, lo, hi, dc, g; fx_x2_t x; } muff_t;
static void muff_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    muff_t *s = st;
    int32_t d = fx_p(p[0]), g = 12288 + d * d * 40, t = fx_p(p[1]) * 258, lv = fx_level(p[2]), b0 = fx_soft(3000), u[2 * CTL];
    uint32_t i;
    (void)in, (void)r;
    fx_cut(&s->hp, l, n, 280);
    fx_up2(s->x.u, l, u, n);
    fx_gain(&s->g, g, u, 2u * n, 500000);
    for (i = 0; i < 2u * n; i++)
        u[i] = fx_soft(fx_lp(&s->b, fx_soft(fx_lp(&s->a, u[i], 4860)) * 5, 4860) + 3000) - b0;
    fx_dn2(s->x.d, u, l, n);
    for (i = 0; i < n; i++) {
        int32_t y = l[i], lo, hi;
        lo = fx_lp(&s->lo, y, 1830);                          /* 408 Hz */
        hi = fx_lp(&s->hi, y, 7500);                          /* 1.8 kHz: between them the scoop */
        l[i] = fx_mul(lo, 32767 - t) + fx_mul(y - hi, t);
    }
    fx_cut(&s->dc, l, n, 146);
    for (i = 0; i < n; i++)
        l[i] = fx_mul12(l[i], lv);
}
const mod_fx_t mod_desc_muff = {
    "MUFF", {{"SUST", F_PCT, 0, 127, 70, 0, 0}, {"TONE", F_PCT, 0, 127, 50, 0, 0}, {"LEVEL", F_DB, 0, 127, 102, 0, 0}}, 1, muff_run, 0,
};
MODULE(MODK_INSERT, 16, sizeof(muff_t), 2, "MUFF", mod_desc_muff)
