/* SPDX-License-Identifier: GPL-3.0-only */
/* VALVE: A tube preamp: warm, then crunchy. The harder you play, the more it growls */
#include "module_sdk.h"
/* Two triodes one after the other, at twice the rate. Each rounds one side of the wave sooner than the other (the grid takes current, the
 * plate runs out), the second the other way round. BIAS: how lopsided, so how many even overtones. A loud note pulls the first one's
 * working point down for a moment (the coupling capacitor charges): the attack bites, then it blooms. As loud at every GAIN */
typedef struct { int32_t hp, sag, c1, m, t1, t2, dc, g; fx_x2_t x; } valve_t;
static void valve_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    valve_t *s = st;
    int32_t d = fx_p(p[0]), g = 4096 + d * d * 13 + d * d / 16 * d * 2, b = 4000 + fx_p(p[1]) * 420, t = fx_p(p[2]), k = 5200 + t * t * 3 / 2;
    int32_t mk = (int32_t)((17300u << 12) / (uint32_t)(4096 + d * 40)), b1, b2, u[2 * CTL];
    uint32_t i;
    (void)in, (void)r;
    fx_cut(&s->hp, l, n, 190);
    fx_up2(s->x.u, l, u, n);
    fx_gain(&s->g, g, u, 2u * n, 600000);
    b1 = fx_soft(b), b2 = fx_soft(b / 2);
    for (i = 0; i < 2u * n; i++) {
        int32_t v = u[i], y;
        fx_lp(&s->sag, v > 40000 ? v - 40000 : 0, 30);        /* 13 ms */
        y = fx_lp(&s->m, fx_soft(v + b - (s->sag >> 7)) - b1, 17000);   /* the grid's own capacitance: 10 kHz */
        y -= fx_lp(&s->c1, y, 60);
        u[i] = b2 - fx_soft(b / 2 - y * 2);
    }
    fx_dn2(s->x.d, u, l, n);
    fx_cut(&s->dc, l, n, 100);
    for (i = 0; i < n; i++)
        l[i] = fx_mul(fx_lp(&s->t2, fx_lp(&s->t1, l[i], k), 24000), mk);
}
const mod_fx_t mod_desc_valve = {
    "VALVE", {{"GAIN", F_PCT, 0, 127, 64, 0, 0}, {"BIAS", F_PCT, 0, 127, 50, 0, 0}, {"TONE", F_PCT, 0, 127, 80, 0, 0}}, 1, valve_run, 0,
};
MODULE(MODK_INSERT, 47, sizeof(valve_t), 1, "VALVE", mod_desc_valve)
