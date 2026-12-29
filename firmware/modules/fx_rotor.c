/* SPDX-License-Identifier: GPL-3.0-only */
/* ROTOR: A rotating organ speaker that speeds up and slows down */
#include "module_sdk.h"
/* A horn over 800 Hz and a drum below, each with its own speed and inertia (0.8 / 6.7 Hz, 0.7 / 5.7 Hz); two microphones, half a turn
 * apart: the way changes (Doppler), how much faces them, and how
 * bright it is (a horn throws its highs straight ahead). DRIVE its tube amplifier; MIC near (much) .. far (little) */
static const char *const N_ROTOR[] = {"STOP", "SLOW", "FAST", 0};
typedef struct { uint32_t hp, dp, w; int32_t hs, ds, dc; fx_z2_t x; int32_t sl, sr; int16_t h[64], d[64]; } rotor_t;
static void rotor_run(void *st, const int16_t *p, const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static const int32_t HS[3] = {0, 77913, 652520}, DS[3] = {0, 68174, 555129};      /* Hz x 2^32 / FS */
    rotor_t *s = st;
    uint32_t m = fx_pick(p[0], 3u), i;
    int32_t dr = fx_p(p[1]), g = 4096 + dr * dr * 2, mk = (int32_t)((4096u << 12) / (uint32_t)(4096 + dr * dr)), mic = 6000 + fx_p(p[2]) * 150, b0 = fx_soft(6000);
    fx_svf_t f;
    (void)in;
    fx_svf(&f, FXHZ(664), 5793);
    s->hs += (HS[m] - s->hs) >> 9;                            /* (0.4 s, the heavy drum 1.5 s) */
    s->ds += (DS[m] - s->ds) >> 11;
    for (i = 0; i < n; i++) {
        int32_t x = (fx_in(l[i]) + fx_in(r[i])) >> 1, lp, bp, hi, sh, sd, a, b;
        if (dr) {
            x = fx_soft((int32_t)(((int64_t)x * g) >> 12) + 6000) - b0;
            x -= fx_lp(&s->dc, x, 200);
            x = (int32_t)(((int64_t)x * mk) >> 12);
        }
        fx_svf_tick(&f, &s->x, x, &lp, &bp);
        hi = fx_svf_hp(&f, x, lp, bp);
        s->h[s->w & 63u] = fx_q(hi), s->d[s->w & 63u] = fx_q(lp);
        s->w++, s->hp += (uint32_t)s->hs, s->dp += (uint32_t)s->ds;
        sh = osc_sine(s->hp), sd = osc_sine(s->dp);
        a = fx_tap(s->h, s->w, (uint32_t)(5120 + (sh * 18 >> 7)), 63u);       /* 20 +- 18 samples */
        b = fx_tap(s->h, s->w, (uint32_t)(5120 - (sh * 18 >> 7)), 63u);
        sh = osc_sine(s->hp + 0x40000000u);
        a = fx_lp(&s->sl, a, 21000 + (fx_mul(sh, mic) >> 1)), b = fx_lp(&s->sr, b, 21000 - (fx_mul(sh, mic) >> 1));      /* from behind it sounds dull */
        l[i] = fx_mul(a, 32768 - mic + fx_mul(sh, mic)), r[i] = fx_mul(b, 32768 - mic - fx_mul(sh, mic));
        a = fx_tap(s->d, s->w, (uint32_t)(3072 + (sd * 8 >> 7)), 63u);
        b = fx_tap(s->d, s->w, (uint32_t)(3072 - (sd * 8 >> 7)), 63u);
        sd = osc_sine(s->dp + 0x40000000u);
        l[i] += fx_mul(a, 32768 + fx_mul(sd, mic >> 1)), r[i] += fx_mul(b, 32768 - fx_mul(sd, mic >> 1));
    }
}
const mod_fx_t mod_desc_rotor = {
    "ROTOR", {{"SPEED", F_INT, 0, 127, 60, N_ROTOR, 0}, {"DRIVE", F_PCT, 0, 127, 20, 0, 0}, {"MIC", F_PCT, 0, 127, 70, 0, 0}}, 0, rotor_run, 0,
};
MODULE(MODK_STEREO, 31, sizeof(rotor_t), 1, "ROTOR", mod_desc_rotor)
