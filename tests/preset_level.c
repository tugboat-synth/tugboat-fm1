/* SPDX-License-Identifier: GPL-3.0-only */
/* Every factory preset plays a phrase that fits it (a bass line, held chords, comping or a melody), 4.75 s each, through
 * the whole mix (sends, master), for tools/level_presets.py. MASTER is at 1/32 and the result scaled back: what is
 * measured is the sound before the limiter (26.1; it was after it: a pluck the limiter flattened looked "quiet" and was
 * turned up further).
 *   argv[1]: the list: engine, preset, role, loudness (LUFS, ITU-R BS.1770 gated), peak (dB over the limiter's
 *   threshold), name; argv[2] (optional): a mono WAV at the real level, limiter and all
 *   cc -O2 -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/preset_level.c -lm -o build/host/preset_level */
#define main hostsim_main
#include "hostsim.c"
#undef main

enum { R_BASS, R_HELD, R_COMP, R_MELODY, R_ONE, R_BEAT };
static int has(const char *n, const char *w) { return strstr(n, w) != 0; }
static int role_of(const char *n)
{
    static const struct { const char *n; uint8_t r; } BY[] = {        /* (26.1: names that say something else) */
        {"MINI FAT", R_BASS}, {"GROWL", R_BASS}, {"WORSHIP BASS", R_BASS}, {"FM SOLID", R_BASS}, {"DX SOLID", R_BASS},
        {"FM GROWL", R_BASS}, {"DEEP GROWL", R_BASS}, {"SQUELCH", R_BASS}, {"DEEP 303", R_BASS}, {"RUBBER BASS", R_BASS}, {"NIGHT DRIVE", R_BASS}, {"MOOG FUNK", R_BASS}, {"SLOW GROWL", R_BASS}, {"DEEP GROWL", R_BASS}, {"DX SOLID", R_BASS}, {"NEW WAVE", R_BASS}, {"DEEP HOUSE", R_BASS}, {"FANFARE", R_COMP}, {"ROCK GUITAR", R_COMP}, {"FILM BRAAM", R_ONE}, {"CHURCH PIANO", R_COMP}, {"SPACE SOLINA", R_HELD}, {"CRYSTAL PAD", R_HELD},
        {"GRAND PIANO", R_COMP}, {"UPRIGHT", R_COMP}, {"HONKY TONK", R_COMP}, {"STAGE 80", R_COMP}, {"BRIGHT GRAND", R_COMP},
        {"SUITCASE", R_COMP}, {"DX E.PIANO", R_COMP}, {"DX E.PIANO 2", R_COMP}, {"DX REED EP", R_COMP}, {"SOFT EP", R_COMP},
        {"WORSHIP EP", R_COMP}, {"FUNKY WAH", R_COMP}, {"HARPSICHORD", R_COMP}, {"HARPSI 8+4", R_COMP}, {"LUTE", R_COMP},
        {"REGGAE ORGAN", R_COMP}, {"SOLINA", R_HELD}, {"VIOLINS", R_HELD}, {"CELLOS", R_HELD}, {"DARK ENS", R_HELD}, {"SOFT FLUTES", R_HELD}, {"CELESTE", R_HELD},
        {"TRUMPET STOP", R_HELD}, {"PEDAL 16", R_BASS}, {"TREMULANT", R_HELD}, {"HARMONIUM", R_HELD}, {"CHAPEL", R_HELD}, {"DX ORGAN 2", R_HELD},
        {"TAPE CELLO", R_HELD}, {"WORN TAPE", R_HELD}, {"FANTASY", R_HELD}, {"SOUNDTRACK", R_HELD}, {"NOTCH SWEEP", R_HELD}, {"CHARIOTS", R_HELD},
        {"VECTOR SWEEP", R_HELD}, {"WT SWEEP", R_HELD}, {"HARMONICS", R_HELD}, {"SAW ENSEMBLE", R_HELD}, {"SAMPLE CHOIR", R_HELD},
        {"FAT STAB", R_COMP}, {"STR STAB", R_COMP}, {"BIG DROP", R_COMP}, {"80S HITS", R_COMP},
        {"NOISE RISER", R_HELD}, {"VOX HUMANA", R_HELD}, {"PIZZ CHOIR", R_MELODY}, {"SPACE SOLINA", R_HELD}, {"GLASS VOICES", R_HELD}, {"UNIVERSE", R_HELD}, {"TUTTI ORGAN", R_HELD},
        {"PALE ORGAN", R_HELD}, {"COMBO ORGAN", R_COMP}, {"PHASE RHODES", R_COMP}, {"FANFARE", R_COMP}, {"ORCH HIT", R_COMP}, {"TEAROUT", R_BASS}, {"MOOG FUNK", R_BASS},
        {"DISCO MOTOR", R_BASS}, {"GROWL SWEEP", R_BASS}, {"WIDE REESE", R_BASS}, {"WHOOSH", R_HELD}, {"HARP", R_MELODY}, {"STRUM", R_MELODY}, {"STR PLUCK", R_MELODY}};
    uint32_t i;
    for (i = 0; i < NELEM(BY); i++)
        if (!strcmp(n, BY[i].n))
            return BY[i].r;
    if (has(n, "BASS") || has(n, "808") || has(n, "TAURUS") || has(n, "ACID") || has(n, "REESE") || has(n, "WOBBLE") || has(n, "SUB") || has(n, "BOOM"))
        return R_BASS;
    if (has(n, "PAD") || has(n, "STR") || has(n, "CHOIR") || has(n, "OOH") || has(n, "ORGAN") || has(n, "ORGN") || has(n, "GOSPEL") ||
        has(n, "B3") || has(n, "CLOUD") || has(n, "HAZE") || has(n, "ATMOS") || has(n, "ENSEMBLE") || has(n, "DRONE") ||
        has(n, "SHIMMER") || has(n, "OCEAN") || has(n, "RISER") || has(n, "WIND") || has(n, "HISS") || has(n, "VINYL") ||
        has(n, "RAIN") || has(n, "BOWL") || has(n, "BOW") || has(n, "TANPURA") || has(n, "HALO") || has(n, "SWELL") ||
        has(n, "VOWEL") || has(n, "GLASS HARP"))                 /* (0.9: GRAIN's and SAMPLE's slow pads) */
        return R_HELD;
    if ((has(n, "STAB") && !has(n, "HORN") && !has(n, "STRING")) || has(n, "CHORD"))
        return R_ONE;                                  /* TRIO stabs: one key plays the chord */
    if (has(n, "RHODES") || has(n, "WURLI") || has(n, "CLAV") || has(n, "KEYS") || has(n, "STAB") || has(n, "PNO") || has(n, "PIANO") ||
        has(n, "VIBES") || has(n, "BRASS") || has(n, "HORN") || has(n, "ACCORDION") || has(n, "POLY"))
        return R_COMP;
    return R_MELODY;
}

typedef struct { uint8_t step, note, len; } ev_t;   /* 1/16 steps at 100 BPM */
static const ev_t BASS[] = {{0, 36, 3}, {4, 36, 1}, {6, 43, 2}, {8, 41, 3}, {12, 39, 2}, {14, 38, 2},
                            {16, 36, 3}, {20, 36, 1}, {22, 43, 2}, {24, 46, 3}, {28, 43, 4}};
static const ev_t MELODY[] = {{0, 72, 2}, {2, 75, 2}, {4, 77, 3}, {8, 79, 2}, {10, 77, 2}, {12, 75, 4},
                              {16, 72, 2}, {18, 70, 2}, {20, 72, 3}, {24, 67, 4}, {28, 70, 2}, {30, 72, 2}};
static const uint8_t CHORD[2][4] = {{60, 63, 67, 70}, {58, 62, 65, 68}};   /* Cm7, Bb7sus-ish */
static const uint8_t COMP[] = {0, 3, 6, 10, 12, 16, 19, 22, 26, 28};

static uint8_t held[128];
static uint32_t off_at[128];
static void play(uint32_t note, uint32_t vel, uint32_t off)
{
    trk_note_on(&trk[0], note, vel);
    held[note] = 1;
    off_at[note] = off;
}

#define SEG ((FS * 9u / 2u) / CTL * CTL + (FS / 4u) / CTL * CTL)
static double seg[SEG], kw[SEG];
/* BS.1770: K-weighting, 400 ms blocks every 100 ms, the absolute and the relative gate */
static double loudness(void)
{
    double x1 = 0, x2 = 0, y1 = 0, y2 = 0, z1 = 0, z2 = 0, s, g = -70, b[64];
    uint32_t i, k, n = 0, m, w = FS * 4u / 10u, pass;
    for (i = 0; i < SEG; i++) {
        double x = seg[i], z, y = 1.53512485958697 * x - 2.69169618940638 * x1 + 1.19839281085285 * x2 +
                                  1.69065929318241 * y1 - 0.73248077421585 * y2;
        z = y - 2 * y1 + y2 + 1.99004745483398 * z1 - 0.99007225036621 * z2;
        x2 = x1, x1 = x, y2 = y1, y1 = y, z2 = z1, z1 = z;
        kw[i] = z * z;
    }
    for (i = 0; i + w < SEG && n < 64u; i += FS / 10u) {
        for (s = 0, k = 0; k < w; k++)
            s += kw[i + k];
        b[n++] = s / w;
    }
    for (pass = 0;; pass++) {
        for (s = 0, m = 0, i = 0; i < n; i++)
            if (10 * log10(b[i] + 1e-30) - 0.691 > g)
                s += b[i], m++;
        if (!m)
            return -99;
        s = 10 * log10(s / m) - 0.691;
        if (pass)
            return s;
        g = s - 10;
    }
}

int main(int argc, char **argv)
{
    FILE *rep = argc > 1 ? fopen(argv[1], "w") : 0, *w = argc > 2 ? fopen(argv[2], "wb") : 0;
    const int32_t up = argc > 2 ? 1 : 32;
    uint32_t frames = 0, at_ = 0, e, pi, b, n, i;
    const uint32_t step = FS * 60u / 100u / 4u, nb = (FS * 9u / 2u) / CTL, tail = (FS / 4u) / CTL;
    int32_t o[2 * CTL];
    double pk = 0;
    if (!rep || (argc > 2 && !w))
        return 1;
    if (w)
        wav_hdr(w, 0);
    for (e = 0; e < NENGINES; e++)
        for (pi = 0; pi < ENGINES[e]->npresets; pi++) {
            const char *name = ENGINES[e]->presets[pi].name;
            int role = role_of(name);
#if TUGBOAT_SYNTH
            if (e == ENGI_DRUMS)
                role = R_BEAT;
            else if (e == ENGI_ACID)                                /* Tugboat's engines: by what they are */
                role = has(name, "LEAD") ? R_MELODY : R_BASS;
            else if (e == ENGI_STRINGS)
                role = R_HELD;
            else if (e == ENGI_MACRO && ENGINES[e]->presets[pi].e[0] == 0)   /* CHORD: one key, a chord */
                role = R_ONE;
#endif
            host_tracks_init();
            song.master_q12 = 4096 / up;
            song.g[G_BPM] = 100;
            host_preset(&trk[0], e, pi);
            song.sel = 0;
            memset(held, 0, sizeof held);
            for (b = 0; b < FS / CTL; b++)                    /* the last one's sends die out (not kept) */
                mix_block(o, CTL);
            at_ = 0, pk = 0;
            for (b = 0; b < nb + tail; b++) {
                uint32_t s0 = b * CTL, s1 = s0 + CTL, st;
                for (n = 0; n < 128u; n++)
                    if (held[n] && (off_at[n] < s1 || b >= nb)) {
                        trk_note_off(&trk[0], n);
                        held[n] = 0;
                    }
                for (st = 0; st < 32u && b < nb; st++) {
                    uint32_t at = st * step;
                    if (at < s0 || at >= s1)
                        continue;
                    if (role == R_BASS || role == R_MELODY) {
                        const ev_t *ev = role == R_BASS ? BASS : MELODY;
                        uint32_t ne = role == R_BASS ? sizeof BASS / sizeof BASS[0] : sizeof MELODY / sizeof MELODY[0];
                        for (i = 0; i < ne; i++)
                            if (ev[i].step == st)
                                play(ev[i].note, 100, at + ev[i].len * step - step / 4u);
                    } else if (role == R_BEAT) {                 /* kick, snare, hats */
                        static const char K[] = "x..x..x...x.....", N[] = "....x.......x..x", H[] = "x.x.x.x.x.x.x...";
                        if (K[st & 15u] == 'x') play(36, 110, at + step);
                        if (N[st & 15u] == 'x') play(38, 105, at + step);
                        if (H[st & 15u] == 'x') play(42, 90, at + step);
                        if ((st & 15u) == 14u) play(46, 90, at + step);
                    } else if (role == R_HELD) {
                        if (st == 0 || st == 16)
                            for (i = 0; i < 4u; i++)
                                play(CHORD[st / 16u][i], 90, at + 15u * step);
                    } else {
                        for (n = 0; n < sizeof COMP; n++)
                            if (COMP[n] == st)
                                for (i = 0; i < (role == R_ONE ? 1u : 4u); i++)
                                    play(CHORD[st / 16u][i], 95, at + 2u * step - step / 3u);
                    }
                }
                mix_block(o, CTL);
                for (i = 0; i < CTL; i++) {
                    double l = o[2 * i] / 32768.0 * up, r = o[2 * i + 1] / 32768.0 * up;
                    l = fabs(l), r = fabs(r), pk = l > pk ? l : pk, pk = r > pk ? r : pk;
                    if (at_ < SEG)
                        seg[at_++] = (o[2 * i] + o[2 * i + 1]) / 65536.0 * up;
                    if (w)
                        wav_put(w, o[2 * i], o[2 * i + 1]);
                    frames++;
                }
            }
            fprintf(rep, "%u %u %d %.2f %.2f %s\n", e, pi, role, loudness(), 20 * log10(pk * 32768.0 / LIM_T + 1e-9), name);
        }
    if (w) {
        fseek(w, 0, SEEK_SET);
        wav_hdr(w, frames);
        fclose(w);
    }
    fclose(rep);
    return 0;
}
