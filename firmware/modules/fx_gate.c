/* SPDX-License-Identifier: GPL-3.0-only */
/* GATE: Chops a held chord into a rhythm, in time */
#include "module_sdk.h"
static const char *const N_GATE[] = {"8TH", "16TH", "OFF8", "TRNC1", "TRNC2", "3-3-2", "CLAVE", "GALOP", 0};
static const uint16_t GATE_PAT[8] = {0x5555, 0xFFFF, 0x4444, 0xDB6D, 0xB5AD, 0x4949, 0x1449, 0xDDDD};   /* bit k: sixteenth k */
typedef struct { int32_t g; } gate_t;
static void gate_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    gate_t *s = st;
    uint32_t inc, ph = mod_beat(&inc), i, pat = GATE_PAT[fx_pick(p[0], 8u)], k = ph >> 28, len = 0x2000000u + (uint32_t)fx_p(p[1]) * 0x1C00000u;
    int32_t dp = fx_p(p[2]) * 258, to = (pat >> k & 1u) && (ph << 4) < len * 1u + (len >> 4) ? 32768 : 32768 - dp, g = s->g ? s->g : 32768;
    (void)in;
    for (i = 0; i < n; i++) {
        g += (to - g) >> 6;                                   /* (1.5 ms: an edge, no click) */
        l[i] = fx_mul(l[i], g), r[i] = fx_mul(r[i], g);
    }
    s->g = g;
}
const mod_fx_t mod_desc_gate = {
    "GATE", {{"PATTRN", F_INT, 0, 127, 24, N_GATE, 0}, {"LENGTH", F_PCT, 0, 127, 70, 0, 0}, {"DEPTH", F_PCT, 0, 127, 127, 0, 0}}, 0, gate_run, 0,
};
MODULE(MODK_STEREO, 23, sizeof(gate_t), 1, "GATE", mod_desc_gate)
