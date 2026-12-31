/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* Struck things, simulated: a hammer with a soft face flies into a string (or a tine, a reed) that swings in its modes, each a mass on
 * a spring with its own friction. While they touch, the face pushes back with a force that grows faster than it is squeezed, and all
 * modes feel it, sample by sample: how long they touch, and so how bright the note is, comes out of how hard it was played. After that
 * the modes ring on their own. In the base's build without modules and in the modules GRAND and TINES.
 * Units: a length 2^26 a millimetre, time a sample. A mode: v -= k x + d v, x += v. */
#ifndef ENG_MODAL_C
#define ENG_MODAL_C
#include "eng_lib.c"
#define MD_N 48u
typedef struct { int32_t x, v, k, d; int16_t in, g; } md_t;      /* k Q29, d Q31; in: its share at the hammer, Q14; g: at the ear, Q11 */
typedef struct {
    md_t m[MD_N];
    uint32_t inc, blk, nz;
    int32_t h, hv;                   /* the hammer: where, how fast */
    int32_t c, p, mu;                /* its face: log2 force at 1 mm, the exponent (Q8); its mass to half the string's, Q12 */
    int32_t z[4], low;               /* low: nobody hears a mode smaller than this */
    int32_t low2;                    /* one more low pass of an instrument's own */
    int16_t w1, w2, w3, w4;          /* .. and its levels */
    int32_t z4, z5;
    int32_t v0;                      /* how fast the hammer came */
    uint8_t nm, nb, hit, wait;       /* modes; the first nb only take from the hammer (the case); it touches; blocks until it is struck (UNISON) */
} md_voice;
static inline int32_t md_q(int32_t a, int32_t b, int sh) { return (int32_t)(((int64_t)a * b) >> sh); }
/* v at x between points of a table, step apart from x0 */
static int32_t md_at(const int16_t *t, uint32_t n, int32_t x, int32_t x0, int32_t step)
{
    int32_t i;
    x = clamp(x - x0, 0, (int32_t)(n - 1u) * step);
    i = x / step;
    return i >= (int32_t)n - 1 ? t[n - 1u] : t[i] + (t[i + 1] - t[i]) * (x - i * step) / step;
}
static uint32_t md_sqrt(uint32_t x)          /* down to the root by Newton, from above it: for x near 2^28, two or three steps */
{
    uint32_t r = 8193u + (x >> 15), q;
    while ((q = x / r) < r)
        r = (r + q) >> 1;
    return r;
}
/* no two strikes are the same: up to a either way, mostly near 0. MD_KEY: and no two keys, up to a either way, always the same for one */
#define MD_KEY(note, sh, a) ((int32_t)((uint32_t)(note) * 2654435761u << (sh)) / 65536 * (a) >> 15)
static __attribute__((unused, noinline)) int32_t md_vary(uint32_t *nz, int32_t a) { return ((nw_white(nz) + nw_white(nz)) >> 1) * a >> 15; }
#ifndef MOD_SHARED
/* 2^26 (x / 2^26)^(p / 256) 2^(c / 256), smooth to 1 in 10,000: steps in the force would be heard as hiss */
static int32_t md_force(uint32_t x, int32_t p, int32_t c)
{
    int32_t e = 0, f, l, m;
    while (x < 0x40000000u)
        x <<= 1, e--;
    f = (int32_t)(x >> 15) - 32768;                               /* log2 of 1 .. 2, Q15: a cubic, its ends exact */
    l = f + (int32_t)(((((int64_t)f * (32768 - f)) >> 15) * (14355 - ((f * 7756) >> 15) + (((f * f >> 15) * 2632) >> 15))) >> 15);
    l = (int32_t)((((int64_t)(e + 4) * 32768 + l) * p) >> 8) + c * 128 + 26 * 32768;      /* log2 of the result, Q15 */
    if (l < 0)
        return 0;
    e = l >> 15, f = l & 32767;
    m = 32768 + f - (int32_t)(((((int64_t)f * (32768 - f)) >> 15) * (9964 + ((f * 2593) >> 15))) >> 15);
    return e > 30 ? 0x3FFFFFFF : e >= 15 ? (e > 29 ? 0x3FFFFFFF : m << (e - 15)) : m >> (15 - e);
}
#endif
/* inc: a turn is 2^32; dec: how fast it dies, dB a second */
#ifdef MOD_SHARED                                /* (a module: the base's, module.h) */
#define md_add MODH->md_add
#else
static void md_add(md_voice *s, uint32_t inc, int32_t dec, int32_t in, int32_t g)
{
    md_t *m;
    int64_t t2;
    int32_t c, u;
    if (s->nm >= MD_N || inc > 0x55000000u)
        return;
    m = &s->m[s->nm++];
    u = (int32_t)(((uint64_t)inc * 1686629713u) >> 32);          /* 2 pi, Q28 */
    t2 = (int64_t)u * u >> 24;                                   /* Q32 */
    c = (int32_t)(t2 >> 6);                                      /* Q26: 1 - t/12 + t^2/360 */
    c = (1 << 26) - c / 12 + md_q(c, c, 26) / 360;
    m->k = (int32_t)((t2 * c) >> 29);
    m->d = clamp(dec, 0, 90000) * 11211;
    m->x = m->v = 0;
    m->in = (int16_t)clamp(in, -32767, 32767), m->g = (int16_t)clamp(g, -32767, 32767);
}
#endif
/* one that already swings: where it is, and how far it would swing from rest */
static __attribute__((unused)) void md_ring(md_voice *s, uint32_t inc, int32_t dec, int32_t x, int32_t a)
{
    uint32_t n = s->nm;
    md_add(s, inc, dec, 0, 0);
    if (s->nm > n)
        s->m[n].x = x, s->m[n].v = md_q(a, (int32_t)(((uint64_t)inc * 1686629713u) >> 32), 28);
}
static __attribute__((unused)) void md_hit(md_voice *s, int32_t v) { s->hv = s->v0 = v, s->h = 0, s->hit = v > 0; }
/* .. once it is well away: a string that swings back often finds it again, and then the note is quieter. Let go at the first gap,
 * a key was 6 to 8 dB louder now and then */
#define MD_AWAY(s) ((s)->v0 * 2)
#ifndef MOD_SHARED
/* the hammer lets go: from here a mode is as loud as its x */
static void md_free(md_voice *s)
{
    uint32_t j;
    for (j = 0; j < s->nm; j++) {
        md_t *m = &s->m[j];
        m->x = md_q(m->x, m->g, 11), m->v = md_q(m->v, m->g, 11);
    }
    s->hit = 0;
}
#endif
#ifdef MOD_SHARED
#define md_run MODH->md_run
#else
#include "../hal/fm1_modal.h"     /* on the FM-1 the two inner loops by hand (FM1_MODAL_ASM) */
/* one sample of a mode under the hammer (m), ringing on its own (sample q of w), and of two that ring */
#define MD_PUSH(M) { \
        int32_t x_ = (M)->x, in_ = (M)->in, v_ = (M)->v + (int32_t)(((int64_t)f2 * (in_ * 32768) - (int64_t)x_ * (M)->k) >> 29); \
        x_ += v_; \
        (M)->v = v_, (M)->x = x_; \
        at += (int64_t)x_ * in_; \
        o += (int64_t)x_ * (M)->g; \
    }
#define MD_RING(Q) { \
        v = (int32_t)(((int64_t)v * (d) - (int64_t)x * k) >> 29), x += v; \
        w[Q] += x; \
    }
#define MD_RING2(Q) { \
        v = (int32_t)(((int64_t)v * (d) - (int64_t)x * k) >> 29), x += v; \
        v2 = (int32_t)(((int64_t)v2 * (d2) - (int64_t)x2 * k2) >> 29), x2 += v2; \
        w[Q] += x + x2; \
    }
/* one sample of cnt modes under the hammer: MD_PUSH of each; at and o go on */
static __attribute__((noinline)) void md_push(md_t *m, uint32_t cnt, int32_t f2, int64_t *at_, int64_t *o_)
{
    int64_t at = *at_, o = *o_;
#ifdef FM1_MODAL_ASM
    if (cnt >= 2u) {
        FM1_MODAL_PUSH(m, cnt >> 1, f2, at, o);
        m += cnt & ~1u, cnt &= 1u;
    }
#endif
    for (; cnt; cnt--, m++)
        MD_PUSH(m)
    *at_ = at, *o_ = o;
}
/* q4 x 4 samples of two modes ringing: m[0], m[1] added to w */
static __attribute__((noinline)) void md_ring4(md_t *m, int32_t *w, uint32_t q4, int32_t k, int32_t k2)
{
    int32_t x = m[0].x, v = m[0].v, d = (1 << 29) - (m[0].d >> 2), x2 = m[1].x, v2 = m[1].v, d2 = (1 << 29) - (m[1].d >> 2);
#ifdef FM1_MODAL_ASM
    FM1_MODAL_RING(x, v, k, d, x2, v2, k2, d2, w, q4);
#else
    for (; q4; q4--, w += 4) {
        MD_RING2(0)
        MD_RING2(1)
        MD_RING2(2)
        MD_RING2(3)
    }
#endif
    m[0].x = x, m[0].v = v, m[1].x = x2, m[1].v = v2;
}
_Static_assert(sizeof(md_t) == 20u, "as hal/fm1_modal.h reads it");
static int32_t md_bent(int32_t k, int32_t bend)
{
    int64_t x = (int64_t)k * bend >> 28;
    return x > 0x70000000 ? 0x70000000 : (int32_t)x;
}
/* y += the modes. bend: the note's pitch now to the one it was struck at, squared, Q28 */
static void md_run(md_voice *s, int32_t *y, uint32_t n, int32_t bend)
{
    uint32_t i = 0, j;
    int64_t at = 0;
    if (s->hit)                                                 /* where the hammer finds the string: from here on kept in the loop */
        for (j = s->nb; j < s->nm; j++)
            at += (int64_t)s->m[j].x * s->m[j].in;
    for (; s->hit && i < n; i++) {
        int32_t f = 0, f2, xi = s->h - (int32_t)(at >> 14);
        int64_t o = 0;
        if (xi > 1024)
            f = md_force((uint32_t)xi, s->p, s->c);
        else if (s->hv < 0 && xi < -MD_AWAY(s)) {
            md_free(s);
            break;
        }
        f = f > s->hv + (s->hv >> 1) && s->hv > 0 ? s->hv + (s->hv >> 1) : f;    /* (a very hard face: no more than turns it round) */
        f = f > s->hv + s->v0 ? s->hv + s->v0 : f;               /* (and it never leaves faster than it came) */
        s->hv -= f, s->h += s->hv;
        f2 = md_q(f, s->mu, 12);
        md_push(s->m, s->nb, f2, &at, &o);                      /* (their friction: nothing, in these few milliseconds) */
        if (s->nb < s->nm)
            at = 0, md_push(s->m + s->nb, s->nm - s->nb, f2, &at, &o);
        y[i] += (int32_t)(o >> 11);
    }
    if (s->hit || i >= n)
        return;
    for (j = 0; j < s->nm; j += 2u) {                           /* two at a time, four samples a turn: the same sums, few jumps */
        md_t *m = &s->m[j], *m2 = j + 1u < s->nm ? m + 1 : 0;
        int32_t k = m->k, k2 = m2 ? m2->k : 0, *w = y + i;
        uint32_t q = n - i;
        if (bend != 1 << 28)
            k = md_bent(k, bend), k2 = md_bent(k2, bend);     /* (bent far up: a mode stays where it still swings) */
        if (m2 && q >= 4u)
            md_ring4(m, w, q >> 2, k, k2), w += q & ~3u, q &= 3u;
        if (q) {
            int32_t x = m->x, v = m->v, d = (1 << 29) - (m->d >> 2);
            uint32_t r;
            for (r = 0; r < q; r++)
                MD_RING(r)
            m->x = x, m->v = v;
            if (m2) {
                x = m2->x, v = m2->v, k = k2, d = (1 << 29) - (m2->d >> 2);
                for (r = 0; r < q; r++)
                    MD_RING(r)
                m2->x = x, m2->v = v;
            }
        }
    }
    if (!(s->blk & 7u))                                          /* the ones nobody hears any more: gone */
        for (j = 0; j < s->nm;) {
            md_t *m = &s->m[j];
            const int32_t low = s->low;
            if (m->x < low && m->x > -low && (int64_t)m->v * m->v < (((int64_t)low * low) >> 14) * (m->k >> 6) >> 9) {
                const md_t *l = &s->m[--s->nm];                  /* (field by field: a module has no memcpy) */
                m->x = l->x, m->v = l->v, m->k = l->k, m->d = l->d, m->in = l->in, m->g = l->g;
            } else
                j++;
        }
}
#endif
/* a strike takes most of what a core has in one block of sound. So notes that come at the same instant (no hand does that) are struck one
 * after the other, `apart` control blocks (0.73 ms each): how many this voice waits */
static __attribute__((unused)) uint8_t md_queue(const track_t *t, const md_voice *a, const md_voice *s, uint32_t apart)
{
    uint32_t i, w = 0, k = 0;
    for (i = 0; i < NVOICE; i++)
        k += &a[i] != s && t->v[i].active;
    if (apart > 3u)                                              /* closer while little rings, wider when much does: a small chord is tight, */
        apart = k < 3u ? apart - 1u : k > 5u ? apart + 2u : k > 4u ? apart + 1u : apart;   /* and the last strikes of a big one leave time for the effects */
    for (i = 0; i < NVOICE; i++)
        if (&a[i] != s && t->v[i].active) {
            uint32_t q = !a[i].inc ? a[i].wait + apart : a[i].blk < apart ? apart - a[i].blk : 0u;
            w = q > w ? q : w;
        }
    return (uint8_t)(w > 48u ? 48u : w);
}
/* out, as loud as the envelope says. No limit a note, unlike the other synths' nw_out: a hard blow is as loud as it is, the master sees to it */
static __attribute__((noinline, unused)) void md_out(int32_t *out, const int32_t *y, uint32_t n, const vmod_t *m)
{
    int32_t d = m->amp1 - m->amp0, a = d < 0 ? CTL - 1 : 0;
    uint32_t i;
    EACH4(i, n, {
        out[i] += fx_mul(y[i], ((m->amp0 + (a >> CTL_LOG2)) * VOICE_FS) >> 15);
        a += d;
    })
}
static int32_t md_bend(const md_voice *s, uint32_t inc)
{
    uint32_t a = s->inc, sh = 0;
    int32_t r;
    if (inc == a)
        return 1 << 28;
    while (!(a & 0x80000000u))
        a <<= 1, sh++;
    r = 32768 + (int32_t)clamp64(((int64_t)inc - s->inc) << sh >> 1, -0x7FFFFFFF, 0x7FFFFFFF) / (int32_t)(a >> 16);
    r = clamp(r, 8192, 65535);
    return (int32_t)((uint32_t)r * (uint32_t)r >> 2);
}
#endif
