/* SPDX-License-Identifier: GPL-3.0-only */
/* OTT: Three bands squeezed up and down: loud, bright and close */
#include "module_sdk.h"
static const char *const N_OTT[] = {"FAST", "MEDIUM", "SLOW", "LONG", 0};
/* Bands split at 120 Hz and 2.5 kHz (what one leaves the next takes: with DEPTH 0 the sound itself). Each band is pulled towards
 * its level from above and from below */
typedef struct { fx_z2_t a[2], b[2]; int32_t env[3], g[3]; } ott_t;
static void ott_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const int32_t AIM[3] = {14 * 256 + 180, 14 * 256 + 40, 13 * 256 + 60};
    ott_t *s = st;
    int32_t pk[3] = {0, 0, 0}, dp = fx_p(p[0]), b[2][3][CTL], g[3], dg[3], j, sh = 3 + (int32_t)fx_pick(p[1], 4u);
    fx_svf_t c1, c2;
    uint32_t i, c;
    (void)in;
    fx_svf(&c1, FXHZ(280), 5793), fx_svf(&c2, FXHZ(894), 5793);
    for (c = 0; c < 2u; c++)
        for (i = 0; i < n; i++) {
            int32_t x = fx_in(c ? r[i] : l[i]), lp, bp;
            fx_svf_tick(&c1, &s->a[c], x, &lp, &bp);
            b[c][0][i] = lp, x -= lp;
            fx_svf_tick(&c2, &s->b[c], x, &lp, &bp);
            b[c][2][i] = fx_svf_hp(&c2, x, lp, bp);
            b[c][1][i] = x - b[c][2][i];
            for (j = 0; j < 3; j++) {
                int32_t a = fx_abs(b[c][j][i]);
                pk[j] = a > pk[j] ? a : pk[j];
            }
        }
    for (j = 0; j < 3; j++) {
        int32_t e, q, g0 = s->g[j] ? s->g[j] : 32768;
        s->env[j] += pk[j] > s->env[j] ? (pk[j] - s->env[j]) >> 2 : (pk[j] - s->env[j]) >> sh;
        e = AIM[j] - fx_log2((uint32_t)s->env[j] + 1u);       /* + : too quiet */
        q = e > 0 ? (e > 1024 ? 1024 - ((e - 1024) >> 1) : e) * 5 / 8 : e * 3 / 4;   /* (up at most 15 dB, silence not at all) */
        q = (q < 0 && e > 0 ? 0 : q) * dp / 127 + (j == 2 ? (fx_p(p[2]) - 64) * 4 : 0);
        s->g[j] = fx_exp2(q);
        g[j] = g0, dg[j] = (s->g[j] - g0) / (int32_t)n;
    }
    for (i = 0; i < n; i++) {
        int32_t x = 0, y = 0;
        for (j = 0; j < 3; j++)
            g[j] += dg[j], x += fx_mul(b[0][j][i], g[j]), y += fx_mul(b[1][j][i], g[j]);
        l[i] = x, r[i] = y;
    }
}
const mod_fx_t mod_desc_ott = {
    "OTT", {{"DEPTH", F_PCT, 0, 127, 70, 0, 0}, {"TIME", F_INT, 0, 127, 60, N_OTT, 0}, {"BRITE", F_PCT, 0, 127, 64, 0, 0}}, 0, ott_run, 0,
};
MODULE(MODK_STEREO, 21, sizeof(ott_t), 1, "OTT", mod_desc_ott)
