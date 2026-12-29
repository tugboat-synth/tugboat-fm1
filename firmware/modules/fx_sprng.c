/* SPDX-License-Identifier: GPL-3.0-only */
/* SPRNG: The spring reverb of a guitar amplifier: it drips */
#include "module_sdk.h"
/* Two springs: each a chain of all-passes (its low notes come later: the chirp), a delay and a loss round and round */
#define SPR_AP 12u
typedef struct { uint32_t w; int32_t lp[2], hp[2], dc, o[2]; int32_t z[2][SPR_AP][2]; int16_t q[2][4096]; } sprng_t;
static void sprng_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const uint16_t D[2] = {1637, 2089};
    sprng_t *s = st;
    int32_t fb = 14000 + fx_p(p[0]) * 135, k = 6000 + fx_p(p[1]) * 90, a = 12000 + fx_p(p[2]) * 100;
    uint32_t i, j, m;
    for (i = 0; i < n; i++) {
        int32_t x = in[i] - fx_lp(&s->dc, in[i], 1400), o[2];
        for (j = 0; j < 2u; j++) {
            int32_t y = (x >> 1) - fx_mul(s->q[j][(s->w - D[j]) & 4095u] << 2, fb);
            int32_t *z = &s->z[j][0][s->w & 1u];
#define SPR_1 { int32_t q = *z, v = clamp(y - fx_mul(q, a), -500000, 500000); y = q + fx_mul(v, a), *z = v, z += 2; }
            for (m = 0; m < SPR_AP / 4u; m++) {                /* H = (a + z^-2) / (1 + a z^-2); what is 2 samples old gives its place */
                SPR_1 SPR_1 SPR_1 SPR_1
            }
            y = fx_lp(&s->lp[j], y, k);
            s->q[j][s->w & 4095u] = fx_q(fx_soft(y));
            o[j] = y;
        }
        s->w++;
        l[i] = o[0] + (o[1] >> 2), r[i] = o[1] + (o[0] >> 2);
    }
}
const mod_fx_t mod_desc_sprng = {
    "SPRNG", {{"DECAY", F_PCT, 0, 127, 80, 0, 0}, {"TONE", F_PCT, 0, 127, 60, 0, 0}, {"DRIP", F_PCT, 0, 127, 80, 0, 0}}, 4000, sprng_run, 0,
};
MODULE(MODK_SEND, 41, sizeof(sprng_t), 1, "SPRNG", mod_desc_sprng)
