/* SPDX-License-Identifier: GPL-3.0-only */
/* OCTAV: Octaves below a single line: a bass under everything */
#include "module_sdk.h"
/* As the analog octave pedals: the wave's own crossings flip a switch, once an octave down, twice two; the switch turns the
 * low-passed wave over, so it stays round. For one note at a time */
typedef struct { int32_t a, b, c, d, e, q, h1, h2; uint8_t up, f1, f2; } octav_t;
static void octav_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    octav_t *s = st;
    int32_t g1 = fx_p(p[0]) * 380, g2 = fx_p(p[1]) * 380, gd = fx_p(p[2]) * 258;
    uint32_t i;
    (void)in, (void)r;
    for (i = 0; i < n; i++) {
        int32_t x = fx_in(l[i]), w = fx_lp(&s->b, fx_lp(&s->a, x, 900), 900), th, u, v;
        s->e = fx_abs(w) > s->e ? fx_abs(w) : s->e - (s->e >> 12);
        th = s->e >> 3;
        if (!s->up && w > th) {
            s->up = 1, s->f1 ^= 1u;
            if (s->f1)
                s->f2 ^= 1u;
        } else if (s->up && w < -th) {
            s->up = 0;
        }
        s->h1 += ((s->f1 ? 32767 : -32767) - s->h1) >> 5, s->h2 += ((s->f2 ? 32767 : -32767) - s->h2) >> 6;   /* (turned over softly) */
        u = fx_lp(&s->c, fx_mul(s->e, s->h1), 1100), v = fx_lp(&s->d, fx_mul(s->e, s->h2), 700);
        l[i] = fx_mul(x, gd) + fx_mul(u, g1) + fx_mul(v, g2);
    }
}
const mod_fx_t mod_desc_octav = {
    "OCTAV", {{"OCT -1", F_PCT, 0, 127, 90, 0, 0}, {"OCT -2", F_PCT, 0, 127, 0, 0, 0}, {"DRY", F_PCT, 0, 127, 110, 0, 0}}, 0, octav_run, 0,
};
MODULE(MODK_INSERT, 36, sizeof(octav_t), 1, "OCTAV", mod_desc_octav)
