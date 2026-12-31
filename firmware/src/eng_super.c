/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* SUPER: seven saws at once, the sound of the nineties' trance and of every big drop since. The six beside the middle one spread with DETUN
 * (slowly at first, as on the original), MIX brings them in; the high-pass follows the key, so what folds back stays under the note.
 * EDIT 1  DETUN  MIX  SUB  NOISE      EDIT 2  CUT  RES  HPF  WAVE */
#include "eng_lib.c"
static const char *const N_SWAVE[] = {"SAW", "SQR"};
typedef struct { uint32_t ph[7], sub, nz; int32_t ls[4]; fx_z2_t h; } super_v;
typedef struct { super_v v[NVOICE]; } super_t;
static void super_note_on(track_t *t, voice_t *v)
{
    super_v *s = &((super_t *)eng_ram(t))->v[nw_ix(t, v)];
    if (nw_silent(v)) {
        uint32_t j, nz = s->nz * 1664525u + v->note * 2654435761u + 1013904223u;
        nw_zero(s, sizeof *s);
        s->nz = nz | 1u;
        for (j = 0; j < 7u; j++)                                 /* every note starts elsewhere: no two hits the same */
            s->ph[j] = nz *= 0x9E3779B1u;
    }
}
static __attribute__((unused)) void super_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    super_v *s = &((super_t *)eng_ram(t))->v[nw_ix(t, v)];
    s->sub += r;                                  /* (the saws start anywhere already) */
}
static void super_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    static const int16_t D[7] = {-1762, -1007, -314, 0, 319, 995, 1720};       /* x 1/16 cent at the widest: +- a semitone */
    super_v *s = &((super_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    int32_t y[CTL], b[CTL], lp[CTL], d = clamp(fx_p(p[P_E0]) + ((m->shape - (64 << 8)) >> 8), 0, 127), mix = fx_p(p[P_E1]), c, g, sub = fx_p(p[P_E2]) * 180, nl = fx_p(p[P_E3]) * 90;
    uint32_t i, j, sq = p[P_E7] > 0;
    fx_svf_t h;
    d = d < 64 ? d * d / 40 : 102 + (d - 64) * (d - 64) * 154 / 3969;          /* 0 .. 256, slow at first */
    c = 24000 - mix * 90, g = mix * 100;
    for (i = 0; i < n; i++)
        y[i] = 0;
    if (!sq) {                                                   /* (plain ramps: seven of them hide their edges; three in a run) */
        uint32_t a[7], w[7];
        for (j = 0; j < 7u; j++)
            w[j] = nw_cent(m->inc, D[j] * d >> 8), a[j] = s->ph[j], s->ph[j] += w[j] * n;
        for (j = 0; j < 7u; j += 4u) {
            uint32_t a0 = a[j], a1 = a[j + 1u], a2 = a[j + 2u], w0 = w[j], w1 = w[j + 1u], w2 = w[j + 2u];
            EACH2(i, n, {
                y[i] += mulq15((int32_t)(a0 >> 16) - 32768, g) + mulq15((int32_t)(a1 >> 16) - 32768, g) + mulq15((int32_t)(a2 >> 16) - 32768, g);
                a0 += w0; a1 += w1; a2 += w2;
            })
        }
        for (i = 0; i < n; i++, a[3] += w[3])
            y[i] += mulq15((int32_t)(a[3] >> 16) - 32768, c);
    } else for (j = 0; j < 7u; j++) {
        uint32_t inc = nw_cent(m->inc, D[j] * d >> 8), ph = s->ph[j];
        int32_t q = j == 3u ? c : g;
        hy_pulse_run(b, n, ph, inc, 0x80000000u);
        for (i = 0; i < n; i++)
            y[i] += mulq15(b[i], q) * 3 >> 1;
        s->ph[j] = ph + inc * n;
    }
    if (sub || nl) {
        s->sub = hy_pulse_run(b, n, s->sub, m->inc >> 1, 0x80000000u);
        for (i = 0; i < n; i++)
            y[i] += mulq15(b[i], sub) + mulq15(nw_white(&s->nz), nl);
    }
    fx_svf(&h, FXHZ(350) + nw_key(v, 236) + fx_p(p[P_E6]) * 200, 6400);
    nw_svf(&h, &s->h, y, lp, b, n);
    if (sub) {
        EACH4(i, n, { y[i] -= lp[i] >> 1; })
    } else
        for (i = 0; i < n; i++)
            y[i] = fx_svf_hp(&h, y[i], lp[i], b[i]);
    nw_ladder(y, n, (fx_p(p[P_E4]) << 8) + m->cutoff + nw_key(v, 110), fx_p(p[P_E5]), s->ls);
    nw_out(out, y, n, m);
}
static const preset_t SUPER_PRESETS[] = {
    /* {DETUN, MIX, SUB, NOISE, CUT, RES, HPF, WAVE}, {A D S R}, ENV -> FILTER */
    {"SUPERSAW", {60, 100, 0, 0, 104, 6, 0, 0}, {0, 90, 110, 46}, 10, 0, FX(0, 0, 26, 40)},
    {"TRANCE LEAD", {74, 110, 0, 10, 110, 10, 20, 0}, {0, 90, 120, 50}, 0, 0, FX(0, 0, 50, 56), XP(P_SPREAD + 1, 60)},
    {"SUPER PAD", {70, 110, 20, 6, 70, 10, 0, 0}, {76, 100, 120, 100}, 20, 0, FX(0, 0, 20, 84), XP(P_SPREAD + 1, 70)},
    {"BIG DROP", {80, 120, 70, 6, 96, 6, 0, 0}, {0, 86, 90, 30}, 24, 0, FX(16, 0, 0, 34)},
    {"FUTURE CHORD", {66, 118, 50, 0, 70, 14, 0, 0}, {6, 84, 84, 40}, 30, 0, FX(0, 20, 14, 50), XP(P_SPREAD + 1, 60)},
    /* a film trailer's brass hit, low and long */
    {"FILM BRAAM", {50, 110, 120, 6, 56, 14, 0, 0}, {10, 112, 80, 96}, 40, 0, FX(34, 0, 0, 80), XP(P_TRANS + 1, -24, P_SPREAD + 1, 40)},
    {"SUPER PLUCK", {56, 100, 0, 0, 46, 24, 0, 0}, {0, 86, 0, 50}, 60, 0, FX(0, 0, 50, 50)},
    {"HOOVER", {100, 110, 90, 0, 84, 20, 0, 1}, {0, 96, 120, 50}, 0, 1, FX(20, 20, 0, 30), XP(P_GLIDE + 1, 40, P_ED_PIT + 1, 12)},
    {"ORCH HIT", {36, 100, 110, 36, 104, 6, 0, 0}, {0, 86, 0, 50}, 20, 0, FX(0, 0, 0, 50)},
    {"BIG ROOM", {48, 90, 60, 8, 92, 20, 0, 1}, {0, 82, 96, 30}, 20, 1, FX(14, 0, 30, 50), XP(P_GLIDE + 1, 14)},
};
#define SUPER_MORE MODF_TWO_CORES, 0, super_spread, 0
static const engine_t ENG_SUPER = {
    "SUPER", {"SAWS", "FILTER"},
    {{"DETUN", F_PCT, 0, 127, 60, 0, 0}, {"MIX", F_PCT, 0, 127, 100, 0, 0}, {"SUB", F_PCT, 0, 127, 0, 0, 0}, {"NOISE", F_PCT, 0, 127, 0, 0, 0},
     {"CUT", F_CUTOFF, 0, 127, 100, 0, 0}, {"RES", F_PCT, 0, 127, 10, 0, 0}, {"HPF", F_PCT, 0, 127, 0, 0, 0}, {"WAVE", F_ENUM, 0, 1, 0, N_SWAVE, 0}},
    SUPER_PRESETS, NELEM(SUPER_PRESETS), 1, super_note_on, super_render, 0x07FF, {P_E4, P_E5, P_E0, P_E1}, 0, 0, 0, 0,
};
