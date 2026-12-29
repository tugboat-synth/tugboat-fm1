/* SPDX-License-Identifier: GPL-3.0-only */
/* RING: a ring modulator with a tone control */
/* The smallest useful insert. A: the sine's pitch, B: how much of it, C: a tone low-pass */
#include "module_sdk.h"
typedef struct { uint32_t ph; int32_t lp; } ring_t;
static void ring_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    ring_t *s = st;
    uint32_t i, ph = s->ph, inc = pitch_inc((uint32_t)clamp(p[0], 0, 127) * 16u);
    int32_t lp = s->lp, depth = clamp(p[1], 0, 127) * 258, k = 1024 + clamp(p[2], 0, 127) * 249;
    (void)in, (void)r;
    for (i = 0; i < n; i++) {
        int32_t x = clamp(l[i], -262144, 262143), m = 32767 - depth + mulq15(osc_sine(ph), depth);
        x = ((x >> 3) * (m >> 3)) >> 9;
        lp += ((x - lp) >> 3) * (k >> 3) >> 9;
        l[i] = lp;
        ph += inc;
    }
    s->ph = ph;
    s->lp = lp;
}
const mod_fx_t mod_desc_ring = {
    "RING", {{"PITCH", F_NOTE, 0, 127, 60, 0, 0}, {"DEPTH", F_PCT, 0, 127, 127, 0, 0}, {"TONE", F_PCT, 0, 127, 127, 0, 0}},
    0, ring_run, 0,
};
MODULE(MODK_INSERT, 12, sizeof(ring_t), 1, "RING", mod_desc_ring)
