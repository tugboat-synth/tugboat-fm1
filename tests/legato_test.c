/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* Every bass and lead that plays one note at a time: a key pressed while the last one is held is about as loud as the same
 * key pressed on its own, with and without GLIDE. Heard above 400 Hz too: a closed filter leaves only the bottom */
#include "editor_host.c"
static float rec[FS * 2]; static uint32_t N;
static void go(uint32_t ms)
{
    int32_t o[2 * CTL];
    uint32_t n = FS / 1000 * ms / CTL, i;
    while (n--) {
        mix_block(o, CTL);
        fm6_poll();
        for (i = 0; i < CTL && N < FS * 2; i++)
            rec[N++] = (o[2 * i] + o[2 * i + 1]) / 2.f;
    }
}
static void key(int n, int v) { midi_in_q[mi_w % MQ] = (v ? 0x9u : 0x8u) | (v ? 0x90u : 0x80u) << 8 | (uint32_t)n << 16 | (uint32_t)v << 24; mi_w++; }
static double loud(uint32_t a)                       /* the bottom counts a third */
{
    double s = 0, z = rec[a], k = 1 - exp(-2 * M_PI * 400 / FS);
    uint32_t i;
    for (i = a; i < N; i++) {
        double h;
        z += k * (rec[i] - z), h = rec[i] - z + z / 3, s += h * h;
    }
    return 10 * log10(s / (N - a) + 1e-3);
}
int main(void)
{
    uint32_t i, gl, up, n = 0, bad = 0, b[FAV_N];
    harness_init();
    settings.magic = SETTINGS_MAGIC;
    go_home(), ui_frame(), bank_resolve();
    for (i = 0; i < NBANK; i++) {
        double worst = 0;
        if (BANK[i].kind != BK_BASS && BANK[i].kind != BK_LEAD)
            continue;
        song.master_q12 = 512;
        preset_go(fav_list(b) + i);
        if (TSEL->p[P_VOICE] < V_MONO || TSEL->p[P_VOICE] > V_UNISON)
            continue;
        for (gl = 0; gl < 2; gl++)
            for (up = 5; up <= 12; up += 7) {
                int lo = (BANK[i].kind == BK_BASS ? 48 : 60), hi = lo + (int)up;
                double one, two;
                uint32_t a;
                if (gl)
                    TSEL->p[P_GLIDE] = 50;
                N = 0, go(600), N = 0, key(hi, 100), go(350), one = loud(0), key(hi, 0);
                N = 0, go(900), N = 0, key(lo, 100), go(370), a = N, key(hi, 100), go(350), two = loud(a);
                key(lo, 0), key(hi, 0), go(20);
                worst = two - one < worst ? two - one : worst;
            }
        n++;
        if (worst < -9)
            bad++, printf("  %s: %.1f dB when held over FAIL\n", BANK[i].name, worst);
    }
    printf("held-over keys: %u basses and leads, %u bad\n", n, bad);
    return bad != 0 || n < 20;
}
