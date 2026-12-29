/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* What the synths of the 26.1 library share (eng_phat.c ..): levels, intervals, envelopes in log2, and waves added up from
 * harmonics. In the base's build without modules and in every module of them. Signals: a loud voice peaks around +-32767 */
#ifndef ENG_LIB_C
#define ENG_LIB_C
#include "fx_common.c"
static void nw_zero(void *p, uint32_t n)                                             /* (a module has no memset; halves: a delay line is no word's) */
{
    uint16_t *w = p;
    for (n >>= 1; n--; w++) {
        *w = 0;
        __asm__ volatile("" ::: "memory");                                           /* (or the compiler calls memset here) */
    }
}
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define nw_out MODH->out
#else
static __attribute__((noinline)) int32_t nw_knee(int32_t x) { return soft_knee(x, 24000); }
static void nw_out(int32_t *out, const int32_t *y, uint32_t n, const vmod_t *m)
{
    uint32_t i;
    int32_t d = m->amp1 - m->amp0, a = d < 0 ? CTL - 1 : 0;                          /* (dsp.c amp_at, step by step) */
    EACH4(i, n, {
        int32_t x = clamp(y[i], -131072, 131071);
        if (__builtin_expect(x > 24000 || x < -24000, 0))
            x = nw_knee(x);
        out[i] += mulq15(mulq15(x, m->amp0 + (a >> CTL_LOG2)), VOICE_FS);
        a += d;
    })
}
#endif
static inline int nw_silent(const voice_t *v) { return !v->env && !v->env_out; }    /* the note starts from silence */
#define nw_ix(t, v) ((uint32_t)((v) - (t)->v) % NVOICE)
static inline int32_t nw_key(const voice_t *v, int32_t track)                        /* the cutoff follows the key: 256 all of it */
{
    return ((v->pitch16 - 60 * 16) * track) >> 4;
}
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define nw_semi MODH->semi
#else
static uint32_t nw_semi(uint32_t inc, int32_t st)                                    /* st semitones up, +-36 */
{
    uint32_t q = (pitch_inc((uint32_t)(960 + clamp(st, -36, 36) * 16)) << 3) / (pitch_inc(960) >> 11);    /* Q14 */
    return (uint32_t)(((uint64_t)inc * q) >> 14);
}
#endif
static inline uint32_t nw_cent(uint32_t inc, int32_t c16)                            /* c16 sixteenths of a cent up */
{
    return inc + (uint32_t)(int32_t)(((int64_t)inc * c16 * 2423) >> 26);
}
/* a time in blocks since the note began -> how far a sound that takes t60 ms to -60 dB has fallen (log2, Q8, <= 0) */
static int32_t nw_fall(uint32_t blk, uint32_t ms)
{
    uint32_t r = 121300000u / (ms < 20u ? 20u : ms);                                 /* Q8 a block, Q16 */
    int64_t d = ((int64_t)blk * r) >> 16;
    return d > 3584 ? -3584 : -(int32_t)d;
}
static uint32_t nw_ms(int32_t v) { return (uint32_t)(20 + fx_p(v) * fx_p(v) * 3 / 8 + (fx_p(v) * fx_p(v) >> 7) * (fx_p(v) * fx_p(v) >> 7) / 8); }   /* a knob -> 20 ms .. 8 s */
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define nw_ladder MODH->ladder
#define nw_svf MODH->svf
#else
static void nw_ladder(int32_t *y, uint32_t n, int32_t cut, int32_t res, int32_t *ls)
{
    ladder_t f;
    int32_t s[4] = {ls[0], ls[1], ls[2], ls[3]};
    uint32_t i;
    ladder_coef(&f, cut, res);
    for (i = 0; i + 2u <= n; i += 2u) {
        y[i] = ladder_step(&f, y[i], s);
        y[i + 1u] = ladder_step(&f, y[i + 1u], s);
    }
    if (i < n)
        y[i] = ladder_step(&f, y[i], s);
    ls[0] = s[0], ls[1] = s[1], ls[2] = s[2], ls[3] = s[3];
}
#include "../hal/fm1_svf.h"       /* on the FM-1 its loop by hand (FM1_SVF_ASM) */
/* n samples of x through a filter: its low-pass to lp (x itself may be it), its band-pass to bp */
static __attribute__((unused, noinline)) void nw_svf(const fx_svf_t *c, fx_z2_t *zp, const int32_t *x, int32_t *lp, int32_t *bp, uint32_t n)
{
    fx_z2_t z = *zp;
#ifdef FM1_SVF_ASM
    if (n >= 4u) {
        int32_t a = z.a, b = z.b;
        FM1_SVF_RUN(c->a1, c->a2, c->a3, a, b, "1000000", x, lp, bp, n >> 2);
        z.a = a, z.b = b;
        x += n & ~3u, lp += n & ~3u, bp += n & ~3u, n &= 3u;
    }
#endif
    for (; n; n--)
        fx_svf_tick(c, &z, *x++, lp++, bp++);
    *zp = z;
}
#endif
/* y += b x g (Q15) */
static __attribute__((unused, noinline)) void nw_add(int32_t *y, const int32_t *b, uint32_t n, int32_t g)
{
    uint32_t i;
    EACH4(i, n, { y[i] += mulq15(b[i], g); })
}
/* a saw that starts again whenever the master's cycle does (hard sync), both steps corrected (polyBLEP, a sample late: *z).
 * The master's phase is mp, minc before the run */
static uint32_t nw_sync(int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, uint32_t mp, uint32_t minc, int32_t *z)
{
    int32_t cr[CTL + 1], i;
    uint32_t dm = (minc >> 15) + 1u, ds = (inc >> 15) + 1u;
    for (i = 0; i <= (int32_t)n; i++)
        cr[i] = 0;
    for (i = 0; i < (int32_t)n; i++) {
        uint32_t o = mp, was = ph;
        int32_t v, x, j = 0, q;
        mp += minc, ph += inc;
        if (mp < o) {
            x = (int32_t)(mp / dm);                                                  /* how long ago, Q15 of a sample */
            x = clamp(x, 0, 32767);
            was += inc - (uint32_t)(((uint64_t)inc * (uint32_t)x) >> 15);
            ph = (uint32_t)(((uint64_t)inc * (uint32_t)x) >> 15);
            j = -(int32_t)(was >> 16);
        } else if (ph < was) {
            x = clamp((int32_t)(ph / ds), 0, 32767);
            j = -65536;
        }
        if (j) {
            q = 32767 - x;
            cr[i] += (int32_t)(((int64_t)j * ((x * x) >> 15)) >> 16), cr[i + 1] -= (int32_t)(((int64_t)j * ((q * q) >> 15)) >> 16);
        }
        v = (int32_t)(ph >> 16) - 32768;
        y[i] = *z + cr[i];
        *z = v;
    }
    *z += cr[n];
    return ph;
}
/* a note's own randomness: from the voice's last one, its key and which voice it is, so no two notes are the same */
#define nw_seed(nz, t, v) ((nz) * 1664525u + ((v)->note + 128u * nw_ix(t, v) + 1u) * 2654435761u)
static inline int32_t nw_white(uint32_t *s) { return (int32_t)(fx_noise(s) >> 16) - 32768; }

/* ---- waves out of harmonics: six bands, an octave of them each (1, 2-3, 4-7 .. 32-63), a table a band. A note plays the bands that
 * fit below half the sampling rate, each with its own level (and decay, and pitch): bright low notes, nothing folded back, little
 * work. The tables are made on the FM-1, a few harmonics a block, beside those that play */
#define ADD_B 6u
#define ADD_N 1792u
static const uint16_t ADD_AT[ADD_B] = {0, 128, 256, 512, 768, 1280};
static const uint8_t ADD_LG[ADD_B] = {7, 7, 8, 8, 9, 9};
typedef struct {
    uint32_t want, have;             /* what they are made for (+ 1), what those that play were */
    uint8_t cur, h;                  /* the set that plays, the harmonic at work (0: none) */
    int16_t w[2][ADD_N];
} add_t;
/* amp: harmonic h's level, Q15 (1.0 its loudest: 0.4 of full scale). A few harmonics a block, so that a stop turned under a full
 * chord is never late: the new set plays 50 ms after; the first one, with nothing to hear yet, after 13. One begun is finished, so a
 * knob that keeps turning is heard on the way */
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define add_make MODH->add_make
#else
static void add_make(add_t *a, uint32_t key, int32_t (*amp)(uint32_t key, uint32_t h))
{
    int32_t left = a->have ? 512 : 2048;
    if (!a->h && a->want != key + 1u)
        a->want = key + 1u, a->h = 1;
    key = a->want - 1u;
    while (a->h && left > 0) {
        uint32_t h = a->h, b = 0, k, len;
        int32_t g = amp(key, h);
        int16_t *w;
        while (h >> (b + 1u))
            b++;
        len = 1u << ADD_LG[b], w = a->w[a->cur ^ 1u] + ADD_AT[b];
        if (h == 1u << b)
            nw_zero(w, len * sizeof *w);
        if (g) {
            uint32_t ph = h * h * 0x3A7F1D5Bu, inc = h << (32u - ADD_LG[b]);
            g = g * 13000 >> 15;
            EACH4(k, len, { w[k] = (int16_t)clamp(w[k] + ((osc_sine(ph) * g) >> 15), -32767, 32767); ph += inc; })
            left -= (int32_t)len;
        }
        left -= 128;                                                                 /* (amp has its price too) */
        if (++a->h > 63u)
            a->h = 0, a->cur ^= 1u, a->have = a->want;
    }
}
#endif
static inline int add_fits(uint32_t b, uint32_t inc) { return ((uint64_t)inc << (b + 1u)) - inc < 0x74000000u; }   /* its top harmonic < 20 kHz */
/* y += the bands b and b + 1 (as long as each other) at phase ph, at the levels g0 and g1 */
#ifdef MOD_SHARED
#define add_pair MODH->add_pair
#define add_band MODH->add_band
#define add_band2 MODH->add_band2
#else
static __attribute__((unused)) void add_pair(const add_t *a, uint32_t b, int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, int32_t g0, int32_t g1)
{
    const int16_t *w = a->w[a->cur] + ADD_AT[b], *z = w + (1u << ADD_LG[b]);
    uint32_t i, lg = ADD_LG[b], mask = (1u << lg) - 1u, sh = 32u - lg;
    g0 >>= 2, g1 >>= 2;                                                              /* (both together stay in 32 bits) */
    EACH4(i, n, {
        uint32_t k = ph >> sh; uint32_t q = (k + 1u) & mask;
        int32_t u = (w[k] * g0 + z[k] * g1) >> 13; int32_t x = (w[q] * g0 + z[q] * g1) >> 13;
        y[i] += u + (((x - u) * (int32_t)(ph << lg >> 19)) >> 13);
        ph += inc;
    })
}
/* y += band b at phase ph, the level from g0 to g1 (Q15, up to 65535) */
static void add_band(const add_t *a, uint32_t b, int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, int32_t g0, int32_t g1)
{
    const int16_t *w = a->w[a->cur] + ADD_AT[b];
    uint32_t i, lg = ADD_LG[b], mask = (1u << lg) - 1u, sh = 32u - lg;
    int32_t dg = (g1 - g0) / (int32_t)n;
    if (g0 < 3 && g1 < 3)
        return;
    for (i = 0; i < n; i++, ph += inc, g0 += dg) {
        uint32_t k = ph >> sh;
        int32_t u = w[k];
        u += ((w[(k + 1u) & mask] - u) * (int32_t)(ph << lg >> 17)) >> 15;
        y[i] += (u * g0) >> 15;
    }
}
/* y += the bands b and b + 1, each as add_band has it (one position for both, a third less work) */
static __attribute__((unused)) void add_band2(const add_t *a, uint32_t b, int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, const int32_t *g0, const int32_t *g1)
{
    const int16_t *w = a->w[a->cur] + ADD_AT[b], *z = w + (1u << ADD_LG[b]);
    uint32_t i, lg = ADD_LG[b], mask = (1u << lg) - 1u, sh = 32u - lg;
    int32_t p = g0[0], q = g0[1], dp = (g1[0] - p) / (int32_t)n, dq = (g1[1] - q) / (int32_t)n;
    if ((p < 3 && g1[0] < 3) || (q < 3 && g1[1] < 3)) {
        add_band(a, b, y, n, ph, inc, p, g1[0]);
        add_band(a, b + 1u, y, n, ph, inc, q, g1[1]);
        return;
    }
    EACH4(i, n, {
        uint32_t k = ph >> sh; uint32_t l = (k + 1u) & mask;
        int32_t f = (int32_t)(ph << lg >> 17); int32_t u = w[k]; int32_t v = z[k];
        u += ((w[l] - u) * f) >> 15;
        v += ((z[l] - v) * f) >> 15;
        y[i] += ((u * p) >> 15) + ((v * q) >> 15);
        ph += inc;
        p += dp;
        q += dq;
    })
}
#endif
#endif
