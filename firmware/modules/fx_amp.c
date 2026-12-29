/* SPDX-License-Identifier: GPL-3.0-only */
/* AMP: A guitar amplifier with its cabinet: clean, crunch or lead */
#include "module_sdk.h"
/* Two tube stages (lopsided: even harmonics), a tone control around 650 Hz, a speaker: 90 Hz to 4.5 kHz with its bump at 2.4 kHz.
 * The tubes at twice the rate */
static const char *const N_AMP[] = {"CLEAN", "CRNCH", "LEAD", 0};
typedef struct { int32_t hp, a, b, dc, g; fx_z2_t z[4]; fx_x2_t x; } amp_t;
static void amp_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const int32_t G0[3] = {4096, 12000, 26000}, G1[3] = {14, 60, 240};
    static const uint16_t F[4] = {FXHZ(622), FXHZ(1012), FXHZ(1012), FXHZ(222)}, K[4] = {5000, 2300, 6400, 5000};   /* TONE; the cabinet */
    amp_t *s = st;
    uint32_t i, j, m = fx_pick(p[0], 3u);
    int32_t d = fx_p(p[1]), g = G0[m] + d * d * G1[m], t = (fx_p(p[2]) - 64) * 256, u[2 * CTL];
    fx_svf_t c;
    (void)in, (void)r;
    fx_cut(&s->hp, l, n, m ? 900 : 300);
    fx_up2(s->x.u, l, u, n);
    fx_gain(&s->g, g, u, 2u * n, 400000);
    for (i = 0; i < 2u * n; i++) {
        int32_t y = fx_soft(u[i] + 14000) - 13800;
        y = fx_lp(&s->a, y, 9300);
        if (m)
            y = fx_soft(y * (m == 2u ? 4 : 2) - 8000) + 7900;
        u[i] = y;
    }
    fx_dn2(s->x.d, u, l, n);
    fx_cut(&s->dc, l, n, 200);
    for (j = 0; j < 4u; j++) {
        int32_t *lp = u, *bp = u + CTL;
        fx_svf(&c, F[j], K[j]);
        fx_svf_run(&c, &s->z[j], l, lp, bp, n);
        for (i = 0; i < n; i++)
            l[i] = !j ? l[i] + fx_mul(bp[i], t) : j < 3u ? lp[i] : fx_mul(fx_svf_hp(&c, l[i], lp[i], bp[i]), m ? 9500 : 14000);
    }
}
const mod_fx_t mod_desc_amp = {
    "AMP", {{"MODEL", F_INT, 0, 127, 64, N_AMP, 0}, {"GAIN", F_PCT, 0, 127, 60, 0, 0}, {"TONE", F_PCT, 0, 127, 64, 0, 0}}, 1, amp_run, 0,
};
MODULE(MODK_INSERT, 18, sizeof(amp_t), 2, "AMP", mod_desc_amp)
