/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* BLADE: the Japanese giant of 1977, a film's whole future. Two of everything a little apart, a high-pass and a low-pass, both resonant, a pure sine
 * beside them that no filter touches, and the brass' SWELL: the filter rises past where it stays, then settles.
 * EDIT 1  WAVE  DETUN  SINE  SWELL      EDIT 2  HPF  CUT  RES  RING */
#include "eng_lib.c"
enum { BL_SAW, BL_SQR, BL_BOTH };
static const char *const N_BWAVE[] = {"SAW", "SQR", "BOTH"};
typedef struct { uint32_t ph[2], rg, blk; fx_z2_t h, l1, l2; } blade_v;
typedef struct { blade_v v[NVOICE]; } blade_t;
static void blade_note_on(track_t *t, voice_t *v)
{
    blade_v *s = &((blade_t *)eng_ram(t))->v[nw_ix(t, v)];
    if (nw_silent(v)) {
        nw_zero(&s->h, sizeof s->h), nw_zero(&s->l1, sizeof s->l1), nw_zero(&s->l2, sizeof s->l2);
        s->ph[1] = s->ph[0] + 0x24000000u;          /* (near each other: far apart, the note began with a hole) */
    }
    s->blk = 0;
}
static __attribute__((unused)) void blade_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    blade_v *s = &((blade_t *)eng_ram(t))->v[nw_ix(t, v)];
    s->ph[0] += r, s->ph[1] += r;
}
static void blade_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    blade_v *s = &((blade_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    uint32_t w = (uint32_t)clamp(p[P_E0], 0, 2), i, j, irg;
    int32_t y[CTL], b[CTL], si = fx_p(p[P_E2]) * 220, dt = fx_p(p[P_E1]), rg = fx_p(p[P_E7]) * 258, sw, r = fx_p(p[P_E6]), lp[CTL];
    uint32_t inc[2], pw = 0x80000000u - (uint32_t)clamp(3000 + m->shape - (64 << 8), 0, 30000) * 65000u;
    fx_svf_t h, l, l2;
    uint32_t ph;
    inc[0] = nw_cent(m->inc, -dt * 2), inc[1] = nw_cent(m->inc, dt * 2);
    for (i = 0; i < n; i++)
        y[i] = 0;
    for (j = 0; j < 2u; j++) {
        if (w != BL_SQR) {
            hy_saw_run(b, n, s->ph[j], inc[j]);
            EACH4(i, n, { y[i] += b[i] >> 1; })
        }
        if (w != BL_SAW) {
            hy_pulse_run(b, n, s->ph[j], inc[j], pw);
            EACH4(i, n, { y[i] += b[i] * 3 >> 2; })
        }
    }
    /* the swell: up over 90 ms, back over half a second */
    sw = s->blk < 124u ? (int32_t)s->blk * 264 : fx_exp2(nw_fall(s->blk - 124u, 2600u));
    sw = fx_mul(clamp(sw, 0, 32767), fx_p(p[P_E3]) * (30 + v->vel)) * 2 - fx_p(p[P_E3]) * 90;
    fx_svf(&h, (fx_p(p[P_E4]) << 8) + nw_key(v, 100), 6000 - r * 20);
    fx_svf(&l, (fx_p(p[P_E5]) << 8) + m->cutoff + nw_key(v, 100) + sw, 7400 - r * 48);
    fx_svf(&l2, (fx_p(p[P_E5]) << 8) + m->cutoff + nw_key(v, 100) + sw + 6 * 256, 7000);
    irg = (uint32_t)(((uint64_t)m->inc * 181u) >> 7);
    if (p[P_E4] > 0) {
        nw_svf(&h, &s->h, y, lp, b, n);
        for (i = 0; i < n; i++)
            y[i] = fx_svf_hp(&h, y[i], lp[i], b[i]);
    }
    nw_svf(&l, &s->l1, y, y, b, n);
    nw_svf(&l2, &s->l2, y, y, b, n);
    ph = s->ph[0];
    EACH4(i, n, { y[i] += fx_mul(osc_sine(ph), si); ph += inc[0]; })
    s->ph[0] = ph, ph = s->rg;
    if (rg)
        for (i = 0; i < n; i++, ph += irg)
            y[i] += fx_mul(fx_mul(y[i], osc_sine(ph)) - y[i], rg);
    s->rg += irg * n;
    s->ph[1] += inc[1] * n;
    s->blk++;
    nw_out(out, y, n, m);
}
static const preset_t BLADE_PRESETS[] = {
    /* {WAVE, DETUN, SINE, SWELL, HPF, CUT, RES, RING}, {A D S R}, ENV -> FILTER */
    {"BLADE BRASS", {BL_SAW, 40, 30, 80, 0, 62, 20, 0}, {34, 100, 110, 92}, 10, 0, FX(0, 0, 20, 96), XP(P_VINT + 1, 40, P_LRATE + 1, 74, P_LD_PIT + 1, 1)},
    {"CHARIOTS", {BL_SAW, 30, 40, 50, 20, 70, 16, 0}, {10, 98, 80, 80}, 14, 0, FX(0, 0, 30, 80), XP(P_VINT + 1, 30)},
    {"BLADE PAD", {BL_BOTH, 60, 20, 20, 24, 66, 10, 0}, {80, 100, 120, 108}, 10, 0, FX(0, 20, 20, 90), XP(P_VINT + 1, 50)},
    {"RING BELLS", {BL_SQR, 10, 60, 0, 40, 90, 10, 100}, {0, 108, 0, 96}, 10, 0, FX(0, 0, 30, 80)},
    {"SOLO SINE", {BL_SAW, 10, 110, 20, 30, 50, 10, 0}, {12, 90, 120, 50}, 10, 1, FX(0, 0, 40, 70), XP(P_GLIDE + 1, 40, P_LRATE + 1, 76, P_LD_PIT + 1, 1)},
    /* a 70s polyphonic's famous choir-like string: two saws apart, no lows, a slow vibrato */
    {"VOX HUMANA", {BL_SAW, 28, 14, 0, 38, 82, 4, 0}, {24, 100, 124, 58}, 0, 0, FX(0, 0, 0, 50), XP(P_LRATE + 1, 66, P_LD_PIT + 1, 1, P_VINT + 1, 20)},
};
#define BLADE_MORE MODF_TWO_CORES, 0, blade_spread, 0
static const engine_t ENG_BLADE = {
    "BLADE", {"OSC", "FILTERS"},
    {{"WAVE", F_ENUM, 0, 2, 0, N_BWAVE, 0}, {"DETUN", F_PCT, 0, 127, 40, 0, 0}, {"SINE", F_PCT, 0, 127, 20, 0, 0}, {"SWELL", F_PCT, 0, 127, 50, 0, 0},
     {"HPF", F_CUTOFF, 0, 127, 0, 0, 0}, {"CUT", F_CUTOFF, 0, 127, 70, 0, 0}, {"RES", F_PCT, 0, 127, 16, 0, 0}, {"RING", F_PCT, 0, 127, 0, 0, 0}},
    BLADE_PRESETS, NELEM(BLADE_PRESETS), 1, blade_note_on, blade_render, 0xF9A6, {P_E5, P_E4, P_E3, P_E2}, 0, 0, 0, 0,
};
