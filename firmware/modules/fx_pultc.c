/* SPDX-License-Identifier: GPL-3.0-only */
/* PULTC: A tube equalizer that makes the bass big without mud */
#include "module_sdk.h"
/* The old trick: boost at 60 Hz and cut a little above it at once; HIGH a wide bell at 8 kHz; WARM its tubes */
typedef struct { int32_t a, b, c; fx_z2_t h; } pultc_t;
static void pultc_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    pultc_t *s = st;
    int32_t lo = fx_p(p[0]) * 600, hi = fx_p(p[1]) * 500, w = 4096 + fx_p(p[2]) * 40;
    fx_svf_t f;
    uint32_t i;
    (void)in, (void)r;
    fx_svf(&f, FXHZ(1129), 7000);
    for (i = 0; i < n; i++) {
        int32_t x = fx_in(l[i]), y, lp, bp;
        y = x + fx_mul(fx_lp(&s->b, fx_lp(&s->a, x, 420), 420), lo);
        y -= fx_mul(fx_lp(&s->c, x, 1400) - (s->a >> 6), lo >> 2);
        fx_svf_tick(&f, &s->h, x, &lp, &bp);
        y += fx_mul(bp, hi);
        if (w != 4096)
            y = (int32_t)(((int64_t)fx_soft((int32_t)(((int64_t)y * w) >> 13)) * 8192) / w);
        l[i] = y;
    }
}
const mod_fx_t mod_desc_pultc = {
    "PULTC", {{"LOW", F_PCT, 0, 127, 60, 0, 0}, {"HIGH", F_PCT, 0, 127, 30, 0, 0}, {"WARM", F_PCT, 0, 127, 20, 0, 0}}, 0, pultc_run, 0,
};
MODULE(MODK_INSERT, 27, sizeof(pultc_t), 1, "PULTC", mod_desc_pultc)
