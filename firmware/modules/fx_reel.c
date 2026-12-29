/* SPDX-License-Identifier: GPL-3.0-only */
/* REEL: A tape machine: warm saturation, the bump in the bass, soft treble */
#include "module_sdk.h"
/* Loud treble saturates first (pre-emphasis before the curve, taken back after); BUMP at 70 Hz; AGE closes the top and lets hiss in */
typedef struct { int32_t e1, e2, t1, t2, g; fx_z2_t b; uint32_t nz; } reel_t;
static void reel_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    reel_t *s = st;
    int32_t d = fx_p(p[0]), g = 4096 + d * d, mk = (int32_t)((4096u << 12) / (uint32_t)(4096 + d * d * 5 / 8)), b = fx_p(p[1]) * 300, a = fx_p(p[2]), k = 30000 - a * 170, dg;
    fx_svf_t c;
    uint32_t i;
    (void)in, (void)r;
    fx_svf(&c, FXHZ(170), 4200);
    dg = (g - s->g) / (int32_t)n;
    for (i = 0; i < n; i++) {
        int32_t x = fx_in(l[i]), y, lp, bp;
        y = x + ((x - fx_lp(&s->e1, x, 11391)) >> 1);
        s->g += dg;
        y = fx_soft((int32_t)clamp64(((int64_t)y * s->g) >> 12, -400000, 400000) + 2500) - 2498;
        y -= (y - fx_lp(&s->e2, y, 11391)) / 3;
        y = (int32_t)(((int64_t)y * mk) >> 12);
        fx_svf_tick(&c, &s->b, y, &lp, &bp);
        y += fx_mul(bp, b);
        y += (int32_t)(fx_noise(&s->nz) >> 16) * a >> 14;
        l[i] = fx_lp(&s->t2, fx_lp(&s->t1, y, k), k);
    }
}
const mod_fx_t mod_desc_reel = {
    "REEL", {{"DRIVE", F_PCT, 0, 127, 50, 0, 0}, {"BUMP", F_PCT, 0, 127, 40, 0, 0}, {"AGE", F_PCT, 0, 127, 20, 0, 0}}, 0, reel_run, 0,
};
MODULE(MODK_INSERT, 19, sizeof(reel_t), 1, "REEL", mod_desc_reel)
