/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* MALLET: struck bars and bells, simulated (eng_modal.c): a mallet, soft or hard, meets a bar that swings in its modes; how long the two
 * touch makes it dull or bright. The bars' modes and how fast wood and steel lose them: set to recordings (Versilian Studios, CC0,
 * and the University of Iowa: marimba, xylophone, vibraphone, glockenspiel, tubular bells; none of them is in here). The others: from the literature (Fletcher and Rossing, The Physics of
 * Musical Instruments). A tube under a bar takes the fundamental up, a little late. Bells have every mode twice, a hair apart: they beat.
 * EDIT 1  MODEL  MALET  DECAY  POS      EDIT 2  TONE  TUBE  MOTOR  RATE */
#include "eng_modal.c"
enum { ML_MARIM, ML_XYLO, ML_VIBES, ML_GLOCK, ML_CELST, ML_KALIM, ML_MBOX, ML_TUBUL, ML_BELL, ML_NUM };
static const char *const N_MALLET[] = {"MARIM", "XYLO", "VIBES", "GLOCK", "CELST", "KALIM", "M.BOX", "TUBUL", "BELL"};
#define ML_M 9u
typedef struct {
    uint16_t r[ML_M];                /* the modes, to the note's pitch, Q8; 0: no more */
    int16_t g[ML_M];                 /* how much of each is heard, log2 Q8 */
    int16_t tilt[4];                 /* and how that changes an octave up, the second to the fifth */
    int16_t c, lo, hi, p, mu;        /* the mallet: its hardness on note 72 (log2 Q8), 1/16 a key below and above; the exponent (Q8); its mass */
    int16_t p0;                      /* where it strikes, when POS is in the middle: 1/256 of the bar off its centre (-1: anywhere) */
    int16_t d0, d1, d2, sq;          /* how they die, 1/16 dB a second: d0 + d1 f / 1024 the first, d0 + d2 f / 1024 the others, + sq (f / 1024)^2 */
    int16_t tube, late, dip;         /* the tube: how much more of the first mode (Q7), how soon it has filled, and how much is missing until then (Q7) */
    uint8_t click;                   /* the mallet's own noise */
    uint8_t from, drop;              /* from this note up the higher modes come closer: 1/256 an octave */
    uint8_t dull, gone;              /* the knock: its low pass, 1/256; how fast it is over, ms */
    int16_t lev[7];                  /* all of it, by note, from 36 on, 12 apart, log2, Q5: as even as the recorded ones */
} ml_t;
static const ml_t ML[ML_NUM] = {
    {{256, 1195, 2470, 4866, 7591, 741}, {0, -1049, -688, -1077, -1168, -892}, {-60, -619, -13, -57}, 473, -77, 521, 1086, 167, 35, 42, 1581, 905, 219, 21, 41, 96, 129, 72, 13, 19, 44, {-16, -43, -37, -41, -44, -43, -50}},
    {{256, 849, 1736, 3316, 4865, 6117}, {0, -381, 1011, -462, -515, -590}, {-502, -1232, -698, -346}, 1443, 52, 490, 1090, 1014, 41, 215, 1069, 1094, 55, 182, 100, 99, 255, 72, 21, 43, 100, {-216, -174, -127, -80, -26, -38, -36}},
    {{256, 1211, 2453, 4861}, {0, -927, -365, -1464}, {-80, -606, -696, -150}, 362, 263, 426, 1066, 189, 34, 101, 32, 290, 23, 9, 9, 109, 164, 84, 12, 12, 61, {-85, -57, -6, -21, -28, -29, -29}},
    {{256, 866, 1600, 2327, 3466}, {0, -1019, -237, 405, 762}, {92, 136, -758, -958}, 1549, 224, 484, 1054, 3024, 30, 122, 2, 125, 18, 125, 30, 128, 170, 79, 34, 112, 56, {-183, -175, -159, -78, -7, -15, 11}},
    {{256, 706, 1383, 2286}, {0, -768, -1024, -1280}, {-150, -150, -150, -150}, -240, 224, 352, 640, 900, 18, 144, 320, 800, 96, 128, 30, 32, 8, 96, 10, 60, 22, {-31, -33, -33, -29, -24, -27, -24}},
    {{256, 1420, 3700, 7000}, {0, -896, -1280, -1664}, {-100, -100, -100, -100}, -288, 224, 352, 640, 900, -1, 192, 800, 1120, 128, 128, 30, 32, 40, 84, 10, 60, 22, {-64, -70, -70, -69, -67, -67, -63}},
    {{256, 1605, 4493, 8806}, {0, -640, -1152, -1664}, {-100, -100, -100, -100}, 480, 224, 352, 640, 900, -1, 96, 160, 320, 32, 128, 30, 32, 10, 96, 10, 60, 22, {-15, -17, -17, -14, -8, -15, -1}},
    {{57, 163, 311, 515, 744, 1071, 1391, 1710, 2188}, {-896, -508, 197, 584, 383, 705, 277, 807, 628}, {829, 792, 1089, 356}, 93, 207, 342, 873, 1112, -1, 90, 139, 0, 61, 128, 30, 32, 255, 84, 10, 126, 95, {-33, -67, -105, -127, -182, -200, -200}},
    {{128, 256, 305, 385, 512, 640, 768, 1070, 1400}, {-256, -256, -64, -512, 0, -512, -320, -512, -768}, {0, 0, 0, 0}, 0, 224, 352, 640, 900, -1, 16, 80, 224, 96, 128, 30, 32, 14, 84, 10, 60, 22, {-92, -93, -85, -70, -61, -65, -63}},
};
typedef struct { uint32_t lfo; int32_t sc[NVOICE]; md_voice v[NVOICE]; } mallet_t;       /* sc: how loud a voice's modes are together, Q8 */
static void mallet_block(track_t *t) { ((mallet_t *)eng_ram(t))->lfo += LFO_INC[fx_p(t->p[P_E7])]; }
static void mallet_note_on(track_t *t, voice_t *v)
{
    md_voice *a = ((mallet_t *)eng_ram(t))->v, *s = &a[nw_ix(t, v)];
    uint32_t nz = nw_seed(s->nz, t, v);
    s->wait = md_queue(t, a, s, 2);
    s->nm = s->nb = s->hit = 0, s->blk = 0, s->nz = nz, s->inc = 0;
    s->z[0] = s->z[1] = s->z[2] = s->z[3] = 0;
}
/* a mode; how loud it is waits in g: the loudest must fit its 16 bits */
static void mallet_mode(md_voice *s, int32_t *g, uint32_t inc, int32_t d, int32_t in, int32_t gain)
{
    if (s->nm < 2u * ML_M && inc <= 0x55000000u) {
        g[s->nm] = gain;
        md_add(s, inc, d, in, 0);
    }
}
static void mallet_strike(track_t *t, voice_t *v, md_voice *s, uint32_t inc, int32_t shape)
{
    static const uint16_t FREE[4] = {24664, 40960, 57344, 8192};                     /* how a free bar bends: its modes' turns along it, Q15 */
    const int16_t *p = t->p;
    const int32_t k = clamp(p[P_E0], 0, ML_NUM - 1), note = clamp(v->note, 24, 108);
    const ml_t *M = &ML[k];
    int32_t gs[2u * ML_M], top = 1, i, q, base, at, at0, up = note > M->from ? (note - M->from) * M->drop / 12 : 0;
    s->nm = s->nb = 0, s->inc = inc, s->low = 20000;
    s->c = M->c + (note - 72) * (note < 72 ? M->lo : M->hi) / 16 + (fx_p(p[P_E1]) - 64) * 14 + ((shape - (64 << 8)) >> 5) + md_vary(&s->nz, 8);
    s->p = M->p;
    s->mu = fx_exp2((note < 84 ? note - 84 : 0) * 17) * M->mu >> 15;                   /* the mallet to the bar: a low bar is long and heavy */
    q = fx_exp2((64 - fx_p(p[P_E2])) * 10 + md_vary(&s->nz, 12));
    at0 = clamp(M->p0 + ((fx_p(p[P_E3]) - 64) * 3 >> 1), 0, 120), at = clamp(at0 + md_vary(&s->nz, 1), 0, 120);
    /* as loud at every pitch: a mode swings the wider the slower it is */
    base = (int32_t)(((uint64_t)inc * 11u) >> 20) * 127 / clamp(v->vel, 16, 127);
    base = base * 1100 / (s->mu + 60);
    base = k == ML_MARIM ? base * 7 : base;                                         /* (its mallet is light) */
    for (i = 0; i < (int32_t)ML_M && M->r[i]; i++) {
        uint64_t x = (uint64_t)inc * (uint32_t)(M->r[i] * (256 - (i && M->p0 >= 0 ? clamp(up, 0, 110) : 0)) >> 8) >> 8;
        int32_t f, d, g, in = 16384;
        uint32_t j;
        if (x > 0x4A000000u)
            break;
        f = (int32_t)((x * 44100u) >> 32);
        if (M->p0 >= 0) {
            j = i < 3 ? FREE[i] : FREE[2] + (uint32_t)(i - 2) * 16384u;
            in = osc_sine((((uint32_t)(i ? at : at0) * j) << 9) + (i & 1 ? 0u : 0x40000000u)) >> 1;
        }
        d = (M->d0 + (f * (i ? M->d2 : M->d1) >> 10) + (((f >> 5) * (f >> 5)) >> 10) * M->sq) / 16 + md_vary(&s->nz, 2);
        d = md_q(clamp(d, 1, 280), q, 15);
        g = md_q(base * (k == ML_KALIM || k >= ML_TUBUL ? 60 : 38), fx_exp2(M->g[i] + (i ? M->tilt[i < 5 ? i - 1 : 3] * (note - 72) / 12 : 0) + (i ? (fx_p(p[P_E4]) - 64) * 6 : 0) + md_vary(&s->nz, 16)), 15);
        g = clamp((int32_t)((int64_t)g * M->r[i] >> 12), 1, 1 << 20);
        if (M->p0 < 0 && k >= ML_TUBUL) {                                           /* round: every mode twice, in its two directions */
            j = (uint32_t)(x >> 11) + (uint32_t)i * 9001u;
            mallet_mode(s, gs, (uint32_t)x, d, in, g >> 1);
            mallet_mode(s, gs, (uint32_t)x + j, d + 1, in * 7 >> 3, g >> 1);
        } else if (!i && M->p0 >= 0) {                                              /* the tube: more of the first mode, once it has filled */
            int32_t w = fx_p(p[P_E5]);
            g += (g * w >> 6) * M->tube / 128;
            mallet_mode(s, gs, (uint32_t)x, d, in, g);
            if (w)                                                                  /* a bar alone hardly sounds down there: until the tube has filled, that much is missing */
                mallet_mode(s, gs, (uint32_t)x, d + M->late + (f >> 2), in, -(g * (w < 64 ? w : 64) >> 6) * M->dip / 128);
        } else
            mallet_mode(s, gs, (uint32_t)x, d, in, g);
    }
    for (i = 0; i < (int32_t)s->nm; i++)
        top = gs[i] > top ? gs[i] : top;
    top = (top >> 7) + 1;
    ((mallet_t *)eng_ram(t))->sc[nw_ix(t, v)] = top;
    i = clamp(note - 36, 0, 71);
    s->low2 = fx_exp2(M->lev[i / 12] * 8 + (M->lev[i / 12 + 1] - M->lev[i / 12]) * (i % 12) * 8 / 12 + ((int32_t)v->vel - 112) * 3 + 256);      /* and a soft blow softer */
    for (i = 0; i < (int32_t)s->nm; i++)
        s->m[i].g = (int16_t)(gs[i] * 128 / top);
    q = (int32_t)v->vel - 112;
    md_hit(s, md_q(6390000, fx_exp2(q * 256 / 50 + md_vary(&s->nz, 6)), 15));
}
/* UNISON (voice.c unison_spread): struck in step the voices would stack; so each a little later, up to 11 ms */
static __attribute__((unused)) void mallet_spread(track_t *t, voice_t *v, uint32_t r) { ((mallet_t *)eng_ram(t))->v[nw_ix(t, v)].wait = (uint8_t)(r >> 28); }
static void mallet_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    mallet_t *a = eng_ram(t);
    md_voice *s = &a->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    const ml_t *M = &ML[clamp(p[P_E0], 0, ML_NUM - 1)];
    int32_t y[CTL], tr, g, x;
    uint32_t i;
    if (!s->inc && s->wait) {
        s->wait--;
        return;
    }
    if (!s->inc)
        mallet_strike(t, v, s, m->inc ? m->inc : 1u, m->shape);
    for (i = 0; i < n; i++)
        y[i] = 0;
    md_run(s, y, n, md_bend(s, m->inc));
    g = a->sc[nw_ix(t, v)];
    for (i = 0; i < n; i++)
        y[i] = md_q(y[i], g, 7);
    if (s->blk < 60u) {                                                             /* the mallet's head on the bar, and what holds the bar */
        int32_t hp = clamp((int32_t)(m->inc >> 14), 60, 12000);                      /* next to nothing of it below the note */
        g = fx_mul(fx_exp2(nw_fall(s->blk, M->gone)), M->click * (40 + v->vel)) >> 1;
        for (i = 0; i < n; i++)
            x = fx_lp(&s->z[0], nw_white(&s->nz), M->dull * 128), y[i] += fx_mul(x - fx_lp(&s->z[1], x, hp), g) * 2048;
    }
    tr = fx_mul(32767 - fx_mul((osc_sine(a->lfo) + 32768) >> 1, fx_p(p[P_E6]) * 200), s->low2);      /* the discs that turn in the tubes */
    for (i = 0; i < n; i++) {
        x = y[i] >> 11;
        y[i] = fx_mul(x, tr);
    }
    s->blk++;
    md_out(out, y, n, m);
}
static const preset_t MALLET_PRESETS[] = {
    /* {MODEL, MALET, DECAY, POS, TONE, TUBE, MOTOR, RATE}, {A D S R} */
    {"MARIMBA", {ML_MARIM, 64, 64, 64, 64, 64, 0, 60}, {0, 127, 127, 112}, 0, 0, FX(0, 0, 0, 30)},
    {"XYLOPHONE", {ML_XYLO, 64, 64, 64, 64, 64, 0, 60}, {0, 127, 127, 112}, 0, 0, FX(0, 0, 0, 30)},
    {"VIBRAPHONE", {ML_VIBES, 64, 64, 64, 64, 64, 70, 74}, {0, 127, 127, 84}, 0, 0, FX(0, 0, 0, 28)},
    {"SOFT VIBES", {ML_VIBES, 30, 74, 58, 50, 80, 0, 60}, {0, 127, 127, 92}, 0, 0, FX(0, 0, 14, 44)},
    {"GLOCKENSPIEL", {ML_GLOCK, 56, 64, 64, 64, 0, 0, 60}, {0, 127, 127, 118}, 0, 0, FX(0, 0, 0, 34), XP(P_TRANS + 1, 12, XP_KEY(MT_AMP, 50))},
    {"CELESTA", {ML_CELST, 64, 64, 64, 64, 50, 0, 60}, {0, 127, 127, 90}, 0, 0, FX(0, 0, 0, 30), XP(P_TRANS + 1, 12)},
    {"KALIMBA", {ML_KALIM, 64, 64, 64, 64, 0, 0, 60}, {0, 127, 127, 108}, 0, 0, FX(0, 0, 10, 30)},
    {"MUSIC BOX", {ML_MBOX, 64, 64, 64, 64, 0, 0, 60}, {0, 127, 127, 118}, 0, 0, FX(0, 0, 0, 36), XP(P_TRANS + 1, 12)},
    {"TUBULAR BELL", {ML_TUBUL, 64, 64, 64, 64, 0, 0, 60}, {0, 127, 127, 120}, 0, 0, FX(0, 0, 0, 50)},
    {"CHURCH BELL", {ML_BELL, 64, 64, 64, 64, 0, 0, 60}, {0, 127, 127, 124}, 0, 0, FX(0, 0, 0, 56), XP(P_TRANS + 1, -12)},
};
#define MALLET_MORE MODF_TWO_CORES, 0, mallet_spread, 0
static const engine_t ENG_MALLET = {
    "MALLET", {"BAR", "TUBE"},
    {{"MODEL", F_ENUM, 0, ML_NUM - 1, 0, N_MALLET, 0}, {"MALET", F_PCT, 0, 127, 64, 0, 0}, {"DECAY", F_PCT, 0, 127, 64, 0, 0}, {"POS", F_PCT, 0, 127, 64, 0, 0},
     {"TONE", F_PCT, 0, 127, 64, 0, 0}, {"TUBE", F_PCT, 0, 127, 64, 0, 0}, {"MOTOR", F_PCT, 0, 127, 0, 0, 0}, {"RATE", F_LFOHZ, 0, 127, 70, 0, 0}},
    MALLET_PRESETS, NELEM(MALLET_PRESETS), -1, mallet_note_on, mallet_render, 0xFD0A, {P_E1, P_E2, P_E4, P_E6}, 0, 0, 0, mallet_block,
};
