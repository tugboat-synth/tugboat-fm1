/* SPDX-License-Identifier: GPL-3.0-only */
/* What several effect modules share (../modules/fx_NAME.c), after dsp.c: in the base's build without modules and in every module.
 * Signals: a loud sound peaks around +-65536, never past +-262144 (fx_in). Cutoffs: SVF_G's scale, 30 Hz .. 16 kHz over 127 steps,
 * in 1/256 step: FXHZ(steps x 10) */
#ifndef FX_COMMON_C
#define FX_COMMON_C
#define FXHZ(s10) ((s10) * 256 / 10)
static inline int32_t fx_mul(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 15); }          /* any a, b Q15 */
static inline int32_t fx_in(int32_t x) { return clamp(x, -262144, 262143); }
static inline int32_t fx_p(int32_t v) { return clamp(v, 0, 127); }
static inline int32_t fx_abs(int32_t x) { return x < 0 ? -x : x; }
/* one-pole low-pass, z with 6 more bits (no dead band); k Q15 = 1 - e^(-2 pi f / FS): 100 Hz 464, 720 Hz 3194, 3 kHz 11391 */
static inline int32_t fx_lp(int32_t *z, int32_t x, int32_t k) { *z += fx_mul((x << 6) - *z, k); return *z >> 6; }
/* tanh with its knee at 65536 */
static inline int32_t fx_soft(int32_t x) { return softclip(clamp(x >> 1, -65536, 65535)) << 1; }
static inline int32_t fx_level(int32_t v) { return LEVEL_Q12[fx_p(v)]; }       /* F_DB: 112 is 0 dB; Q12. Once a block */
static inline int32_t fx_mul12(int32_t x, int32_t g) { return (int32_t)(((int64_t)x * g) >> 12); }
/* a two-pole filter: what the mode asks of one sample (64-bit: any level) */
typedef struct { int32_t a, b; } fx_z2_t;
typedef struct { int32_t a1, a2, a3, k; } fx_svf_t;
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define fx_svf(c, cut, k) MODH->svf_set(c, cut, k)
#else
static void fx_svf(fx_svf_t *c, int32_t cut, int32_t k)                 /* k damping Q12: 8192 no resonance, 5793 flat, 400 sharp */
{
    hsvf_t h;
    hsvf_coef(&h, cut, k);
    c->a1 = h.a1, c->a2 = h.a2, c->a3 = h.a3, c->k = k;
}
#endif
static inline void fx_svf_tick(const fx_svf_t *c, fx_z2_t *z, int32_t x, int32_t *lp, int32_t *bp)
{
    int32_t v3 = x - z->b;
    int32_t v1 = (int32_t)(((int64_t)c->a1 * z->a + (int64_t)c->a2 * v3) >> 13);
    int32_t v2 = z->b + (int32_t)(((int64_t)c->a2 * z->a + (int64_t)c->a3 * v3) >> 13);
    int32_t a = 2 * v1 - z->a, b = 2 * v2 - z->b;
    if (__builtin_expect((uint32_t)(a + 1000000) > 2000000u, 0))
        a = a < 0 ? -1000000 : 1000000;
    if (__builtin_expect((uint32_t)(b + 1000000) > 2000000u, 0))
        b = b < 0 ? -1000000 : 1000000;
    z->a = a, z->b = b;
    *lp = v2, *bp = v1;
}
#ifdef MOD_SHARED
#define fx_svf_run(c, z, x, lp, bp, n) MODH->svf(c, z, x, lp, bp, n)
#else
#include "../hal/fm1_svf.h"       /* on the FM-1 its loop by hand (FM1_SVF_ASM) */
static __attribute__((unused)) void fx_svf_run(const fx_svf_t *c, fx_z2_t *z, const int32_t *x, int32_t *lp, int32_t *bp, uint32_t n)
{
#ifdef FM1_SVF_ASM
    if (n >= 4u) {
        int32_t a = z->a, b = z->b;
        FM1_SVF_RUN(c->a1, c->a2, c->a3, a, b, "1000000", x, lp, bp, n >> 2);
        z->a = a, z->b = b;
        x += n & ~3u, lp += n & ~3u, bp += n & ~3u, n &= 3u;
    }
#endif
    for (; n; n--)
        fx_svf_tick(c, z, *x++, lp++, bp++);
}
#endif
static inline int32_t fx_svf_hp(const fx_svf_t *c, int32_t x, int32_t lp, int32_t bp) { return x - lp - (int32_t)(((int64_t)c->k * bp) >> 12); }
/* log2(x) and 2^x, Q8 (x >= 1; within 1 %) */
static int32_t fx_log2(uint32_t x)
{
    int32_t e = 0;
    uint32_t f;
    if (!x)
        return 0;
    while (x >= 512u)
        x >>= 1, e++;
    while (x < 256u)
        x <<= 1, e--;
    f = x - 256u;                                       /* log2(1 + f) ~ f + 0.343 f (1 - f) */
    return ((e + 8) << 8) + (int32_t)f + (int32_t)((f * (256u - f) * 88u) >> 16);
}
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define fx_exp2 MODH->exp2
#else
static int32_t fx_exp2(int32_t x)                       /* x Q8, -> Q15 (x 0: 32768), up to 2^5 */
{
    int32_t e, f, m;
    x = clamp(x, -14 * 256, 5 * 256 - 1);
    e = x >> 8, f = x & 255;
    m = 32768 + f * 128 - ((f * (256 - f) * 11285) >> 16);   /* 2^f ~ 1 + f - 0.344 f (1 - f) */
    return e < 0 ? m >> -e : m << e;
}
#endif
/* Drives bend the sound at twice the sample rate: what is bent there makes overtones over half the sample rate, and at the rate itself
 * they would fold back as tones that are in no scale. Up and down by a half-band filter of allpasses, four products a sample each way:
 * flat to 20 kHz, 53 dB down at 26 kHz, 70 from 28 kHz on */
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define fx_up2(z, x, y, n) MODH->up2(z, x, y, n)
#define fx_dn2(z, x, y, n) MODH->dn2(z, x, y, n)
#define fx_cut(z, l, n, k) MODH->cut(z, l, n, k)
#define fx_gain(g, to, u, n, lim) MODH->gain(g, to, u, n, lim)
#else
#define FX_AP(z, x, k) { int32_t o_ = (z)[0] + (int32_t)(((int64_t)((x) - (z)[1]) * (k)) >> 15); (z)[0] = (x), (z)[1] = o_, (x) = o_; }
static void fx_up2(int32_t *z, const int32_t *x, int32_t *y, uint32_t n)      /* x[n] -> y[2 n]; z[8], zero at first. x to +-2^26 */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t a = x[i] * 16, b = a;
        FX_AP(z, a, 2617)
        FX_AP(z + 2, a, 17870)
        FX_AP(z + 4, b, 9301)
        FX_AP(z + 6, b, 27342)
        y[2u * i] = a >> 4, y[2u * i + 1u] = b >> 4;
    }
}
static void fx_dn2(int32_t *z, const int32_t *x, int32_t *y, uint32_t n)      /* x[2 n] -> y[n] */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t a = x[2u * i + 1u] * 16, b = x[2u * i] * 16;
        FX_AP(z, a, 2617)
        FX_AP(z + 2, a, 17870)
        FX_AP(z + 4, b, 9301)
        FX_AP(z + 6, b, 27342)
        y[i] = (a + b) >> 5;
    }
}
static void fx_cut(int32_t *z, int32_t *l, uint32_t n, int32_t k)             /* what is under k (fx_lp's) taken out, fx_in first */
{
    uint32_t i;
    int32_t s = *z;
    EACH2(i, n, {                                       /* (n even) */
        int32_t x = fx_in(l[i]);
        s += fx_mul((x << 6) - s, k);
        l[i] = x - (s >> 6);
    })
    *z = s;
}
static void fx_gain(int32_t *g, int32_t to, int32_t *u, uint32_t n, int32_t lim)   /* u times g (Q12), gliding to to, within +-lim */
{
    int32_t v = *g, dg = (to - v) / (int32_t)n;
    uint32_t i;
    EACH2(i, n, {
        int32_t y;
        v += dg;
        y = (int32_t)(((int64_t)u[i] * v) >> 12);                     /* (32 bits hold it: u under 2^20 after fx_cut and fx_up2, g under 2^22) */
        u[i] = clamp(y, -lim, lim);
    })
    *g = v;
}
#endif
typedef struct { int32_t u[8], d[8]; } fx_x2_t;
static inline uint32_t fx_noise(uint32_t *s) { return *s = *s * 1664525u + 1013904223u; }
static inline int32_t fx_tri(uint32_t ph) { return (int32_t)((ph & 0x80000000u ? ~ph : ph) >> 15) - 32768; }   /* -32768 .. 32767 */
/* a line of int16 (the sound at a quarter): d samples Q8 before the one written last at w - 1; mask: length - 1 */
static inline int16_t fx_q(int32_t x) { return (int16_t)clamp(x >> 2, -32767, 32767); }
static inline int32_t fx_tap(const int16_t *b, uint32_t w, uint32_t d8, uint32_t mask)
{
    uint32_t i = w - 1u - (d8 >> 8);
    int32_t a = b[i & mask], c = b[(i - 1u) & mask];
    return (a << 2) + (((c - a) * (int32_t)(d8 & 255u)) >> 6);
}
/* a length of time by TEMPO in samples (inc: mod_beat's), k: 1/16 .. of a bar in 96ths */
static uint32_t fx_ticks(uint32_t inc, uint32_t k, uint32_t max)
{
    uint32_t bar96 = 0xFFFFFFFFu / (inc ? inc : 1u) / 96u, n = bar96 * k;
    while (n > max)
        n >>= 1;
    return n < 64u ? 64u : n;
}
static inline uint32_t fx_pick(int32_t v, uint32_t n) { return (uint32_t)fx_p(v) * n >> 7; }     /* a value of names: its part */
#endif
