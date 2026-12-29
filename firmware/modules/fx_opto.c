/* SPDX-License-Identifier: GPL-3.0-only */
/* OPTO: A smooth studio compressor, both sides together */
#include "module_sdk.h"
static const char *const N_OPTO[] = {"SLOW", "MEDIUM", "FAST", 0};
/* 4 : 1 over a threshold PEAK moves (its loudness made up half), a light cell's two-stage release: quick at first, then slow */
typedef struct { int32_t env, slow, g; } opto_t;
static void opto_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    opto_t *s = st;
    int32_t pk = 0, a = fx_p(p[0]), over, g, g0 = s->g ? s->g : 32768, dg, sp = (int32_t)fx_pick(p[2], 3u);
    uint32_t i;
    (void)in;
    for (i = 0; i < n; i++) {
        int32_t x = fx_abs(l[i]) > fx_abs(r[i]) ? fx_abs(l[i]) : fx_abs(r[i]);
        pk = x > pk ? x : pk;
    }
    s->env += pk > s->env ? (pk - s->env) >> (sp > 1 ? 1 : sp ? 2 : 4) : (pk - s->env) >> (sp > 1 ? 5 : sp ? 7 : 8);
    s->slow += (s->env - s->slow) >> 8;
    over = fx_log2((uint32_t)((s->env * 3 + s->slow) >> 2) + 1u) - (16 * 256 - a * 14);     /* PEAK: 0 .. -42 dB */
    g = -(over > 0 ? over * 3 / 4 : 0) + a * 14 * 3 / 8 + (fx_p(p[1]) - 64) * 8;
    s->g = g = fx_exp2(g);
    dg = (g - g0) / (int32_t)n;
    for (i = 0; i < n; i++)
        g0 += dg, l[i] = fx_mul(l[i], g0), r[i] = fx_mul(r[i], g0);
}
const mod_fx_t mod_desc_opto = {
    "OPTO", {{"PEAK", F_PCT, 0, 127, 60, 0, 0}, {"GAIN", F_PCT, 0, 127, 64, 0, 0}, {"SPEED", F_INT, 0, 127, 50, N_OPTO, 0}}, 0, opto_run, 0,
};
MODULE(MODK_STEREO, 20, sizeof(opto_t), 1, "OPTO", mod_desc_opto)
