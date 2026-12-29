/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* PIPES: a church organ. Its stops as knobs: the pedal's 16', flutes, principals up to the mixture on top, strings, and the reeds. All
 * ranks are harmonics of the 16' pipe, so one set of waves (eng_lib.c) is made for the registration and a chord costs what one rank
 * would. CHIFF is the pipe's breath as it speaks, WIND how steady the bellows are, ROOM comes from the effects.
 * EDIT 1  16FT  FLUTE  PRINC  MIXTR      EDIT 2  REED  CELST  CHIFF  WIND */
#include "eng_lib.c"
typedef struct { uint32_t ph, ph2, blk, nz; fx_z2_t z; } pipes_v;
typedef struct { add_t a; uint32_t w1, w2; pipes_v v[NVOICE]; } pipes_t;
static int32_t pipes_rank(uint32_t h, uint32_t at, uint32_t tilt)      /* a pipe that speaks at harmonic at: its own harmonic h / at */
{
    return h % at ? 0 : fx_exp2(-(int32_t)((uint32_t)fx_log2(h / at) * tilt >> 4));
}
static int32_t pipes_amp(uint32_t k, uint32_t h)                       /* k: the five stops, 5 bits each */
{
    int32_t sub = (int32_t)(k & 31u), fl = (int32_t)(k >> 5 & 31u), pr = (int32_t)(k >> 10 & 31u), mx = (int32_t)(k >> 15 & 31u), rd = (int32_t)(k >> 20 & 31u), s;
    s = pipes_rank(h, 1, 46) * sub;                                    /* the 16' bourdon */
    s += pipes_rank(h, 2, 52) * fl + pipes_rank(h, 4, 56) * fl / 2;    /* 8' and 4' flutes */
    s += pipes_rank(h, 2, 23) * pr + pipes_rank(h, 4, 24) * pr * 3 / 4 + pipes_rank(h, 8, 26) * (pr > 14 ? pr - 14 : 0);    /* 8' 4' 2' */
    s += (pipes_rank(h, 6, 28) + pipes_rank(h, 8, 28) + pipes_rank(h, 12, 28) + pipes_rank(h, 16, 28)) * mx / 2;            /* 2 2/3' 2' 1 1/3' 1' */
    if (rd)                                                            /* 16' and 8' reeds: the high ones as strong as the low */
        s += (pipes_rank(h, 2, 11) - (h == 2u ? 14000 : 0)) * rd * 3 / 4 + pipes_rank(h, 1, 14) * (rd > 16 ? rd - 16 : 0) / 2;
    return clamp(s / 44, 0, 32767);
}
static uint32_t pipes_key(const int16_t *p)
{
    uint32_t k = 0, i;
    for (i = 0; i < 5u; i++)
        k |= (uint32_t)(fx_p(p[P_E0 + i]) >> 2) << (5u * i);
    return k;
}
static void pipes_block(track_t *t)
{
    pipes_t *a = eng_ram(t);
    add_make(&a->a, pipes_key(t->p), pipes_amp);
    a->w1 += 560000u * CTL, a->w2 += 71000u * CTL;                     /* the tremulant, 5.7 Hz; the bellows */
}
static void pipes_note_on(track_t *t, voice_t *v)
{
    pipes_v *s = &((pipes_t *)eng_ram(t))->v[nw_ix(t, v)];
    uint32_t nz = nw_seed(s->nz, t, v);
    nw_zero(s, sizeof *s);
    s->nz = nz, s->ph2 = nz;
}
static __attribute__((unused)) void pipes_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    pipes_v *s = &((pipes_t *)eng_ram(t))->v[nw_ix(t, v)];
    s->ph += r, s->ph2 += r;
}
static void pipes_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    pipes_t *a = eng_ram(t);
    pipes_v *s = &a->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    int32_t h0[2], h1[2], c0[2], c1[2], y[CTL], wd = fx_p(p[P_E7]), ce = fx_p(p[P_E5]), ch = fx_p(p[P_E6]), g, g0, g1, wob = mulq15(osc_sine(a->w1), wd) * 2 / 3 + mulq15(osc_sine(a->w2 + v->note * 0x9000000u), 10) + (int32_t)((v->note * 2654435761u) >> 27) - 16, vol;
    uint32_t b, i, inc = nw_cent(m->inc >> 1, wob), inc2 = nw_cent(inc, 40 + ce * 2);
    for (i = 0; i < n; i++)
        y[i] = 0;
    vol = 32767 + mulq15(osc_sine(a->w1), wd * 50);
    for (b = 0; b < ADD_B; b++)
        if (add_fits(b, inc)) {                                        /* the low harmonics are there sooner */
            g0 = (int32_t)(s->blk * (32u >> (b > 4u ? 4u : b)) * 160u), g1 = g0 + (int32_t)((32u >> (b > 4u ? 4u : b)) * 160u);
            g0 = s->blk > 200u ? 32767 : clamp(g0, 0, 32767), g1 = s->blk > 200u ? 32767 : clamp(g1, 0, 32767);
            g0 = fx_mul(g0, vol), g1 = fx_mul(g1, vol);
            g0 = clamp(g0 + ((int32_t)b * ((m->shape >> 8) - 64) * 100), 0, 60000), g1 = clamp(g1 + ((int32_t)b * ((m->shape >> 8) - 64) * 100), 0, 60000);
            h0[b & 1u] = g0, h1[b & 1u] = g1, c0[b & 1u] = g0 * ce >> 8, c1[b & 1u] = g1 * ce >> 8;
            if (b & 1u) {                                              /* (two bands at once) */
                add_band2(&a->a, b - 1u, y, n, s->ph, inc, h0, h1);
                if (ce && b < 4u)
                    add_band2(&a->a, b - 1u, y, n, s->ph2, inc2, c0, c1);
            } else if (!add_fits(b + 1u, inc)) {
                add_band(&a->a, b, y, n, s->ph, inc, g0, g1);
                if (ce && b < 4u)
                    add_band(&a->a, b, y, n, s->ph2, inc2, c0[0], c1[0]);
            }
        }
    s->ph += inc * n, s->ph2 += inc2 * n;
    if (ch) {                                                     /* the chiff: breath around the second harmonic */
        fx_svf_t f;
        g = fx_mul(fx_exp2(nw_fall(s->blk, 110u)), ch * 180) + ch * 3;
        fx_svf(&f, 60 * 256 + nw_key(v, 210) + 20 * 256, 700);
        int32_t w[CTL], lp[CTL];
        uint32_t nz = s->nz;
        for (i = 0; i < n; i++)
            w[i] = fx_mul(nw_white(&nz), g);
        s->nz = nz;
        nw_svf(&f, &s->z, w, lp, w, n);
        EACH4(i, n, { y[i] += w[i]; })
    }
    s->blk++;
    nw_out(out, y, n, m);
}
static const preset_t PIPES_PRESETS[] = {
    /* {16FT, FLUTE, PRINC, MIXTR, REED, CELST, CHIFF, WIND}, {A D S R}: an organ gives every key the same */
    {"CHURCH ORGAN", {60, 60, 90, 60, 0, 10, 50, 10}, {2, 0, 127, 64}, 0, 0, FX(0, 0, 0, 80), XP(P_VELF + 1, 0)},
    {"TUTTI ORGAN", {110, 60, 120, 110, 100, 10, 30, 6}, {2, 0, 127, 64}, 0, 0, FX(0, 0, 0, 84)},
    {"SOFT FLUTES", {20, 110, 0, 0, 0, 20, 70, 14}, {4, 0, 127, 68}, 0, 0, FX(0, 0, 0, 70)},
    {"CELESTE", {40, 60, 30, 0, 0, 120, 20, 20}, {20, 0, 127, 60}, 0, 0, FX(0, 0, 0, 90)},
    {"TRUMPET STOP", {0, 30, 50, 0, 120, 0, 30, 0}, {2, 0, 127, 60}, 0, 0, FX(0, 0, 0, 70)},
    {"PEDAL 16", {127, 50, 20, 0, 40, 0, 30, 0}, {4, 0, 127, 70}, 0, 0, FX(0, 0, 0, 50)},
};
#define PIPES_MORE MODF_TWO_CORES, 0, pipes_spread, 0
static const engine_t ENG_PIPES = {
    "PIPES", {"STOPS", "WIND"},
    {{"16FT", F_PCT, 0, 127, 50, 0, 0}, {"FLUTE", F_PCT, 0, 127, 60, 0, 0}, {"PRINC", F_PCT, 0, 127, 90, 0, 0}, {"MIXTR", F_PCT, 0, 127, 50, 0, 0},
     {"REED", F_PCT, 0, 127, 0, 0, 0}, {"CELST", F_PCT, 0, 127, 10, 0, 0}, {"CHIFF", F_PCT, 0, 127, 50, 0, 0}, {"WIND", F_PCT, 0, 127, 10, 0, 0}},
    PIPES_PRESETS, NELEM(PIPES_PRESETS), -1, pipes_note_on, pipes_render, 0xC618, {P_E1, P_E2, P_E3, P_E4}, 0, 0, 0, pipes_block,
};
