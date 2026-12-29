/* SPDX-License-Identifier: GPL-3.0-only */
/* PUMP: Ducks the sound on every beat, as if a kick drum pushed it away */
#include "module_sdk.h"
static const char *const N_PUMP[] = {"1/2", "1/4", "1/8", "1/16", 0};
typedef struct { int32_t g; } pump_t;
static void pump_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    pump_t *s = st;
    uint32_t inc, ph = mod_beat(&inc), sh = 1u + fx_pick(p[1], 4u), i;
    int32_t dp = fx_p(p[0]) * 258, g0 = s->g ? s->g : 32768, g, x, len = 6000 + fx_p(p[2]) * 200, dg;
    (void)in;
    x = (int32_t)((ph << sh) >> 17);                          /* where in the beat, Q15 */
    x = x < len ? (int32_t)(((int64_t)x << 15) / len) : 32767;
    x = 32767 - x;
    x = mulq15(x, x);                                         /* (down at once, up in a curve) */
    g = 32768 - fx_mul(x, dp);
    g = clamp(g, 200, 32768);
    dg = (g - g0) / (int32_t)n / (g < g0 ? 4 : 1);            /* (3 ms down: no click) */
    for (i = 0; i < n; i++)
        g0 += dg, l[i] = fx_mul(l[i], g0), r[i] = fx_mul(r[i], g0);
    s->g = g0;
}
const mod_fx_t mod_desc_pump = {
    "PUMP", {{"DEPTH", F_PCT, 0, 127, 90, 0, 0}, {"RATE", F_INT, 0, 127, 40, N_PUMP, 0}, {"LENGTH", F_PCT, 0, 127, 80, 0, 0}}, 0, pump_run, 0,
};
MODULE(MODK_STEREO, 22, sizeof(pump_t), 1, "PUMP", mod_desc_pump)
