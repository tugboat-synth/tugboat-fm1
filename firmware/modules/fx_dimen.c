/* SPDX-License-Identifier: GPL-3.0-only */
/* DIMEN: The studio rack chorus with four buttons: wide, without a wobble */
#include "module_sdk.h"
/* Two taps that move against each other, each side takes away a little of the other's: the movement is felt, not heard */
static const char *const N_DIMEN[] = {"1", "2", "3", "4", 0};
typedef struct { uint32_t w, ph; int32_t dep, la, lb, ha, hb; int16_t q[1024]; } dimen_t;
static void dimen_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const uint16_t RATE[4] = {24000, 24000, 48700, 48700}, DEP[4] = {60, 110, 110, 190};
    dimen_t *s = st;
    uint32_t i, m = fx_pick(p[0], 4u), inc = RATE[m];
    int32_t w = fx_p(p[1]) * 230, k = 12000 + fx_p(p[2]) * 150, o = fx_tri(s->ph) / 4 * s->dep, a = (90000 << 6) + o, b = (90000 << 6) - o, da;
    (void)in;
    s->ph += inc * n, s->dep += clamp(DEP[m] * 2 - s->dep, -4, 4);
    da = (fx_tri(s->ph) / 4 * s->dep - o) / (int32_t)n;
    for (i = 0; i < n; i++) {
        int32_t x, y;
        s->q[s->w++ & 1023u] = fx_q((fx_in(l[i]) + fx_in(r[i])) >> 1);
        x = fx_lp(&s->la, fx_tap(s->q, s->w, (uint32_t)a >> 6, 1023u), k), y = fx_lp(&s->lb, fx_tap(s->q, s->w, (uint32_t)b >> 6, 1023u), k);
        a += da, b -= da;
        x -= fx_lp(&s->ha, x, 700), y -= fx_lp(&s->hb, y, 700);              /* (the bass stays in the middle) */
        l[i] = fx_mul(l[i], 28000) + fx_mul(x - (y >> 1), w), r[i] = fx_mul(r[i], 28000) + fx_mul(y - (x >> 1), w);
    }
}
const mod_fx_t mod_desc_dimen = {
    "DIMEN", {{"MODE", F_INT, 0, 127, 40, N_DIMEN, 0}, {"WIDTH", F_PCT, 0, 127, 90, 0, 0}, {"TONE", F_PCT, 0, 127, 90, 0, 0}}, 0, dimen_run, 0,
};
MODULE(MODK_STEREO, 33, sizeof(dimen_t), 1, "DIMEN", mod_desc_dimen)
