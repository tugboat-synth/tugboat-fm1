/* SPDX-License-Identifier: GPL-3.0-only */
/* Every effect while something changes: put in, bypassed and taken out under a held tone, its knobs moved one step, the first note after
 * a rest, what is left after BYPASS, a ring that is let out. The measure of a click: the largest third difference of the sound. */
#define SIMRENDER_HOST
#define main sr_main
#include "simrender.c"
#undef main
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
static int32_t out[2][2 * 44100 * 8];
static uint32_t N, T, fails;
static double amp;
static void run(uint32_t nb)
{
    uint32_t i;
    int32_t l[CTL], r[CTL];
    while (nb--) {
        for (i = 0; i < CTL; i++, T++)
            l[i] = r[i] = (int32_t)lrint(sin(2 * M_PI * 220 / 44100 * T) * amp);
        fx_slots(l, r, CTL);
        for (i = 0; i < CTL && N < NELEM(out[0]); i++, N++)
            out[0][N] = l[i], out[1][N] = r[i];
    }
}
static void reset(double a)
{
    uint32_t i;
    sr_setup(0, 0);
    trk[0].p[P_LEVEL] = 112, trk[0].p[P_ED_FX] = 0, trk[0].p[P_MAC4] = 0;
    memset(&fx, 0, sizeof fx), memset(cho_buf, 0, sizeof cho_buf), memset(dly_buf, 0, sizeof dly_buf);
    memset(rev_line, 0, sizeof rev_line), memset(rev_ap, 0, sizeof rev_ap), memset(fs, 0, sizeof fs), memset(fs_cl, 0, sizeof fs_cl);
    fs_e = 32768, fs_still = FS_IDLE, fs_fb_on = 0, fs_lay = 0, pl.ready = 0, fs_lvl = 4096, beat_ph = 0, T = 0, amp = 0;
    run(2);
    for (i = 0; i < FX_SLOTS; i++)
        fx_set_type(i, FT_OFF);
    trk[0].p[P_LEVEL] = 112, trk[0].p[P_ED_FX] = 0;
    run(2);
    N = T = 0, amp = a;
}
static double jump(uint32_t a)
{
    double m = 0;
    uint32_t i, c;
    for (c = 0; c < 2u; c++)
        for (i = a < 3u ? 3u : a; i < N; i++) {
            double d = fabs((double)out[c][i] - 3. * out[c][i - 1] + 3. * out[c][i - 2] - out[c][i - 3]);
            m = d > m ? d : m;
        }
    return m;
}
static double peak(uint32_t a)
{
    double m = 0;
    uint32_t i;
    for (i = a; i < N; i++)
        m = fabs((double)out[0][i]) > m ? fabs((double)out[0][i]) : m;
    return m;
}
static void is(const char *fx, const char *what, double v, double max)
{
    if (v > max || getenv("ALL"))
        printf("fx change: %-6s %-34s %8.0f (at most %.0f)%s\n", fx, what, v, max, v > max ? " FAIL" : "");
    fails += v > max;
}
int main(void)
{
    uint32_t t, j, k, tested = 0;
    for (t = 1; t < FT_N; t++) {
        const char *nm = N_FXT[t];
        double still = 0;
        if (!fx_have((int32_t)t))
            continue;
        tested++;
        reset(30000);
        fx_set_type(0, t);
        run(1200), still = jump(700 * CTL);
        reset(30000);
        run(100), N = 0;
        fx_set_type(0, t);
        run(500), is(nm, "put in under a tone", jump(0), 2 * still + 1700);
        N = 0, song.g[G_FXM(0)] = FM_BYPASS;
        run(200), is(nm, "bypassed", jump(0), 2 * still + 1700);
        reset(5);                                       /* the first quiet note */
        fx_set_type(0, t);
        run(300), is(nm, "a whisper after a rest", peak(0), 1000);
        reset(60000);                                   /* loud, bypassed, silence, back, a whisper */
        fx_set_type(0, t);
        run(700), song.g[G_FXM(0)] = FM_BYPASS, run(30), amp = 0, run(6);
        song.g[G_FXM(0)] = (int16_t)fx_mode_def((int32_t)t), run(10), N = 0, amp = 20;
        run(300);
        if (fx_class((int32_t)t) < 2u || fx_class((int32_t)t) > 3u)   /* (a reverb or a delay may ring on) */
            is(nm, "old sound after BYPASS", peak(0), 3000);     /* (CHAIN, MUFF: the whisper itself, turned up) */
        for (j = 2; j < 5u; j++) {                      /* A B C by a step at a few places */
            const param_desc_t *d = fx_desc((int32_t)t, j - 2u);
            double w = 0, c;
            if (!d || d->names || d->fmt == F_ENUM || !strcmp(nm, "LOFI"))   /* (LOFI crackles by itself) */
                continue;
            for (k = 1; k < 4u; k++) {
                reset(30000);
                fx_set_type(0, t);
                song.g[G_FXT(0) + j] = (int16_t)(d->min + (d->max - d->min) * (int32_t)k / 4);
                run(700), still = jump(400 * CTL), N = 0;
                song.g[G_FXT(0) + j] += 1;
                run(60), c = jump(0) - 2 * still;
                w = c > w ? c : w;
            }
            is(nm, d->label, w, 1500);
        }
    }
    for (j = 0; j < 101u; j += 50u) {                    /* ROOM's PRE: that much later, the same room; the tank's old tail is not in it */
        uint32_t i, first[2] = {0, 0};
        for (k = 0; k < 2u; k++) {
            reset(30000);
            if (j)
                fx_set_type(0, FT_PLATE), run(400), fx_set_type(0, FT_OFF), amp = 0, run(200);
            fx_set_type(0, FT_ROOM), song.g[G_FXT(0) + 1] = 127, song.g[G_FXT(0) + 4] = (int16_t)(k ? j : 0);
            amp = 0, run(1400), N = T = 0, amp = 30000, run(1), amp = 0, run(500);
            for (i = 2u * CTL; i < N && fabs((double)out[0][i]) < 40; i++)
                ;
            first[k] = i;
        }
        is("ROOM", "PRE: ms off", fabs((first[1] - (double)first[0]) / 44.1 - j), 1.5);
    }
    for (t = FT_MOD1; t < FT_N; t++) {
        if (!strcmp(N_FXT[t], "ECHO")) {                 /* all three heads, FDBK 80 %: it dies away; the end of the knob howls, bounded */
            reset(30000);
            fx_set_type(0, t), song.g[G_FXT(0) + 1] = 127, song.g[G_FXT(0) + 3] = 100, song.g[G_FXT(0) + 4] = 127;
            run(1378), amp = 0, run(1378 * 3), N = 0, run(1378 * 4), N = 0, run(1378 * 4), N = 0, run(400);
            is("ECHO", "ALL, FDBK 80 %: left after 11 s", peak(0), 6000);
        }
        if (!strcmp(N_FXT[t], "STUTR")) {                /* a quarter at 90 BPM: 667 ms, not half of it */
            double best[2] = {1e9, 1e9};                 /* the nearest repeat: a quarter later, an 1/8 later */
            uint32_t i, L = 44100u * 60u / 90u, q;
            reset(30000);
            song.g[G_BPM] = 90, fx_set_type(0, t), song.g[G_FXT(0) + 1] = 127, song.g[G_FXT(0) + 2] = 0, song.g[G_FXT(0) + 3] = 127;
            for (i = 0; i < 1378u * 6u; i++)
                amp = 4000. + 26000. * ((i / 97u) % 7u) / 7., run(1);
            for (q = 0; q < 2u; q++)
                for (k = 0; k < 40u; k++) {
                    double e = 0, a = 1;
                    for (i = L * 5u / 4u; i < L * 7u / 4u; i++)
                        e += fabs((double)out[0][i] - out[0][i + (L >> q) + k - 20u]), a += fabs((double)out[0][i]);
                    best[q] = 100. * e / a < best[q] ? 100. * e / a : best[q];
                }
            is("STUTR", "1/4 at 90 BPM: repeats, % off", best[0], 5), is("STUTR", "and not after an 1/8 (0)", best[1] < 5., 0);
            song.g[G_BPM] = 120;
        }
        if (!strcmp(N_FXT[t], "STUTR")) {
            reset(30000);
            fx_set_type(0, t), song.g[G_FXT(0) + 3] = 64;
            run(1378 * 4), is("STUTR", "a slice repeats", jump(0), 3000);
        }
        if (!strcmp(N_FXT[t], "COMB")) {
            reset(30000);
            fx_set_type(0, t), song.g[G_FXT(0) + 3] = 127;
            run(700), amp = 0, run(600), N = 0, run(100);
            is("COMB", "its ring cut short (0: none)", peak(0) > 20 ? 0 : 1, 0);
        }
    }
    printf("fx change: %u effects, %u failed\n", tested, fails);
    return fails != 0 || tested < 50u;
}
