/* SPDX-License-Identifier: GPL-3.0-only */
/* STUTR: Repeats a slice of the bar, in time: fills without hands */
#include "module_sdk.h"
/* The last AMOUNT of each bar is a slice of RATE's length, played again and again; before it the sound passes */
static const char *const N_STUTR[] = {"1/4", "1/8", "1/16", "1/32", "1/64", 0};
#define STU_N 16000u
typedef struct { uint32_t len, at, on, half; int32_t pa, pb; int32_t w, g; int16_t q[2][STU_N]; } stutr_t;
static void stutr_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    stutr_t *s = st;
    uint32_t inc, ph = mod_beat(&inc), from = 0xFFFFFFFFu - (uint32_t)fx_p(p[1]) * 0x2000000u, i, on = p[1] > 0 && ph >= from;
    int32_t pit = fx_p(p[2]) * 200;
    (void)in;
    if (on && !s->on) {
        uint32_t bar = 0xFFFFFFFFu / (inc ? inc : 1u);
        s->len = bar >> (2u + fx_pick(p[0], 5u));
        while (s->len > 2u * STU_N)
            s->len >>= 1;
        s->half = s->len > STU_N, s->len &= ~1u;                /* (a long one, at a slow tempo: every other sample) */
        s->at = 0, s->g = 32767;
    }
    if (!on && s->on && s->at < s->len)
        s->g = 0;                                               /* (over before the slice was all written: what follows it is an older one) */
    s->on = on;
    for (i = 0; i < n; i++) {
        int32_t a = l[i], b = r[i];
        if (on || s->w) {
            if (s->at < s->len) {                              /* the first time: written, and heard */
                uint32_t m = s->len - s->at;
                if (!on)
                    ;
                else if (!s->half)
                    s->q[0][s->at] = fx_q(a), s->q[1][s->at] = fx_q(b);
                else if (s->at & 1u)
                    s->q[0][s->at >> 1] = fx_q((a + s->pa) >> 1), s->q[1][s->at >> 1] = fx_q((b + s->pb) >> 1);
                s->pa = a, s->pb = b;
                if (m < 64u)
                    a = fx_mul(a, (int32_t)m * 512), b = fx_mul(b, (int32_t)m * 512);
            } else if (s->len) {
                uint32_t k = s->at % s->len, m = s->len - k;
                int32_t e = k < 64u ? (int32_t)k * 512 : m < 64u ? (int32_t)m * 512 : 32767;
                if (!k && s->g > 600)
                    s->g -= fx_mul(s->g, pit);
                if (!s->half)
                    a = s->q[0][k] << 2, b = s->q[1][k] << 2;
                else {
                    uint32_t h = k >> 1, h1 = h + ((k & 1u) && k + 1u < s->len);
                    a = (s->q[0][h] + s->q[0][h1]) << 1, b = (s->q[1][h] + s->q[1][h1]) << 1;
                }
                a = fx_mul(fx_mul(a, e), s->g), b = fx_mul(fx_mul(b, e), s->g);
            }
            s->w += on ? (32767 - s->w) >> 4 : -(s->w >> 5) - 1;
            if (s->w < 0)
                s->w = 0;
            l[i] += fx_mul(a - l[i], s->w), r[i] += fx_mul(b - r[i], s->w);
            s->at++;
        }
    }
}
const mod_fx_t mod_desc_stutr = {
    "STUTR", {{"RATE", F_INT, 0, 127, 60, N_STUTR, 0}, {"AMOUNT", F_PCT, 0, 127, 32, 0, 0}, {"FADE", F_PCT, 0, 127, 0, 0, 0}}, 5000, stutr_run, 0,
};
MODULE(MODK_STEREO, 44, sizeof(stutr_t), 1, "STUTR", mod_desc_stutr)
