/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* TINES: the electric pianos with hammers, simulated (eng_modal.c): a rubber tip strikes a steel tine (or a reed). It swings at the
 * note's pitch, and for a moment in its own higher modes, the bell, 7 and 20 times as high. Its end moves in front of a pickup, a little
 * off the middle: the pickup's field falls off to the sides, and what comes out is how fast it changes. So a soft note is nearly pure
 * and a hard one, swinging past the pickup and out again, barks. The curve and the swings: fitted to recordings of a Rhodes (jRhodes3d,
 * Jeff Learman, CC BY 4.0) and a Wurlitzer (Greg Sullivan, CC BY 3.0); none of them is in here.
 * EDIT 1  MODEL  BARK  BELL  DECAY      EDIT 2  TONE  TREM  RATE  KNOCK */
#include "eng_modal.c"
enum { TN_MK1, TN_MK2, TN_DYNO, TN_REED };
static const char *const N_TMODEL[] = {"MARK1", "MARK2", "DYNO", "REED"};
typedef struct { md_voice s; int32_t yo, sc, nrm; } tines_v;
typedef struct { uint32_t lfo; tines_v v[NVOICE]; } tines_t;
static void tines_block(track_t *t) { ((tines_t *)eng_ram(t))->lfo += LFO_INC[fx_p(t->p[P_E6])]; }
static void tines_note_on(track_t *t, voice_t *v)
{
    tines_v *a = &((tines_t *)eng_ram(t))->v[nw_ix(t, v)];
    md_voice *s = &a->s;
    s->nz = nw_seed(s->nz, t, v);
    s->nm = s->nb = s->hit = s->wait = 0, s->blk = 0, s->inc = 0, a->yo = 0;
    s->z[0] = s->z[1] = s->z[2] = s->z[3] = 0;
}
/* the pickup: how steep its field is, 1/8 of its width apart from its middle (Rhodes: (1 + y^2)^-0.37, Wurlitzer: ^-0.18), Q15 */
static const int16_t TN_FIELD[2][65] = {
    {0,2935,5519,7515,8842,9554,9778,9653,9305,8829,8291,7736,7191,6671,6185,5736,5323,4946,4603,4290,4005,3746,
     3510,3294,3098,2917,2752,2600,2460,2332,2213,2102,2000,1906,1818,1736,1659,1588,1521,1458,1399,1344,1292,1243,
     1197,1154,1113,1074,1037,1002,969,937,908,879,852,826,802,778,756,734,714,694,675,657,640},
    {0,1479,2805,3869,4629,5100,5331,5382,5307,5151,4947,4718,4480,4243,4013,3794,3587,3393,3212,3044,2888,2743,
     2608,2484,2368,2260,2160,2067,1979,1898,1822,1751,1684,1621,1562,1507,1455,1405,1359,1315,1273,1233,1196,1160,
     1126,1094,1063,1034,1006,979,953,929,906,883,862,841,821,802,784,767,750,733,718,703,688}};
static void tines_strike(track_t *t, voice_t *v, tines_v *a, uint32_t inc, int32_t shape)
{
    /* from note 28 on, 12 apart: how far the end swings in front of the pickup, log2 (Q8) */
    static const int16_t SWING[2][7] = {{-1432, -1420, -1321, -1301, -1047, -423, -102}, {-1375, -1174, -1234, -1057, -1227, -1027, -1229}};
    /* the tine and its tone bar swing as one, a hair apart, in two ways: one gives its force away soon, one rings on. dB a second, Q3; how much
     * is in the first, Q11 */
    static const int16_t DIES[2][7] = {{25, 24, 43, 45, 90, 57, 374}, {9, 19, 54, 49, 128, 160, 272}}, SOON[2][7] = {{12, 8, 26, 285, 278, 216, 1443}, {8, 32, 18, 153, 613, 690, 1098}};
    static const int16_t SHARE[2][7] = {{1395, 263, 192, 313, 419, 842, 447}, {938, 967, 376, 176, 184, 125, 276}};
    static const int16_t HARD[2][7] = {{-3088, -2919, -2282, -1521, -1696, -659, -843}, {-3268, -2294, -1951, -281, -1543, -230, 225}};   /* the tip, log2 of its force, Q8 */
    static const int16_t RING[2][7] = {{75, 130, 121, 145, 57, 60, 60}, {43, 52, 55, 52, 40, 35, 41}};   /* the bell: how much, and how its two modes die */
    static const int16_t BELL1[2][7] = {{39, 8, 9, 24, 80, 72, 73}, {159, 162, 157, 164, 160, 162, 160}}, BELL2[2][7] = {{134, 143, 162, 170, 186, 198, 210}, {299, 303, 301, 296, 300, 300, 300}};
    static const int16_t GROWS[2] = {689, 671}, HIGH[2] = {1204, 1188};
    static const int16_t KN_G[2][3] = {{209, 434, 1031}, {1394, 658, 1004}};
    static const int16_t REED[7] = {384, 384, 384, 384, 715, 661, 1012};
    static const uint8_t KN_F[3] = {40, 82, 150}, KN_D[3] = {90, 120, 170};
    static const int16_t BELL[4] = {256, 316, 512, 256};                            /* the models, against the recorded ones */
    md_voice *s = &a->s;
    const int16_t *p = t->p;
    int32_t k = clamp(p[P_E0], 0, 3), rd = k == TN_REED, note = clamp(v->note, 28, 100), q, d, i, bell;
    inc = inc < 0x000C0000u ? 0x000C0000u : inc;                                    /* (under 8 Hz its swing would not fit) */
    s->nm = s->nb = 0, s->inc = inc;
    s->c = md_at(HARD[rd], 7, note, 28, 12) + (k == TN_DYNO ? 200 : 0) + (fx_p(p[P_E2]) - 60) * 5 + ((shape - (64 << 8)) >> 6) + md_vary(&s->nz, 8);
    s->p = GROWS[rd], s->mu = 1600;
    q = fx_exp2((80 - fx_p(p[P_E3])) * 10);
    d = md_at(DIES[rd], 7, note, 28, 12) >> 3;
    for (i = 0; i < 3; i++)                                                         /* the harp shakes the pickups too */
        md_add(s, (uint32_t)KN_F[i] * 97392u, KN_D[i], KN_G[rd][i], fx_p(p[P_E7]) * (i ? 10 : 7));
    s->nb = s->nm;
    bell = (md_at(RING[rd], 7, note, 28, 12) * BELL[k] >> 8) * (fx_p(p[P_E2]) * (32 + MD_KEY(note, 0, 5) + md_vary(&s->nz, 4)) >> 5);
    i = md_at(SHARE[rd], 7, note, 28, 12);
    md_add(s, inc, md_q(d, q, 15) + 1, 16384, 2048 - i);
    md_add(s, inc + (uint32_t)(((uint64_t)inc * 300u) >> 20), md_q(md_at(SOON[rd], 7, note, 28, 12) >> 3, q, 15) + 1, 16384, i);
    d = md_at(BELL1[rd], 7, note, 28, 12), i = md_at(BELL2[rd], 7, note, 28, 12);
    if (rd) {
        md_add(s, (uint32_t)clamp64((int64_t)inc * 401 >> 6, 0, 0x7F000000), d, 9000, bell >> 5);
        md_add(s, (uint32_t)clamp64((int64_t)inc * 1104 >> 6, 0, 0x7F000000), i, -6000, bell * HIGH[rd] >> 15);
    } else {
        md_add(s, (uint32_t)clamp64((int64_t)inc * 464 >> 6, 0, 0x7F000000), d, 10000, bell >> 5);
        md_add(s, (uint32_t)clamp64((int64_t)inc * 1290 >> 6, 0, 0x7F000000), i, -8000, bell * HIGH[rd] >> 15);
    }
    a->sc = fx_exp2(md_at(SWING[rd], 7, note, 28, 12) + (fx_p(p[P_E1]) - 60) * 5 + MD_KEY(note, 5, 14));
    s->low = clamp((60 << 15) / a->sc, 200, 20000);
    /* (the reed's top swings less than that: made up for in the level, by note as above) */
    a->nrm = fx_exp2(16 * 256 - fx_log2(inc >> 10) + (rd ? md_at(REED, 7, note, 28, 12) : 60)) * 127 / clamp(v->vel, 16, 127);
    md_hit(s, md_q(6390000, fx_exp2(((int32_t)v->vel - 112) * 256 / 36 + md_vary(&s->nz, 6)), 15));
}
/* UNISON (voice.c unison_spread): struck in step the voices would stack; so each a little later, up to 11 ms */
static __attribute__((unused)) void tines_spread(track_t *t, voice_t *v, uint32_t r) { ((tines_t *)eng_ram(t))->v[nw_ix(t, v)].s.wait = (uint8_t)(r >> 28); }
static void tines_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    /* how far off the middle of the pickup it rests: 256 is 1/16 of its width; and the models, against the recorded ones */
    static const int16_t REST[2][7] = {{9000, 4239, 4590, 4667, 4690, 3101, 4952}, {7607, 7361, 3443, 5689, 2344, 3083, 2980}}, SETUP[4] = {256, 242, 220, 256};
    static const int16_t TONE[2] = {6596, 15466}, TIP[2] = {97, 85}, TIP_LP[2] = {1654, 2602}, TIP_G[2] = {1310, 2469};
    tines_t *a = eng_ram(t);
    tines_v *w = &a->v[nw_ix(t, v)];
    md_voice *s = &w->s;
    const int16_t *p = t->p, *fld;
    int32_t y[CTL], k = clamp(p[P_E0], 0, 3), lp, tr, kn, rd = k == TN_REED, off = md_at(REST[rd], 7, clamp(v->note, 28, 100), 28, 12) * SETUP[k] + MD_KEY(v->note, 9, 30000);        /* (each pickup is set by hand) */
    uint32_t i;
    if (s->wait) {
        s->wait--;
        return;
    }
    if (!s->inc)
        tines_strike(t, v, w, m->inc ? m->inc : 1u, m->shape);
    fld = TN_FIELD[rd];
    for (i = 0; i < n; i++)
        y[i] = 0;
    md_run(s, y, n, md_bend(s, m->inc));
    lp = clamp(md_q(TONE[rd], fx_exp2((fx_p(p[P_E4]) - 90) * 6), 15), 600, 30000);
    tr = 32767 - fx_mul((osc_sine(a->lfo) + 32768) >> 1, fx_p(p[P_E5]) * 220);
    kn = s->blk < 90u ? fx_mul(fx_exp2(nw_fall(s->blk, (uint32_t)TIP[rd])), fx_p(p[P_E7]) * (30 + v->vel)) >> 5 : 0;
    for (i = 0; i < n; i++) {
        int32_t x = md_q(y[i], w->sc, 15), dy = x - w->yo, r, f, z;
        w->yo = x, x -= off;
        r = x < 0 ? -x : x;
        r = r > (63 << 17) ? 63 << 17 : r;
        f = fld[r >> 17] + md_q(fld[(r >> 17) + 1] - fld[r >> 17], r & 131071, 17);
        z = md_q(md_q(x < 0 ? dy : -dy, f, 15), w->nrm, 17);
        if (kn)
            z += fx_mul(fx_lp(&s->z[2], nw_white(&s->nz), TIP_LP[rd]) * TIP_G[rd] >> 9, kn);
        z = clamp(z, -200000, 200000);
        z = fx_lp(&s->z[1], fx_lp(&s->z[0], z, lp), 24000);
        y[i] = fx_mul(z, tr);
    }
    s->blk++;
    nw_out(out, y, n, m);
}
static const preset_t TINES_PRESETS[] = {
    /* {MODEL, BARK, BELL, DECAY, TONE, TREM, RATE, KNOCK}, {A D S R} */
    {"RHODES", {TN_MK1, 60, 58, 80, 90, 0, 74, 30}, {0, 127, 127, 80}, 0, 0, FX(0, 24, 0, 26), XP(XP_KEY(MT_AMP, 30))},
    {"SUITCASE", {TN_MK1, 50, 50, 90, 80, 60, 74, 24}, {0, 127, 127, 82}, 0, 0, FX(0, 30, 0, 26), XP(XP_KEY(MT_AMP, 30))},
    {"DYNO RHODES", {TN_DYNO, 60, 102, 76, 118, 0, 74, 20}, {0, 127, 127, 79}, 0, 0, FX(0, 60, 0, 26), XP(XP_KEY(MT_AMP, 30))},
    {"RHODES BARK", {TN_MK2, 110, 40, 70, 96, 0, 74, 40}, {0, 127, 127, 78}, 0, 0, FX(14, 14, 0, 22)},
    {"WURLITZER", {TN_REED, 64, 40, 76, 90, 50, 86, 30}, {0, 127, 127, 76}, 0, 0, FX(0, 14, 0, 24), XP(XP_KEY(MT_AMP, 50))},
    {"WURLI DRIVE", {TN_REED, 110, 30, 70, 100, 0, 86, 40}, {0, 127, 127, 75}, 0, 0, FX(26, 10, 0, 22)},
    {"SOFT EP", {TN_MK1, 16, 30, 90, 60, 20, 60, 10}, {2, 127, 127, 88}, 0, 0, FX(0, 40, 10, 50), XP(XP_KEY(MT_AMP, 30))},
    {"WORSHIP EP", {TN_MK2, 34, 70, 100, 84, 0, 60, 10}, {2, 127, 127, 92}, 0, 0, FX(0, 50, 30, 66), XP(XP_KEY(MT_AMP, 30))},
    {"PHASE RHODES", {TN_MK1, 56, 54, 86, 88, 0, 74, 24}, {0, 127, 127, 81}, 0, 0, FX(0, 0, 0, 24), XP(P_ITYPE + 1, 6, P_IMIX + 1, 84)},
};
#define TINES_MORE MODF_TWO_CORES, 0, tines_spread, 0
static const engine_t ENG_TINES = {
    "TINES", {"TINE", "AMP"},
    {{"MODEL", F_ENUM, 0, 3, 0, N_TMODEL, 0}, {"BARK", F_PCT, 0, 127, 60, 0, 0}, {"BELL", F_PCT, 0, 127, 60, 0, 0}, {"DECAY", F_PCT, 0, 127, 80, 0, 0},
     {"TONE", F_PCT, 0, 127, 90, 0, 0}, {"TREM", F_PCT, 0, 127, 0, 0, 0}, {"RATE", F_LFOHZ, 0, 127, 74, 0, 0}, {"KNOCK", F_PCT, 0, 127, 30, 0, 0}},
    TINES_PRESETS, NELEM(TINES_PRESETS), -1, tines_note_on, tines_render, 0xFB08, {P_E1, P_E2, P_E4, P_E5}, 0, 0, 0, tines_block,
};
