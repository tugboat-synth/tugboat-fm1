/* SPDX-License-Identifier: GPL-3.0-only */
/* The library of 26.1 (firmware/src/eng_new.c, firmware/modules/fx_*.c), built in: every sound of its synths speaks, is in tune, has no
 * offset and ends; every effect at its defaults is about as loud as the sound without it, and at any setting it stays bounded, without
 * an offset, and dies out. And the lists of sounds: each preset once, the live set there.
 *   cc -O2 -DTUGBOAT_SYNTH=1 -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/library_test.c -lm -o build/host/library_test */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"

static uint32_t lib_fails, lib_cases;
static void ck(int ok, const char *what, const char *who, double v)
{
    lib_cases++;
    if (!ok)
        lib_fails++, printf("   FAIL %s: %s (%.1f)\n", who, what, v);
}
static double wv[FS * 3];
static double db(double p) { return 10 * log10(p + 1e-12); }
static double rms(const double *p, uint32_t n) { double s = 0; uint32_t i; for (i = 0; i < n; i++) s += p[i] * p[i]; return db(s / n); }
static double tone(const double *p, uint32_t n, double f)    /* the power at f (Hann) */
{
    double re = 0, im = 0;
    uint32_t i;
    for (i = 0; i < n; i++) {
        double w = .5 - .5 * cos(2 * M_PI * i / n);
        re += p[i] * w * cos(2 * M_PI * f * i / FS), im += p[i] * w * sin(2 * M_PI * f * i / FS);
    }
    return (re * re + im * im) / n / n;
}
static double comb(double f)                                 /* .. at its harmonics, half of it too (a sub) */
{
    double s = tone(wv + FS / 5, FS / 2, f / 2);
    uint32_t h;
    for (h = 1; h <= 6u; h++)
        s += tone(wv + FS / 5, FS / 2, f * h);
    return s;
}
static void dry(uint32_t e, uint32_t pi)                     /* a sound without its effects, far under the limiter */
{
    uint32_t k;
    host_tracks_init();
    song.g[G_BPM] = 100;
    host_preset(&trk[0], e, pi);
    for (k = 0; k < FX_SLOTS; k++)
        song.g[G_FXT(k)] = 0;
    trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = trk[0].p[P_DIST] = 0;
}
static void synths(void)
{
    uint32_t e, pi, b, i;
    int32_t o[2 * CTL];
    for (e = 24; e < 36u; e++)
        for (pi = 0; pi < ENGINES[e]->npresets; pi++) {
            const char *n = ENGINES[e]->presets[pi].name;
            double dc = 0, f, on;
            int noise = strstr(n, "NOISE") != 0, note = 60, bell = strstr(n, "BELL") || strstr(n, "BEL") || strstr(n, "CHOIR") || strstr(n, "MALLET");
            dry(e, pi);
            song.master_q12 = 128;
            f = 440 * pow(2, (note + trk[0].p[P_TRANS] - 69) / 12.);
            for (b = 0; b < 800u; b++)
                mix_block(o, CTL);
            trk_note_on(&trk[0], (uint32_t)note, 100);
            for (b = 0; b < FS * 3u / CTL; b++) {
                if (b == FS * 3u / 2u / CTL)
                    trk_note_off(&trk[0], (uint32_t)note);
                mix_block(o, CTL);
                for (i = 0; i < CTL; i++)
                    wv[b * CTL + i] = (o[2 * i] + o[2 * i + 1]) / 65536. * 32;
            }
            for (i = 0; i < FS; i++)
                dc += wv[FS / 4 + i] / FS;
            on = fmax(rms(wv, FS / 2), rms(wv + FS, FS / 2));    /* (a riser is still on its way) */
            ck(on > -40 && on < 3, "how loud (dB)", n, on);
            ck(20 * log10(fabs(dc) + 1e-6) < -38, "an offset (dB)", n, 20 * log10(fabs(dc) + 1e-6));
            if (!noise && !bell)
                ck(db(comb(f)) > db(comb(f * 1.0293)) + 3 && db(comb(f)) > db(comb(f / 1.0293)) + 3, "in tune: over the quarter tones beside it (dB)", n,
                   db(comb(f)) - fmax(db(comb(f * 1.0293)), db(comb(f / 1.0293))));
            for (b = 0; b < FS * 8u / CTL; b++)              /* (the longest release) */
                mix_block(o, CTL);
            for (i = 0, on = 0; i < 2u * CTL; i++)
                on = fmax(on, fabs((double)o[i]));
            ck(on <= 1, "it ends (steps left)", n, on);
        }
}
static uint32_t seed = 1;
static void effects(void)
{
    static const char *const RING_ON[] = {"ECHO", "BBD", "REVRS", "CLOUD", "SPRNG"};
    int32_t o[2 * CTL];
    double ref = 0;
    int ty;
    uint32_t s, j, k, b, i, n;
    seed = getenv("SEED") ? (uint32_t)atoi(getenv("SEED")) : 1u;   /* (the same moves however many sounds came before) */
    for (ty = -1; ty < (int)MOD_FX_N; ty++) {
        const char *name = ty < 0 ? "dry" : N_FXT[FT_MOD1 + ty];
        int32_t t = FT_MOD1 + ty;
        int rings = 0;
        if (ty >= 0 && !fx_have(t))
            continue;
        for (i = 0; i < NELEM(RING_ON); i++)
            rings |= !strcmp(name, RING_ON[i]);
        for (s = 0; s < 4u; s++) {                           /* its defaults, all down, all up, moving at random */
            const uint32_t N = FS * (strcmp(name, "STUTR") ? 4u : 8u) / CTL;   /* (STUTR: repeats what it caught to the end of the bar, 2.4 s) */
            double e = 0, pk = 0, dl = 0, tail = 0;
            dry(ENGI_SUPER, 0);
            song.master_q12 = 256;
            if (ty >= 0) {
                fx_set_type(0, t);
                if (s)
                    song.g[G_FXT(0) + 1] = 127;
                for (j = 0; s && j < 3u; j++)
                    song.g[G_FXT(0) + 2 + j] = (int16_t)(s == 1 ? fx_desc(t, j)->min : fx_desc(t, j)->max);
            } else if (s) {
                break;
            }
            for (b = 0, n = 0; b < N; b++) {
                if (s == 3u && b % 60u == 0)
                    for (j = 0; j < 3u; j++)
                        seed = seed * 1664525u + 1013904223u, song.g[G_FXT(0) + 2 + j] = (int16_t)((seed >> 8) % 128u);
                if (b < N / 2u && b % 344u == 0)
                    for (k = 0; k < 4u; k++)
                        trk_note_off(&trk[0], 48 + k * 4), trk_note_on(&trk[0], 48 + k * 4, 100);
                if (b == N / 2u)
                    for (k = 0; k < 4u; k++)
                        trk_note_off(&trk[0], 48 + k * 4);
                mix_block(o, CTL);
                for (i = 0; i < CTL; i++) {
                    double l = o[2 * i] * 16. / 32768, r = o[2 * i + 1] * 16. / 32768;
                    pk = fmax(pk, fmax(fabs(l), fabs(r)));
                    if (b < N / 2u)
                        e += (l * l + r * r) / 2, dl += l, n++;
                    else if (b >= N * 9u / 10u)
                        tail += (l * l + r * r) / 2;
                }
            }
            e = db(e / n), tail = db(tail / (N / 10u * CTL));
            if (ty < 0) {
                ref = e;
                break;
            }
            if (!s)
                ck(fabs(e - ref) < 5, "its defaults as loud as without it (dB)", name, e - ref);
            ck(20 * log10(pk) < 12, "a peak (dB)", name, 20 * log10(pk));
            ck(20 * log10(fabs(dl / n) + 1e-6) < -45, "an offset (dB)", name, 20 * log10(fabs(dl / n) + 1e-6));
            if (!rings || !s)
                ck(tail < (rings ? -18 : -60), "it dies out (dB)", name, tail);
        }
    }
}
static void lists(void)
{
    uint32_t e, k, i, n;
    bank_resolve();
    for (e = 0; e < NENGINES; e++)
        for (k = 0; k < ENGINES[e]->npresets; k++) {
            const char *s = ENGINES[e]->presets[k].name;
            for (i = 0, n = 0; i < NBANK; i++)
                n += BANK[i].e == e && bank_pi[i] == k;
            ck(n == 1u, "once in the list of sounds (times)", s, n);
            ck(strlen(s) <= 12u, "its name fits", s, (double)strlen(s));
            for (i = k + 1u, n = 0; i < ENGINES[e]->npresets; i++)
                n += !strcmp(s, ENGINES[e]->presets[i].name);
            ck(!n, "a name twice in one synth", s, n);
        }
    for (i = 0; i < NBANK; i++)
        ck(bank_pi[i] != 0xFFu, "in the list but not there", BANK[i].name, i);
    fav_live();
    for (k = 0; k < FAV_N; k++) {
        ck(fav[k] < NBANK, "the live set has it", LIVE_SET[k], fav[k]);
        for (i = 0, n = 0; i < NBANK; i++)
            n += str_eq(BANK[i].name, LIVE_SET[k]);
        ck(n == 1u, "one sound of this name", LIVE_SET[k], n);
    }
}
int main(void)
{
    lists();
    synths();
    effects();
    printf("library: %u checks, %u wrong\n", lib_cases, lib_fails);
    return lib_fails != 0;
}
