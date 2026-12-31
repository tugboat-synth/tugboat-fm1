/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* FIVE: the first poly synth that remembered its sounds (1978): two oscillators, A hard-synced to B if you like, the poly mod (B and the
 * envelope bend A's pitch), a four-pole ladder.
 * EDIT 1  WAVE  B PIT  FINE  PMOD      EDIT 2  PW  CUT  RES  B LEV */
#include "eng_lib.c"
enum { FV_SAW, FV_PLS, FV_SP, FV_SYNC };
static const char *const N_FWAVE[] = {"SAW", "PLS", "S+P", "SYNC"};
typedef struct { uint32_t a, b, blk; int32_t ls[4], z, lb; } five_v;
typedef struct { five_v v[NVOICE]; } five_t;
static void five_note_on(track_t *t, voice_t *v)
{
    five_v *s = &((five_t *)eng_ram(t))->v[nw_ix(t, v)];
    if (nw_silent(v)) {
        uint32_t a = s->a;                                        /* (A never stops; B starts near it, else the note may begin with a hole) */
        nw_zero(s, sizeof *s);
        s->a = a, s->b = a + 0x28000000u;
    }
    s->blk = 0;
}
static __attribute__((unused)) void five_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    five_v *s = &((five_t *)eng_ram(t))->v[nw_ix(t, v)];
    s->a += r, s->b += r;
}
static void five_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    five_v *s = &((five_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    uint32_t w = (uint32_t)clamp(p[P_E0], 0, 3), i, ib = nw_cent(nw_semi(m->inc, p[P_E1]), p[P_E2] * 6), ia = m->inc, pw;
    int32_t y[CTL], b[CTL], pm = fx_p(p[P_E3]), lb = fx_p(p[P_E7]) * 200;
    pw = 0x80000000u - (uint32_t)clamp(fx_p(p[P_E4]) * 240 + m->shape - (64 << 8), 0, 30000) * 65000u;
    if (w == FV_SYNC) {                                          /* A runs free, B restarts it: PMOD and the envelope pull it up */
        uint32_t k = 32768u + (uint32_t)fx_mul(m->envq15, pm * 700) + (uint32_t)pm * 60u;
        ib = m->inc;
        ia = (uint32_t)(((uint64_t)nw_semi(m->inc, p[P_E1] > 0 ? p[P_E1] : 0) * k) >> 15);
        if (ia > 0x40000000u)
            ia = 0x40000000u;
        s->a = nw_sync(y, n, s->a, ia, s->b, ib, &s->z);
        s->b = hy_pulse_run(b, n, s->b, ib, 0x80000000u);
    } else {
        s->b = hy_saw_run(b, n, s->b, ib);
        if (pm) {                                                /* poly mod: B on A's pitch, as deep as the envelope is high */
            int32_t d = fx_mul(m->envq15, pm * pm * 2);
            for (i = 0; i < n; i++) {
                uint32_t q = ia + (uint32_t)(int32_t)(((int64_t)ia * fx_mul(b[i], d)) >> 14);
                y[i] = w == FV_PLS ? osc_pulse(s->a, ia, pw) * 2 : osc_saw(s->a, ia);
                s->a += q;
            }
        } else if (w == FV_PLS) {
            s->a = hy_pulse_run(y, n, s->a, ia, pw);
            for (i = 0; i < n; i++)
                y[i] = y[i] * 3 >> 1;
        } else {
            uint32_t a0 = s->a;
            s->a = hy_saw_run(y, n, a0, ia);
            if (w == FV_SP) {
                int32_t q[CTL];
                hy_pulse_run(q, n, a0, ia, pw);
                for (i = 0; i < n; i++)
                    y[i] = (y[i] * 3 >> 2) + q[i];
            }
        }
    }
    for (i = 0; i < n; i++)
        y[i] = y[i] + fx_mul(b[i], lb);
    nw_ladder(y, n, (fx_p(p[P_E5]) << 8) + m->cutoff + nw_key(v, 128), fx_p(p[P_E6]), s->ls);
    for (i = 0; i < n; i++)
        y[i] = y[i] * 3 >> 2;
    s->blk++;
    nw_out(out, y, n, m);
}
static const preset_t FIVE_PRESETS[] = {
    /* {WAVE, B PIT, FINE, PMOD, PW, CUT, RES, B LEV}, {A D S R}, ENV -> FILTER */
    {"FIVE BRASS", {FV_SAW, 0, 12, 0, 0, 44, 20, 110}, {18, 84, 96, 50}, 44, 0, FX(0, 12, 0, 36), XP(P_VINT + 1, 30)},
    {"FIVE PAD", {FV_SP, 0, 16, 0, 40, 60, 20, 110}, {76, 100, 110, 92}, 16, 0, FX(0, 20, 0, 60), XP(P_VINT + 1, 40)},
    {"FIVE SYNC", {FV_SYNC, 7, 0, 90, 0, 104, 10, 30}, {2, 96, 70, 40}, 10, 1, FX(0, 0, 34, 30), XP(P_GLIDE + 1, 16)},
    {"POLYMOD BELL", {FV_SAW, 19, 6, 70, 0, 84, 10, 0}, {0, 106, 0, 86}, 20, 0, FX(0, 0, 24, 54)},
    {"FIVE STRINGS", {FV_SAW, 12, 14, 0, 0, 78, 6, 70}, {64, 100, 120, 80}, 4, 0, FX(0, 50, 0, 50), XP(P_VINT + 1, 30)},
    /* a drum machine ballad's chords: slow, dark, a little apart */
    {"TONIGHT PAD", {FV_SAW, 0, 20, 0, 0, 50, 26, 110}, {58, 104, 96, 84}, 22, 0, FX(0, 0, 0, 70), XP(P_VINT + 1, 50)},
    /* 1984's synth pop: the pad whose filter opens slowly, the short bright chords */
    {"FOREVER PAD", {FV_SAW, 0, 18, 0, 0, 46, 24, 116}, {66, 108, 104, 88}, 46, 0, FX(0, 36, 0, 62), XP(P_VINT + 1, 36)},
    {"POP BRASS", {FV_SAW, 0, 14, 0, 0, 56, 14, 116}, {6, 82, 92, 44}, 38, 0, FX(0, 26, 0, 40), XP(P_VINT + 1, 24)},
    {"HEROIC LEAD", {FV_SP, 0, 12, 0, 84, 58, 18, 90}, {12, 92, 112, 46}, 34, 1, FX(0, 16, 36, 52), XP(P_GLIDE + 1, 14, P_LRATE + 1, 76, P_LD_PIT + 1, 1)},   /* half trumpet */
};
#define FIVE_MORE MODF_TWO_CORES, 0, five_spread, 0
static const engine_t ENG_FIVE = {
    "FIVE", {"OSC", "FILTER"},
    {{"WAVE", F_ENUM, 0, 3, 0, N_FWAVE, 0}, {"B PIT", F_SEMI, -24, 24, 0, 0, 0}, {"FINE", F_BIPCT, -64, 63, 10, 0, 0}, {"PMOD", F_PCT, 0, 127, 0, 0, 0},
     {"PW", F_PCT, 0, 127, 0, 0, 0}, {"CUT", F_CUTOFF, 0, 127, 70, 0, 0}, {"RES", F_PCT, 0, 127, 20, 0, 0}, {"B LEV", F_PCT, 0, 127, 100, 0, 0}},
    FIVE_PRESETS, NELEM(FIVE_PRESETS), 1, five_note_on, five_render, 0xC2A0, {P_E5, P_E6, P_E3, P_E1}, 0, 0, 0, 0,
};
