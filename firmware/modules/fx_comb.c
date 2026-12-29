/* SPDX-License-Identifier: GPL-3.0-only */
/* COMB: A tuned resonator: turns noise and drums into a note */
#include "module_sdk.h"
#define COMB_N 1920u
typedef struct { uint32_t w; int32_t lp, d; int16_t b[COMB_N]; } comb_t;
static void comb_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    comb_t *s = st;
    uint32_t i, note = (uint32_t)p[0] < 18u ? (uint32_t)fx_p(p[0]) % 12u + 12u : (uint32_t)p[0], inc = pitch_inc((note < 18u ? note + 12u : note) * 16u);   /* (lower than its line is long: an octave up) */
    int32_t d = (int32_t)(0xFFFFFFFFu / (inc >> 8)), fb = 16000 + fx_p(p[1]) * 129, k = 5000 + fx_p(p[2]) * 210;
    (void)in;
    d = clamp(d - 256, 512, (int32_t)(COMB_N - 4u) * 256);   /* (the loop's low-pass is about a sample late) */
    if (!s->d)
        s->d = d;
    for (i = 0; i < n; i++) {
        int32_t x = (fx_in(l[i]) + fx_in(r[i])) >> 1, at, a, b, y;
        s->d += (d - s->d + (d < s->d ? 511 : 0)) >> 9, s->d += (d > s->d) - (d < s->d);   /* (all the way: in tune) */
        at = (int32_t)s->w - 1 - (s->d >> 8);
        if (at < 0)
            at += (int32_t)COMB_N;
        a = s->b[at], b = s->b[at ? at - 1 : (int32_t)COMB_N - 1];
        y = (a << 2) + (((b - a) * (s->d & 255)) >> 6);
        y = fx_lp(&s->lp, y, k);
        a = fx_soft((x >> 2) + fx_mul(y, fb));
        s->b[s->w] = fx_q(a);
        s->w = s->w + 1u >= COMB_N ? 0u : s->w + 1u;
        l[i] = r[i] = a;
    }
}
const mod_fx_t mod_desc_comb = {
    "COMB", {{"NOTE", F_NOTE, 0, 127, 48, 0, 0}, {"RING", F_PCT, 0, 127, 100, 0, 0}, {"BRITE", F_PCT, 0, 127, 90, 0, 0}}, 5000, comb_run, 0,
};
MODULE(MODK_STEREO, 26, sizeof(comb_t), 1, "COMB", mod_desc_comb)
