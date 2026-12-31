/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* OBIE: the big American poly of 1979: two oscillators, or four (FAT, its unison), into a two-pole filter that keeps its bass and that MORPH
 * turns from low-pass through a notch to high-pass. Brass, wide pads.
 * EDIT 1  WAVE  INTVL  DETUN  FAT      EDIT 2  CUT  RES  MORPH  PW */
#include "eng_lib.c"
enum { OB_SAW, OB_PLS, OB_SP };
static const char *const N_OWAVE[] = {"SAW", "PLS", "S+P"};
static const char *const N_OFAT[] = {"2", "4"};
typedef struct { uint32_t ph[4]; fx_z2_t z; int32_t d; } obie_v;
typedef struct { obie_v v[NVOICE]; } obie_t;
static void obie_note_on(track_t *t, voice_t *v)
{
    obie_v *s = &((obie_t *)eng_ram(t))->v[nw_ix(t, v)];
    if (nw_silent(v))
        s->z.a = s->z.b = 0, s->ph[1] = s->ph[0] + 0x17000000u, s->ph[2] = s->ph[0] + 0x0B000000u, s->ph[3] = s->ph[0] + 0x25000000u;
}
static __attribute__((unused)) void obie_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    obie_v *s = &((obie_t *)eng_ram(t))->v[nw_ix(t, v)];
    s->ph[0] += r, s->ph[1] += r, s->ph[2] += r, s->ph[3] += r;
}
static void obie_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    obie_v *s = &((obie_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    uint32_t w = (uint32_t)clamp(p[P_E0], 0, 2), i, j, no = p[P_E3] > 0 ? 4u : 2u;
    int32_t y[CTL], b[CTL], dt = fx_p(p[P_E2]), g = no == 4u ? 15000 : 24000, mo = fx_p(p[P_E6]), a, c, lp[CTL];
    uint32_t i2 = nw_semi(m->inc, p[P_E1]), pw = 0x80000000u - (uint32_t)clamp(fx_p(p[P_E7]) * 240 + m->shape - (64 << 8), 0, 30000) * 65000u;
    fx_svf_t f;
    for (i = 0; i < n; i++)
        y[i] = 0;
    for (j = 0; j < no; j++) {
        static const int8_t D[4] = {-5, 7, 13, -12};
        uint32_t inc = nw_cent(j & 1u ? i2 : m->inc, D[j] * dt / 4), ph = s->ph[j];
        if (w != OB_PLS) {
            hy_saw_run(b, n, ph, inc);
            nw_add(y, b, n, g);
        }
        if (w != OB_SAW) {
            hy_pulse_run(b, n, ph, inc, pw);
            nw_add(y, b, n, w == OB_SP ? g : g * 3 / 2);
        }
        s->ph[j] = ph + inc * n;
    }
    fx_svf(&f, (fx_p(p[P_E4]) << 8) + m->cutoff + nw_key(v, 128), 8192 - fx_p(p[P_E5]) * 56);
    a = mo < 64 ? 32767 : (127 - mo) * 520, c = mo < 64 ? mo * 512 : 32767;       /* low, low + high: a notch, high */
    for (i = 0; i < n; i++)
        y[i] = softclip(clamp(y[i], -65536, 65535)) * 5 >> 2;
    nw_svf(&f, &s->z, y, lp, b, n);
    for (i = 0; i < n; i++)
        y[i] = fx_mul(lp[i], a) + fx_mul(fx_svf_hp(&f, y[i], lp[i], b[i]), c);
    nw_out(out, y, n, m);
}
static const preset_t OBIE_PRESETS[] = {
    /* {WAVE, INTVL, DETUN, FAT, CUT, RES, MORPH, PW}, {A D S R}, ENV -> FILTER */
    {"JUMP BRASS", {OB_SAW, 0, 50, 1, 60, 10, 0, 0}, {4, 80, 110, 40}, 34, 0, FX(0, 0, 0, 34), XP(P_VINT + 1, 30)},
    {"OBIE PAD", {OB_SAW, 0, 60, 1, 56, 20, 0, 0}, {74, 100, 120, 96}, 20, 0, FX(0, 20, 0, 66), XP(P_VINT + 1, 50)},
    {"OBIE STRINGS", {OB_SAW, 12, 50, 1, 84, 6, 0, 0}, {60, 100, 120, 80}, 6, 0, FX(0, 30, 0, 56), XP(P_VINT + 1, 40)},
    {"NOTCH SWEEP", {OB_SP, 0, 50, 1, 64, 50, 64, 40}, {60, 100, 120, 90}, 0, 0, FX(0, 0, 20, 60), XP(P_LRATE + 1, 20, P_LD_FLT + 1, 40)},
    {"SLOW GROWL", {OB_SAW, 0, 40, 1, 34, 56, 0, 0}, {0, 118, 60, 70}, 50, 1, FX(0, 0, 14, 40), XP(P_TRANS + 1, -12, P_ED_FLT + 1, 10)},
    {"SOLO LEAD", {OB_SP, 0, 60, 1, 86, 20, 0, 50}, {2, 90, 120, 44}, 16, 1, FX(0, 0, 40, 40), XP(P_GLIDE + 1, 26)},
    {"FANFARE", {OB_SP, 12, 46, 1, 74, 14, 0, 30}, {6, 84, 108, 42}, 26, 0, FX(0, 0, 0, 40), XP(P_VINT + 1, 24)},
};
#define OBIE_MORE MODF_TWO_CORES, 0, obie_spread, 0
static const engine_t ENG_OBIE = {
    "OBIE", {"OSC", "FILTER"},
    {{"WAVE", F_ENUM, 0, 2, 0, N_OWAVE, 0}, {"INTVL", F_SEMI, -24, 24, 0, 0, 0}, {"DETUN", F_PCT, 0, 127, 40, 0, 0}, {"FAT", F_ENUM, 0, 1, 1, N_OFAT, 0},
     {"CUT", F_CUTOFF, 0, 127, 70, 0, 0}, {"RES", F_PCT, 0, 127, 20, 0, 0}, {"MORPH", F_PCT, 0, 127, 0, 0, 0}, {"PW", F_PCT, 0, 127, 0, 0, 0}},
    OBIE_PRESETS, NELEM(OBIE_PRESETS), 1, obie_note_on, obie_render, 0x34DF, {P_E4, P_E5, P_E6, P_E2}, 0, 0, 0, 0,
};
