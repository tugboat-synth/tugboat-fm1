/* SPDX-License-Identifier: GPL-3.0-only */
/* TUBES: A green overdrive pedal: soft clipping of the middle, the bass kept clean */
#include "module_sdk.h"
/* As the Tube Screamer's circuit: only what is over 720 Hz gets the gain and the diodes, the dry goes along under it. At twice the rate */
typedef struct { int32_t hp, dc, t1, t2, g; fx_x2_t x; } tubes_t;
static void tubes_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    tubes_t *s = st;
    int32_t d = fx_p(p[0]), g = 8192 + d * d * 48, k = 3200 + fx_p(p[1]) * fx_p(p[1]) * 3 / 2, lv = fx_level(p[2]), u[2 * CTL], dry[2 * CTL];   /* 2 x .. 190 x (Q12), 720 Hz .. 9 kHz */
    uint32_t i;
    (void)in, (void)r;
    for (i = 0; i < n; i++)
        l[i] = fx_in(l[i]);
    fx_up2(s->x.u, l, u, n);
    for (i = 0; i < 2u * n; i++)
        dry[i] = u[i] >> 1, u[i] -= fx_lp(&s->hp, u[i], 1638);
    fx_gain(&s->g, g, u, 2u * n, 400000);
    for (i = 0; i < 2u * n; i++) {
        int32_t y = fx_soft(u[i]);
        u[i] = y - (fx_abs(y) >> 4) + dry[i];
    }
    fx_dn2(s->x.d, u, l, n);
    fx_cut(&s->dc, l, n, 146);
    for (i = 0; i < n; i++)
        l[i] = fx_mul12(fx_lp(&s->t2, fx_lp(&s->t1, l[i], k), 26000) >> 1, lv);
}
const mod_fx_t mod_desc_tubes = {
    "TUBES", {{"DRIVE", F_PCT, 0, 127, 60, 0, 0}, {"TONE", F_PCT, 0, 127, 70, 0, 0}, {"LEVEL", F_DB, 0, 127, 104, 0, 0}}, 1, tubes_run, 0,
};
MODULE(MODK_INSERT, 14, sizeof(tubes_t), 2, "TUBES", mod_desc_tubes)
