/* SPDX-License-Identifier: GPL-3.0-only */
/* PAN: Moves the sound from side to side, as the stage pianos do */
#include "module_sdk.h"
typedef struct { uint32_t ph; int32_t a, b; } pan_t;
static void pan_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    pan_t *s = st;
    int32_t x, sh = fx_p(p[2]), d, da, db;
    uint32_t i;
    (void)in;
    if (!s->a)
        s->a = s->b = 32768;
    s->ph += LFO_INC[fx_p(p[0])];
    x = osc_sine(s->ph);
    x = mulq15(x, 32767 - sh * 129) + (softclip(clamp(x * (1 + sh / 4), -65536, 65535)) * sh >> 7);
    d = fx_mul(x, fx_p(p[1]) * 258);
    da = (32768 - (d > 0 ? d : d / 4) - s->a) / (int32_t)n;       /* (the near side a little louder) */
    db = (32768 + (d < 0 ? d : d / 4) - s->b) / (int32_t)n;
    for (i = 0; i < n; i++)
        s->a += da, s->b += db, l[i] = fx_mul(l[i], s->a), r[i] = fx_mul(r[i], s->b);
}
const mod_fx_t mod_desc_pan = {
    "PAN", {{"RATE", F_LFOHZ, 0, 127, 74, 0, 0}, {"DEPTH", F_PCT, 0, 127, 80, 0, 0}, {"SHAPE", F_PCT, 0, 127, 0, 0, 0}}, 0, pan_run, 0,
};
MODULE(MODK_STEREO, 30, sizeof(pan_t), 1, "PAN", mod_desc_pan)
