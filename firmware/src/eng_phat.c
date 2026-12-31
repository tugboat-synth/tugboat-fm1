/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* PHAT: basses made to be felt. A body (an 808's sine, saws, a square, a reese, a picked string, FM, an 808 with a zap, a dirty one), a punch at its start (a fall in
 * pitch and a click), a filter that travels from bright to CUT, a drive, and under it all a clean sine that none of this touches.
 * EDIT 1  BODY  PUNCH  SUB  DRIVE      EDIT 2  CUT  RES  SWEEP  TIME */
#include "eng_lib.c"
enum { PB_808, PB_SAW, PB_SQR, PB_REESE, PB_PICK, PB_FM, PB_ZAP, PB_DIRT };
static const char *const N_PBODY[] = {"808", "SAW", "SQR", "REESE", "PICK", "FM", "ZAP", "DIRT"};
typedef struct { uint32_t ph[4], blk, nz, key; uint32_t zp, step; int32_t eq[4][4]; int32_t last, jump; int32_t ls[4], hp, dc, lp, off, top, top2; fx_x2_t x2; } phat_v;
typedef struct { phat_v v[NVOICE]; } phat_t;
/* {QUAKE's, DRIVEN 808's, GRIT's}: a low shelf and three bells each */
static const int32_t PHAT_EQ[3][4][5] = {
    {{268936828, -534990204, 266152871, 535018925, -266625522}, {266974693, -526124309, 260440372, 526124309, -258979608}, {268303816, -527348578, 259639357, 527348578, -259507717}, {260348401, -207490312, 124929815, 207490312, -116842760}},
    {{324153520, 2434761, 63218427, 61755434, -54746296}, {264305440, -511845565, 251257488, 511845565, -247127472}, {267284284, -530092155, 262949132, 530092155, -261797959}, {277401722, -490930572, 234282525, 490930572, -243248791}},
    {{268376587, -535391205, 267022168, 535390524, -266963981}, {260406299, -313669298, 93961297, 313669298, -85932140}, {269676657, -535909883, 266268432, 535909883, -267509632}, {270119235, -527287131, 258391589, 527287131, -260075368}}};
/* the tone of UNISON's two sides: four filters after the drive (b0 b1 b2 -a1 -a2, Q28), on 10 bits more than the sound has */
static __attribute__((noinline)) void phat_eq(int32_t z[4][4], const int32_t (*c)[5], int32_t *y, uint32_t n)
{
    uint32_t i, k;
    for (i = 0; i < n; i++)
        y[i] = clamp(y[i], -130000, 130000) << 10;
    for (k = 0; k < 4u; k++, c++) {
        int32_t x1 = z[k][0], x2 = z[k][1], y1 = z[k][2], y2 = z[k][3];
        const int32_t *q = *c;
        for (i = 0; i < n; i++) {
            int32_t x = y[i], o;
            o = (int32_t)(((int64_t)x * q[0] + (int64_t)x1 * q[1] + (int64_t)x2 * q[2] + (int64_t)y1 * q[3] + (int64_t)y2 * q[4]) >> 28);
            x2 = x1, x1 = x, y2 = y1, y1 = o;
            y[i] = o;
        }
        z[k][0] = x1, z[k][1] = x2, z[k][2] = y1, z[k][3] = y2;
    }
}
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
/* UNISON is two voices here, left and right (WIDTH), each into a drive of its own: thick, and as wide as it is loud. The right one starts a
 * fixed bit apart, not anywhere: every note is as full as the one before */
static uint32_t phat_poly(const track_t *t) { return t->p[P_VOICE] == V_UNISON ? 2u : 0u; }
static __attribute__((unused)) void phat_spread(track_t *t, voice_t *v, uint32_t r)      /* (voice.c unison_spread) */
{
    phat_v *s = &((phat_t *)eng_ram(t))->v[nw_ix(t, v)];
    if (t->p[P_VOICE] != V_UNISON)                                    /* (UNI2, UNI4: anywhere, or four in step are too loud) */
        s->ph[0] += r, s->ph[1] += r * 3u, s->ph[2] += r * 5u;
    else if (t->p[P_E0] < PB_ZAP)
        s->ph[0] += 0xBF000000u, s->ph[1] += 0x93000000u, s->ph[2] += 0x36000000u;
}
static __attribute__((noinline)) int32_t ph_fall(uint32_t blk, uint32_t r) { return fx_exp2(nw_fall(blk, r)); }
static __attribute__((noinline)) uint32_t ph_cent(uint32_t inc, int32_t c) { return nw_cent(inc, c); }
static void phat_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    phat_v *s = &((phat_t *)eng_ram(t))->v[nw_ix(t, v)];
    const int16_t *p = t->p;
    uint32_t body = (uint32_t)clamp(p[P_E0], 0, 7), i, inc, i2, zap = body >= PB_ZAP, low, uni = t->p[P_VOICE] == V_UNISON, two = t->p[P_VOICE] == V_UNISON && nw_ix(t, v) == 1u, iz;
    int32_t y[CTL], b[CTL], pun = fx_p(p[P_E1]), sub = fx_p(p[P_E2]) * 220, dr = fx_p(p[P_E3]), cut, x, e, g, mk, shp = m->shape - (64 << 8);
    /* the fall in pitch: up to an octave and a half (an 808's: twice as long), gone in 60 .. 120 ms */
    e = pun ? fx_mul(ph_fall(s->blk, (body == PB_808 ? 260u : 130u)), pun * (body == PB_808 ? 420 : 200)) : 0;
    inc = m->inc + (uint32_t)(((uint64_t)m->inc * (uint32_t)e) >> 15);
    if (zap && (s->key != v->note || !s->blk)) {                      /* (a slide to the next note has its click too) */
        s->key = v->note, s->zp = 0;
        s->ph[0] = body == PB_ZAP ? 0xC9000000u : 0x90000000u, s->ph[1] = 0xC3000000u, s->ph[2] = 0x2E000000u;
        s->off = 0, s->step = 1;
    }
    if (zap) {                                                        /* .. ZAP, DIRT: from some octaves above the note, gone after two or three turns of
                                                                       * it, as a drum sample played on the keys: a click up high, a short slide down low */
        int32_t o = (pun * (body == PB_ZAP ? 777 : 711) >> 7) - (int32_t)(((s->zp >> 8) * (body == PB_ZAP ? 355u : 357u)) >> 8);      /* octaves, Q8; zp: turns, Q16 */
        if (o > 0) {
            uint64_t q;
            s->zp += (uint32_t)(((uint64_t)m->inc * n) >> 16);
            o = o > 1279 ? 1279 : o;
            q = ((uint64_t)m->inc * (uint32_t)fx_exp2((o & 255) - 256) >> 15) << ((o >> 8) + 1);
            inc = q > 0x20000000u ? 0x20000000u : (uint32_t)q;
        }
    }
    iz = inc;
    low = m->inc;
    if (uni) {                                                        /* (what both sides share is not detuned: voice.c's inc x (1 + fine / 4096) undone) */
        int32_t d = (int32_t)(low >> 12) * v->fine;
        low -= (uint32_t)(d - (d >> 12) * v->fine);
        if (body == PB_REESE)                                         /* (the saws lie wider than DETUNE says) */
            inc = low + (uint32_t)(d * 3);
    }
    if (zap && two) {                                                 /* the right one a millisecond or so later, on any key */
        uint32_t late = body == PB_ZAP ? 88u : 104u;                   /* (never past 80 degrees: high up it would cancel the left one in mono) */
        int32_t off = m->inc > 0x38000000u / late ? 0x38000000 : (int32_t)(m->inc * late);
        if (!s->off)
            s->off = off, s->ph[0] -= (uint32_t)off, s->ph[1] -= (uint32_t)off;
        iz -= (uint32_t)((off - s->off) / (int32_t)n);                /* (a slide moves it over the block: no step) */
        s->off = off;
    }
    switch (body) {
    case PB_808:                                                      /* a sine, its top a little flat: 2nd and 3rd harmonics */
        for (i = 0; i < n; i++, s->ph[0] += inc)
            y[i] = softclip(osc_sine(s->ph[0]) + (osc_sine(s->ph[0] * 2u) >> 4) + ((shp > 0 ? shp : 0) >> 1)) * 5 >> 2;
        break;
    case PB_SAW:
        i2 = ph_cent(inc, 90);
        s->ph[0] = hy_saw_run(y, n, s->ph[0], inc);
        s->ph[1] = hy_saw_run(b, n, s->ph[1], i2);
        for (i = 0; i < n; i++)
            y[i] = (y[i] * 5 + b[i] * 4) >> 3;
        break;
    case PB_SQR: {
        uint32_t w = 0x80000000u - (uint32_t)clamp(4000 + shp, 0, 28000) * 60000u;
        s->ph[0] = hy_pulse_run(y, n, s->ph[0], inc, w);
        s->ph[1] = hy_pulse_run(b, n, s->ph[1], ph_cent(inc, 60), 0x80000000u);
        for (i = 0; i < n; i++)
            y[i] = (y[i] * 5 + b[i] * 4) >> 2;
        break;
    }
    case PB_REESE:                                                    /* three saws that beat against each other */
        s->ph[0] = hy_saw_run(y, n, s->ph[0], ph_cent(inc, 210 + (shp >> 5)));
        s->ph[1] = hy_saw_run(b, n, s->ph[1], ph_cent(inc, -230 - (shp >> 5)));
        for (i = 0; i < n; i++)
            y[i] += b[i];
        s->ph[2] = hy_saw_run(b, n, s->ph[2], inc);
        for (i = 0; i < n; i++)
            y[i] = (y[i] + b[i]) >> 1;
        if (uni)                                                      /* (UNISON: a sine that both sides share, so the bottom stands still) */
            for (i = 0; i < n; i++)
                y[i] = ((y[i] * 243) >> 8) + ((osc_sine(s->ph[3] + i * low) * 16) >> 7);
        break;
    case PB_ZAP:                                                      /* a sine for DRIVE to clip */
        for (i = 0; i < n; i++, s->ph[0] += iz)
            y[i] = osc_sine(s->ph[0]);
        break;
    case PB_DIRT:                                                     /* .. with two saws in it, an octave and a fifth up, that drift: they tear holes into what DRIVE clips */
        i2 = ph_cent(iz, (two ? 191 : -191) + (shp >> 5));
        s->ph[1] = hy_saw_run(y, n, s->ph[1], i2 * 3u);
        s->ph[2] = hy_saw_run(b, n, s->ph[2], ph_cent(iz, two ? -25 : 25) * 3u);
        for (i = 0; i < n; i++, s->ph[0] += iz)
            y[i] = osc_sine(s->ph[0]) + ((b[i] * 254 + y[i] * (30)) >> 8);
        break;
    default: {                                                        /* two sines on one: a picked string, or the FM bass */
        int32_t k = body == PB_PICK, vel = 40 + v->vel;
        int32_t d1 = fx_mul(ph_fall(s->blk, (k ? 1500u : 900u)), (k ? 38 : 70) * vel + (shp >> 3)) + (k ? 1200 : 2600);
        int32_t d2 = fx_mul(ph_fall(s->blk, (k ? 160u : 260u)), (k ? 34 : 40) * vel);
        d1 = clamp(d1, 0, 20000), d2 = clamp(d2, 0, 12000);
        for (i = 0; i < n; i++, s->ph[0] += inc) {
            int32_t o = fx_mul(osc_sine(s->ph[0] * (k ? 2u : 1u) + 0x20000000u), d1) + fx_mul(osc_sine(s->ph[0] * (k ? 7u : 3u)), d2);
            y[i] = osc_sine(s->ph[0] + ((uint32_t)o << 15));
        }
        break;
    }
    }
    if (zap) {
        if (s->step)
            s->jump = s->last - y[0], s->step = 0;
        for (i = 0; i < n; i++)
            y[i] += s->jump, s->jump -= fx_mul(s->jump, (body == PB_ZAP ? 484 : 5665));
        s->last = y[n - 1u];
    }
    if (pun && s->blk < 24u && !zap) {                                        /* the click */
        g = fx_mul(ph_fall(s->blk, (18u)), pun * 130);
        for (i = 0; i < n; i++)
            y[i] += fx_mul(fx_lp(&s->lp, nw_white(&s->nz), 9000), g);
    }
    x = fx_p(p[P_E7]);
    cut = (fx_p(p[P_E4]) << 8) + m->cutoff + nw_key(v, 200) + 24 * 200 + fx_mul(ph_fall(s->blk, (nw_ms(x) * 2u)), p[P_E6] * 256);
    if (body != PB_808 || cut < 100 << 8)
        nw_ladder(y, n, cut, fx_p(p[P_E5]), s->ls);
    g = 4096 + dr * dr * 3 + (dr > 80 ? (dr - 80) * (dr - 80) * 12 : 0);   /* .. x 20: warm, then dirty */
    mk = 32767 - dr * 60;
    if (uni && dr) {                                                  /* both sides at twice the rate: a harder edge, and still clean */
        static const int16_t BIAS[4] = {63, -216, -149, 20}, HARD[4] = {8, 152, 118, 0}, TOP[4] = {7240, 21744, 25543, 32767};
        int32_t u[2 * CTL], k3 = body == PB_REESE ? 0 : body == PB_ZAP ? 1 : body == PB_DIRT ? 2 : 3;
        int32_t bias = dr * BIAS[k3], h = HARD[k3], top = TOP[k3];
        for (i = 0; i < n; i++)
            y[i] = clamp(y[i], -230000, 230000);
        fx_up2(s->x2.u, y, u, n);
        for (i = 0; i < 2u * n; i++) {
            int32_t z = clamp((int32_t)(((int64_t)u[i] * g) >> 12) + bias, -65536, 65535), k = clamp(z, -28000, 28000);
            z = softclip(z);
            u[i] = z + (((k - z) * h) >> 8);
        }
        fx_dn2(s->x2.d, u, y, n);
        for (i = 0; i < n; i++) {
            y[i] -= fx_lp(&s->dc, y[i], 100);
            y[i] = fx_mul(fx_lp(&s->top, y[i], top), mk);
            if (body == PB_REESE)                                     /* (saws: a second pole, or it fizzes) */
                y[i] = fx_lp(&s->top2, y[i], top);
        }
        if (k3 < 3) {                                                 /* (and as loud at the top of the keys as at the bottom) */
            int32_t up = 256 + clamp(((int32_t)(low >> 16) - 900) * 11 >> 6, 0, k3 == 0 ? 800 : k3 == 1 ? 0 : 110);
            phat_eq(s->eq, PHAT_EQ[k3], y, n);
            for (i = 0; i < n; i++)
                y[i] = (y[i] >> 10) * up >> 8;
        }
        dr = 0;
    }
    for (i = 0; i < n; i++, s->ph[3] += low) {
        int32_t z = y[i];
        if (dr) {
            z = softclip(clamp((int32_t)(((int64_t)z * g) >> 12) + dr * (body == PB_ZAP ? -155 : zap ? -247 : 20), -65536, 65535));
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
    {"PHAT BASS", {PB_SAW, 30, 90, 40, 44, 24, 50, 60}, {0, 90, 100, 26}, 0, 1, FX(0, 12, 0, 8), XP(P_GLIDE + 1, 12)},
    {"808 LONG", {PB_808, 60, 0, 30, 90, 0, 20, 30}, {0, 108, 0, 60}, 0, 1, FX(0, 8, 0, 6), XP(P_GLIDE + 1, 36)},
    {"808 DIRTY", {PB_808, 74, 30, 92, 74, 0, 40, 40}, {0, 104, 0, 50}, 0, 1, FX(0, 8, 0, 6), XP(P_GLIDE + 1, 36)},
    {"TAURUS PEDAL", {PB_SAW, 0, 80, 24, 38, 16, 34, 90}, {2, 100, 100, 60}, 0, 1, FX(0, 12, 0, 8)},
    {"WIDE REESE", {PB_REESE, 0, 90, 50, 58, 10, 0, 40}, {4, 90, 127, 30}, 0, 1, FX(0, 14, 0, 10), XP(P_LRATE + 1, 30, P_LD_FLT + 1, 10)},
    /* a rock bass with a pick; a muted square that bounces; a bright saw pair for night drives; a saw into a tube preamp */
    {"PICK BASS", {PB_PICK, 40, 60, 56, 96, 6, 24, 40}, {0, 104, 40, 24}, 0, 1, FX(0, 0, 0, 14)},
    {"RUBBER BASS", {PB_SQR, 34, 50, 30, 26, 52, 44, 26}, {0, 74, 40, 18}, 0, 1, FX(0, 12, 0, 8), XP(P_GLIDE + 1, 14)},
    {"NIGHT DRIVE", {PB_SAW, 14, 64, 34, 60, 22, 40, 44}, {0, 82, 84, 20}, 0, 1, FX(0, 14, 0, 8)},
    {"TUBE BASS", {PB_SAW, 20, 50, 20, 46, 20, 40, 60}, {0, 96, 90, 26}, 0, 1, FX(0, 12, 0, 8), XP(P_ITYPE + 1, 47, P_IA + 1, 96, P_IMIX + 1, 110, P_GLIDE + 1, 8)},
    {"GROWL", {PB_SQR, 20, 70, 84, 50, 60, 50, 56}, {0, 90, 100, 26}, 0, 1, FX(0, 12, 0, 8), XP(P_GLIDE + 1, 16)},
    {"WORSHIP BASS", {PB_SAW, 0, 110, 14, 30, 8, 14, 90}, {24, 100, 127, 70}, 0, 1, FX(0, 0, 0, 18)},
    {"TEAROUT", {PB_REESE, 40, 70, 120, 66, 70, 30, 50}, {0, 90, 120, 20}, 0, 1, FX(0, 12, 0, 8), XP(P_GLIDE + 1, 14, P_LRATE + 1, 92, P_LD_FLT + 1, 34)},
    {"MOOG FUNK", {PB_SAW, 8, 20, 36, 32, 66, 58, 54}, {0, 78, 50, 18}, 0, 1, FX(0, 12, 0, 8), XP(P_GLIDE + 1, 20)},
    /* today's gliding basses: detuned saws that slide; an 808 driven hard and held; a dirty, wide one */
    {"QUAKE BASS", {PB_REESE, 0, 5, 114, 52, 10, 18, 29}, {0, 100, 127, 10}, 0, 1, FX(0, 0, 0, 8), XP(P_VOICE + 1, V_UNISON, P_GLIDE + 1, 35, P_SPREAD + 1, 107, P_ITYPE + 1, 33)},
    {"DRIVEN 808", {PB_ZAP, 100, 0, 63, 41, 58, -17, 9}, {0, 100, 127, 8}, 0, 1, FX(0, 12, 0, 8), XP(P_VOICE + 1, V_UNISON, P_SPREAD + 1, 104, P_DETUNE + 1, 0)},
    {"GRIT BASS", {PB_DIRT, 100, 0, 21, 91, 20, 24, 55}, {0, 100, 127, 8}, 0, 1, FX(0, 11, 0, 8), XP(P_VOICE + 1, V_UNISON, P_SPREAD + 1, 124, P_DETUNE + 1, 0)},
};
#define PHAT_MORE MODF_TWO_CORES, 0, phat_spread, phat_poly
static const engine_t ENG_PHAT = {
    "PHAT", {"BODY", "FILTER"},
    {{"BODY", F_ENUM, 0, 7, 1, N_PBODY, 0}, {"PUNCH", F_PCT, 0, 127, 30, 0, 0}, {"SUB", F_PCT, 0, 127, 80, 0, 0}, {"DRIVE", F_PCT, 0, 127, 30, 0, 0},
     {"CUT", F_CUTOFF, 0, 127, 50, 0, 0}, {"RES", F_PCT, 0, 127, 20, 0, 0}, {"SWEEP", F_BIPCT, -64, 63, 40, 0, 0}, {"TIME", F_PCT, 0, 127, 60, 0, 0}},
    PHAT_PRESETS, NELEM(PHAT_PRESETS), 1, phat_note_on, phat_render, 0xFD20, {P_E4, P_E3, P_E1, P_E2}, 0, 0, 0, 0,
};
