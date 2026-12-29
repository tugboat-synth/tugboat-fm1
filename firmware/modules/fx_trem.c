/* SPDX-License-Identifier: GPL-3.0-only */
/* TREM: The tremolo of an old amplifier, from soft to chopping */
#include "module_sdk.h"
typedef struct { uint32_t ph; int32_t g; } trem_t;
static void trem_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    trem_t *s = st;
    int32_t x, g, g0 = s->g ? s->g : 32768, dg, sh = fx_p(p[2]);
    uint32_t i;
    (void)in;
    s->ph += LFO_INC[fx_p(p[0])];
    x = osc_sine(s->ph);
    x = mulq15(x, 32767 - sh * 129) + (softclip(clamp(x * (1 + sh / 4), -65536, 65535)) * sh >> 7);   /* SHAPE: to a square */
    g = 32768 - fx_mul((x + 32768) >> 1, fx_p(p[1]) * 258);
    dg = (g - g0) / (int32_t)n;
    for (i = 0; i < n; i++)
        g0 += dg, l[i] = fx_mul(l[i], g0), r[i] = fx_mul(r[i], g0);
    s->g = g0 ? g0 : 1;
}
const mod_fx_t mod_desc_trem = {
    "TREM", {{"RATE", F_LFOHZ, 0, 127, 80, 0, 0}, {"DEPTH", F_PCT, 0, 127, 70, 0, 0}, {"SHAPE", F_PCT, 0, 127, 0, 0, 0}}, 0, trem_run, 0,
};
MODULE(MODK_STEREO, 29, sizeof(trem_t), 1, "TREM", mod_desc_trem)
