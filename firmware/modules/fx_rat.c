/* SPDX-License-Identifier: GPL-3.0-only */
/* RAT: A hard distortion pedal with its backwards FILTER knob */
#include "module_sdk.h"
/* As the RAT's: a high gain whose treble falls with the gain (its slow op-amp), a hard clip, a low-pass FILTER (up: darker). At twice the rate */
typedef struct { int32_t hp, slew, f, dc, g; fx_x2_t x; } rat_t;
static void rat_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    rat_t *s = st;
    int32_t d = fx_p(p[0]), g = 8192 + d * d * 120, f = 127 - fx_p(p[1]), k = 2100 + f * f * 9 / 5, sl = 30000 - d * 150, lv = fx_level(p[2]), u[2 * CTL];
    uint32_t i;
    (void)in, (void)r;
    fx_cut(&s->hp, l, n, 420);
    for (i = 0; i < n; i++)
        l[i] = fx_lp(&s->slew, l[i], sl);
    fx_up2(s->x.u, l, u, n);
    fx_gain(&s->g, g, u, 2u * n, 1000000);
    for (i = 0; i < 2u * n; i++)
        u[i] = clamp(u[i], -52000, 52000) + (fx_soft(u[i]) >> 3);   /* (a hard top, its corner a little round) */
    fx_dn2(s->x.d, u, l, n);
    for (i = 0; i < n; i++)
        l[i] = fx_lp(&s->f, l[i], k);
    fx_cut(&s->dc, l, n, 146);
    for (i = 0; i < n; i++)
        l[i] = fx_mul12(l[i], lv);
}
const mod_fx_t mod_desc_rat = {
    "RAT", {{"DIST", F_PCT, 0, 127, 60, 0, 0}, {"FILTER", F_PCT, 0, 127, 50, 0, 0}, {"LEVEL", F_DB, 0, 127, 88, 0, 0}}, 1, rat_run, 0,
};
MODULE(MODK_INSERT, 15, sizeof(rat_t), 2, "RAT", mod_desc_rat)
