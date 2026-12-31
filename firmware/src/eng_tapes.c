/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* TAPES: the keyboard that plays a tape a key: three violins, a flute, a choir, a cello, brass. No tape of anyone's is in here: the
 * players are made of harmonics (eng_lib.c), three of them slightly apart, through the resonances of a body or a mouth; then the
 * machine: its motor's wow, a flutter, hiss, a narrow band, and (END) the tape's eight seconds.
 * EDIT 1  TAPE  AGE  WOW  PLAYR      EDIT 2  TONE  BODY  BRETH  END */
#include "eng_lib.c"
enum { TP_VIOLN, TP_FLUTE, TP_CHOIR, TP_CELLO, TP_BRASS, TP_BOYS };
static const char *const N_TTAPE[] = {"VIOLN", "FLUTE", "CHOIR", "CELLO", "BRASS", "BOYS"};
static const char *const N_TEND[] = {"OFF", "ON"};
typedef struct { uint32_t ph[3], vib, blk, nz; fx_z2_t f[3]; int32_t n1, l1, l2, h; } tapes_v;
typedef struct { add_t a; uint32_t wow, flut; tapes_v v[NVOICE]; } tapes_t;
static int32_t tapes_amp(uint32_t k, uint32_t h)
{
    static const uint8_t TILT[6] = {14, 44, 15, 13, 14, 19};
    int32_t s = fx_exp2(-(fx_log2(h) * TILT[k] >> 4));
    if (k == TP_FLUTE)                                            /* a flute: the first, some second, hardly more */
        s = h == 1u ? 32767 : h == 2u ? 9000 : h == 3u ? 5200 : s >> 2;
    if (k == TP_BRASS && h < 4u)
        s = s * 3 >> 2;
    return h > 40u ? s >> 1 : s;
}
static void tapes_block(track_t *t)
{
    tapes_t *a = eng_ram(t);
    add_make(&a->a, (uint32_t)clamp(t->p[P_E0], 0, 5), tapes_amp);
    a->wow += 73000u * CTL, a->flut += 790000u * CTL;            /* 0.75 Hz, 8.1 Hz */
}
static void tapes_note_on(track_t *t, voice_t *v)
{
    tapes_v *s = &((tapes_t *)eng_ram(t))->v[nw_ix(t, v)];
    uint32_t nz = nw_seed(s->nz, t, v);
    nw_zero(s, sizeof *s);
    s->nz = nz, s->vib = nz, s->ph[1] = nz * 5u, s->ph[2] = nz * 11u;      /* (each player with a bow of their own) */
}
static __attribute__((unused)) void tapes_spread(track_t *t, voice_t *v, uint32_t r)      /* UNISON: the voices not in step (voice.c unison_spread) */
{
    tapes_v *s = &((tapes_t *)eng_ram(t))->v[nw_ix(t, v)];
    s->ph[0] += r, s->ph[1] += r, s->ph[2] += r;
}
static void tapes_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    /* the resonances: cutoff steps x 10 (30 Hz .. 16 kHz over 127), level /128 */
    static const uint16_t FQ[6][3] = {{478, 730, 930}, {700, 0, 0}, {600, 700, 926}, {392, 560, 760}, {560, 760, 900}, {560, 690, 952}};
    static const uint8_t FG[6][3] = {{80, 110, 100}, {40, 0, 0}, {190, 130, 60}, {110, 100, 70}, {90, 130, 60}, {170, 90, 80}};
    static const uint8_t DRY[6] = {70, 110, 26, 80, 80, 40}, VIB[6] = {10, 9, 12, 9, 4, 5}, RISE[6] = {90, 40, 130, 80, 50, 110}, DET[6] = {70, 0, 100, 50, 60, 90};
    tapes_t *a = eng_ram(t);
    tapes_v *s = &a->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    uint32_t k = (uint32_t)clamp(p[P_E0], 0, 5), i, b, j, np = DET[k] ? 2u : 1u;   /* two players a key: three cost more than the FM-1 has for eight keys */
    int32_t y[CTL], x[CTL], age = fx_p(p[P_E1]), wow, br, at, g, lp[CTL], bp[CTL], kl, body = fx_p(p[P_E5]), nl;
    fx_svf_t f[3];
    for (i = 0; i < n; i++)
        x[i] = 0;
    /* the tape's speed: the capstan slips a little as the pinch roller takes hold, then wow and flutter, 1/16 cent */
    wow = (int32_t)(((osc_sine(a->wow) * 3 + osc_sine(a->flut)) >> 9) * fx_p(p[P_E2]) >> 8);
    wow -= s->blk < 60u ? (int32_t)(60u - s->blk) * fx_p(p[P_E2]) / 14 : 0;
    s->vib += 250000u * CTL + (s->nz & 0x3FFFu) * CTL;                      /* the players' vibrato, ~5 Hz, after a moment */
    at = s->blk > 700u ? 700 : (int32_t)s->blk;
    br = (p[P_E4] - 64) * 3 + (m->shape >> 7) - 128 - (127 - v->vel) / 2 - (k == TP_BRASS ? 220 - at * 220 / 700 * 3 / 2 : 0);
    for (j = 0; j < np; j++) {
        int32_t vb = mulq15(osc_sine(s->vib + j * 0x5B000000u), VIB[k] * 16) * at / 700, dt = ((int32_t)j * 2 - 1) * DET[k] * fx_p(p[P_E3]) / 40;
        uint32_t inc = nw_cent(m->inc, wow + vb + (np > 1u ? dt : 0));
        for (b = 0; b < ADD_B && add_fits(b, inc); b += 2u) {
            int32_t g[2] = {0, 0};
            uint32_t q;
            for (q = 0; q < 2u; q++)
                if (add_fits(b + q, inc)) {
                    int32_t l = fx_exp2(clamp((int32_t)(b + q) * br / 2, -3000, 500));
                    g[q] = clamp(np > 1u ? l * 3 >> 2 : l * 3 >> 1, 0, 65535);
                }
            if (g[0] + g[1] > 40)
                add_pair(&a->a, b, x, n, s->ph[j], inc, g[0], g[1]);
        }
        s->ph[j] += inc * n;
    }
    nl = fx_p(p[P_E6]) * (k == TP_FLUTE ? 90 : 30);                          /* the breath, more of it as the note begins */
    nl += nl * (100 - (at > 100 ? 100 : at)) / 50;
    for (j = 0; j < 3u; j++)
        if (FG[k][j])
            fx_svf(&f[j], FXHZ((int32_t)FQ[k][j]) + (body - 64) * 24, 1500);
    kl = 26000 - age * 150;
    g = fx_exp2(-(int32_t)((uint32_t)(RISE[k] * 256) / (s->blk + 24u)));     /* the bow takes a moment */
    if (p[P_E7] && s->blk > 10300u)                                          /* 7.5 s: the tape runs out */
        g = s->blk > 11000u ? 0 : fx_mul(g, (int32_t)(11000u - s->blk) * 46);
    {
        int32_t w[CTL], dry = DRY[k], n1 = s->n1, l1 = s->l1, l2 = s->l2, h = s->h, kh = 400 + age * 8;
        uint32_t nz = s->nz;
        EACH2(i, n, {
            w[i] = nw_white(&nz);
            if (nl)
                x[i] += fx_mul(fx_lp(&n1, w[i], 14000), nl);
            y[i] = x[i] * dry >> 7;
        })
        for (j = 0; j < 3u; j++)
            if (FG[k][j]) {
                int32_t fg = FG[k][j];
                nw_svf(&f[j], &s->f[j], x, lp, bp, n);
                EACH4(i, n, { y[i] += (bp[i] >> 1) * fg >> 7; })
            }
        EACH2(i, n, {
            int32_t o = fx_mul(y[i], g) + (w[i] * age >> 13);                /* (the hiss is the tape's) */
            o = fx_lp(&l2, fx_lp(&l1, o, kl), kl);
            o -= fx_lp(&h, o, kh);
            y[i] = o * 3 >> 1;
        })
        s->nz = nz, s->n1 = n1, s->l1 = l1, s->l2 = l2, s->h = h;
    }
    s->blk++;
    nw_out(out, y, n, m);
}
static const preset_t TAPES_PRESETS[] = {
    /* {TAPE, AGE, WOW, PLAYR, TONE, BODY, BREATH, END}, {A D S R} */
    {"TAPE FLUTE", {TP_FLUTE, 60, 50, 40, 60, 64, 50, 0}, {10, 127, 127, 40}, 0, 0, FX(0, 0, 0, 34)},
    {"TAPE STRINGS", {TP_VIOLN, 60, 50, 44, 60, 64, 10, 0}, {14, 127, 127, 44}, 0, 0, FX(0, 0, 0, 34)},
    {"TAPE CHOIR", {TP_CHOIR, 50, 44, 50, 60, 64, 20, 0}, {24, 127, 127, 56}, 0, 0, FX(0, 0, 0, 56)},
    {"TAPE CELLO", {TP_CELLO, 50, 44, 40, 64, 64, 10, 0}, {12, 127, 127, 40}, 0, 0, FX(0, 0, 0, 38)},
    {"TAPE BRASS", {TP_BRASS, 50, 44, 50, 66, 64, 10, 0}, {8, 127, 127, 34}, 0, 0, FX(0, 0, 0, 38)},
    {"BOYS CHOIR", {TP_BOYS, 20, 24, 60, 70, 70, 20, 0}, {50, 127, 127, 76}, 0, 0, FX(0, 20, 0, 90)},
    {"WORN TAPE", {TP_VIOLN, 120, 120, 70, 48, 50, 30, 1}, {20, 127, 127, 60}, 0, 0, FX(10, 0, 20, 50)},
};
#define TAPES_MORE MODF_TWO_CORES, 0, tapes_spread, 0
static const engine_t ENG_TAPES = {
    "TAPES", {"TAPE", "PLAYER"},
    {{"TAPE", F_ENUM, 0, 5, 0, N_TTAPE, 0}, {"AGE", F_PCT, 0, 127, 50, 0, 0}, {"WOW", F_PCT, 0, 127, 50, 0, 0}, {"PLAYR", F_PCT, 0, 127, 44, 0, 0},
     {"TONE", F_PCT, 0, 127, 64, 0, 0}, {"BODY", F_PCT, 0, 127, 64, 0, 0}, {"BREATH", F_PCT, 0, 127, 20, 0, 0}, {"END", F_ENUM, 0, 1, 0, N_TEND, 0}},
    TAPES_PRESETS, NELEM(TAPES_PRESETS), -1, tapes_note_on, tapes_render, 0xEF7D, {P_E4, P_E1, P_E2, P_E3}, 0, 0, 0, tapes_block,
};
