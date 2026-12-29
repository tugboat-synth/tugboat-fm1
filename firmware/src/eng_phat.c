/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* PHAT: basses made to be felt. A body (an 808's sine, saws, a square, a reese, a picked string, FM), a punch at its start (a fall in
 * pitch and a click), a filter that travels from bright to CUT, a drive, and under it all a clean sine that none of this touches.
 * EDIT 1  BODY  PUNCH  SUB  DRIVE      EDIT 2  CUT  RES  SWEEP  TIME */
#include "eng_lib.c"
enum { PB_808, PB_SAW, PB_SQR, PB_REESE, PB_PICK, PB_FM };
static const char *const N_PBODY[] = {"808", "SAW", "SQR", "REESE", "PICK", "FM"};
typedef struct { uint32_t ph[4], blk, nz; int32_t ls[4], hp, dc, lp; } phat_v;
typedef struct { phat_v v[NVOICE]; } phat_t;
static void phat_note_on(track_t *t, voice_t *v)
{
    phat_v *s = &((phat_t *)eng_ram(t))->v[nw_ix(t, v)];
    uint32_t ph = s->ph[0];
    if (nw_silent(v)) {
        nw_zero(s, sizeof *s);
        s->ph[2] = 0x60000000u;
    } else if (t->p[P_GLIDE] && !v->gate) {
        s->ph[0] = ph;
    }
    s->blk = 0;
}
static __attribute__((unused)) void phat_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    phat_v *s = &((phat_t *)eng_ram(t))->v[nw_ix(t, v)];
    s->ph[0] += r, s->ph[1] += r, s->ph[2] += r, s->ph[3] += r;
}
static void phat_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    phat_v *s = &((phat_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    uint32_t body = (uint32_t)clamp(p[P_E0], 0, 5), i, inc, i2;
    int32_t y[CTL], b[CTL], pun = fx_p(p[P_E1]), sub = fx_p(p[P_E2]) * 220, dr = fx_p(p[P_E3]), cut, x, e, g, mk, shp = m->shape - (64 << 8);
    /* the fall in pitch: up to an octave and a half (an 808's: twice as long), gone in 60 .. 120 ms */
    e = pun ? fx_mul(fx_exp2(nw_fall(s->blk, body == PB_808 ? 260u : 130u)), pun * (body == PB_808 ? 420 : 200)) : 0;
    inc = m->inc + (uint32_t)(((uint64_t)m->inc * (uint32_t)e) >> 15);
    switch (body) {
    case PB_808:                                                      /* a sine, its top a little flat: 2nd and 3rd harmonics */
        for (i = 0; i < n; i++, s->ph[0] += inc)
            y[i] = softclip(osc_sine(s->ph[0]) + (osc_sine(s->ph[0] * 2u) >> 4) + ((shp > 0 ? shp : 0) >> 1)) * 5 >> 2;
        break;
    case PB_SAW:
        i2 = nw_cent(inc, 90);
        s->ph[0] = hy_saw_run(y, n, s->ph[0], inc);
        s->ph[1] = hy_saw_run(b, n, s->ph[1], i2);
        for (i = 0; i < n; i++)
            y[i] = (y[i] * 5 + b[i] * 4) >> 3;
        break;
    case PB_SQR: {
        uint32_t w = 0x80000000u - (uint32_t)clamp(4000 + shp, 0, 28000) * 60000u;
        s->ph[0] = hy_pulse_run(y, n, s->ph[0], inc, w);
        s->ph[1] = hy_pulse_run(b, n, s->ph[1], nw_cent(inc, 60), 0x80000000u);
        for (i = 0; i < n; i++)
            y[i] = (y[i] * 5 + b[i] * 4) >> 2;
        break;
    }
    case PB_REESE:                                                    /* three saws that beat against each other */
        s->ph[0] = hy_saw_run(y, n, s->ph[0], nw_cent(inc, 210 + (shp >> 5)));
        s->ph[1] = hy_saw_run(b, n, s->ph[1], nw_cent(inc, -230 - (shp >> 5)));
        for (i = 0; i < n; i++)
            y[i] += b[i];
        s->ph[2] = hy_saw_run(b, n, s->ph[2], inc);
        for (i = 0; i < n; i++)
            y[i] = (y[i] + b[i]) >> 1;
        break;
    default: {                                                        /* two sines on one: a picked string, or the FM bass */
        int32_t k = body == PB_PICK, vel = 40 + v->vel;
        int32_t d1 = fx_mul(fx_exp2(nw_fall(s->blk, k ? 1500u : 900u)), (k ? 38 : 70) * vel + (shp >> 3)) + (k ? 1200 : 2600);
        int32_t d2 = fx_mul(fx_exp2(nw_fall(s->blk, k ? 160u : 260u)), (k ? 34 : 40) * vel);
        d1 = clamp(d1, 0, 20000), d2 = clamp(d2, 0, 12000);
        for (i = 0; i < n; i++, s->ph[0] += inc) {
            int32_t o = fx_mul(osc_sine(s->ph[0] * (k ? 2u : 1u) + 0x20000000u), d1) + fx_mul(osc_sine(s->ph[0] * (k ? 7u : 3u)), d2);
            y[i] = osc_sine(s->ph[0] + ((uint32_t)o << 15));
        }
        break;
    }
    }
    if (pun && s->blk < 24u) {                                        /* the click */
        g = fx_mul(fx_exp2(nw_fall(s->blk, 18u)), pun * 130);
        for (i = 0; i < n; i++)
            y[i] += fx_mul(fx_lp(&s->lp, nw_white(&s->nz), 9000), g);
    }
    x = fx_p(p[P_E7]);
    cut = (fx_p(p[P_E4]) << 8) + m->cutoff + nw_key(v, 200) + 24 * 200 + fx_mul(fx_exp2(nw_fall(s->blk, nw_ms(x) * 2u)), p[P_E6] * 256);
    if (body != PB_808 || cut < 100 << 8)
        nw_ladder(y, n, cut, fx_p(p[P_E5]), s->ls);
    g = 4096 + dr * dr * 3 + (dr > 80 ? (dr - 80) * (dr - 80) * 12 : 0);   /* .. x 20: warm, then dirty */
    mk = 32767 - dr * 60;
    for (i = 0; i < n; i++, s->ph[3] += m->inc) {
        int32_t z = y[i];
        if (dr) {
            z = softclip(clamp((int32_t)(((int64_t)z * g) >> 12) + dr * 20, -65536, 65535));
            z -= fx_lp(&s->dc, z, 100);
            z = fx_mul(z, mk);
        }
        if (sub) {                                                    /* (the body gives its lowest octave to the clean one) */
            z -= fx_mul(fx_lp(&s->hp, z, 900), sub);
            z += fx_mul(osc_sine(s->ph[3]), sub);
        }
        y[i] = z;
    }
    s->blk++;
    nw_out(out, y, n, m);
}
static const preset_t PHAT_PRESETS[] = {
    /* {BODY, PUNCH, SUB, DRIVE, CUT, RES, SWEEP, TIME}, {A D S R} */
    {"PHAT BASS", {PB_SAW, 30, 90, 40, 44, 24, 50, 60}, {0, 90, 100, 26}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 12)},
    {"808 LONG", {PB_808, 60, 0, 30, 90, 0, 20, 30}, {0, 108, 0, 60}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 36)},
    {"808 DIRTY", {PB_808, 74, 30, 92, 74, 0, 40, 40}, {0, 104, 0, 50}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 36)},
    {"TAURUS PEDAL", {PB_SAW, 0, 80, 24, 38, 16, 34, 90}, {2, 100, 110, 60}, 0, 1, FX(0, 0, 0, 6)},
    {"WIDE REESE", {PB_REESE, 0, 90, 50, 58, 10, 0, 40}, {4, 90, 127, 30}, 0, 1, FX(0, 0, 0, 6), XP(P_LRATE + 1, 30, P_LD_FLT + 1, 10)},
    /* a rock bass with a pick; a muted square that bounces; a bright saw pair for night drives; a saw into a tube preamp */
    {"PICK BASS", {PB_PICK, 40, 60, 56, 96, 6, 24, 40}, {0, 104, 40, 24}, 0, 1, FX(0, 0, 0, 4)},
    {"RUBBER BASS", {PB_SQR, 34, 50, 30, 26, 52, 44, 26}, {0, 74, 40, 18}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 14)},
    {"NIGHT DRIVE", {PB_SAW, 14, 64, 34, 60, 22, 40, 44}, {0, 82, 84, 20}, 0, 1, FX(0, 14, 0, 8)},
    {"TUBE BASS", {PB_SAW, 20, 50, 20, 46, 20, 40, 60}, {0, 96, 90, 26}, 0, 1, FX(0, 0, 0, 0), XP(P_ITYPE + 1, 47, P_IA + 1, 96, P_IMIX + 1, 110, P_GLIDE + 1, 8)},
    {"GROWL", {PB_SQR, 20, 70, 84, 50, 60, 50, 56}, {0, 90, 100, 26}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 16)},
    {"WORSHIP BASS", {PB_SAW, 0, 110, 14, 30, 8, 14, 90}, {24, 100, 127, 70}, 0, 1, FX(0, 0, 0, 14)},
    {"TEAROUT", {PB_REESE, 40, 70, 120, 66, 70, 30, 50}, {0, 90, 120, 20}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 14, P_LRATE + 1, 92, P_LD_FLT + 1, 34)},
    {"MOOG FUNK", {PB_SAW, 8, 20, 36, 32, 66, 58, 54}, {0, 78, 50, 18}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 20)},
};
#define PHAT_MORE MODF_TWO_CORES, 0, phat_spread, 0
static const engine_t ENG_PHAT = {
    "PHAT", {"BODY", "FILTER"},
    {{"BODY", F_ENUM, 0, 5, 1, N_PBODY, 0}, {"PUNCH", F_PCT, 0, 127, 30, 0, 0}, {"SUB", F_PCT, 0, 127, 80, 0, 0}, {"DRIVE", F_PCT, 0, 127, 30, 0, 0},
     {"CUT", F_CUTOFF, 0, 127, 50, 0, 0}, {"RES", F_PCT, 0, 127, 20, 0, 0}, {"SWEEP", F_BIPCT, -64, 63, 40, 0, 0}, {"TIME", F_PCT, 0, 127, 60, 0, 0}},
    PHAT_PRESETS, NELEM(PHAT_PRESETS), 1, phat_note_on, phat_render, 0xFD20, {P_E4, P_E3, P_E1, P_E2}, 0, 0, 0, 0,
};
