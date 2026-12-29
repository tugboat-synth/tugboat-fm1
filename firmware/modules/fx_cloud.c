/* SPDX-License-Identifier: GPL-3.0-only */
/* CLOUD: Scatters the sound into a cloud of grains, some an octave up */
#include "module_sdk.h"
/* Eight grains read the last second (the line at half the rate) at places chosen by chance, at the speed 1, 2 or 1/2 */
#define CLD_N 30000
typedef struct { uint32_t w, nz; int32_t acc, lp, ol, or_; struct { int32_t at, sp, age, len, pan; } g[8]; uint8_t odd; int16_t q[CLD_N]; } cloud_t;
static void cloud_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    cloud_t *s = st;
    int32_t len = 700 + fx_p(p[0]) * 50, up = fx_p(p[1]), fb = fx_p(p[2]) * 180;
    uint32_t i, j;
    for (i = 0; i < n; i++) {
        if (s->odd) {
            int32_t a = 0, b = 0, y;
            for (j = 0; j < 8u; j++) {
                int32_t e, v, k, x;
                if (s->g[j].age >= s->g[j].len) {              /* a new one */
                    uint32_t z = fx_noise(&s->nz) >> 8;
                    s->g[j].len = len + (int32_t)(z % (uint32_t)len);
                    s->g[j].sp = (int32_t)((z >> 9) & 127u) < up ? ((z >> 17 & 3u) ? 512 : 128) : 256;
                    s->g[j].at = (s->g[j].len * (s->g[j].sp > 256 ? 1 : 0) + 200 + (int32_t)((z >> 3) % 12000u)) << 8;   /* behind the writer */
                    s->g[j].pan = (int32_t)(fx_noise(&s->nz) >> 17);
                    s->g[j].age = j < 7u || s->w > 100u ? 0 : -(int32_t)j * len / 4;
                }
                x = s->g[j].age++;
                if (x < 0)
                    continue;
                s->g[j].at += 256 - s->g[j].sp;                /* (how far behind: the writer moves on) */
                k = (int32_t)s->w - 1 - (s->g[j].at >> 8);
                while (k < 0)
                    k += CLD_N;
                e = (int32_t)(((int64_t)x << 16) / s->g[j].len);
                e = e < 32768 ? e : 65535 - e;                 /* a triangle, rounded */
                e = 32767 - mulq15(32767 - e, 32767 - e);
                v = fx_mul(s->q[k] << 2, e) >> 1;
                a += fx_mul(v, s->g[j].pan), b += fx_mul(v, 32767 - s->g[j].pan);
            }
            y = fx_lp(&s->lp, a + b, 14000);
            s->q[s->w] = fx_q(((s->acc + in[i]) >> 1) + fx_mul(y, fb) / 2 + 2);
            s->w = s->w + 1u >= CLD_N ? 0u : s->w + 1u;
            s->ol = a, s->or_ = b;
        }
        s->acc = in[i], s->odd ^= 1u;
        l[i] = s->ol + (s->ol >> 1), r[i] = s->or_ + (s->or_ >> 1);
    }
}
const mod_fx_t mod_desc_cloud = {
    "CLOUD", {{"SIZE", F_PCT, 0, 127, 70, 0, 0}, {"OCTAVE", F_PCT, 0, 127, 40, 0, 0}, {"FDBK", F_PCT, 0, 127, 60, 0, 0}}, 5000, cloud_run, 0,
};
MODULE(MODK_SEND, 43, sizeof(cloud_t), 1, "CLOUD", mod_desc_cloud)
