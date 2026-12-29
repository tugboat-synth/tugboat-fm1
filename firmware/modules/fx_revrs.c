/* SPDX-License-Identifier: GPL-3.0-only */
/* REVRS: Plays what you just played backwards, swelling in */
#include "module_sdk.h"
/* The line at half the rate; two heads run backwards through the last TIME, half of it apart, each faded in and out */
static const char *const N_REVRS[] = {"1/8", "1/4", "1/4D", "1/2", 0};
#define REVRS_N 32000u
typedef struct { uint32_t w, at; int32_t len, acc, lp, o, y, z, off; uint8_t odd; int16_t q[REVRS_N]; } revrs_t;
static void revrs_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const uint8_t T[4] = {12, 24, 36, 48};
    revrs_t *s = st;
    uint32_t i, j, inc;
    int32_t to, fb = fx_p(p[1]) * 230, k = 4000 + fx_p(p[2]) * 220;
    (void)mod_beat(&inc);
    to = (int32_t)fx_ticks(inc, T[fx_pick(p[0], 4u)], REVRS_N - 100u) >> 1 & ~1;
    if (!s->len)
        s->len = to;
    for (i = 0; i < n; i++) {
        if (s->odd) {
            int32_t y = 0;
            for (j = 0; j < 2u; j++) {
                int32_t a = (int32_t)s->at + (j ? s->len / 2 : 0), g, d;
                if (a >= s->len)
                    a -= s->len;
                g = (int32_t)(((int64_t)a << 16) / s->len);    /* 0 .. 65535: a window, a long rise and a short fall */
                g = g < 52000 ? (int32_t)((int64_t)g * g / 82520) : (65536 - g) * 2420 / 1000;
                d = (int32_t)s->w - 1 - 2 * a;
                while (d < 0)
                    d += (int32_t)REVRS_N;
                y += fx_mul(s->q[d] << 2, clamp(g, 0, 32767));
            }
            if (s->z)                                          /* a new TIME: from where the old one was */
                s->z = 0, s->off = s->y - y;
            y += s->off, s->off -= s->off / 64, s->y = y;
            if (++s->at >= (uint32_t)s->len)
                s->z = s->len != to, s->at = 0, s->len = to;
            y = fx_lp(&s->lp, y, k);
            s->q[s->w] = fx_q(((s->acc + in[i]) >> 1) + fx_mul(y, fb) + 2);
            s->w = s->w + 1u >= REVRS_N ? 0u : s->w + 1u;
            s->o = y;
        }
        s->acc = in[i], s->odd ^= 1u;
        l[i] = r[i] = s->o;
    }
}
const mod_fx_t mod_desc_revrs = {
    "REVRS", {{"TIME", F_INT, 0, 127, 50, N_REVRS, 0}, {"FDBK", F_PCT, 0, 127, 30, 0, 0}, {"TONE", F_PCT, 0, 127, 80, 0, 0}}, 5000, revrs_run, 0,
};
MODULE(MODK_SEND, 40, sizeof(revrs_t), 1, "REVRS", mod_desc_revrs)
