/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* CLAVI: single strings, simulated (eng_modal.c). The clavinet: a rubber tip throws the string's end against an anvil and holds it there,
 * and the pulse runs past two magnetic pickups, which hear how fast the string moves where they are; the two can be wired against each
 * other. The harpsichord: a quill pulls the string aside and lets go; the bridge hears it. Its stiffness, decay and board: set to
 * recordings (Clavecin, S. Christian Collins). Guitars: a finger or a pick instead of the quill, and the body's own two notes, or a
 * pickup; set to recordings too (Emilyguitar, Shinyguitar
 * and Growlybass by Karoryfer, FreePats' Spanish classical guitar, all CC0). None of them is in here. Then a filter that opens with the key (AUTO: a wah for free).
 * EDIT 1  MODEL  DECAY  MUTE  CLICK      EDIT 2  CUT  RES  AUTO  TWANG */
#include "eng_modal.c"
enum { CV_NECK, CV_BRIDG, CV_BOTH, CV_HARP8, CV_HARP4, CV_NYLON, CV_STEEL, CV_EGTR, CV_EBASS };
static const char *const N_CMODEL[] = {"NECK", "BRIDG", "BOTH", "HARPS", "HARP2", "NYLON", "STEEL", "CLEAN", "BASS"};
typedef struct { md_voice v[NVOICE]; } clavi_t;
/* what is plucked, each set to its recordings */
typedef struct {
    int16_t stiff[7];                /* log2 B, Q8, by note, from 24 on, 12 apart */
    int16_t dies[7];                 /* dB a second, Q3, by note, from 24 on, 12 apart */
    int16_t board[16];               /* what the wood makes of it, by half octaves from 64 Hz, log2, Q8 */
    uint16_t at, over;               /* where it is plucked, and the pickup (the electric ones), Q16 of the string */
    int16_t soft, up;                /* how wide or soft the finger or the quill is, Q3, and how that grows up the keys */
    int16_t d2, d1, dh;              /* the higher parts die sooner: by f squared, by f, by their number up to 12 */
    int16_t knock, dull, gone;       /* the noise of it: how much, its low pass, how fast it is over */
    int16_t lev;                     /* as loud as the others, log2, Q8 */
    int16_t two, slow;               /* the string swings in two planes, one dies later: its share, Q8, and its rate to the other's, Q8 */
    int16_t thud, tdull, tgone;      /* the body answers the pluck: how much, its low pass, how fast it is over */
} cv_t;
static const cv_t CV[5] = {
    {{-4002, -3855, -3808, -3682, -3524, -3029, -2700}, {40, 53, 100, 162, 229, 251, 336}, {-1310, -542, -989, -605, -565, -629, -898, -803, -965, -923, -762, -595, -456, 47, 364, 1707}, 10698, 8200, 1024, 40, 156, 0, 0, 129, 6932, 111, 490, 144, 159, 223, 1278, 900},      /* the harpsichord */
    {{-3000, -3101, -3251, -3491, -3266, -3334, -3200}, {32, 29, 56, 94, 115, 204, 192}, {-710, -20, 340, 540, 451, 554, 419, 10, -21, -257, -56, -46, 248, 400, -453, -791}, 14280, 8200, 1117, -19, 0, 191, 0, 449, 6726, 130, -64, 97, 194, 246, 7776, 457},      /* the nylon guitar */
    {{-3000, -3056, -3284, -3350, -3403, -3257, -3200}, {32, 9, 63, 51, 209, 128, 192}, {-1905, -1731, -1040, -424, -400, -948, -4, -543, -294, -540, 160, 5, 20, 528, 746, 1006}, 9785, 8200, 1453, -241, 0, 0, 73, 138, 9537, 148, 234, 118, 124, 450, 296, 20},      /* the steel one */
    {{-3000, -3009, -3162, -3444, -3400, -3263, -3200}, {32, 2, 105, 2, 37, 90, 192}, {-446, 308, 450, 387, 759, 540, 493, 448, 489, 198, 242, 480, 440, 608, 348, 338}, 14529, 7267, 1370, -4, 356, 387, 41, 461, 2381, 90, -64, 91, 109, 18, 1503, 118},      /* the electric one */
    {{-3400, -3400, -3450, -3400, -3300, -3200, -3100}, {15, 87, 59, 40, 88, 144, 224}, {-417, -156, 105, 207, 309, 80, -148, 29, 206, 165, 124, 370, 616, 321, 27, 27}, 15048, 10329, 114, -1, 0, 201, 2, 382, 1672, 43, 43, 0, 64, 0, 1500, 120},      /* the bass and its amplifier */
};
static void clavi_note_on(track_t *t, voice_t *v)
{
    md_voice *a = ((clavi_t *)eng_ram(t))->v, *s = &a[nw_ix(t, v)];
    uint32_t nz = nw_seed(s->nz, t, v);
    s->wait = md_queue(t, a, s, 3);
    s->nm = s->nb = s->hit = 0, s->blk = 0, s->nz = nz, s->inc = 0;
    s->z[0] = s->z[1] = s->z[2] = s->z[3] = s->low2 = 0;
}
/* sin(pi h x), x Q16 of the string, Q15 */
static int32_t clavi_at(uint32_t h, uint32_t x) { return osc_sine(h * x << 15); }
static void clavi_strike(track_t *t, voice_t *v, md_voice *s, uint32_t inc, int32_t shape)
{
    /* the clavinet, the harpsichord, guitars, the bass; by note, from 24 on, 12 apart */
    static const int16_t STIFF[7] = {-3530, -3450, -3270, -3000, -2760, -2560, -2400};       /* the clavinet, log2 B, Q8 */
    static const int16_t DIES[7] = {48, 64, 88, 120, 176, 272, 400};               /* the clavinet, dB a second, Q3 */
    static const int16_t LOUD[7] = {0, 70, 130, 210, 300, 410, 510};               /* log2, Q8 */
    const int16_t *p = t->p;
    int32_t k = clamp(p[P_E0], 0, 8), harp = k >= CV_HARP8, note = clamp(v->note, 24, 96), b, gain, dec, mu, q, soft, pos, step = 1, oct;
    uint32_t h, n;
    const cv_t *C = &CV[k <= CV_HARP4 ? 0 : k - CV_HARP4];
    s->nm = 0, s->inc = inc, s->low = 20000;
    b = fx_exp2(md_at(harp ? C->stiff : STIFF, 7, note, 24, 12) + 12 * 256);                    /* Q27 */
    dec = md_at(harp ? C->dies : DIES, 7, note, 24, 12);
    gain = fx_exp2(harp ? 0 : md_at(LOUD, 7, note, 24, 12)) << 9;                        /* 1 is 2^15 */
    q = fx_exp2((70 - fx_p(p[P_E1])) * 9);
    mu = fx_p(p[P_E2]) * fx_p(p[P_E2]) >> 7;                   /* the slider with the foam */
    /* how long the tip takes to stop, or how wide the quill is: 1/16 octave of loss at 1 kHz, growing with f squared */
    soft = harp ? C->soft * (k >= CV_NYLON ? 255 - v->vel : 128) >> 7 : clamp(20 + ((127 - v->vel) * 3 >> 3) - (shape >> 9), 4, 120);
    soft = soft * fx_exp2((70 - fx_p(p[P_E7])) * 6 + (harp ? (note - 60) * C->up / 8 : 0) + md_vary(&s->nz, 44)) >> 15;
    pos = md_vary(&s->nz, 260) + MD_KEY(note, 0, 100);                              /* (no finger, no quill finds quite the same place) */
    gain = md_q(gain, 32768 + md_vary(&s->nz, 1500), 15);
    if (harp)
        gain = md_q(gain, fx_exp2(C->lev - (k == CV_STEEL ? clamp(note - 66, 0, 30) * 22 : 0)), 15);   /* (up there its box would ring far too loud) */
    for (oct = 0; oct < (k == CV_HARP4 ? 2 : 1); oct++) {
        step = 1, n = oct ? 48u : k == CV_HARP4 ? 28u : 48u;
        for (h = 1; s->nm < n && h < 140u; h += (uint32_t)step) {
            uint32_t w = md_sqrt((1u << 28) + (uint32_t)(((uint64_t)(uint32_t)b * h * h) << 1));                /* Q14 */
            uint64_t x = ((uint64_t)inc * (h << oct) * w) >> 14;
            int32_t f, a, l, d;
            if (x > 0x4A000000u)
                break;
            f = (int32_t)((x * 44100u) >> 32);
            if (harp) {                                                             /* pulled aside at 1/8 of the string; 1/n at the bridge */
                a = clavi_at(h, (uint32_t)((oct ? 9400 : C->at) + pos));
                if (k >= CV_EGTR)                                                   /* and over one pickup */
                    a = md_q(a, clavi_at(h, C->over), 14);
                a /= (int32_t)h;
                l = md_at(C->board, 16, fx_log2((uint32_t)f), 1536, 128);
            } else {                                                                /* how fast the string moves over the pickups */
                a = k == CV_NECK ? clavi_at(h, 13900u) : k == CV_BRIDG ? clavi_at(h, 4300u) * 5 / 4 : clavi_at(h, 13900u) - clavi_at(h, 4300u);
                a >>= 3, l = 0;
            }
            l -= (int32_t)(((int64_t)f * f >> 10) * soft >> (harp ? 16 : 13));
            a = md_q(md_q(a, fx_exp2(clamp(l, -3000, 700)), 15), gain, oct ? 16 : 15);
            if (step > 1)
                a = a / 64 * (step == 2 ? 91 : step == 3 ? 111 : 128);
            d = dec >> 3;
            if (harp)
                d += (int32_t)(((int64_t)f * f >> 12) * C->d2 >> 16) + (int32_t)((int64_t)f * C->d1 >> 14) + ((h < 12u ? (int32_t)h : 12) * C->dh >> 4);
            else
                d += (int32_t)(((int64_t)f * f) >> 17);
            d = md_q(d, q, 15) + mu + (int32_t)((int64_t)mu * f >> 10);
            if (harp && C->two && h <= 8u) {                                        /* its two planes, a hair apart */
                int32_t a2 = md_q(a, C->two, 8);
                md_ring(s, (uint32_t)x, d, a - a2, 0);
                md_ring(s, (uint32_t)x + (uint32_t)(x >> 12), (d * C->slow >> 8) + 1, a2, 0);
            } else if (harp)
                md_ring(s, (uint32_t)x, d, a, 0);
            else
                md_ring(s, (uint32_t)x, d, 0, a);
            step = h < 16u ? 1 : h < 28u ? 2 : h < 43u ? 3 : 4;
        }
    }
}
/* UNISON (voice.c unison_spread): struck in step the voices would stack; so each a little later, up to 11 ms */
static __attribute__((unused)) void clavi_spread(track_t *t, voice_t *v, uint32_t r) { ((clavi_t *)eng_ram(t))->v[nw_ix(t, v)].wait = (uint8_t)(r >> 28); }
static void clavi_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    md_voice *s = &((clavi_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    int32_t y[CTL], g0, harp = p[P_E0] >= CV_HARP8, cut, lp, bp, x;
    const cv_t *C = &CV[clamp(p[P_E0] - CV_HARP4, 0, 4)];
    uint32_t i;
    fx_z2_t z;
    fx_svf_t f;
    if (s->wait) {
        s->wait--;
        return;
    }
    if (!s->inc)
        clavi_strike(t, v, s, m->inc ? m->inc : 1u, m->shape);
    for (i = 0; i < n; i++)
        y[i] = 0;
    md_run(s, y, n, md_bend(s, m->inc));
    for (i = 0; i < n; i++)
        y[i] >>= 11;
    if (s->blk < 90u && p[P_E3]) {                                                  /* the tip on its anvil; the jack in its rail, in the box */
        g0 = fx_mul(fx_exp2(nw_fall(s->blk, harp ? (uint32_t)C->gone : 24u)), fx_p(p[P_E3]) * (harp ? C->knock : 90));
        for (i = 0; i < n; i++) {
            x = nw_white(&s->nz);
            lp = fx_lp(&s->z[2], x, harp ? C->dull : 9000);
            y[i] += fx_mul(harp ? lp : x - lp, g0);
        }
    }
    if (harp && C->thud && s->blk < 700u && p[P_E3]) {                              /* the body, after the pluck */
        g0 = fx_mul(fx_exp2(nw_fall(s->blk, (uint32_t)C->tgone)), fx_p(p[P_E3]) * C->thud);
        for (i = 0; i < n; i++)
            y[i] += fx_mul(fx_lp(&s->z[3], fx_lp(&s->low2, nw_white(&s->nz), C->tdull), C->tdull), g0);
    }
    cut = (fx_p(p[P_E4]) << 8) + m->cutoff + nw_key(v, 90) + fx_mul(fx_exp2(nw_fall(s->blk, 700u)), p[P_E6] * (40 + v->vel) * 3 / 2);
    fx_svf(&f, cut, 7600 - fx_p(p[P_E5]) * 54);
    z.a = s->z[0], z.b = s->z[1];
    for (i = 0; i < n; i++) {
        fx_svf_tick(&f, &z, y[i], &lp, &bp);
        y[i] = (lp + fx_mul(bp, fx_p(p[P_E5]) * 90)) * 3 >> 1;
    }
    s->z[0] = z.a, s->z[1] = z.b;
    s->blk++;
    if (harp)
        md_out(out, y, n, m);
    else
        nw_out(out, y, n, m);                                                       /* (its pickups and amplifier give in a little) */
}
static const preset_t CLAVI_PRESETS[] = {
    /* {MODEL, DECAY, MUTE, CLICK, CUT, RES, AUTO, TWANG}, {A D S R} */
    {"CLAVINET", {CV_NECK, 70, 20, 40, 104, 20, 20, 70}, {0, 127, 127, 52}, 0, 0, FX(0, 10, 0, 22)},
    {"FUNKY WAH", {CV_BOTH, 60, 30, 50, 60, 84, 50, 84}, {0, 127, 127, 50}, 0, 0, FX(10, 0, 10, 22), XP(XP_KEY(MT_AMP, 50))},
    {"MUTED CLAV", {CV_NECK, 40, 84, 50, 96, 30, 30, 80}, {0, 127, 127, 48}, 0, 0, FX(0, 0, 16, 22)},
    {"PHASE CLAV", {CV_BOTH, 70, 20, 40, 108, 20, 10, 76}, {0, 127, 127, 52}, 0, 0, FX(0, 0, 0, 24), XP(P_ITYPE + 1, 6, P_IMIX + 1, 90)},
    {"HARPSICHORD", {CV_HARP8, 80, 0, 50, 122, 0, 0, 70}, {0, 127, 127, 66}, 0, 0, FX(0, 0, 0, 30)},
    {"HARPSI 8+4", {CV_HARP4, 80, 0, 50, 124, 0, 0, 74}, {0, 127, 127, 66}, 0, 0, FX(0, 0, 0, 34)},
    {"NYLON GUITAR", {CV_NYLON, 70, 0, 40, 120, 0, 0, 64}, {0, 127, 127, 80}, 0, 0, FX(0, 0, 0, 30), XP(XP_KEY(MT_AMP, 50))},
    {"STEEL GUITAR", {CV_STEEL, 70, 0, 50, 124, 0, 0, 70}, {0, 127, 127, 80}, 0, 0, FX(0, 0, 0, 30)},
    {"CLEAN GUITAR", {CV_EGTR, 70, 0, 20, 122, 0, 0, 70}, {0, 127, 127, 76}, 0, 0, FX(0, 24, 0, 24), XP(XP_KEY(MT_AMP, 50))},
    {"MUTED GUITAR", {CV_EGTR, 40, 90, 30, 100, 10, 10, 70}, {0, 127, 127, 58}, 0, 0, FX(0, 10, 18, 24), XP(XP_KEY(MT_AMP, 50))},
    {"FINGER BASS", {CV_EBASS, 70, 0, 20, 118, 0, 0, 60}, {0, 127, 127, 68}, 0, 1, FX(0, 0, 0, 14)},
    {"UPRIGHT BASS", {CV_EBASS, 44, 40, 60, 78, 0, 0, 110}, {0, 127, 127, 60}, 0, 1, FX(0, 0, 0, 20)},
    {"ROCK GUITAR", {CV_EGTR, 90, 0, 30, 122, 0, 0, 80}, {0, 127, 127, 72}, 0, 0, FX(0, 10, 10, 26), XP(P_ITYPE + 1, 18, P_IB + 1, 104)},
};
#define CLAVI_MORE MODF_TWO_CORES, 0, clavi_spread, 0
static const engine_t ENG_CLAVI = {
    "CLAVI", {"STRINGS", "FILTER"},
    {{"MODEL", F_ENUM, 0, 8, 0, N_CMODEL, 0}, {"DECAY", F_PCT, 0, 127, 70, 0, 0}, {"MUTE", F_PCT, 0, 127, 20, 0, 0}, {"CLICK", F_PCT, 0, 127, 40, 0, 0},
     {"CUT", F_CUTOFF, 0, 127, 104, 0, 0}, {"RES", F_PCT, 0, 127, 20, 0, 0}, {"AUTO", F_BIPCT, -64, 63, 20, 0, 0}, {"TWANG", F_PCT, 0, 127, 70, 0, 0}},
    CLAVI_PRESETS, NELEM(CLAVI_PRESETS), 1, clavi_note_on, clavi_render, 0xFBE0, {P_E4, P_E6, P_E2, P_E7}, 0, 0, 0, 0,
};
