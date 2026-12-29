/* SPDX-License-Identifier: GPL-3.0-only */
/* GATED: The big drum room of the eighties, cut off short */
#include "module_sdk.h"
/* A dense room (two diffusers, four lines crossed) that a gate opens on every hit and shuts after HOLD */
typedef struct { uint32_t w, hold; int32_t env, gate, lp[4]; int16_t d[2][1024], q[4][4096]; } gated_t;
static void gated_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const uint16_t L[4] = {1423, 1913, 2557, 3089}, A[2] = {341, 613};
    gated_t *s = st;
    int32_t pk = 0, to, fb = 20000 + fx_p(p[0]) * 90, k = 6000 + fx_p(p[2]) * 200;
    uint32_t i, j;
    for (i = 0; i < n; i++)
        pk = fx_abs(in[i]) > pk ? fx_abs(in[i]) : pk;
    if (pk > s->env + (s->env >> 1) + 400)
        s->hold = 60u + (uint32_t)fx_p(p[1]) * 5u;             /* blocks: 45 .. 500 ms */
    s->env += pk > s->env ? (pk - s->env) >> 1 : (pk - s->env) >> 6;
    to = s->hold ? 32767 : 0;
    s->hold -= s->hold != 0u;
    for (i = 0; i < n; i++) {
        int32_t x = in[i] >> 1, o[4], a, b, c, d;
        for (j = 0; j < 2u; j++) {
            int32_t z = s->d[j][(s->w - A[j]) & 1023u] << 2, v = x + (z >> 1);
            s->d[j][s->w & 1023u] = fx_q(v);
            x = z - (v >> 1);
        }
        for (j = 0; j < 4u; j++)
            o[j] = fx_lp(&s->lp[j], s->q[j][(s->w - L[j]) & 4095u] << 2, k);
        a = o[0] + o[1], b = o[0] - o[1], c = o[2] + o[3], d = o[2] - o[3];
        s->q[0][s->w & 4095u] = fx_q(x + fx_mul((a + c) >> 1, fb)), s->q[1][s->w & 4095u] = fx_q(-x + fx_mul((b + d) >> 1, fb));
        s->q[2][s->w & 4095u] = fx_q(x + fx_mul((a - c) >> 1, fb)), s->q[3][s->w & 4095u] = fx_q(-x + fx_mul((b - d) >> 1, fb));
        s->w++;
        s->gate += (to - s->gate) >> (to ? 5 : 9);
        l[i] = fx_mul(o[0] + o[2], s->gate), r[i] = fx_mul(o[1] - o[3], s->gate);
    }
}
const mod_fx_t mod_desc_gated = {
    "GATED", {{"SIZE", F_PCT, 0, 127, 80, 0, 0}, {"HOLD", F_PCT, 0, 127, 50, 0, 0}, {"TONE", F_PCT, 0, 127, 80, 0, 0}}, 2000, gated_run, 0,
};
MODULE(MODK_SEND, 42, sizeof(gated_t), 1, "GATED", mod_desc_gated)
