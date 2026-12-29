/* SPDX-License-Identifier: GPL-3.0-only */
/* ECHO: The tape echo with three heads: warm repeats that wobble a little */
#include "module_sdk.h"
/* The line at half the rate (1.4 s). Three heads at one, two and three thirds of TIME (by TEMPO: the last one's); the tape saturates and
 * loses treble and bass each time round, wow and flutter; the heads spread left, middle, right */
static const char *const N_ECHO[] = {"1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2", 0};
static const char *const N_EHEAD[] = {"1", "2", "3", "1+2", "2+3", "1+3", "ALL", 0};
#define ECHO_N 32000u
typedef struct { uint32_t w, wow, flut; int32_t t8, acc, lp, hp, o[3], g[3]; uint8_t odd; int16_t q[ECHO_N]; } echo_t;
static void echo_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const uint8_t T[7] = {6, 8, 12, 18, 24, 36, 48}, H[7] = {1, 2, 4, 3, 6, 5, 7};
    echo_t *s = st;
    uint32_t i, j, inc, h = H[fx_pick(p[2], 7u)];
    int32_t to, fb = fx_p(p[1]) * 270, hg = h == 7u ? 384 : h == 3u || h == 5u || h == 6u ? 328 : 256, wob, t8, dt, dw;
    (void)mod_beat(&inc);
    if (fb * hg >> 8 > 26000)                                  /* more heads add up: near the top FDBK rises slower, and only its end howls */
        fb = (26000 + (int32_t)((int64_t)((fb * hg >> 8) - 26000) * 8290 / ((34290 * hg >> 8) - 26000))) * 256 / hg;
    to = (int32_t)fx_ticks(inc, T[fx_pick(p[0], 7u)], 2u * ECHO_N - 400u) << 7;          /* Q8, half rate */
    if (!s->t8)
        s->t8 = to;
    t8 = s->t8, wob = (osc_sine(s->wow) >> 4) + (osc_sine(s->flut) >> 7);
    s->t8 += (to - s->t8) >> 7;                                /* (a new TIME: the tape speeds up or slows down) */
    s->wow += 97391u * 32u, s->flut += 700000u * 32u;
    dt = (s->t8 - t8) / (int32_t)(CTL / 2), dw = ((osc_sine(s->wow) >> 4) + (osc_sine(s->flut) >> 7) - wob) / (int32_t)(CTL / 2);
    for (i = 0; i < n; i++) {
        int32_t x = in[i], y = 0;
        if (s->odd) {
            t8 += dt, wob += dw;
            for (j = 0; j < 3u; j++) {
                int32_t d = t8 / 3 * (int32_t)(j + 1u) + wob * (int32_t)(j + 1u) / 3, at, a, b;
                s->g[j] += ((h >> j & 1u ? 32767 : 0) - s->g[j]) >> 5;
                if (!s->g[j]) {
                    s->o[j] = 0;
                    continue;
                }
                at = (int32_t)s->w - 1 - (clamp(d, 512, (int32_t)(ECHO_N - 4u) << 8) >> 8);
                if (at < 0)
                    at += (int32_t)ECHO_N;
                a = s->q[at], b = s->q[at ? at - 1 : (int32_t)ECHO_N - 1];
                s->o[j] = fx_mul((a << 2) + (((b - a) * (d & 255)) >> 6), s->g[j]);
                y += s->o[j];
            }
            if (h == 3u || h == 5u || h == 6u)
                y = fx_mul(y, 21000);
            else if (h == 7u)
                y /= 2;
            y = fx_lp(&s->lp, y, 13000);
            y -= fx_lp(&s->hp, y, 750);
            s->q[s->w] = fx_q(fx_soft(((s->acc + x) >> 1) + fx_mul(y, fb)));
            s->w = s->w + 1u >= ECHO_N ? 0u : s->w + 1u;
        }
        s->acc = x, s->odd ^= 1u;
        l[i] = s->o[0] + (s->o[1] * 3 >> 2) + (s->o[2] >> 1), r[i] = (s->o[0] >> 1) + (s->o[1] * 3 >> 2) + s->o[2];
    }
}
const mod_fx_t mod_desc_echo = {
    "ECHO", {{"TIME", F_INT, 0, 127, 80, N_ECHO, 0}, {"FDBK", F_PCT, 0, 127, 60, 0, 0}, {"HEADS", F_INT, 0, 127, 118, N_EHEAD, 0}}, 5000, echo_run, 0,
};
MODULE(MODK_SEND, 38, sizeof(echo_t), 1, "ECHO", mod_desc_echo)
