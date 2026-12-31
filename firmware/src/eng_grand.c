/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* GRAND: a piano, simulated (eng_modal.c): a felt hammer strikes two stiff strings a hair apart, tied at the bridge; what reaches the
 * bridge moves the soundboard, and the blow itself knocks on the case. Masses, felt and strike points: measurements in the literature
 * (Chaigne and Askenfelt, 1994); the strings' stiffness, how fast each partial dies and how the board weighs them: set to recordings of
 * a concert grand (Salamander Grand Piano, Alexander Holm, CC BY 3.0; none of them is in here).
 * EDIT 1  PIANO  HAMMR  DECAY  KNOCK      EDIT 2  TONE  DETUN  STIFF  LOW */
#include "eng_modal.c"
enum { GP_GRAND, GP_UPRT, GP_FELT, GP_HONKY, GP_STAGE };
static const char *const N_GPIANO[] = {"GRAND", "UPRT", "FELT", "HONKY", "STAGE"};
typedef struct { md_voice v[NVOICE]; } grand_t;
/* what the curves below leave, against the recordings: laws along the keyboard, not keys: each a smooth curve of the note (Chebyshev, four
 * numbers), so they hold for the keys between the recorded ones too. LEV, DEC, VEL (how a harder blow changes it): by partial, 1 2 3 4 6 8 12
 * .. 96; STAY, SLOW: 1 2 3 4 6 8. 1/32 octave of level or rate */
enum { GK_LEV, GK_DEC = 13, GK_STAY = 26, GK_SLOW = 32, GK_VEL = 38, GK_KNOCK = 51, GK_WOOD = 59, GK_AIR, GK_KVEL, GK_NVEL, GK_CRACK, GK_CGONE, GK_CVEL, GK_N };
static const int8_t GP_LAW[GK_N][4] = {
#include "eng_grand_keys.h"
};
static __attribute__((noinline)) void gp_row(int8_t *w, int32_t note)
{
    int32_t x = (note * 2 - 129) * 4096 / 87, x2 = (x * x >> 11) - 4096, x3 = (x * x2 >> 11) - x;         /* Q12: T1, T2, T3 */
    uint32_t i;
    for (i = 0; i < GK_N; i++) {
        const int8_t *c = GP_LAW[i];
        w[i] = (int8_t)clamp((c[0] * 4096 + c[1] * x + c[2] * x2 + c[3] * x3 + 2048) >> 12, -127, 127);
    }
}
/* the curve w at point i (f: 1/256 on the way to the next), log2, Q8 */
static inline int32_t gp_pt(const int8_t *w, int32_t i, int32_t f) { return (w[i] * 256 + (w[i + 1] - w[i]) * f) >> 5; }
static __attribute__((noinline)) int32_t gp_at(const int16_t *t, int32_t note) { return md_at(t, 8, note, 21, 12); }   /* an octave a point */
static void grand_note_on(track_t *t, voice_t *v)
{
    md_voice *a = ((grand_t *)eng_ram(t))->v, *s = &a[nw_ix(t, v)];
    uint32_t nz = nw_seed(s->nz, t, v);
    s->wait = md_queue(t, a, s, t->p[P_E0] == GP_FELT ? 5u : 4u);                   /* (the soft hammer stays on the string longer) */
    s->nm = s->nb = s->hit = 0, s->blk = 0, s->nz = nz, s->inc = 0;
    s->z[0] = s->z[1] = s->z[2] = s->z[3] = s->low2 = 0;
}
static void grand_strike(track_t *t, voice_t *v, md_voice *s, uint32_t inc, int32_t shape)
{
    /* by note, from 21 on, 12 (or 15, 12 ..) apart: A0 A1 A2 A3 A4 A5 A6 A7 C8 */
    static const int16_t STIFF[8] = {-3070, -3450, -3450, -3130, -2745, -2325, -1910, -1540};    /* log2 B, Q8 */
    static const int16_t FAST[8] = {35, 40, 51, 138, 234, 486, 814, 973}, SLOW[8] = {18, 11, 21, 39, 39, 79, 96, 223};    /* dB a second */
    static const int16_t LOUD[8] = {-540, -566, -563, -189, -167, 197, 354, 1165};                                /* log2, Q8 */
    static const int16_t KNOCK[8] = {-1536, -1051, -1834, -1240, -2116, -1346, -1833, -1515};      /* the case, the same */
    static const int16_t FELT[8] = {-1937, -1896, -1865, -1392, -901, -735, -532, 233};      /* how hard the hammers are, log2, Q8 */
    /* what the soundboard makes of it, by half octaves from 40 Hz, log2, Q8 */
    static const int16_t BOARD[18] = {-695, -529, 373, 358, 103, 15, 70, 116, 160, 29, 104, 31, -120, -54, -762, -919, -1467, -1360};
    static const uint8_t KN_F[8] = {12, 17, 23, 41, 58, 83, 118, 170};              /* the case: its modes, 4 Hz */
    static const int16_t KN_D[8] = {37, 95, 91, 131, 177, 199, 261, 339}, KN_G[8] = {52, 35, 237, 272, 169, 152, 89, 42};
    static const int16_t GROWS[8] = {812, 924, 818, 844, 855, 905, 847, 962};                 /* how the felt stiffens, the exponent, Q8 */
    static const int16_t HEAVY[8] = {-918, -581, -215, 74, 324, 569, 785, 1066};                /* the hammer against half the string, log2, Q8 */
    static const int16_t WHERE[8] = {3950, 4217, 4025, 4151, 3683, 2889, 1999, 1184};         /* where it strikes: 1/8 of the string, less on top, Q15 */
    static const int16_t TOPS[8] = {142, 47, 45, 11, 179, 305, 241, 227};                      /* how the top dies: (f / 4 kHz)^2, dB a second */
    static const int16_t TILT[8] = {345, -54, 100, -264, 239, -304, -535, -456};               /* above 2 kHz each part of the strings has its own slope, Q8 */
    static const int16_t STAYS[8] = {691, 527, 721, 648, 588, 441, 294, 126};                    /* how much of it is in the slow one of the two strings' ways to swing, Q11 */
    static const int16_t TOUCH[5] = {-748, -313, -79, 84, 184};                         /* the hammer's speed, 28 steps of the key apart from 16 on, log2, Q8 */
    const int16_t *p = t->p;
    int32_t k = clamp(p[P_E0], 0, 4), note = clamp(v->note, 21, 108), b, at, dec, slow, gain, q, i, step = 1, det, brd;
    uint32_t h, r = v->note * 2654435761u;
    int32_t vel = clamp(v->vel, 16, 127), vx = (vel - 84) * 6, lh, pt, stay = gp_at(STAYS, note), top = gp_at(TOPS, note), tilt = gp_at(TILT, note);                  /* (-1.6 .. 1, Q8) */
    int8_t w_[GK_N];
    gp_row(w_, note);
    if (k == GP_STAGE)                                                              /* (no board: none of this) */
        for (i = 0; i < GK_N; i++)
            w_[i] = 0;
    s->nm = s->nb = 0, s->inc = inc, s->low = 20000;
    /* the hammer: how hard its felt (log2 of the force at 1 mm), how that grows, how heavy against half the string */
    s->c = gp_at(FELT, note) + (fx_p(p[P_E1]) - 64) * -10 + ((shape - (64 << 8)) >> 6);
    s->c += md_vary(&s->nz, 8) + MD_KEY(note, 0, 12);                              /* (no blow is quite like the last, no felt like its neighbour's) */
    s->c += k == GP_FELT ? -900 : k == GP_HONKY ? 500 : k == GP_STAGE ? 300 : k == GP_UPRT ? -80 : 0;
    s->p = gp_at(GROWS, note);
    q = gp_at(HEAVY, note) - (k == GP_STAGE ? 250 : k == GP_HONKY ? 200 : 0);     /* (hard hammers bounced: light ones leave at once) */
    s->mu = fx_exp2(q) >> 3;
    at = gp_at(WHERE, note);
    at += md_vary(&s->nz, 24);
    b = fx_exp2(gp_at(STIFF, note) + 12 * 256 + (k == GP_UPRT ? 330 : k == GP_STAGE ? 400 : 0) + (fx_p(p[P_E6]) - 40) * 8);    /* B, Q27 */
    dec = gp_at(FAST, note), slow = gp_at(SLOW, note);
    gain = gp_at(LOUD, note);
    gain = fx_exp2(gain) >> 5;                                                      /* Q10 */
    gain = gain * 127 / vel;                                     /* (the voice's level follows the key again) */
    /* the case and the keybed: only the blow moves them */
    q = fx_exp2(gp_at(KNOCK, note) + 5 * 256) / vel * 127;          /* Q20 */
    q = md_q(q, 125 + md_vary(&s->nz, 24), 2) / (s->mu + 1024);
    for (i = 0; i < 8; i++)
        md_add(s, (uint32_t)KN_F[i] * 4u * 97392u + (r >> 14), KN_D[i], q,
               md_q((int32_t)KN_G[i] * fx_p(p[P_E3]) >> 4, fx_exp2(w_[GK_KNOCK + i] * 8 + (w_[GK_KVEL] * vx >> 5)), 15));
    s->nb = s->nm;
    s->w3 = (int16_t)(-1500 + w_[GK_CRACK] * 16 + (w_[GK_CVEL] * vx >> 5)), s->w4 = (int16_t)clamp(24 + (w_[GK_CGONE] >> 2), 4, 60);
    s->z4 = s->z5 = 0;
    s->w1 = (int16_t)(w_[GK_WOOD] * 8 + (w_[GK_NVEL] * vx >> 5)), s->w2 = (int16_t)(w_[GK_AIR] * 8 + (w_[GK_NVEL] * vx >> 5));
    q = fx_exp2((80 - fx_p(p[P_E2])) * 10 + (k == GP_FELT ? 120 : k == GP_UPRT ? 80 : k == GP_STAGE ? -60 : 0) + md_vary(&s->nz, 12));
    det = p[P_E5] * 9 + 16 + (k == GP_HONKY ? 2600 : 0);                            /* the second string, 1/256 cent */
    for (h = 1; s->nm < MD_N && h < 110u; h += (uint32_t)step) {
        uint32_t w = md_sqrt((1u << 28) + (uint32_t)(((uint64_t)(uint32_t)b * h * h) << 1)), i1;    /* Q14 */
        int32_t f, in, g, d, l;
        uint64_t x = ((uint64_t)inc * h * w) >> 14;
        if (x > 0x4A000000u)
            break;
        i1 = (uint32_t)x;
        f = (int32_t)(((uint64_t)i1 * 44100u) >> 32);
        in = osc_sine((uint32_t)at * h << 16) >> 1;
        l = fx_log2((uint32_t)f);
        brd = k == GP_STAGE ? (l > 2957 ? (l - 2957) * -2 : 0) : md_at(BOARD, 18, l, 1362, 128);
        if (k == GP_UPRT || k == GP_HONKY)
            brd += f < 200 ? (l - 1957) : 0;
        i = note < 40 ? 2189 - (40 - note) * 12 : 2189;                             /* the long strings' bridge gives less of the top */
        if (note < 60 && l > i)
            brd -= (l - i) * (60 - note) * 3 >> 7;
        brd += (l - 2304) * (fx_p(p[P_E4]) - 64) >> 6;
        brd += l > 2816 ? (l - 2816) * tilt >> 8 : 0;
        lh = fx_log2(h), lh = lh < 256 ? lh : lh * 2 - 256;                          /* the points: 1, 2, then half an octave apart */
        lh = lh > 3072 ? 3072 : lh, pt = lh >= 3072 ? 11 : lh >> 8, lh -= pt << 8;
        brd += gp_pt(w_ + GK_LEV, pt, lh) + (gp_pt(w_ + GK_VEL, pt, lh) * vx >> 8);
        g = md_q(md_q(fx_exp2(clamp(brd, -2800, 1200)), gain, 10), (int32_t)h * 320, 15);
        if (step > 1)
            g = g * (step * 19 + 53) >> 6;
        g = h & 1u ? g : -g;
        d = (dec >> 3) + (int32_t)((int64_t)f * 67 >> 16) + (int32_t)(((int64_t)f * f * top) >> 28);
        d = md_q(md_q(d, q, 15), fx_exp2(gp_pt(w_ + GK_DEC, pt, lh)), 15);
        if (h <= 10u) {                                                              /* two strings: together they die fast, against each other slowly */
            int32_t c = det * ((r >> (h * 3u) & 7u) + 5) / 8;
            int32_t j = pt > 4 ? 4 : pt, e = pt > 4 ? 256 : lh;
            int32_t st = clamp(md_q(stay, fx_exp2(gp_pt(w_ + GK_STAY, j, e)), 15), 8, 4000), sl = fx_exp2(gp_pt(w_ + GK_SLOW, j, e));
            g += md_q(g, md_vary(&s->nz, 1100), 15);
            md_add(s, i1, d, in * 7 >> 3, g - (int32_t)((int64_t)g * st >> 12));
            md_add(s, i1 + (uint32_t)(((uint64_t)i1 * ((uint32_t)c * 9695u)) >> 32), md_q(md_q((slow >> 3) + (int32_t)(((int64_t)f * f * 95) >> 27), q, 15), sl, 15), in * 31 >> 6, (int32_t)((int64_t)g * (k == GP_HONKY ? 1638 : st) >> 11));
        } else
            md_add(s, i1, d, in, g);
        step = h < 14u ? 1 : h < 30u ? 2 : 4;
    }
    q = (int32_t)v->vel - 112 - (k == GP_FELT ? 20 : 0);
    md_hit(s, md_q(6390000, fx_exp2(md_at(TOUCH, 5, clamp(q + 112, 16, 128), 16, 28) + md_vary(&s->nz, 6)), 15));                            /* 4.2 m/s at 112 */
}
static void grand_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    md_voice *s = &((grand_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    /* the soundboard: it answers at every frequency at once, so it is noise that dies away, the low half (to 300 Hz) and the rest. Levels
     * by note as in the recordings, log2, Q8 */
    static const int16_t WOOD[8] = {-843, -789, -680, -632, -912, -498, -900, -1453}, AIR[8] = {-2035, -2226, -2380, -2320, -2474, -850, -946, -627};
    int32_t y[CTL], g1, g2, x, lo, note = clamp(v->note, 21, 108);
    uint32_t i;
    if (!s->inc && s->wait) {
        s->wait--;
        return;
    }
    if (!s->inc)
        grand_strike(t, v, s, m->inc ? m->inc : 1u, m->shape);
    for (i = 0; i < n; i++)
        y[i] = 0;
    md_run(s, y, n, md_bend(s, m->inc));
    lo = (fx_p(p[P_E7]) - 40) * 260;
    if (v->stage == 3u && !s->wait) {                                               /* the felt falls back on the strings; the board rings on */
        s->wait = 1;                                                                /* (struck long ago: free to say so) */
        if (note < 90)
            for (i = 0; i < s->nm; i++)
                s->m[i].d += (note * 3 - 3) * 11211;                                                 /* dB a second; the top strings have none */
    }
    if (s->blk < 90u && p[P_E0] != GP_STAGE) {                                                             /* the blow itself: a crack in the board, over in a moment */
        g1 = fx_mul(fx_exp2(s->w3 + nw_fall(s->blk, (uint32_t)s->w4)), fx_p(p[P_E3]) * 819);
        for (i = 0; i < n; i++) {
            x = fx_lp(&s->z4, nw_white(&s->nz), 16000);
            y[i] += fx_mul(x - fx_lp(&s->z5, x, 3600), g1) * 2048;
        }
    }
    if (s->blk < 1200u) {
        int32_t k = fx_p(p[P_E3]) * 819, f = nw_fall(s->blk, 1165u);                  /* 40: as the recorded one */
        g1 = fx_mul(fx_exp2(gp_at(WOOD, note) + f + s->w1), k);
        g2 = fx_mul(fx_exp2(gp_at(AIR, note) + f + (f >> 2) + s->w2), k);
        for (i = 0; i < n; i += 2u) {                                               /* (every other sample: nothing in it is above 2 kHz) */
            int32_t w = nw_white(&s->nz);
            x = (fx_mul(fx_lp(&s->z[3], fx_lp(&s->z[1], w, 3880), 3880), g1) + fx_mul(fx_lp(&s->z[2], fx_lp(&s->low2, w, 8709), 8709), g2)) * 2048;
            y[i] += x, y[i + 1u] += x;
        }
    }
    for (i = 0; i < n; i++) {
        x = y[i] >> 11;
        y[i] = x + fx_mul(fx_lp(&s->z[0], x, 900), lo);
    }
    s->blk++;
    md_out(out, y, n, m);
}
static const preset_t GRAND_PRESETS[] = {
    /* {PIANO, HAMMR, DECAY, KNOCK, TONE, DETUN, STIFF, LOW}, {A D S R} */
    {"GRAND PIANO", {GP_GRAND, 64, 80, 40, 64, 10, 40, 40}, {0, 127, 127, 92}, 0, 0, FX(0, 0, 0, 28)},
    {"BRIGHT GRAND", {GP_GRAND, 66, 80, 50, 84, 8, 44, 20}, {0, 127, 127, 90}, 0, 0, FX(0, 0, 0, 26)},
    {"CHURCH PIANO", {GP_GRAND, 64, 100, 24, 54, 14, 36, 50}, {0, 127, 127, 102}, 0, 0, FX(0, 10, 26, 64)},
    {"FELT PIANO", {GP_FELT, 90, 76, 70, 50, 14, 30, 60}, {2, 127, 127, 94}, 0, 0, FX(0, 0, 0, 44), XP(XP_KEY(MT_AMP, 50))},
    {"UPRIGHT", {GP_UPRT, 66, 60, 60, 64, 30, 60, 30}, {0, 127, 127, 88}, 0, 0, FX(0, 0, 0, 22)},
    {"HONKY TONK", {GP_HONKY, 62, 60, 60, 76, 64, 60, 10}, {0, 127, 127, 88}, 0, 0, FX(0, 0, 0, 22)},
    {"STAGE 80", {GP_STAGE, 58, 70, 10, 74, 14, 70, 30}, {0, 127, 127, 84}, 0, 0, FX(0, 46, 0, 24)},
    {"HOUSE PIANO", {GP_STAGE, 58, 50, 12, 94, 8, 40, 40}, {0, 100, 90, 72}, 0, 0, FX(0, 0, 14, 26)},
};
#define GRAND_MORE MODF_TWO_CORES, 0, 0, 0
static const engine_t ENG_GRAND = {
    "GRAND", {"STRINGS", "BODY"},
    {{"PIANO", F_ENUM, 0, 4, 0, N_GPIANO, 0}, {"HAMMR", F_PCT, 0, 127, 64, 0, 0}, {"DECAY", F_PCT, 0, 127, 80, 0, 0}, {"KNOCK", F_PCT, 0, 127, 40, 0, 0},
     {"TONE", F_PCT, 0, 127, 64, 0, 0}, {"DETUN", F_PCT, 0, 127, 10, 0, 0}, {"STIFF", F_PCT, 0, 127, 40, 0, 0}, {"LOW", F_PCT, 0, 127, 40, 0, 0}},
    GRAND_PRESETS, NELEM(GRAND_PRESETS), -1, grand_note_on, grand_render, 0xFFFF, {P_E4, P_E2, P_E1, P_E3}, 0, 0, 0, 0,
};
