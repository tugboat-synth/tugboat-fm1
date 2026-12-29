/* SPDX-License-Identifier: GPL-3.0-only */
/* Vector graphics (26.1): filled shapes from tools/gen_logo.py (the format: there) drawn into the canvas (gfx.c
 * cv_px, rows shifted by cv_oy), anti-aliased: 4 rows and 16 columns of coverage per pixel, the nonzero rule.
 * Each shape is one colour; lines and quadratic curves. A shape is walked once for its edges, a band of
 * rows at a time where it has many, and the rows then only look at those.
 *
 *   vg_draw(data, m)    (vg_draw_n: its first n shapes)
 *                       m: x' = (m[0] x + m[1] y) >> 16 + m[4], y' = (m[2] x + m[3] y) >> 16 + m[5]
 *                       (data units to 1/16 pixel: scale and rotate, then move) */

#define VG_MAXX 64u                                     /* crossings of a sub-row (more: the rest dropped) */

#define VG_EDGES 320u
#ifdef VG_HOST
static int16_t vg_e[VG_EDGES][4];
static uint16_t vg_now[VG_EDGES];
#else
static int16_t vg_e[VG_EDGES][4] __attribute__((section(".lowram")));   /* x0 y0 x1 y1, 1/16 pixel */
static uint16_t vg_now[VG_EDGES] __attribute__((section(".lowram")));      /* those that touch the next 8 rows */
#endif
static uint32_t vg_ne, vg_nn;                                   /* .. how many */
static int32_t vg_y0, vg_y1;                            /* the band they are of, 1/16 pixel */
static int16_t vg_acc[242];                            /* the coverage of the row, 0..64 a pixel */

typedef struct {
    int32_t xs[4][VG_MAXX];                             /* crossings per sub-row: x << 1 | (1: upward) */
    uint8_t n[4];
    int32_t y0;                                         /* the row's top, 1/16 pixel */
} vg_row_t;

static int16_t vg_16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
static void vg_edge(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    int32_t lo = y0 < y1 ? y0 : y1, hi = y0 < y1 ? y1 : y0;
    if (y0 == y1 || hi <= vg_y0 || lo >= vg_y1)
        return;
    if (vg_ne < VG_EDGES)
        vg_e[vg_ne][0] = vg_16(x0), vg_e[vg_ne][1] = vg_16(y0), vg_e[vg_ne][2] = vg_16(x1), vg_e[vg_ne][3] = vg_16(y1);
    vg_ne++;
}
/* where the edges cross the row's four sub-rows */
static void vg_cross(vg_row_t *r)
{
    uint32_t i, j, s;
    r->n[0] = r->n[1] = r->n[2] = r->n[3] = 0;
    for (j = 0; j < vg_nn; j++) {
        i = vg_now[j];
        int32_t y0 = vg_e[i][1], y1 = vg_e[i][3], lo = y0 < y1 ? y0 : y1, hi = y0 < y1 ? y1 : y0, x0, dx;
        if (hi <= r->y0 || lo >= r->y0 + 16)
            continue;
        x0 = vg_e[i][0], dx = vg_e[i][2] - x0;
        for (s = 0; s < 4u; s++) {                      /* sub-rows at 2, 6, 10, 14 / 16 */
            int32_t sy = r->y0 + 2 + (int32_t)s * 4;
            if (sy >= lo && sy < hi && r->n[s] < VG_MAXX) {
                int32_t x = x0 + (sy - y0) * dx / (y1 - y0);
                r->xs[s][r->n[s]++] = (x * 2) | (y1 < y0);
            }
        }
    }
}

/* one contour: its edges (e) or its bounds (bb); p points at its first point; returns the byte after it */
static const uint8_t *vg_contour(int e, const uint8_t *p, const int32_t *m, int32_t *bb)
{
    uint32_t n = *p++, k;
    int32_t x = (int16_t)(p[0] | p[1] << 8), y = (int16_t)(p[2] | p[3] << 8);
    int32_t fx = 0, fy = 0, px = 0, py = 0, cx = 0, cy = 0, ctl = 0, flags = 0;
    p += 4;
    for (k = 0; k <= n; k++) {
        int32_t tx, ty, on = 1;
        if (k && k < n) {
            if (!((k - 1u) & 7u))
                flags = *p++;
            on = !((flags >> ((k - 1u) & 7u)) & 1);
            x += (int8_t)p[0], y += (int8_t)p[1];
            p += 2;
        }
        if (k == n)
            tx = fx, ty = fy;                           /* (back to the first point) */
        else {
            tx = (((m[0] >> 2) * x + (m[1] >> 2) * y) >> 14) + m[4];   /* (32 bits: up to 8000 pixels) */
            ty = (((m[2] >> 2) * x + (m[3] >> 2) * y) >> 14) + m[5];
            if (bb) {
                if (tx < bb[0]) bb[0] = tx;
                if (tx > bb[2]) bb[2] = tx;
                if (ty < bb[1]) bb[1] = ty;
                if (ty > bb[3]) bb[3] = ty;
            }
        }
        if (!k) {
            fx = px = tx, fy = py = ty;
            continue;
        }
        if (!on) {
            cx = tx, cy = ty, ctl = 1;
            continue;
        }
        if (ctl && e) {                                 /* a quadratic: 2, 4 or 8 lines, never 1/16 pixel off */
            int32_t i, ax = px, ay = py, dx = px - 2 * cx + tx, dy = py - 2 * cy + ty, q;
            q = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
            q = q <= 16 ? 1 : q <= 64 ? 2 : 3;
            for (i = 1; i <= 1 << q; i++) {
                int32_t u = (1 << q) - i;
                int32_t bx = (u * u * px + 2 * u * i * cx + i * i * tx) >> (2 * q);
                int32_t by = (u * u * py + 2 * u * i * cy + i * i * ty) >> (2 * q);
                vg_edge(ax, ay, bx, by);
                ax = bx, ay = by;
            }
        } else if (e) {
            vg_edge(px, py, tx, ty);
        }
        px = tx, py = ty, ctl = 0;
    }
    return p;
}

#define VG_WHITE 0xF7BEu
static uint16_t vg_white = VG_WHITE;                    /* what the pictures' white is drawn in: another colour on paper (palette_use) */
static void vg_draw_n(const uint8_t *d, const int32_t *m, uint32_t ns)
{
    FT0;
    if (ns > *d)
        ns = *d;
    d++;
    while (ns--) {
        uint32_t col = (uint32_t)d[0] | (uint32_t)d[1] << 8, nc = d[2], k, s;
        if (col == VG_WHITE)
            col = vg_white;
        const uint8_t *c0 = d + 3, *p = c0;
        int32_t bb[4] = {0x7FFFFFFF, 0x7FFFFFFF, -0x7FFFFFFF, -0x7FFFFFFF}, y, ya, yb, xa, xb, to, band, from = 0, all;
        vg_row_t r;
        vg_y0 = (cv_by - cv_oy) * 16, vg_y1 = vg_y0 + (int32_t)cv_h * 16, vg_ne = 0;
        for (k = 0; k < nc; k++)                        /* the bounds, the edges (and where the next shape starts) */
            p = vg_contour(1, p, m, bb);
        all = vg_ne <= VG_EDGES;
        d = p;
        ya = bb[1] >> 4, yb = (bb[3] + 15) >> 4;
        if (ya < cv_by - cv_oy) ya = cv_by - cv_oy;
        if (yb > (int32_t)cv_h + cv_by - cv_oy) yb = (int32_t)cv_h + cv_by - cv_oy;
        xa = (bb[0] >> 4) + cv_ox, xb = ((bb[2] + 15) >> 4) + cv_ox;
        if (xa < cv_x0) xa = cv_x0;
        if (xb > cv_x1) xb = cv_x1;
        if (xa >= xb)
            continue;
        for (y = to = ya, band = yb - ya; y < yb; y++) {
            if (all && y == ya)
                from = y, to = yb;
            else if (y == to)
                for (;; band = (band + 1) / 2) {        /* the next band's edges; too many: a smaller band */
                    from = y;
                    to = y + band < yb ? y + band : yb;
                    vg_y0 = y * 16, vg_y1 = to * 16, vg_ne = 0;
                    for (p = c0, k = 0; k < nc; k++)
                        p = vg_contour(1, p, m, 0);
                    if (vg_ne <= VG_EDGES || band < 2)
                        break;
                }
            vg_ne = vg_ne > VG_EDGES ? VG_EDGES : vg_ne;
            if (y == from || !((y - from) & 7)) {
                int32_t a, b, t0 = y * 16, t1 = t0 + 128;
                for (vg_nn = k = 0; k < vg_ne; k++) {
                    a = vg_e[k][1], b = vg_e[k][3];
                    if ((a < t1 || b < t1) && (a > t0 || b > t0))
                        vg_now[vg_nn++] = (uint16_t)k;
                }
            }
            uint16_t *row = cv_px + (uint32_t)(y + cv_oy - cv_by) * cv_w;
            int32_t x, cov = 0;
            uint16_t sc = swap16(col);
            r.y0 = y * 16;
            vg_cross(&r);
            for (x = xa; x <= xb; x++)
                vg_acc[x] = 0;
            for (s = 0; s < 4u; s++) {
                int32_t *xs = r.xs[s], a, b, w = 0;
                for (a = 1; a < (int32_t)r.n[s]; a++)   /* (a few: insertion sort) */
                    for (b = a; b > 0 && xs[b - 1] > xs[b]; b--) {
                        int32_t t = xs[b]; xs[b] = xs[b - 1]; xs[b - 1] = t;
                    }
                for (a = 0; a + 1 < (int32_t)r.n[s]; a++) {
                    int32_t x0, x1, p0, p1;
                    w += (xs[a] & 1) ? 1 : -1;
                    if (!w)
                        continue;
                    x0 = (xs[a] >> 1) + cv_ox * 16, x1 = (xs[a + 1] >> 1) + cv_ox * 16;   /* inside from x0 to x1 (1/16 pixel) */
                    if (x0 < xa * 16) x0 = xa * 16;
                    if (x1 > xb * 16) x1 = xb * 16;
                    if (x0 >= x1)
                        continue;
                    p0 = x0 >> 4, p1 = x1 >> 4;
                    if (p0 == p1) {
                        vg_acc[p0] = (int16_t)(vg_acc[p0] + x1 - x0), vg_acc[p0 + 1] = (int16_t)(vg_acc[p0 + 1] - x1 + x0);
                    } else {
                        int32_t f = x0 & 15, l = x1 & 15;   /* (as differences: 16 - f, then 16s, then l) */
                        vg_acc[p0] = (int16_t)(vg_acc[p0] + 16 - f), vg_acc[p0 + 1] = (int16_t)(vg_acc[p0 + 1] + f);
                        vg_acc[p1] = (int16_t)(vg_acc[p1] - 16 + l), vg_acc[p1 + 1] = (int16_t)(vg_acc[p1 + 1] - l);
                    }
                }
            }
            for (x = xa; x < xb; x++) {
                uint32_t a = (uint32_t)(cov += vg_acc[x]), dst, rr, gg, bl;
                if (!a)
                    continue;
                if (a >= 64u) {
                    row[x] = sc;
                    continue;
                }
                dst = swap16(row[x]);                   /* (the canvas holds the LCD's byte order) */
                rr = ((dst >> 11) * (64u - a) + (col >> 11) * a) >> 6;
                gg = (((dst >> 5) & 63u) * (64u - a) + ((col >> 5) & 63u) * a) >> 6;
                bl = ((dst & 31u) * (64u - a) + (col & 31u) * a) >> 6;
                row[x] = swap16((rr << 11) | (gg << 5) | bl);
            }
        }
    }
    FT1(2);
}

static void vg_draw(const uint8_t *d, const int32_t *m) { vg_draw_n(d, m, 255u); }

#include "vg_logo.h"
static const int16_t VG_MARK_BOX[4] = VG_MARK_VB, VG_WORD_BOX[4] = VG_WORD_VB;

/* a transform: data units (SVG unit / 4) to 1/16 pixel, scaled by s (Q16: pixels per SVG unit), turned by
 * (sn, cs) (Q15), the data point (ox, oy) to the pixel (x, y) in 1/16 pixel */
static void vg_xform(int32_t *m, int32_t s, int32_t sn, int32_t cs, int32_t ox, int32_t oy, int32_t x, int32_t y)
{
    int32_t k = s * 4;                                  /* (x 16 / 4: data units to 1/16 pixel, Q16) */
    m[0] = (int32_t)(((int64_t)k * cs) >> 15), m[1] = -(int32_t)(((int64_t)k * sn) >> 15);
    m[2] = (int32_t)(((int64_t)k * sn) >> 15), m[3] = (int32_t)(((int64_t)k * cs) >> 15);
    m[4] = x - (int32_t)(((int64_t)m[0] * ox + (int64_t)m[1] * oy) >> 16);
    m[5] = y - (int32_t)(((int64_t)m[2] * ox + (int64_t)m[3] * oy) >> 16);
}

/* the mark (px: its size) or the wordmark (px: its width), its view box's corner at the pixel (x, y), turned by
 * (sn, cs) (Q15) about that corner */
static void vg_place(const uint8_t *d, const int16_t *vb, int32_t x, int32_t y, int32_t px, int32_t sn, int32_t cs)
{
    int32_t m[6];
    vg_xform(m, (int32_t)(((int64_t)px << 18) / vb[2]), sn, cs, vb[0], vb[1], x * 16, y * 16);
    vg_draw(d, m);
}
