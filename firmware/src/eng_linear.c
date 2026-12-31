/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* LINEAR: the idea of 1987: the ear knows an instrument by its first instant, so a short attack is laid over a plain synth. The attacks here
 * are made, not sampled: a bell, a breath, a pluck, a mallet, a pick, glass.
 * EDIT 1  ATTCK  A LEV  A DEC  RING      EDIT 2  WAVE  CUT  RES  DETUN */
#include "eng_lib.c"
enum { LA_BELL, LA_BREATH, LA_PLUCK, LA_MALLET, LA_PICK, LA_GLASS };
static const char *const N_LATK[] = {"BELL", "BREAT", "PLUCK", "MALLT", "PICK", "GLASS"};
static const char *const N_LWAVE2[] = {"SAW", "SQR", "PWM"};
typedef struct { uint32_t ph[2], pa[3], lfo, blk, nz; fx_z2_t z, f1; int32_t f2; } linear_v;
typedef struct { linear_v v[NVOICE]; } linear_t;
static void linear_note_on(track_t *t, voice_t *v)
{
    linear_v *s = &((linear_t *)eng_ram(t))->v[nw_ix(t, v)];
    if (nw_silent(v)) {
        uint32_t nz = nw_seed(s->nz, t, v);
        nw_zero(s, sizeof *s);
        s->nz = nz, s->ph[1] = 0x20000000u + (nz >> 4);     /* (near ph[0]: far apart, the note began with a hole) */
    }
    s->pa[0] = s->pa[1] = s->pa[2] = 0;
    s->blk = 0;
}
static __attribute__((unused)) void linear_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    linear_v *s = &((linear_t *)eng_ram(t))->v[nw_ix(t, v)];
    uint32_t j;
    s->ph[0] += r, s->ph[1] += r;
    for (j = 0; j < 3u; j++)
        s->pa[j] += r * (j + 1u);
}
static void linear_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    static const uint16_t RT[6][3] = {{512, 705, 1382}, {0, 0, 0}, {512, 768, 1024}, {256, 1004, 2560}, {768, 1280, 1792}, {1024, 1418, 2765}};   /* x 256 */
    static const uint8_t LV[6][3] = {{90, 60, 40}, {0, 0, 0}, {80, 50, 40}, {110, 60, 30}, {60, 50, 50}, {90, 50, 40}}, LEN[6] = {80, 24, 10, 14, 5, 60};   /* x 20 ms */
    linear_v *s = &((linear_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    uint32_t k = (uint32_t)clamp(p[P_E0], 0, 5), w = (uint32_t)clamp(p[P_E4], 0, 2), i, j, i2 = nw_cent(m->inc, fx_p(p[P_E7]) * 3), ms, pw, nz;
    int32_t y[CTL], b[CTL], a[CTL], al = fx_p(p[P_E1]) * 200, rg = fx_p(p[P_E3]) * 258, lp[CTL], e, g;
    fx_svf_t f;
    s->lfo += 40000u * CTL;
    pw = w == 2u ? 0x80000000u - (uint32_t)(osc_sine(s->lfo) + 36000) * 24000u : 0x80000000u - (uint32_t)clamp(m->shape - (64 << 8), 0, 16000) * 100000u;
    if (w) {
        s->ph[0] = hy_pulse_run(y, n, s->ph[0], m->inc, pw), s->ph[1] = hy_pulse_run(b, n, s->ph[1], i2, pw);
        EACH4(i, n, { y[i] += b[i]; })
    } else {
        s->ph[0] = hy_saw_run(y, n, s->ph[0], m->inc), s->ph[1] = hy_saw_run(b, n, s->ph[1], i2);
        EACH4(i, n, { y[i] = (y[i] + b[i]) * 5 >> 3; })
    }
    fx_svf(&f, (fx_p(p[P_E5]) << 8) + m->cutoff + nw_key(v, 128), 8192 - fx_p(p[P_E6]) * 54);
    nw_svf(&f, &s->z, y, y, b, n);
    for (i = 0; i < n; i++)
        a[i] = 0;
    /* the attack: up to three partials, each falling sooner than the one below, or breath */
    ms = LEN[k] * 20u * (uint32_t)(10 + fx_p(p[P_E2])) / 60u + 20u;
    if (nw_fall(s->blk, ms) > -3000) {
        for (j = 0; j < 3u; j++) {
            uint32_t ia = (uint32_t)(((uint64_t)m->inc * RT[k][j]) >> 8), pa = s->pa[j];
            int32_t g1;
            if (!ia || ia > 0x70000000u)
                continue;
            g = fx_exp2(nw_fall(s->blk, ms / (j + 1u))) * LV[k][j] >> 7, g1 = fx_exp2(nw_fall(s->blk + 1u, ms / (j + 1u))) * LV[k][j] >> 7;
            g1 = (g1 - g) / (int32_t)n;
            EACH4(i, n, { a[i] += mulq15(osc_sine(pa), g); pa += ia; g += g1; })
            s->pa[j] = pa;
        }
        e = fx_exp2(nw_fall(s->blk, k == LA_BREATH ? ms : 40u));
        g = k == LA_BREATH ? 60000 : k == LA_PICK ? 26000 : k == LA_PLUCK ? 20000 : 7000;
        if (k == LA_BREATH)
            g = fx_mul(g, clamp((int32_t)s->blk * 700, 0, 32767));
        fx_svf(&f, 72 * 256 + nw_key(v, 220), k == LA_BREATH ? 500 : 5000);
        nz = s->nz;
        for (i = 0; i < n; i++)
            b[i] = fx_mul(fx_mul(nw_white(&nz), e), g);
        s->nz = nz;
        nw_svf(&f, &s->f1, b, lp, b, n);
        EACH4(i, n, { a[i] += b[i]; })
    }
    for (i = 0; i < n; i++) {
        int32_t x = y[i], q = fx_mul(a[i], al) * 5 >> 2;
        if (rg)
            x += fx_mul(fx_mul(clamp(x, -60000, 60000), clamp(q * 2, -60000, 60000)) - (x >> 1), rg);       /* the two rung against each other */
        y[i] = x + q;
    }
    s->blk++;
    nw_out(out, y, n, m);
}
static const preset_t LINEAR_PRESETS[] = {
    /* {ATTACK, A LEV, A DEC, RING, WAVE, CUT, RES, DETUN}, {A D S R}, ENV -> FILTER */
    {"FANTASY", {LA_BELL, 100, 90, 0, 2, 66, 10, 50}, {20, 100, 90, 90}, 10, 0, FX(0, 60, 20, 70), XP(P_VINT + 1, 20)},
    {"STACCATO", {LA_PLUCK, 100, 60, 0, 0, 84, 10, 60}, {0, 76, 30, 80}, 20, 0, FX(0, 50, 10, 80)},
    {"GLASS BELLS", {LA_GLASS, 120, 80, 40, 1, 60, 10, 30}, {0, 104, 0, 88}, 20, 0, FX(0, 40, 26, 64)},
    {"SOUNDTRACK", {LA_BREATH, 40, 110, 0, 0, 58, 14, 90}, {76, 110, 120, 112}, 20, 0, FX(0, 60, 0, 96), XP(P_VINT + 1, 40)},
    {"NEW AGE KEYS", {LA_PICK, 110, 50, 0, 0, 52, 10, 40}, {0, 98, 20, 70}, 34, 0, FX(0, 50, 20, 60)},
    {"GLASS VOICES", {LA_GLASS, 70, 100, 20, 1, 66, 14, 60}, {60, 104, 116, 100}, 10, 0, FX(0, 40, 10, 84), XP(P_VINT + 1, 20)},
    {"SHAKU FLUTE", {LA_BREATH, 112, 40, 0, 1, 54, 6, 4}, {4, 96, 114, 44}, 0, 1, FX(0, 0, 20, 60), XP(P_ED_PIT + 1, -1, P_LRATE + 1, 70, P_LD_PIT + 1, 1, P_VOICE + 1, V_MONO)},
};
#define LINEAR_MORE MODF_TWO_CORES, 0, linear_spread, 0
static const engine_t ENG_LINEAR = {
    "LINEAR", {"ATTACK", "SYNTH"},
    {{"ATTCK", F_ENUM, 0, 5, 0, N_LATK, 0}, {"A LEV", F_PCT, 0, 127, 90, 0, 0}, {"A DEC", F_PCT, 0, 127, 70, 0, 0}, {"RING", F_PCT, 0, 127, 0, 0, 0},
     {"WAVE", F_ENUM, 0, 2, 0, N_LWAVE2, 0}, {"CUT", F_CUTOFF, 0, 127, 70, 0, 0}, {"RES", F_PCT, 0, 127, 10, 0, 0}, {"DETUN", F_PCT, 0, 127, 40, 0, 0}},
    LINEAR_PRESETS, NELEM(LINEAR_PRESETS), 1, linear_note_on, linear_render, 0x865F, {P_E5, P_E1, P_E2, P_E7}, 0, 0, 0, 0,
};
