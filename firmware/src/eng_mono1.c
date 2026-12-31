/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* MONO1: the little grey monosynth of 1982 with one oscillator and four faders: saw, pulse, sub and noise, mixed; a four-pole filter that
 * whistles. Acid house's bass, and most of electro's.
 * EDIT 1  SAW  PULSE  SUB  NOISE      EDIT 2  PW  CUT  RES  SUB W */
#include "eng_lib.c"
static const char *const N_MSUB[] = {"-1SQR", "-2SQR", "-2PLS"};
typedef struct { uint32_t ph, sub, nz; int32_t ls[4]; } mono1_v;
typedef struct { mono1_v v[NVOICE]; } mono1_t;
static void mono1_note_on(track_t *t, voice_t *v)
{
    mono1_v *s = &((mono1_t *)eng_ram(t))->v[nw_ix(t, v)];
    if (nw_silent(v))
        s->ls[0] = s->ls[1] = s->ls[2] = s->ls[3] = 0, s->sub = s->ph = 0;
}
static __attribute__((unused)) void mono1_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    mono1_v *s = &((mono1_t *)eng_ram(t))->v[nw_ix(t, v)];
    s->ph += r, s->sub += r;
}
static void mono1_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    mono1_v *s = &((mono1_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    int32_t y[CTL], b[CTL], sa = fx_p(p[P_E0]) * 200, pu = fx_p(p[P_E1]) * 300, su = fx_p(p[P_E2]) * 300, no = fx_p(p[P_E3]) * 180;
    uint32_t i, w = (uint32_t)clamp(p[P_E7], 0, 2), is = m->inc >> (w ? 2 : 1);
    uint32_t pw = 0x80000000u - (uint32_t)clamp(fx_p(p[P_E4]) * 240 + m->shape - (64 << 8), 0, 30000) * 65000u;
    hy_saw_run(y, n, s->ph, m->inc);
    for (i = 0; i < n; i++)
        y[i] = mulq15(y[i], sa);
    if (pu) {
        hy_pulse_run(b, n, s->ph, m->inc, pw);
        for (i = 0; i < n; i++)
            y[i] += mulq15(b[i], pu);
    }
    s->ph += m->inc * n;
    if (su) {
        hy_pulse_run(b, n, s->sub, is, w == 2u ? 0x40000000u : 0x80000000u);
        for (i = 0; i < n; i++)
            y[i] += mulq15(b[i], su);
    }
    s->sub += is * n;
    if (no)
        for (i = 0; i < n; i++)
            y[i] += mulq15(nw_white(&s->nz), no);
    nw_ladder(y, n, (fx_p(p[P_E5]) << 8) + m->cutoff + nw_key(v, 160), fx_p(p[P_E6]), s->ls);
    nw_out(out, y, n, m);
}
static const preset_t MONO1_PRESETS[] = {
    /* {SAW, PULSE, SUB, NOISE, PW, CUT, RES, SUB W}, {A D S R}, ENV -> FILTER */
    {"101 BASS", {90, 0, 100, 0, 0, 34, 50, 0}, {0, 78, 40, 20}, 44, 1, FX(0, 12, 0, 8), XP(P_GLIDE + 1, 8)},
    {"ELECTRO BASS", {0, 100, 90, 0, 20, 36, 40, 1}, {0, 74, 60, 18}, 44, 1, FX(8, 12, 0, 8)},
    {"NEW WAVE", {70, 90, 50, 0, 30, 52, 30, 0}, {0, 70, 36, 16}, 36, 1, FX(0, 24, 0, 16)},
    {"WHISTLE LEAD", {60, 60, 40, 0, 40, 62, 90, 0}, {2, 90, 100, 34}, 30, 1, FX(0, 0, 40, 30), XP(P_GLIDE + 1, 22, P_LRATE + 1, 74, P_LD_PIT + 1, 1)},
    {"PWM MONO", {0, 120, 60, 0, 50, 70, 20, 0}, {2, 90, 110, 36}, 14, 1, FX(0, 30, 20, 24), XP(P_LRATE + 1, 50, P_LD_SHP + 1, 40)},
    {"ACID 101", {110, 0, 40, 0, 0, 34, 104, 0}, {0, 84, 0, 20}, 56, 1, FX(20, 8, 30, 22), XP(P_GLIDE + 1, 20)},
    {"NOISE RISER", {0, 0, 0, 127, 0, 56, 60, 0}, {110, 100, 127, 80}, 60, 1, FX(0, 0, 30, 70)},
    {"DISCO MOTOR", {120, 0, 0, 0, 0, 46, 48, 0}, {0, 72, 44, 18}, 46, 1, FX(0, 12, 30, 14)},
    {"STORM LEAD", {90, 80, 30, 0, 30, 72, 80, 1}, {0, 72, 90, 20}, 26, 1, FX(10, 12, 34, 30)},
    {"POP BASS", {80, 70, 70, 0, 20, 44, 34, 0}, {0, 72, 52, 18}, 42, 1, FX(0, 18, 0, 10)},
};
#define MONO1_MORE MODF_TWO_CORES, 0, mono1_spread, 0
static const engine_t ENG_MONO1 = {
    "MONO1", {"MIXER", "FILTER"},
    {{"SAW", F_PCT, 0, 127, 90, 0, 0}, {"PULSE", F_PCT, 0, 127, 0, 0, 0}, {"SUB", F_PCT, 0, 127, 60, 0, 0}, {"NOISE", F_PCT, 0, 127, 0, 0, 0},
     {"PW", F_PCT, 0, 127, 0, 0, 0}, {"CUT", F_CUTOFF, 0, 127, 60, 0, 0}, {"RES", F_PCT, 0, 127, 40, 0, 0}, {"SUB W", F_ENUM, 0, 2, 0, N_MSUB, 0}},
    MONO1_PRESETS, NELEM(MONO1_PRESETS), 1, mono1_note_on, mono1_render, 0xBDF7, {P_E5, P_E6, P_E1, P_E2}, 0, 0, 0, 0,
};
