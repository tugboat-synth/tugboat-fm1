/* SPDX-License-Identifier: GPL-3.0-only */
/* The synths whose note starts a body of its own (GRAND, TINES, CLAVI, TAPES, PIPES, MALLET): a key struck again while it
 * rings makes no click, bent far up nothing runs away; a plate or hall put in again brings no old tail back. */
#define SIMRENDER_HOST
#define main sr_main
#include "simrender.c"
#undef main
#include <stdio.h>
#include <math.h>
static double pk, st, last;
static void run(uint32_t n)
{
    uint32_t i;
    while (n--) {
        sr_run(1);
        for (i = 0; i < CTL; i++) {
            double x = sr_out[2 * i], d = fabs(x - last);
            if (d > st) st = d;
            if (fabs(x) > pk) pk = fabs(x);
            last = x;
        }
    }
}
static uint32_t amps, amp_n;
static int32_t amp_count(uint32_t key, uint32_t h)              /* .. and how many samples of a wave each harmonic takes */
{
    amps++, amp_n += h < 4u ? 128u : h < 16u ? 256u : 512u;
    return (int32_t)(key + h);
}
int main(void)
{
    static const uint8_t E[6] = {ENGI_GRAND, ENGI_TINES, ENGI_CLAVI, ENGI_TAPES, ENGI_PIPES, ENGI_MALLET};
    static const uint8_t PL[3] = {FT_PLATE, FT_HALL, FT_SHIMMER};
    uint32_t i, p, g, fails = 0, n = 0, bad = 0;
    for (i = 0; i < 6u; i++)
        for (p = 0; p < sr_presets(E[i]); p++) {
            double norm;
            sr_setup(E[i], p); trk[0].p[P_LEVEL] /= 4; last = pk = st = 0;
            sr_note(60, 100); run(500); norm = st; n++;
            for (g = 0; g < 3u; g++) {                /* 10, 97 ms after its end; and still held */
                sr_note(60, 100); run(300);
                if (g < 2u) { sr_note(60, 0); run(g ? 134 : 14); }
                st = 0; sr_note(60, 100); run(60);
                if (st > norm * 2 + pk * .06) printf("%s %s: %.0f, struck alone %.0f, peak %.0f\n", ENGINES[E[i]]->name, ENGINES[E[i]]->presets[p].name, st, norm, pk), bad++;
                sr_note(60, 0); run(100);
            }
        }
    printf("strike: %u sounds struck again while they ring: no click  %s\n", (unsigned)n, bad ? "FAIL" : "ok"); fails += bad != 0;
    for (i = bad = 0; i < 6u; i++)
        for (p = 0; p < sr_presets(E[i]); p++) {
            double a;
            sr_setup(E[i], p); trk[0].p[P_LEVEL] /= 8; pk = 0; run(400); sr_note(60, 100); run(200); a = pk;
            trk[0].p[P_GLIDE] = 20; trk[0].p[P_VOICE] = V_LEGATO; sr_note(72, 100); run(500);
            if (pk > a * 6 + 400) printf("%s %s: %.0f, bent up %.0f\n", ENGINES[E[i]]->name, ENGINES[E[i]]->presets[p].name, a, pk), bad++;
            sr_note(72, 0); sr_note(60, 0); run(20);
        }
    printf("strike: an octave up in LEGATO: nothing runs away  %s\n", bad ? "FAIL" : "ok"); fails += bad != 0;
    for (i = bad = 0; i < 3u; i++) {
        sr_setup(0, 0); song.g[G_FXT(0)] = PL[i]; song.g[G_FXT(0) + 1] = 100; run(300);
        sr_note(60, 110); sr_note(64, 110); run(400); sr_note(60, 0); sr_note(64, 0); run(30);
        song.g[G_FXT(0)] = FT_OFF; run(6000); pk = 0; run(100); song.g[G_FXT(0)] = PL[i]; run(3000);
        if (pk > 60) printf("reverb %u: %.0f with no key\n", (unsigned)i, pk), bad++;
        song.g[G_FXT(0)] = FT_OFF; run(100);
    }
    printf("strike: a reverb put in again is empty  %s\n", bad ? "FAIL" : "ok"); fails += bad != 0;
    {   /* PIPES, TAPES: their waves are made a little each block, whatever a stop's knob does, and what is begun gets finished */
        static add_t a;
        uint32_t most = 0, sets = 0, first = 0, was = 0;
        for (i = 0; i < 1400u; i++) {
            amps = amp_n = 0;
            add_make(&a, i < 700u ? 5u : i, amp_count);
            if (a.have && a.cur != was) sets++, was = a.cur, first = first ? first : i;
            if (i > 700u && amp_n > most) most = amp_n;
            if (amps > 8u && a.have) bad++;
        }
        bad += most > 1024u || first * CTL * 1000u / FS > 20u || sets < 6u;
        printf("strike: waves of harmonics: %u samples a block at most, the first after %u ms, %u sets while a knob turns  %s\n",
               (unsigned)most, (unsigned)(first * CTL * 1000u / FS), (unsigned)sets, bad ? "FAIL" : "ok"); fails += bad != 0;
    }
    return fails != 0;
}
