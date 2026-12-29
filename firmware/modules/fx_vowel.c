/* SPDX-License-Identifier: GPL-3.0-only */
/* VOWEL: a talking filter, from A over E, I and O to U */
/* Three band-passes in parallel at a vowel's formants. A: the vowel, gliding between the five; B: the size of the mouth,
 * an octave down to an octave up; C: how narrow the bands are. The matrix can move A (INS A): a wah that talks.
 * Formants: adult male means, Hillenbrand et al., JASA 97 (1995), as eng_formant.c, on SVF_G's scale (30 Hz to 16 kHz over
 * 127 steps) in 1/256 step. */
#include "module_sdk.h"
typedef struct { int32_t z[3][2], v, size; } vowel_t;
static const uint16_t VOW[5][3] = {
    {16789, 19644, 22946},
    {15336, 21197, 23114},
    {12601, 22518, 23845},
    {14536, 17668, 22815},
    {13119, 18141, 22565},
};
static const int16_t VOW_LEVEL[3] = {4096, 3000, 1900};     /* Q12 */
static void vowel_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    vowel_t *s = st;
    int32_t v = clamp(p[0], 0, 127) * 516, z = (clamp(p[1], 0, 127) - 64) * 56, q = 70 + clamp(p[2], 0, 127) * 42 / 127, j, f;
    tsvf_t c[3];
    uint32_t i;
    (void)in, (void)r;
    s->v += (v - s->v) >> 3;                    /* (a knob or an LFO: no steps) */
    s->size += (z - s->size) >> 3;
    j = s->v >> 14, f = s->v & 16383;           /* (v: 0 .. 127 x 516, under 4 x 16384) */
    for (i = 0; i < 3u; i++) {
        tsvf_coef(&c[i], VOW[j][i] + (((VOW[j + 1][i] - VOW[j][i]) * f) >> 14) + s->size, q);
    }
    for (i = 0; i < n; i++) {
        int32_t x = clamp(l[i], -262144, 262143) >> 2, y = 0, k;
        for (k = 0; k < 3; k++) {
            int32_t *w = s->z[k], v3 = x - w[1];
            int32_t v1 = (c[k].a1 * (w[0] >> 1) + c[k].a2 * (v3 >> 1)) >> 12;
            int32_t v2 = w[1] + ((c[k].a2 * (w[0] >> 1) + c[k].a3 * (v3 >> 1)) >> 12);
            w[0] = clamp(2 * v1 - w[0], -150000, 150000);
            w[1] = clamp(2 * v2 - w[1], -150000, 150000);
            y += (v1 >> 2) * VOW_LEVEL[k] >> 9;
        }
        l[i] = clamp(y * 2, -262144, 262143);
    }
}
const mod_fx_t mod_desc_vowel = {
    "VOWEL", {{"VOWEL", F_PCT, 0, 127, 0, 0, 0}, {"SIZE", F_PCT, 0, 127, 64, 0, 0}, {"SHARP", F_PCT, 0, 127, 80, 0, 0}},
    0, vowel_run, 0,
};
MODULE(MODK_INSERT, 13, sizeof(vowel_t), 1, "VOWEL", mod_desc_vowel)
