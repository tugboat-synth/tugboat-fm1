/* SPDX-License-Identifier: GPL-3.0-only */
/* WAH: A wah that follows how hard you play */
#include "module_sdk.h"
typedef struct { fx_z2_t z; int32_t env, cut; } wah_t;
static void wah_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    wah_t *s = st;
    int32_t pk = 0, c;
    fx_svf_t f;
    uint32_t i;
    (void)in, (void)r;
    for (i = 0; i < n; i++)
        pk = fx_abs(l[i]) > pk ? fx_abs(l[i]) : pk;
    s->env += pk > s->env ? (pk - s->env) >> 3 : (pk - s->env) >> 7;
    c = FXHZ(470) + (fx_p(p[1]) - 32) * 128 + (int32_t)(((int64_t)clamp(s->env, 0, 65536) * fx_p(p[0]) * 110) >> 16);
    s->cut += (clamp(c, FXHZ(300), FXHZ(1080)) - s->cut) >> 2;
    fx_svf(&f, s->cut, 6000 - fx_p(p[2]) * 43);
    for (i = 0; i < n; i++) {
        int32_t x = fx_in(l[i]), lp, bp;
        fx_svf_tick(&f, &s->z, x, &lp, &bp);
        l[i] = bp + (bp >> 1) + (lp >> 1);
    }
}
const mod_fx_t mod_desc_wah = {
    "WAH", {{"SENS", F_PCT, 0, 127, 80, 0, 0}, {"BASE", F_PCT, 0, 127, 32, 0, 0}, {"RES", F_PCT, 0, 127, 90, 0, 0}}, 0, wah_run, 0,
};
MODULE(MODK_INSERT, 24, sizeof(wah_t), 1, "WAH", mod_desc_wah)
