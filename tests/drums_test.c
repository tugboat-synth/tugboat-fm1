/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* DRUMS (firmware/src/eng_drums.c): every note of every kit sounds, ends by itself and gives its voice back; letting go
 * does nothing; TUNE, DECAY, TONE and the four levels do what they say; a closed hat ends the open one; hitting a drum that
 * still sounds does not click; the keys are drums from the kick up, in no scale; all of it bounded.
 *   drums_test [OUT.wav]: a beat on every preset. Exit status: the number of failed checks. */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <math.h>
static int bad;
static void check(const char *what, int ok)
{
    printf("drums: %-94s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}
#define T (&trk[0])
static double y[FS * 4];
static uint32_t ny;
static double peak;
static void setup(uint32_t pi)
{
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    host_preset(T, ENGI_DRUMS, pi);
    T->p[P_REV] = T->p[P_DLY] = T->p[P_CHOR] = 0;
    ny = 0;
}
static void run(uint32_t blocks)
{
    static int32_t b[CTL];
    uint32_t i;
    while (blocks--) {
        track_render(T, b, CTL);
        for (i = 0; i < CTL; i++) {
            if (fabs(b[i]) > peak)
                peak = fabs(b[i]);
            if (ny < FS * 4u)
                y[ny++] = b[i];
        }
    }
}
static double rms(uint32_t a, uint32_t b)
{
    double e = 0;
    uint32_t i;
    for (i = a; i < b; i++)
        e += y[i] * y[i];
    return sqrt(e / (b - a));
}
static double bright(uint32_t a, uint32_t b)
{
    double e = 0, d = 0;
    uint32_t i;
    for (i = a + 1; i < b; i++)
        e += y[i] * y[i], d += (y[i] - y[i - 1]) * (y[i] - y[i - 1]);
    return sqrt(d / (e + 1e-9));
}
static double cross(uint32_t a, uint32_t b)               /* zero crossings a second / 2: a drum's pitch, about */
{
    uint32_t i, n = 0;
    for (i = a + 1; i < b; i++)
        n += (y[i] < 0) != (y[i - 1] < 0);
    return n * (double)FS / 2 / (b - a);
}
static uint32_t live(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += T->v[i].active;
    return n;
}
static double one(uint32_t note, uint32_t blocks)
{
    ny = 0;
    trk_note_on(T, note, 110);
    run(blocks);
    return rms(0, ny);
}

int main(int argc, char **argv)
{
    char w[160];
    uint32_t k, n, i, quiet = 0, stuck = 0;
    double a, b;
    for (k = 0; k < ENGINES[ENGI_DRUMS]->npresets; k++)
        for (n = 27; n < 82u; n++) {
            setup(k);
            quiet += one(n, 60) < 60;
            for (i = 0; i < 600u && live(); i++)
                run(10);
            stuck += live() != 0;
        }
    snprintf(w, sizeof w, "%u presets, notes 27..81 (27..34 the effects): %u silent, %u never end", ENGINES[ENGI_DRUMS]->npresets, quiet, stuck);
    check(w, !quiet && !stuck);
    snprintf(w, sizeof w, "one drum at velocity 110: the highest peak %.0f", peak);
    check(w, peak > 3000 && peak < 60000);

    for (k = 0; k < DR_NFX; k++) {                      /* the effects: as loud as the drums, each its own */
        peak = 0, setup(0), a = one(27 + k, 200);
        printf("drums:   effect %u: rms %.0f, peak %.0f, bright %.2f\n", k, a, peak, bright(0, ny));
    }
    setup(0), a = one(36, 400);
    setup(0), ny = 0;
    trk_note_on(T, 36, 110), run(10), trk_note_off(T, 36), run(390);
    b = rms(0, ny);
    snprintf(w, sizeof w, "letting go changes nothing (%.1f, %.1f)", a, b);
    check(w, fabs(a - b) < a * 0.01);

    setup(0), T->p[P_E1] = 0, one(36, 300), a = cross(FS / 20, FS / 5);
    setup(0), T->p[P_E1] = 12, one(36, 300), b = cross(FS / 20, FS / 5);
    snprintf(w, sizeof w, "TUNE +12: the kick an octave up (%.0f -> %.0f Hz)", a, b);
    check(w, b > a * 1.8 && b < a * 2.2);
    setup(0), T->p[P_E2] = -40, one(36, 500), a = rms(FS / 4, FS / 2);
    setup(0), T->p[P_E2] = 40, one(36, 500), b = rms(FS / 4, FS / 2);
    snprintf(w, sizeof w, "DECAY: 1/4 .. 1/2 s in, %.0f and %.0f", a, b);
    check(w, b > a * 4);
    setup(0), T->p[P_E3] = -50, one(38, 60), a = bright(0, ny);
    setup(0), one(38, 60), b = bright(0, ny);
    setup(0), T->p[P_E3] = 50, one(38, 60);
    snprintf(w, sizeof w, "TONE: the snare darker and brighter (%.2f %.2f %.2f)", a, b, bright(0, ny));
    check(w, a < b * 0.8 && bright(0, ny) > b);
    for (i = 0; i < 4u; i++) {
        static const uint8_t N[4] = {36, 38, 42, 56};
        double x[4];
        uint32_t ok = 1;
        for (k = 0; k < 4u; k++)
            setup(0), T->p[P_E4 + i] = 0, x[k] = one(N[k], 60), ok &= (x[k] < 1) == (k == i);
        snprintf(w, sizeof w, "%s 0: only it is silent (%.0f %.0f %.0f %.0f)", ENGINES[ENGI_DRUMS]->edit[4 + i].label, x[0], x[1], x[2], x[3]);
        check(w, ok);
    }
    setup(0), one(46, 60), run(60), a = rms(ny - 30 * CTL, ny);
    setup(0), one(46, 60), T->p[P_E6] = 0, trk_note_on(T, 42, 100), run(60), b = rms(ny - 30 * CTL, ny);
    snprintf(w, sizeof w, "a closed hat ends the open one (%.0f -> %.0f)", a, b);
    check(w, a > 50 && b < a / 20);
    {   /* a kick in the middle of a kick: no jump larger than a kick alone makes */
        double j = 0, j0 = 0;
        for (k = 0; k < 64u; k++) {                     /* (its beater is noise: another one each time) */
            setup(0), T->p[P_E2] = 40, one(36, 4);
            for (i = 1; i < ny; i++)
                j0 = fmax(j0, fabs(y[i] - y[i - 1]));
        }
        for (k = 40; k < 72u; k++) {
            setup(0), T->p[P_E2] = 40, one(36, k), trk_note_on(T, 36, 110), run(4);
            j = fmax(j, fabs(y[k * CTL] - y[k * CTL - 1]));
        }
        snprintf(w, sizeof w, "a drum hit again while it sounds: no click (step at the join %.0f, alone %.0f)", j, j0);
        check(w, j < j0);
    }
    setup(0);
    T->p[P_SCALE] = 1;
    song.octave = 0;
    {
        uint32_t seen[4] = {0}, twice = 0, n;
        for (k = 0; k < 27u; k++) {
            song.octave = (int8_t)((int32_t)(k % 7u) - 3);
            n = kb_map(T, k);
            twice += seen[n >> 5] >> (n & 31u) & 1u || n < 27u || n > 81u;
            seen[n >> 5] |= 1u << (n & 31u);
        }
        song.octave = 0;
        check("the keys: 27 different sounds, the lowest the kick, in no scale, whatever OCT", !twice && kb_map(T, 0) == 36 && kb_map(T, 1) == 27 && !kb_scaled(T));
    }
    peak = 0;
    for (k = 0; k < ENGINES[ENGI_DRUMS]->npresets; k++) {
        uint32_t s = 7;
        setup(k);
        for (i = 0; i < 400u; i++) {
            s = s * 1664525u + 1013904223u;
            if (s >> 30 == 0)
                trk_note_on(T, 35 + (s >> 8) % 47u, 127);
            if (i == 200u)
                for (n = 0; n < 8u; n++)
                    T->p[P_E0 + n] = (int16_t)(ENGINES[ENGI_DRUMS]->edit[n].min + (int32_t)((s >> n) % (uint32_t)(ENGINES[ENGI_DRUMS]->edit[n].max - ENGINES[ENGI_DRUMS]->edit[n].min + 1)));
            run(2);
        }
    }
    snprintf(w, sizeof w, "every preset, many drums at once, any values: bounded (peak %.0f)", peak);
    check(w, peak < 400000);
    if (argc > 1) {
        static const uint8_t BD[] = {0, 3, 6, 10}, SD[] = {4, 12};
        FILE *f = fopen(argv[1], "wb");
        uint32_t st, step = FS * 60u / 100u / 4u / CTL, np = ENGINES[ENGI_DRUMS]->npresets;
        int32_t o[2 * CTL];
        wav_hdr(f, np * 32u * step * CTL);
        for (k = 0; k < np; k++) {
            host_tracks_init();
            host_preset(T, ENGI_DRUMS, k);
            for (st = 0; st < 32u; st++) {
                for (i = 0; i < 4u; i++)
                    if (st % 16u == BD[i])
                        trk_note_on(T, 36, 110);
                if (st % 16u == SD[0] || st % 16u == SD[1])
                    trk_note_on(T, st > 16u ? 39 : 38, 105);
                if (!(st & 1u))
                    trk_note_on(T, st % 16u == 14u ? 46 : 42, st & 2u ? 100 : 70);
                if (st >= 28u)
                    trk_note_on(T, st & 1u ? 45 : 50, 100);
                for (i = 0; i < step; i++) {
                    mix_block(o, CTL);
                    for (n = 0; n < CTL; n++)
                        wav_put(f, o[2 * n], o[2 * n + 1]);
                }
            }
        }
        fclose(f);
    }
    printf(bad ? "drums: %d FAILED\n" : "drums test passed\n", bad);
    return bad;
}
