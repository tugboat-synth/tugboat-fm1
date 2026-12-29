/* SPDX-License-Identifier: GPL-3.0-only */
/* LADDR: The fat four-pole ladder filter, driven, with its own slow sweep */
#include "module_sdk.h"
typedef struct { int32_t s[4], cut; uint32_t ph; } laddr_t;
static void laddr_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    laddr_t *s = st;
    ladder_t f;
    uint32_t i;
    (void)in, (void)r;
    s->ph += LFO_INC[34];
    s->cut += ((fx_p(p[0]) << 8) + (osc_sine(s->ph) * fx_p(p[2]) >> 9) - s->cut) >> 2;
    ladder_coef(&f, s->cut, fx_p(p[1]) * 120 / 127);
    for (i = 0; i < n; i++)
        l[i] = ladder_tick(&f, clamp(l[i], -131072, 131071), s->s);
}
const mod_fx_t mod_desc_laddr = {
    "LADDR", {{"CUT", F_CUTOFF, 0, 127, 80, 0, 0}, {"RES", F_PCT, 0, 127, 50, 0, 0}, {"SWEEP", F_PCT, 0, 127, 0, 0, 0}}, 0, laddr_run, 0,
};
MODULE(MODK_INSERT, 25, sizeof(laddr_t), 1, "LADDR", mod_desc_laddr)
