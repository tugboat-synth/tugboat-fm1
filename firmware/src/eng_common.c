/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* What several engines share, after dsp.c: in the base (engines.c) and in every module (../modules/module_sdk.h), which
 * carries its own copy of what it uses. No state here. */
static inline int32_t voice_amp(int32_t s, const vmod_t *m, uint32_t i) { return mulq15(mulq15(s, amp_at(m, i)), VOICE_FS); }
static inline int32_t soft_knee(int32_t y, int32_t k)   /* linear up to k, then only the peaks saturate */
{
    int32_t a = y < 0 ? -y : y;
    if (a <= k)
        return y;
    a = k + (softclip((a - k) * 2) >> 1);
    return y < 0 ? -a : a;
}
/* (0.9) the filter MODEL the engines with a low-pass of their own play (dsp.c fmod_*): P_FMODEL after the short duck
 * a change of it brings (fx.c mix_part1: no click), SVF in the groovebox */
static inline int32_t fm_model(const track_t *t)
{
#if TUGBOAT_SYNTH
    return t->fm_eff ? t->fm_eff : clamp(t->p[P_FMODEL], FM_SVF, FM_LAST);
#else
    (void)t;
    return FM_SVF;
#endif
}
/* (after Tugboat 1.2) UNISON's start-phase spread (voice.c unison_spread): r (Q32: a turn of the note at pitch p16,
 * 1/16 semitone) in turns of an oscillator d16 (1/16 semitone) above it, the share of the same time; per note */
static uint32_t uni_turns(uint32_t r, int32_t p16, int32_t d16)
{
    uint32_t b = pitch_inc((uint32_t)clamp(p16, 0, 2047));
    return b ? (uint32_t)(((uint64_t)r * pitch_inc((uint32_t)clamp(p16 + d16, 0, 2047))) / b) : r;
}
#if TUGBOAT_SYNTH
/* a per-block decay factor (Q16) from a time index (DECAY_K: per sample, to -60 dB in 5 ms .. 4 s) */
static int32_t acid_block_k(uint32_t idx)
{
    uint32_t k = DECAY_K[idx & 127u], i;
    for (i = 0; i < CTL_LOG2; i++)                   /* k^32: five squarings */
        k = (k * k) >> 16;
    return (int32_t)k;
}
#endif

enum { JW_SAW, JW_PLS, JW_SP };                      /* JUNO's WAVE (eng_juno.c), also for TYPE (ui_synth.c) */

/* ---- the HYBRID's oscillators and filter, also ACID's, STRINGS', MACRO's and JUNO's */
/* a state-variable filter that also gives the band and the high-pass (Simper; tsvf_coef's scaling) */
typedef struct { int32_t a1, a2, a3, k; } hsvf_t;
static inline void hsvf_coef(hsvf_t *c, int32_t cut, int32_t k)   /* cut 0..127 << 8; k damping, Q12 */
{
    int32_t i, g, den;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    den = 4096 + ((g * (g + k)) >> 12);
    c->a1 = (int32_t)((4096u << 13) / (uint32_t)den);
    c->a2 = (c->a1 * g) >> 12;
    c->a3 = (c->a2 * g) >> 12;
    c->k = k;
}
static inline int32_t hy_damp(int32_t res) { return 8192 - clamp(res, 0, 127) * 7600 / 127; }   /* 2.0 .. 0.145 */

/* one SVF stage over a buffer: one loop per output (the choice made once a block, not per sample). Inputs within
 * +-60000 (the mix is, by construction; hybrid_render bounds a filter's output going into another): with the states
 * clamped at +-150000 every product fits in 32 bits at any cutoff and resonance (checked over the whole table) */
/* Tugboat 0.2: the states saturate softly above 96000 (a tanh knee towards 150000) instead of being cut there:
 * a screaming resonance rounds off like an analog one instead of clipping */
static inline int32_t hsvf_sat(int32_t x)
{
    int32_t a;
    if ((uint32_t)(x + 96000) <= 192000u)
        return x;
    a = x < 0 ? -x : x;
    a = 96000 + ((softclip(((a - 96000) * 155) >> 8) * 54000) >> 15);   /* tanh((a - 96000) / 54000) */
    return x < 0 ? -a : a;
}
#define HSVF_ONE(OUT)                                                                                          \
    int32_t in = x[i], v3 = in - ic2;                                                                          \
    int32_t v1 = (a1 * ic1 + a2 * v3) >> 13;                                                                   \
    int32_t v2 = ic2 + ((a2 * ic1 + a3 * v3) >> 13);                                                           \
    ic1 = hsvf_sat(2 * v1 - ic1);                                                                              \
    ic2 = hsvf_sat(2 * v2 - ic2);                                                                              \
    x[i] = (OUT)
#define HSVF_LOOP(OUT) EACH4(i, n, {HSVF_ONE(OUT);})
static void hsvf_run(const hsvf_t *c, int32_t *x, uint32_t n, int32_t *st, uint32_t mode)   /* 0 LP .. 4 PEAK */
{
    int32_t ic1 = st[0], ic2 = st[1], a1 = c->a1, a2 = c->a2, a3 = c->a3, k = c->k;
    uint32_t i;
    switch (mode) {
    case 0: HSVF_LOOP(v2) break;
    case 1: HSVF_LOOP(v1) break;
    case 2: HSVF_LOOP(in - ((k * v1) >> 12) - v2) break;
    case 3: HSVF_LOOP(in - ((k * v1) >> 12)) break;
    default: HSVF_LOOP(2 * v2 - in + ((k * v1) >> 12)) break;             /* LP - HP */
    }
    st[0] = ic1;
    st[1] = ic2;
}

/* a band-limited saw (osc_saw's polyBLEP): one test a sample for "near the wrap" (ph within inc of it, either
 * side: ph + inc wraps below 2 inc), the residual only there */
static inline int32_t hy_saw(uint32_t ph, uint32_t inc)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    if (ph + inc < (inc << 1))
        s -= blep(ph, inc);
    return s;
}

/* (26.1) the saws a run at a time: the test "near the wrap" once a run instead of once a sample (from ph the next sample
 * near it is ~ph / inc away, the ones before are the plain ramp), four samples a turn (a jump back costs ~9 cycles).
 * The same samples as hy_saw's, bit for bit. HY_RUNS: near NEAR do ONE, else K samples of ONE_PLAIN */
#define HY_SHORT 0x10000000u                         /* (above 2.7 kHz the runs are too short to pay) */
#define HY_NEAR(ph, inc) ((ph) + (inc) < ((inc) << 1))
#define HY_RUNS(NEAR, TO, ONE, PLAIN)                                        \
    while (y < end) {                                                        \
        if (!inc || inc >= HY_SHORT || (NEAR)) {                             \
            ONE;                                                             \
            y++, ph += inc;                                                  \
        } else {                                                             \
            uint32_t r = ~(TO) / inc, left = (uint32_t)(end - y);            \
            if (r > left)                                                    \
                r = left;                                                    \
            for (; r >= 4u; r -= 4u) {                                       \
                PLAIN; y++, ph += inc;                                       \
                PLAIN; y++, ph += inc;                                       \
                PLAIN; y++, ph += inc;                                       \
                PLAIN; y++, ph += inc;                                       \
            }                                                                \
            for (; r; r--) {                                                 \
                PLAIN; y++, ph += inc;                                       \
            }                                                                \
        }                                                                    \
    }
static uint32_t hy_saw_add(int32_t *y, uint32_t n, uint32_t ph, uint32_t inc)   /* y += saw; the phase after */
{
    int32_t *end = y + n;
    HY_RUNS(HY_NEAR(ph, inc), ph, *y += hy_saw(ph, inc), *y += (int32_t)(ph >> 16) - 32768)
    return ph;
}
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define hy_saw_run MODH->saw
#else
static uint32_t hy_saw_run(int32_t *y, uint32_t n, uint32_t ph, uint32_t inc)   /* y = saw */
{
    int32_t *end = y + n;
    HY_RUNS(HY_NEAR(ph, inc), ph, *y = hy_saw(ph, inc), *y = (int32_t)(ph >> 16) - 32768)
    return ph;
}
#endif
/* y = a pulse, two saws pw apart: the next wrap is the one of the higher phase */
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define hy_pulse_run MODH->pulse
#else
static uint32_t hy_pulse_run(int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, uint32_t pw)
{
    int32_t *end = y + n;
    HY_RUNS(HY_NEAR(ph, inc) || HY_NEAR(ph + pw, inc), (ph > ph + pw ? ph : ph + pw),
            *y = (hy_saw(ph, inc) - hy_saw(ph + pw, inc)) >> 1, *y = ((int32_t)(ph >> 16) - (int32_t)((ph + pw) >> 16)) >> 1)
    return ph;
}
#endif
/* a saw towards a square by x (Q15). In a run the square is flat: c */
static inline int32_t hy_sawsq(uint32_t ph, uint32_t inc, int32_t x)
{
    int32_t a = hy_saw(ph, inc);
    return a + mulq15(((a - hy_saw(ph + 0x80000000u, inc)) >> 1) - a, x);
}
static uint32_t hy_sawsq_run(int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, int32_t x)
{
    int32_t *end = y + n, a;
    HY_RUNS(HY_NEAR(ph, inc) || HY_NEAR(ph + 0x80000000u, inc), ph | 0x80000000u, *y = hy_sawsq(ph, inc, x),
            (a = (int32_t)(ph >> 16) - 32768, *y = a + mulq15((a < 0 ? -16384 : 16384) - a, x)))
    return ph;
}
#if TUGBOAT_SYNTH
/* STRINGS' and MACRO's: a register added to acc at level g: a saw, towards a square with SHP (x Q15: 0 saw .. 32767 square) */
static void str_reg(int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, int32_t x, int32_t g)
{
    int32_t *end = y + n, a;
    if (!g)
        return;
    if (!x) {
        HY_RUNS(HY_NEAR(ph, inc), ph, *y += mulq15(hy_saw(ph, inc), g), *y += mulq15((int32_t)(ph >> 16) - 32768, g))
        return;
    }
    HY_RUNS(HY_NEAR(ph, inc) || HY_NEAR(ph + 0x80000000u, inc), ph | 0x80000000u, *y += mulq15(hy_sawsq(ph, inc, x), g),
            (a = (int32_t)(ph >> 16) - 32768, *y += mulq15(a + mulq15((a < 0 ? -16384 : 16384) - a, x), g)))
}
#endif
