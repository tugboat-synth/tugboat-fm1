/* SPDX-License-Identifier: GPL-3.0-only */
/* OCTFZ: A fuzz with an octave above, in the manner of the late sixties */
#include "module_sdk.h"
/* The wave folded up at zero (a rectifier: the octave above), OCTAVE crosses to it, then the fuzz. At twice the rate */
typedef struct { int32_t hp, dc, dc2, f, g; fx_x2_t x; } octfz_t;
static void octfz_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    octfz_t *s = st;
    int32_t d = fx_p(p[0]), g = 8192 + d * d * 30, o = fx_p(p[1]) * 258, k = 2600 + fx_p(p[2]) * 200, u[2 * CTL], b0 = fx_soft(9000);
    uint32_t i;
    (void)in, (void)r;
    fx_cut(&s->hp, l, n, 600);
    fx_up2(s->x.u, l, u, n);
    for (i = 0; i < 2u * n; i++) {
        int32_t x = u[i], w = fx_abs(x) * 2;
        w -= fx_lp(&s->dc, w, 73);
        u[i] = x + fx_mul(w - x, o);
    }
    fx_gain(&s->g, g, u, 2u * n, 400000);
    for (i = 0; i < 2u * n; i++)
        u[i] = fx_soft(u[i] + 9000) - b0;
    fx_dn2(s->x.d, u, l, n);
    fx_cut(&s->dc2, l, n, 146);
    for (i = 0; i < n; i++)
        l[i] = fx_mul(fx_lp(&s->f, l[i], k), 10000);
}
const mod_fx_t mod_desc_octfz = {
    "OCTFZ", {{"FUZZ", F_PCT, 0, 127, 60, 0, 0}, {"OCTAVE", F_PCT, 0, 127, 100, 0, 0}, {"TONE", F_PCT, 0, 127, 70, 0, 0}}, 1, octfz_run, 0,
};
MODULE(MODK_INSERT, 17, sizeof(octfz_t), 2, "OCTFZ", mod_desc_octfz)
