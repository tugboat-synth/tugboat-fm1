/* SPDX-License-Identifier: GPL-3.0-only */
/* VIBE: The throbbing phase pedal of the late sixties */
#include "module_sdk.h"
/* Four phase stages, each with another range (a lamp and four light cells: up quickly, down slowly) */
typedef struct { uint32_t ph; int32_t lamp, x[4], y[4], fb; } vibe_t;
static void vibe_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const uint16_t LO[4] = {60, 220, 420, 900}, HI[4] = {1400, 5200, 9000, 17000};    /* tan(pi f / FS), Q15, dark and lit */
    vibe_t *s = st;
    uint32_t i, j;
    int32_t v, a[4], fb = fx_p(p[2]) * 150;
    (void)in, (void)r;
    s->ph += LFO_INC[fx_p(p[0])];
    v = (osc_sine(s->ph) + 32768) >> 1;
    v = mulq15(v, v);
    s->lamp += (v - s->lamp) >> (v > s->lamp ? 2 : 4);
    for (j = 0; j < 4u; j++) {
        int32_t g = LO[j] + (int32_t)(((int64_t)(HI[j] - LO[j]) * s->lamp >> 15) * fx_p(p[1]) >> 7) + ((HI[j] - LO[j]) >> 4);
        a[j] = (int32_t)(((int64_t)(g - 32768) << 15) / (g + 32768));
    }
    for (i = 0; i < n; i++) {
        int32_t x = fx_in(l[i]), y = x + fx_mul(s->fb, fb);
        for (j = 0; j < 4u; j++) {
            int32_t z = clamp(fx_mul(a[j], y - s->y[j]) + s->x[j], -600000, 600000);
            s->x[j] = y, s->y[j] = z, y = z;
        }
        s->fb = y;
        l[i] = (x + y) >> 1;
    }
}
const mod_fx_t mod_desc_vibe = {
    "VIBE", {{"SPEED", F_LFOHZ, 0, 127, 70, 0, 0}, {"DEPTH", F_PCT, 0, 127, 100, 0, 0}, {"FDBK", F_PCT, 0, 127, 20, 0, 0}}, 0, vibe_run, 0,
};
MODULE(MODK_INSERT, 34, sizeof(vibe_t), 1, "VIBE", mod_desc_vibe)
