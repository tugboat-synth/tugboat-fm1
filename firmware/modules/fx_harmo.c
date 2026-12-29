/* SPDX-License-Identifier: GPL-3.0-only */
/* HARMO: A harmony voice above or below, or a wide detune */
#include "module_sdk.h"
/* Two read heads running through a short line at another speed, half its length apart, crossfaded where one wraps */
static const char *const N_HARMO[] = {"-12", "-7", "-5", "DETUN", "+3", "+4", "+5", "+7", "+12", "+19", 0};
#define HARMO_N 1536
typedef struct { int32_t w, ph[2]; int32_t lp[2]; int16_t q[HARMO_N]; } harmo_t;
static int32_t harmo_at(const harmo_t *s, int32_t d8)
{
    int32_t i = s->w - 1 - (d8 >> 8), a, b;
    if (i < 0)
        i += HARMO_N;
    a = s->q[i], b = s->q[i ? i - 1 : HARMO_N - 1];
    return (a << 2) + (((b - a) * (d8 & 255)) >> 6);
}
static void harmo_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const int16_t RATIO[10] = {-2048, -1362, -1027, 0, 775, 1065, 1371, 2041, 4096, 8178};     /* 2^(st / 12) - 1, Q12 */
    harmo_t *s = st;
    uint32_t i, k, m = fx_pick(p[0], 10u);
    int32_t det = fx_p(p[1]), v[2], half = (HARMO_N - 32) << 7, k0 = 9000 + fx_p(p[2]) * 180;
    (void)in;
    for (k = 0; k < 2u; k++)
        v[k] = RATIO[m] + (k ? -det : det) / (m == 3u ? 2 : 6);          /* Q12 */
    for (i = 0; i < n; i++) {
        int32_t x = (fx_in(l[i]) + fx_in(r[i])) >> 1, y[2];
        s->q[s->w] = fx_q(x);
        s->w = s->w + 1 >= HARMO_N ? 0 : s->w + 1;
        for (k = 0; k < 2u; k++) {
            int32_t d, e, g;
            s->ph[k] -= v[k];                                  /* the delay shrinks: faster, higher (Q12 samples) */
            if (s->ph[k] < 0)
                s->ph[k] += half << 5;
            if (s->ph[k] >= half << 5)
                s->ph[k] -= half << 5;
            d = s->ph[k] >> 4;                                 /* Q8 */
            e = d >= half ? d - half : d + half;
            g = (int32_t)(((int64_t)d << 15) / (half << 1));   /* where in its way: a triangle, squared to a smooth one */
            g = g < 16384 ? g * 2 : 65535 - g * 2;
            g = g < 8192 ? 0 : g > 24576 ? 32767 : (g - 8192) * 2;
            y[k] = harmo_at(s, 512 + d);
            y[k] = fx_mul(y[k], g) + fx_mul(harmo_at(s, 512 + e), 32767 - g);
            y[k] = fx_lp(&s->lp[k], y[k], k0);
        }
        l[i] = y[0], r[i] = y[1];
    }
}
const mod_fx_t mod_desc_harmo = {
    "HARMO", {{"STEPS", F_INT, 0, 127, 108, N_HARMO, 0}, {"DETUNE", F_PCT, 0, 127, 30, 0, 0}, {"TONE", F_PCT, 0, 127, 100, 0, 0}}, 0, harmo_run, 0,
};
MODULE(MODK_STEREO, 37, sizeof(harmo_t), 1, "HARMO", mod_desc_harmo)
