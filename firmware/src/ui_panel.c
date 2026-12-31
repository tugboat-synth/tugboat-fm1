/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: what a synth's page or an effect does, as one picture that all of its values draw: the oscillators, the filter and how
 * far its envelope opens it, the operators as they are wired, the hammer and its string, the pipes; an effect: the machine and
 * what it makes of a sound. What the knob turned last moves is white. A synth or an effect without a picture (a module of
 * yours) has knobs (ui_frame.c graph_std).
 * pv: the values, 0..1024 (a list: which); ph: a bit for the one being turned; pn_*: where the picture lies */
static int32_t pv[8], pn_x, pn_y, pn_w, pn_h;
static uint32_t ph_hot;
static char pn_say[12];                                      /* an effect's first value, as text */
#define PN_C(m) (ph_hot & (m) ? C_WHITE : TE_COL[0])         /* lit; m: the values it shows, as bits */
#define PN_M(m) (ph_hot & (m) ? C_WHITE : TE_MID[0])         /* .. half lit */
#define PSIN(p) (osc_sine(p) >> 5)                           /* -1024..1023 */

/* the shapes of a wave: q its phase (a turn: 2^32), pw 0..1024 (0: a square); -1024..1024 */
enum { WV_SIN, WV_TRI, WV_SAW, WV_PLS, WV_NOI, WV_RSAW, WV_OFF, WV_SP, WV_ORG, WV_VOX, WV_BELL, WV_DIGI, WV_HALF, WV_STEP };
UI_SMALL static int32_t pn_wave(uint32_t s, uint32_t q, int32_t pw)
{
    int32_t p = (int32_t)(q >> 21);                          /* 0..2047 */
    switch (s) {
    case WV_TRI: return p < 512 ? p * 2 : p < 1536 ? 2048 - p * 2 : p * 2 - 4096;
    case WV_SAW: return p - 1024;
    case WV_RSAW: return 1023 - p;
    case WV_PLS: return p < 1024 - pw * 15 / 16 ? 1000 : -1000;
    case WV_NOI: return (int32_t)face_hash(q >> 25) * 2 - 1024;
    case WV_OFF: return 0;
    case WV_SP: return (p - 1024) / 2 + (p < 1024 - pw * 15 / 16 ? 500 : -500);
    case WV_ORG: return (PSIN(q) + PSIN(q * 2u) + PSIN(q * 3u) * 3 / 4) * 2 / 5;
    case WV_VOX: return (PSIN(q) * 2 + PSIN(q * 5u) * 2 + PSIN(q * 6u)) / 5;
    case WV_BELL: return (PSIN(q) * 2 + PSIN(q * 7u) + PSIN(q * 11u)) / 4;
    case WV_DIGI: return pn_wave(WV_SAW, q, 0) / 2 + PSIN(q * 9u) / 2;
    case WV_HALF: return p < 1024 ? PSIN(q) * 2 - 1024 : -1024;
    case WV_STEP: return PSIN(q & 0xF0000000u);
    default: return PSIN(q);
    }
}

UI_SMALL static void pn_dots(int32_t x0, int32_t y, int32_t x1, uint16_t c)   /* a dotted line across */
{
    for (; x0 < x1; x0 += 4)
        cv_rect(x0, y, 2, 1, c);
}

/* one wave: from x on, w wide, around cy, a high; cyc: waves in it (Q8), sh: its phase; thick */
UI_SMALL static void pn_osc(int32_t x, int32_t w, int32_t cy, int32_t a, uint32_t s, uint32_t cyc, uint32_t sh, int32_t pw, uint16_t c)
{
    uint32_t inc = (cyc << 16) / (uint32_t)w << 8;
    int32_t i;
    cv_curve_t cu = {.fat = 1};
    for (i = 0; i < w; i++)
        cu_to(&cu, x + i, cy * 256 - pn_wave(s, sh + inc * (uint32_t)i, pw) * a / 4, c);
    cu_end(&cu);
}

/* a row of n: its name left, its wave as loud as it is (l 0..1024); two: the same again, sh2 apart, behind it */
UI_SMALL static void pn_lane(uint32_t k, uint32_t n, const char *name, uint32_t s, uint32_t cyc, int32_t pw, int32_t l, uint32_t sh2, uint32_t hot)
{
    int32_t h = pn_h / (int32_t)n, cy = pn_y + (int32_t)k * h + h / 2, a = (h / 2 - 2) * (240 + l * 3 / 4) / 1024;
    int32_t x = pn_x + 2, w = pn_w - 4;
    if (name) {
        cv_text(x, cy - 8, &FONT_S, name, ph_hot & hot ? C_WHITE : C_GRAY);
        x += 46, w -= 46;
    }
    if (l < 12) {
        pn_dots(x, cy, x + w, C_LINE);
        return;
    }
    if (sh2)
        pn_osc(x, w, cy, a, s, cyc, sh2, pw, TE_MID[0]);
    pn_osc(x, w, cy, a, s, cyc, 0, pw, PN_C(hot));
}
static uint32_t pn_semi(int32_t st)                          /* semitones: the waves in a lane (Q8), 3 at 0 */
{
    static const uint16_t R[12] = {768, 814, 862, 913, 968, 1025, 1086, 1151, 1219, 1292, 1368, 1450};
    int32_t o = 0;
    while (st < 0)
        st += 12, o--;
    while (st > 11)
        st -= 12, o++;
    return o < 0 ? R[st] >> -o : (uint32_t)R[st] << o;
}
#define PN_DET(v) ((uint32_t)(v) * 1400000u)                  /* a detune, as a phase */

/* a filter: what it lets through. mode 0 LP 1 BP 2 HP 3 NOTCH; hp: a high pass before it; to: where its envelope takes it
 * (-1024..1024 from CUT, 0 none); hot: a bit each for CUT, RES, HPF, the envelope */
UI_SMALL static int32_t pn_filt_at(uint32_t mode, int32_t q, int32_t cut, int32_t res, int32_t hp)
{
    int32_t d = q - 70 - cut * 13 / 16, y, m = 560 + res * 7 / 16;
    int32_t e = d < 0 ? -d : d;
    if (mode == 2u)
        d = -d;
    if (mode == 0u || mode == 2u)
        y = d < -160 ? 560 : d <= 0 ? 560 + (m - 560) * (d + 160) / 160 * (d + 160) / 160 : m - d * d / 36 - d * 2;
    else if (mode == 1u)
        y = m - e * (3 + res / 128) / 2;
    else
        y = e < 110 ? e * 5 : 560;
    d = 30 + hp - q;
    if (hp > 8 && d > 0)
        y -= d * 4;
    return clamp(y, 0, 1024);
}
UI_SMALL static void pn_filter(int32_t x, int32_t w, uint32_t mode, int32_t cut, int32_t res, int32_t hp, int32_t to, uint32_t hot)
{
    static const uint8_t DEC[3] = {30, 55, 80};
    cv_curve_t cu = {.fat = 1}, cg = {.fat = 0};
    int32_t i, y, b = pn_y + pn_h - 1, h = pn_h - 4, c2 = clamp(cut + to, 0, 1024);
    uint16_t c = PN_C(hot);
    for (i = 0; i < 3; i++)
        cv_rect(x + DEC[i] * w / 100, pn_y + 2, 1, h, TE_DIM[0]);
    for (i = 0; i < w; i++) {
        int32_t q = i * 1024 / (w - 1);
        int32_t yy = b * 256 - pn_filt_at(mode, q, cut, res, hp) * h / 4;
        y = yy >> 8;
        cv_rect(x + i, y + 1, 1, b - y - 1, TE_DIM[0]);
        if (to) {                                            /* where the envelope takes it: half lit in between */
            int32_t gg = b * 256 - pn_filt_at(mode, q, c2, res, hp) * h / 4, g = gg >> 8;
            if (g < y)
                cv_rect(x + i, g + 1, 1, y - g, C_LINE);
            cu_to(&cg, x + i, gg, TE_MID[0]);
        }
        cu_to(&cu, x + i, yy, c);
    }
    cu_end(&cg), cu_end(&cu);
    if (c2 != cut) {                                         /* .. an arrow there */
        int32_t x0 = x + (70 + cut * 13 / 16) * w / 1024, x1 = x + (70 + c2 * 13 / 16) * w / 1024, s = x1 > x0 ? -1 : 1;
        if ((x1 - x0) * -s > 6) {
            cv_rect(x0 < x1 ? x0 : x1, pn_y + 6, (x1 - x0) * -s, 2, c);
            for (i = 0; i < 5; i++)
                cv_rect(x1 + s * i, pn_y + 7 - i, 1, 2 * i, c);
        }
    }
    cv_rect(x, b, w, 1, TE_MID[0]);
}

/* a sound's level in time: up in a, down in d to s, filled; all 0..1024 */
UI_SMALL static void pn_env(int32_t x, int32_t w, int32_t y0, int32_t h, int32_t a, int32_t d, int32_t s, uint16_t c)
{
    cv_curve_t cu = {.fat = 1};
    int32_t i, l, b = y0 + h - 1, xa = a * w / 3072, e = 1024;
    int32_t k = 1024 - 60000 / (w * (60 + d) / 40 + 1);
    k = clamp(k, 300, 1020);
    for (i = 0; i < w; i++) {
        if (i < xa)
            l = i * 1024 / xa;
        else
            l = s + (1024 - s) * e / 1024, e = e * k / 1024;
        l = b * 256 - l * (h - 3) / 4;
        cv_rect(x + i, (l >> 8) + 1, 1, b - (l >> 8) - 1, TE_DIM[0]);
        if (!i)
            cu_to(&cu, x, b * 256, c);
        cu_to(&cu, x + i, l, c);
    }
    cu_end(&cu);
    cv_rect(x, b, w, 1, TE_MID[0]);
}

/* operators as they are wired: src[d]: who moves d, as bits (its own: feedback); car: who sounds; r: what stands in each */
UI_SMALL static void pn_ops(int32_t x, int32_t w, uint32_t n, const uint8_t *src, uint32_t car, const char *const *r, uint32_t hot, uint32_t hot_fb)
{
    uint8_t lv[6] = {0}, at[6] = {0}, used[6] = {0};
    uint32_t d, s, k, rows = 1, cols = 1, done = 0, play = car;
    int32_t bw = r ? 30 : 22, dx, dy, bh = 16;
    for (k = 0; k < n; k++)
        for (d = 0; d < n; d++)
            for (s = 0; s < n; s++)
                if (s != d && (src[d] >> s & 1u) && lv[s] <= lv[d] && lv[d] < 5u)
                    lv[s] = (uint8_t)(lv[d] + 1u);
    for (d = 0; d < n; d++)
        play |= src[d];                                      /* (one that does nothing is left out) */
    for (k = 0; k < n; k++)                                  /* from the ones that sound up: each over the one it moves */
        for (s = 0; s < n; s++) {
            uint32_t c = 0;
            if (lv[s] != k || (done >> s & 1u) || !(play >> s & 1u))
                continue;
            for (d = n; d-- > 0u;)
                if (d != s && (src[d] >> s & 1u))
                    c = at[d];
            c = c > used[k] ? c : used[k];
            at[s] = (uint8_t)(c > 5u ? 5u : c), used[k] = (uint8_t)(at[s] + 1u), done |= 1u << s;
            rows = k + 1u > rows ? k + 1u : rows;
            cols = at[s] + 1u > cols ? at[s] + 1u : cols;
        }
    dx = w / (int32_t)cols, dx = dx > 54 ? 54 : dx;
    dy = (pn_h - 6) / (int32_t)rows, dy = dy > 40 ? 40 : dy;
    bh = dy - 5 < 16 ? dy - 5 : 16;
    x += (w - dx * (int32_t)cols) / 2;
#define OPX(o) (x + at[o] * dx + dx / 2)
#define OPY(o) (pn_y + pn_h - 7 - lv[o] * dy - bh)
    for (d = 0; d < n; d++) {
        if (car >> d & 1u)                                   /* to the output, a line along the foot */
            cv_rect(OPX(d), OPY(d) + bh, 2, 6, TE_COL[0]);
        for (s = 0; s < n; s++) {
            int32_t x0 = OPX(s), y0 = OPY(s) + bh, x1 = OPX(d), y1 = OPY(d), m = y1 - 3;
            if (!(src[d] >> s & 1u))
                continue;
            if (s == d) {                                    /* back into itself */
                uint16_t c = PN_C(hot_fb);
                cv_rect(x1 + bw / 2, y1 + bh / 2, 5, 1, c), cv_rect(x1 + bw / 2 + 4, y1 - 3, 1, bh / 2 + 4, c);
                cv_rect(x1 + 3, y1 - 3, bw / 2 + 2, 1, c), cv_rect(x1 + 3, y1 - 3, 1, 3, c);
                continue;
            }
            cv_rect(x0, y0, 1, m - y0 + 1, TE_MID[0]);
            cv_rect(x0 < x1 ? x0 : x1, m, (x0 < x1 ? x1 - x0 : x0 - x1) + 1, 1, TE_MID[0]);
            cv_rect(x1, m, 1, 3, TE_MID[0]);
        }
    }
    cv_rect(x + 4, pn_y + pn_h - 2, dx * (int32_t)cols - 8, 2, TE_COL[0]);
    for (d = 0; d < n; d++) {
        char b[2] = {(char)('1' + d), 0};
        const char *t = r ? r[d] : b;
        uint32_t on = car >> d & 1u;
        if (!(play >> d & 1u))
            continue;
        cv_rr(OPX(d) - bw / 2, OPY(d), bw, bh, PN_C(r ? hot << d : hot));
        if (!on)                                             /* (it moves another: an outline) */
            cv_rr(OPX(d) - bw / 2 + 1, OPY(d) + 1, bw - 2, bh - 2, TE_G1);
        cv_text(OPX(d) - text_w(&FONT_S, t) / 2 + 1, OPY(d) + (bh - 16) / 2, &FONT_S, t, on ? C_BLACK : C_HI);
    }
#undef OPX
#undef OPY
}

/* a sine another one moves: idx how far, ratio (Q8), dying away over the picture by dec (0: it stays); fb: into itself */
UI_SMALL static void pn_fm(int32_t x, int32_t w, int32_t cy, int32_t a, int32_t idx, uint32_t ratio, int32_t dec, int32_t fb, uint16_t c)
{
    cv_curve_t cu = {.fat = 1};
    int32_t i, e = 1024, last = 0, k = dec ? 1024 - 22000 / (dec * 4 + 300) : 1024;
    uint32_t inc = 0xFFFFFFFFu / (uint32_t)w * 3u;
    for (i = 0; i < w; i++) {
        uint32_t p = inc * (uint32_t)i;
        last = PSIN((p >> 8) * ratio + (uint32_t)(last * fb) * 700u);
        cu_to(&cu, x + i, cy * 256 - PSIN(p + (uint32_t)(last * (idx * e / 1024)) * 1800u) * a / 4, c);
        e = e * k / 1024;
    }
    cu_end(&cu);
}

static const uint8_t LIPS[5][2] = {{37, 31}, {42, 17}, {47, 8}, {24, 26}, {15, 13}};   /* A E I O U: half width, height */
UI_SMALL static void pn_mouth(int32_t cx, int32_t cy, int32_t v, int32_t z, uint16_t c)   /* v: the vowel; z: its size, 1024 full */
{
    int32_t i = v * 4 / 1024, j, a, b;
    i = i > 3 ? 3 : i;
    j = v * 4 - i * 1024;
    a = (LIPS[i][0] + (LIPS[i + 1][0] - LIPS[i][0]) * j / 1024) * z / 1024;
    b = (LIPS[i][1] + (LIPS[i + 1][1] - LIPS[i][1]) * j / 1024) * z / 1024;
    for (i = -a - 7; i <= a + 7; i++) {                      /* the lips, the mouth open in them */
        int32_t o = a + 7, l = (b + 9) * (o * o - i * i) / (o * o), n = i > -a && i < a ? b * (a * a - i * i) / (a * a) : 0;
        cv_rect(cx + i, cy - l, 1, 2 * l + 1, c);
        if (n > 0)
            cv_rect(cx + i, cy - n, 1, 2 * n + 1, C_BLACK);
        if (n > 9)
            cv_rect(cx + i, cy - n, 1, n / 3, C_WHITE);      /* teeth */
    }
}

UI_SMALL static void pn_ring(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)   /* an ellipse's edge */
{
    cv_ell(cx, cy, rx * 256 + 128, ry * 256 + 128, 256, c);
}

/* a string from x, w long: swinging a high, less and less (dec 0..1024: how long it does) */
UI_SMALL static void pn_string(int32_t x, int32_t w, int32_t cy, int32_t a, int32_t dec, uint16_t c)
{
    cv_curve_t cu = {.fat = 1}, cb = {.fat = 0};
    int32_t i, e = 1024, k = 1024 - 14000 / (dec + 200);
    for (i = 0; i < w; i++) {
        int32_t y = PSIN((uint32_t)i * 190000000u) * a / 4 * (e >> 2) / 256, r = i < 12 ? i * 85 : 1024;
        y = y / 4 * r / 256;
        cu_to(&cb, x + i, cy * 256 - y, TE_MID[0]);
        cu_to(&cu, x + i, cy * 256 + y, c);
        e = e * k / 1024;
    }
    cu_end(&cb), cu_end(&cu);
}

/* the harmonics as bars: how many fit; tilt 0..1024 (dark..bright), odd: the even ones less, peak at q (0..1024), as high as pk */
UI_SMALL static void pn_bars(int32_t x, int32_t w, int32_t tilt, int32_t odd, int32_t q, int32_t pk, int32_t noise, uint32_t hot)
{
    int32_t i, n = w / 7, b = pn_y + pn_h - 1, h = pn_h - 6;
    for (i = 0; i < n; i++) {
        int32_t l = 300 + tilt / 5 - i * (380 - tilt / 3) / n, d = i * 1024 / n - q;
        d = d < 0 ? -d : d;
        if (i & 1)
            l = l * (1024 - odd) / 1024;
        if (pk && d < 160)
            l += pk * (160 - d) / 200;
        l += noise ? (int32_t)face_hash((uint32_t)i) * noise / 5000 : 0;
        l = clamp(l, 24, 1024) * h / 1024;
        cv_rect(x + i * 7, b - l, 5, l, PN_C(hot));
    }
    cv_rect(x, b, w, 1, TE_MID[0]);
}

/* tape past a head: what is on it, worn by age, wandering by wow; hot: bits for age, wow, head */
UI_SMALL static void pn_tape(int32_t x, int32_t w, int32_t cy, int32_t h, int32_t age, int32_t wow, uint32_t h_age, uint32_t h_wow)
{
    int32_t i;
    for (i = 0; i < w; i++) {
        int32_t y = cy + PSIN((uint32_t)i * 40000000u) * wow / 1024 * 9 / 1024;
        int32_t l = (h / 2 - 3) * (300 + (PSIN((uint32_t)i * 71000000u) > 0 ? PSIN((uint32_t)i * 71000000u) : 0) * 2 / 3) / 1024;
        cv_rect(x + i, y - h / 2, 1, h, TE_DIM[0]);
        cv_rect(x + i, y - h / 2, 1, 1, PN_M(h_wow));
        cv_rect(x + i, y + h / 2, 1, 1, PN_M(h_wow));
        if ((i & 3) == 0 && (int32_t)face_hash((uint32_t)i + 9u) * 3 / 2 > age)   /* (worn: less of it left) */
            cv_rect(x + i, y - l, 2, 2 * l, PN_C(h_age));
    }
}
UI_SMALL static void pn_reel(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t j;
    cv_disc(cx, cy, r, c);
    cv_disc(cx, cy, r - 2, TE_G1);
    for (j = 0; j < 3; j++)
        face_hand(cx, cy, j * 455, 0, r - 4, 512, c);
    cv_disc(cx, cy, 4, c);
}
UI_SMALL static void pn_speaker(int32_t cx, int32_t cy, int32_t r, int32_t l, uint16_t c)   /* l 0..1024: how loud */
{
    cv_disc(cx, cy, r, C_LINE);
    cv_disc(cx, cy, r - 2, TE_G1);
    cv_disc(cx, cy, 3 + (r - 7) * l / 1024, c);
    cv_disc(cx, cy, 3, C_BLACK);
}

UI_SMALL static void pn_mini(int32_t cx, int32_t cy, int32_t r, int32_t v, uint16_t body, uint16_t c)   /* a small knob */
{
    cv_disc(cx, cy, r, body);
    face_hand(cx, cy, v, 0, r - 1, 384, c);
}

/* the grains of a cloud: at pos in the sample, size, how many, how far apart (wide, rnd), tuned (tune -512..512) */
UI_SMALL static void pn_cloud(const int32_t *v)
{
    int32_t i, cx = pn_x + 12 + v[1] * (pn_w - 24) / 1024, m = pn_y + pn_h / 2;
    for (i = 0; i < pn_w - 4; i += 3) {                      /* the sample it reads */
        int32_t l = (12 + (int32_t)face_hash((uint32_t)(i + pv[0] * 61)) / 36) * (600 + PSIN((uint32_t)i * 21000000u) / 3) / 1024;
        cv_rect(pn_x + 2 + i, m - l, 1, 2 * l, TE_DIM[0]);
    }
    cv_rect(cx, pn_y, 2, pn_h, PN_C(1u << 1));
    for (i = 0; i < 6 + v[3] * 52 / 1024; i++) {
        int32_t r = 1 + v[2] * 7 / 1024 * (512 + (int32_t)face_hash((uint32_t)i + 77u) / 2) / 1024;
        int32_t s = 14 + v[6] * 90 / 1024, gy = m - (v[4] - 512) * 30 / 512;
        int32_t gx = cx + ((int32_t)face_hash((uint32_t)i) - 512) * s / 512;
        gy += ((int32_t)face_hash((uint32_t)i + 300u) - 512) * (12 + v[5] * 30 / 1024) / 512;
        if (gx > pn_x + r + 1 && gx < pn_x + pn_w - r - 2 && gy > pn_y + r && gy < pn_y + pn_h - r - 1)
            cv_disc(gx, gy, r, i * 1024 / 52 % 3 ? TE_MID[0] : i % 5 > 3 && v[7] > 300 ? C_HI : PN_C(0xFCu));
    }
}

/* the joystick between its four waves */
UI_SMALL static void pn_joy(const int32_t *v)
{
    static const uint8_t SH[16] = {WV_SIN, WV_TRI, WV_SAW, WV_PLS, WV_PLS, WV_PLS, WV_ORG, WV_VOX, WV_VOX, WV_BELL, WV_PLS, WV_SAW,
                                   WV_DIGI, WV_DIGI, WV_SAW, WV_BELL};
    static const uint16_t PW[16] = {0, 0, 0, 0, 546, 870, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    int32_t i, cx = pn_x + pn_w / 2, cy = pn_y + pn_h / 2, r = pn_h / 2 - 1, a = cx + (v[4] - 512) * (r - 14) / 512, b = cy + (v[5] - 512) * (r - 14) / 512, w = (pn_w - 2 * r) / 2 - 10;
    int32_t px = 0, py = 0, mv = v[6];
    for (i = 0; i < 4; i++) {
        char s[2] = {(char)('A' + i), 0};
        uint32_t k = (uint32_t)v[i] & 15u;
        int32_t x = i & 1 ? pn_x + pn_w - w - 2 : pn_x + 2, y = i & 2 ? pn_y + pn_h * 3 / 4 + 4 : pn_y + pn_h / 4 + 4;
        /* how loud: how near the stick is to its corner */
        int32_t l = (i & 1 ? v[4] : 1024 - v[4]) * (i & 2 ? v[5] : 1024 - v[5]) / 1024;
        cv_text(x, y - pn_h / 4 - 4, &FONT_S, s, PN_M(1u << i));
        pn_osc(x + 12, w - 12, y, (pn_h / 4 - 6) * (300 + l * 7 / 10) / 1024, SH[k], 512, 0, PW[k], PN_C(1u << i));
    }
    cv_disc(cx, cy, r, C_LINE);
    cv_disc(cx, cy, r - 2, TE_G1);
    if (mv)                                                  /* MOVE: the way it goes by itself */
        for (i = 0; i <= 40; i++) {
            uint32_t p = (uint32_t)i * 107374182u;
            int32_t k = (mv - 1) / 2, d = (r - 14) * 2 / 5;
            int32_t dx = k == 4 ? (int32_t)face_hash((uint32_t)i / 5u) * 2 - 1024 : k == 0 ? PSIN(p + 0x40000000u) : k == 3 ? pn_wave(WV_TRI, p, 0) : PSIN(p);
            int32_t dy = k == 4 ? (int32_t)face_hash((uint32_t)i / 5u + 50u) * 2 - 1024 : k == 0 ? PSIN(p) : k == 1 ? PSIN(p * 2u) * 3 / 4 : k == 2 ? 0 : pn_wave(WV_TRI, p + 0x40000000u, 0);
            dx = a + dx * d / 1024, dy = b + dy * d / 1024;
            if (i)
                cv_line(px, py, dx, dy, PN_M(1u << 6));
            px = dx, py = dy;
        }
    for (i = -3; i <= 3; i++)
        cv_line(cx + i, cy, a + i, b, TE_MID[0]);
    cv_disc(a, b, 12, C_BLACK);
    cv_disc(a, b, 10, PN_C(3u << 4));
    cv_disc(a - 3, b - 3, 2, C_WHITE);
}

/* the land's lines and the orbit over it: v: TERR RAD X Y ORB DRIFT */
UI_SMALL static void pn_orbit(const int32_t *v)
{
    int32_t i, j, a, px = 0, py = 0, x = pn_x, y = pn_y, w = pn_w, h = pn_h, cx, cy, r, dx = 0, dy = 0;
    for (j = 0; j < 3; j++)
        for (i = 0; i < 4; i++) {
            int32_t e0 = 8 + i * 11;
            for (a = 0; a <= 32; a++) {
                uint32_t p = (uint32_t)a << 27;
                int32_t e = e0 + (e0 * PSIN(p * (uint32_t)(2 + v[0] % 4) + (uint32_t)j * 0x50000000u) >> 12);
                int32_t x1 = x + w * (1 + j * 2) / 6 + (e * 5 / 4 * PSIN(p) >> 10), y1 = y + (j & 1 ? h / 3 : h * 2 / 3) + (e * PSIN(p + 0x40000000u) >> 10);
                if (a && x1 > x && x1 < x + w && px > x && px < x + w && y1 > y && y1 < y + h - 1 && py > y && py < y + h - 1)
                    cv_line(px, py, x1, y1, TE_DIM[0]);
                px = x1, py = y1;
            }
        }
    r = 5 + v[1] * 26 / 1024;
    cx = x + 34 + v[2] * (w - 68) / 1024;
    cy = y + h - 1 - (34 + v[3] * (h - 68) / 1024);
    if (h < 90)
        cy = y + h / 2 - (v[3] - 512) * (h - 50) / 1024;
    for (a = 0; a <= 48; a++) {
        uint32_t p = (uint32_t)a * 89478485u;
        int32_t x1 = cx + r * 5 / 4 * PSIN(p + 0x40000000u) / 1024, y1 = cy - r * PSIN(p * (v[4] > 700 ? 2u : 1u) + (uint32_t)(v[4] % 700) * 1500000u) / 1024;
        y1 += (int32_t)(face_hash((uint32_t)a) * (uint32_t)v[5] >> 18);
        y1 = clamp(y1, y, y + h - 2);
        if (a)
            cv_fat(px, py, x1, y1, PN_C(0x3Eu));
        else
            dx = x1, dy = y1;
        px = x1, py = y1;
    }
    cv_disc(dx, clamp(dy, y + 4, y + h - 5), 4, C_WHITE);
}

/* a rank of n pipes, x..: as tall as it is loud */
UI_SMALL static void pn_pipes(int32_t x, int32_t n, int32_t l, int32_t tall, int32_t w, uint16_t c)
{
    int32_t i, b = pn_y + pn_h - 18;
    for (i = 0; i < n; i++) {
        int32_t h = (pn_h - 22) * tall / 100 * (100 - i * 9) / 100, f = h * l / 1024, px = x + i * (w + 2);
        cv_rr(px, b - h, w, h, TE_DIM[0]);
        cv_rr(px, b - f, w, f, c);
        cv_rect(px + 1, b - 9, w - 2, 3, C_BLACK);           /* (its mouth) */
        cv_rect(px + w / 2 - 1, b, 2, 4, TE_MID[0]);
    }
}

/* a drum: k 0 kick 1 snare 2 hats 3 percussion, l how loud */
UI_SMALL static void pn_drum(uint32_t k, int32_t x, int32_t w, int32_t l, uint16_t c)
{
    static const char *const N[4] = {"KICK", "SNARE", "HATS", "PERC"};
    int32_t cx = x + w / 2, cy = pn_y + (pn_h - 24) / 2, i, r = (w < pn_h - 24 ? w : pn_h - 24) / 2 - 2;
    if (k == 0u) {
        cv_disc(cx, cy, r, c), cv_disc(cx, cy, r - 3, TE_G1), cv_disc(cx, cy, r / 3, c);
    } else if (k == 1u) {
        cv_rect(cx - r, cy - 8, 2 * r + 1, 22, TE_MID[0]);
        for (i = -r + 4; i < r; i += 7)
            cv_rect(cx + i, cy - 8, 1, 22, C_BLACK);
        for (i = 0; i < 7; i++)
            cv_rect(cx - r + (i > 3 ? i - 3 : 3 - i) * (i > 3 ? i - 3 : 3 - i), cy - 11 + i, 2 * (r - (i > 3 ? i - 3 : 3 - i) * (i > 3 ? i - 3 : 3 - i)) + 1, 1, c);
        cv_rect(cx - r, cy + 13, 2 * r + 1, 2, c);
    } else if (k == 2u) {
        for (i = 0; i < 6; i++) {
            cv_rect(cx - 3 - i * r / 6, cy - 9 + i, 7 + 2 * (i * r / 6), 1, c);
            cv_rect(cx - 3 - i * r / 6, cy + 5 - i, 7 + 2 * (i * r / 6), 1, c);
        }
        cv_rect(cx, cy - 16, 2, 36, TE_MID[0]);
    } else {
        for (i = 0; i < 2; i++) {
            int32_t bx = cx + (i ? 11 : -11), br = i ? 9 : 12;
            cv_rect(bx - br, cy - 8, 2 * br + 1, 24, TE_MID[0]);
            pn_ring(bx, cy - 8, br, 4, c), cv_rect(bx - br + 2, cy - 10, 2 * br - 3, 5, c);
        }
    }
    cv_rr(x + 4, pn_y + pn_h - 23, w - 8, 5, C_LINE);        /* how loud */
    cv_rr(x + 4, pn_y + pn_h - 23, 1 + (w - 9) * l / 1024, 5, c);
    cv_text(cx - text_w(&FONT_S, N[k]) / 2, pn_y + pn_h - 16, &FONT_S, N[k], C_GRAY);
}

/* the synths: page 0 or 1 of engine e; 0: it has no picture */
UI_SMALL static int pn_synth(uint32_t e, uint32_t page)
{
    static const char *const O[4] = {"OSC 1", "OSC 2", "OSC 3", "NOISE"};
    static const uint8_t DCO[4] = {WV_SAW, WV_PLS, WV_SP, WV_SAW};
    const int32_t *v = pv;
    const int16_t *p = &TSEL->p[P_E0];
    int32_t x = pn_x, w = pn_w, y = pn_y, h = pn_h, cx = x + w / 2, cy = y + h / 2, i, j, t;
    switch (e * 2u + page) {
    case 0: {                                                /* ANALOG */
        static const uint8_t A[5] = {WV_SAW, WV_PLS, WV_TRI, WV_SIN, WV_PLS};
        uint32_t s = A[v[0] % 5];
        pn_lane(0, 3, O[0], s, 768, v[0] == 4 ? 500 : 0, 1024 - v[2] / 2, 0, 5);
        pn_lane(1, 3, O[1], s, 768 + (uint32_t)v[1] / 8u, v[0] == 4 ? 500 : 0, v[2], 0, 7);
        pn_lane(2, 3, O[3], WV_NOI, 768, 0, v[3], 0, 8);
        return 1;
    }
    case 1: case 27: pn_filter(x, w, 0, v[4], v[5], 0, 0, 0x70); break;   /* ANALOG, WAVE: DRIVE, TRACK */
    case 2: case 3: {                                        /* DIGITAL: its four operators, or what comes out of them */
        static const uint8_t AL[8][5] = {{2, 4, 8, 8, 1}, {2, 12, 0, 8, 1}, {10, 4, 0, 8, 1}, {6, 0, 8, 8, 1}, {2, 0, 8, 8, 5}, {8, 8, 8, 8, 7}, {0, 0, 8, 8, 7}, {0, 0, 0, 8, 15}};
        if (!page) {
            const char *r[4] = {"1", 0, 0, 0};
            for (i = 1; i < 4; i++)
                r[i] = ENGINES[1]->edit[i].names[p[i]];
            uint8_t src[4];
            memcpy(src, AL[v[0] & 7], 4);
            if (!v[6])                                       /* (no FDBK: no line back) */
                src[3] = 0;
            pn_ops(x, 156, 4, src, AL[v[0] & 7][4], r, 1, 0);
            cv_rect(x + 160, y + 2, 1, h - 4, C_LINE);
            pn_fm(x + 166, w - 168, cy, h / 2 - 6, v[4], (uint32_t)clamp(p[3], 1, 4) * 256u, 0, v[6], TE_COL[0]);
            return 1;
        }
        pn_fm(x + 2, w - 4, cy, h / 2 - 4, v[4], 512, v[5] + 1, v[6], PN_C(0x70));
        return 1;
    }
    case 4: case 5: {                                        /* PHASE: a cosine squeezed (DCW) into the chosen wave */
        for (j = 0; j < 2; j++) {
            int32_t k = j ? v[1] ? v[1] - 1 : v[0] : v[0], lh = page ? h / 3 : h / 2, m = y + lh * j + lh / 2, x0 = page ? x + 42 : x;
            uint16_t c = PN_C(page ? 0x30u : j ? 14u : 13u);
            cv_curve_t cu = {.fat = 1};
            if (page)
                cv_text(x + 2, m - 8, &FONT_S, j ? "LINE 2" : "LINE 1", C_GRAY), x0 += 12;
            for (i = 0; i < x + w - x0 - 2; i++) {
                int32_t q = i * 1024 * 3 / (x + w - x0) + (page && j ? v[4] / 3 : 0), d = 512 - (v[2] + v[3] / 3 > 1024 ? 1024 : v[2] + v[3] / 3) * 15 / 32;
                int32_t s = q & 1023, l;
                if (k == 1 || k == 3)                        /* a square, a double: both halves squeezed */
                    s = (s & 511) < d ? (s & 512) + (s & 511) * 512 / (d + 1) / 2 : (s & 512) + 256 + ((s & 511) - d) * 256 / (512 - d + 1);
                else if (k == 2)                             /* a pulse: it waits */
                    s = s < d * 2 ? s * 1024 / (d * 2 + 1) : 1023;
                else if (k >= 5)                             /* the resonant ones: a faster one, windowed */
                    s = (s * (1 + v[2] / 128)) & 1023;
                else
                    s = s < d ? s * 512 / (d + 1) : 512 + (s - d) * 512 / (1024 - d);
                l = PSIN(((uint32_t)s << 22) + 0x40000000u);
                if (k >= 5)
                    l = l * (1023 - (q & 1023)) / 1024;
                cu_to(&cu, x0 + i, m * 256 - l * (lh / 2 - 4) / 4, c);
            }
            cu_end(&cu);
        }
        if (page) {
            pn_lane(2, 3, "SUB", WV_SIN, 384, 0, v[6], 0, 0x40);
            if (v[5])                                        /* RING: one times the other */
                cv_rr(x + w - 40, y, 38, 16, PN_C(0x20)), cv_text(x + w - 36, y, &FONT_S, "RING", C_BLACK);
        }
        return 1;
    }
    case 6: case 7: {                                        /* LOFI: big pixels; its arpeggio a staircase */
        static const uint8_t L[5] = {WV_PLS, WV_TRI, WV_SAW, WV_NOI, WV_STEP}, AR[4][4] = {{0, 0, 0, 0}, {0, 12, 0, 12}, {0, 4, 7, 12}, {0, 3, 7, 12}};
        uint32_t ph = 0;
        int32_t py = 0;
        j = 3 + v[3] / 256;
        for (i = 0; i < w - 6; i += j) {
            int32_t st = page ? AR[v[6] & 3][i * 4 / w] + v[4] * i / w / 100 : 0, yy;
            yy = cy - pn_wave(L[v[1] % 5], ph, v[2]) * (h / 2 - 8) / 1024;
            yy = y + (yy - y) / j * j;
            if (page)
                yy += PSIN((uint32_t)i * 60000000u) * v[5] / 1024 * 8 / 1024;
            cv_rect(x + 3 + i, yy, j - 1, j - 1, PN_C(0xFF));
            if (i && v[1] != 3)
                for (t = (yy < py ? yy : py) + j; t < (yy < py ? py : yy); t += j)
                    cv_rect(x + 3 + i, t, j - 1, j - 1, TE_MID[0]);
            py = yy;
            ph += (pn_semi(st) << 16) / (uint32_t)w * (uint32_t)j << 8;
        }
        return 1;
    }
    case 8:                                                  /* SAMPLE: the recording; BITS its steps, LOOP its marks */
        for (i = 0; i < w - 6; i += 3) {
            int32_t l = (int32_t)(300 + face_hash((uint32_t)(i / 2 + v[0] * 300)) * 7 / 10) * (i < 12 ? i * 85 : 1024 - (v[3] ? 200 : 900) * i / w) / 1024;
            t = 1 + v[2] / 90;
            l = l * (h / 2 - 6) / 1024 / t * t + 1;
            cv_rect(x + 3 + i, cy - l, 2, 2 * l, PN_C(7));
        }
        if (v[3])
            for (i = 0; i < 2; i++) {
                t = i ? x + w - 6 : x + w / 3;
                cv_rect(t, y, 2, h, PN_C(8)), cv_rect(i ? t - 5 : t, y, 7, 2, PN_C(8)), cv_rect(i ? t - 5 : t, y + h - 2, 7, 2, PN_C(8));
            }
        return 1;
    case 9: pn_filter(x, w, 0, v[4], 0, 0, 0, 0x50); break;
    case 10:                                                 /* VOICE: from one mouth to the other */
        t = 700 - (v[3] - 512) / 3;                           /* (SHIFT: a smaller head sounds higher) */
        t = h < 90 ? t * 4 / 5 : t;
        pn_mouth(x + w / 4 - 2, cy, v[0], t, PN_C(9));
        pn_mouth(x + w * 3 / 4 + 2, cy, v[1], t, PN_C(10));
        j = 2 + v[2] * 6 / 1024;
        for (i = 0; i < j; i++)
            cv_rect(cx - j * 2 + i * 4 - 3, cy - 1, 3, 3, PN_C(4));
        for (i = 0; i < 7; i++)
            cv_rect(cx + j * 2 + i - 2, cy - 6 + i, 1, 13 - 2 * i, PN_C(4));
        return 1;
    case 11: pn_bars(x + 2, w - 4, v[4], 0, 200 + v[0] / 3, v[6], v[5], 0xF0); return 1;
    case 12: {                                               /* TRIO: three oscillators */
        static const uint8_t T[16][3] = {{2, 2, 2}, {3, 3, 3}, {3, 3, 1}, {2, 2, 1}, {1, 1, 1}, {2, 2, 1}, {7, 7, 1}, {3, 6, 4}, {4, 6, 6}, {2, 2, 6}, {3, 3, 6}, {2, 2, 1}, {1, 6, 6}, {1, 6, 1}, {1, 2, 6}, {1, 3, 6}};
        const uint8_t *s = T[v[0] & 15];
        pn_lane(0, 3, O[0], s[0], 768, v[7], 1024, 0, 1);
        pn_lane(1, 3, O[1], s[1], pn_semi(p[1]), v[7], s[1] == WV_OFF ? 0 : 1024, PN_DET(v[3]), 11);
        pn_lane(2, 3, O[2], s[2], pn_semi(p[2]), v[7], s[2] == WV_OFF ? 0 : 1024, PN_DET(v[3]), 13);
        return 1;
    }
    case 13: pn_filter(x, w, (uint32_t)v[4], v[5], v[6], 0, 0, 0x60); return 1;
    case 15: {                                               /* the organ's cabinet: the horn, as fast as it turns; the click */
        int32_t r = h / 2 - 6, sp = v[7];
        cv_rr(x + 2, y + 1, h + 14, h - 2, C_LINE), cv_rr(x + 4, y + 3, h + 10, h - 6, TE_G1);
        for (i = 0; i < 4; i++)
            cv_rect(x + 8, y + 7 + i * 4, h + 2, 1, C_LINE), cv_rect(x + 8, y + h - 8 - i * 4, h + 2, 1, C_LINE);
        t = x + 9 + h / 2;
        cv_disc(t, cy, r - 12, C_BLACK);
        for (i = 0; i <= sp; i++)                            /* (stopped, slow, fast) */
            pn_ring(t, cy, r - 12 - i * 5, (r - 12 - i * 5) / 2, PN_M(0x80));
        cv_fat(t - r + 16, cy + 3, t + r - 16, cy - 3, PN_C(0x80)), cv_disc(t + r - 17, cy - 3, 4, PN_C(0x80)), cv_disc(t, cy, 3, C_WHITE);
        x += h + 22, w -= h + 24;
        cv_curve_t cu = {.fat = 1};
        for (i = 0; i < w; i++) {                             /* a note: the click, the percussion dying away, then the tone, driven */
            int32_t l = clamp(PSIN((uint32_t)i * 110000000u) * (1024 + v[6] * 4) / 1024, -1024, 1024) * 5 / 8, pe = 60 - i * (v[4] > 4 ? 40 : 90) / 100;
            if (v[4] && pe > 0)
                l += PSIN((uint32_t)i * (v[4] & 1 ? 220000000u : 330000000u)) * pe / 160;
            if (i < 8)
                l += ((int32_t)face_hash((uint32_t)i) - 512) * v[5] / 512;
            cu_to(&cu, x + i, cy * 256 - clamp(l, -1024, 1024) * (h / 2 - 3) / 4, i < 8 ? PN_C(0x60) : v[4] && pe > 0 ? PN_C(0x50) : PN_C(0x40));
        }
        cu_end(&cu);
        return 1;
    }
    case 16: case 17: pn_cloud(v); return 1;
    case 18: case 38: {                                      /* FM6, FMX: the algorithm; what it does to a sine */
        uint32_t k = song.sel % NPART, alg = e == 9u ? (p[0] > 0 ? (uint32_t)p[0] : (fm6_patch[k][FP_ALG] & 31u) + 1u) : (uint32_t)p[1];
        uint8_t src[6], car = 0;
        int32_t m = e == 9u ? v[2] : v[2], fb = e == 9u ? v[1] : v[3];
        for (i = 0; i < 6; i++) {
            if (alg) {
                src[i] = FMX_ALG[(alg - 1u) % FMX_NALG][i], car = FMX_ALG[(alg - 1u) % FMX_NALG][6];
                continue;
            }
            for (src[i] = 0, j = 0; j < fmx_eff[k].n[i]; j++)   /* (a patch's own wiring) */
                src[i] |= (uint8_t)(1u << fmx_eff[k].src[i][j]);
            car = fmx_eff[k].carriers;
        }
        pn_ops(x, 156, 6, src, car, 0, e == 9u ? 1u : 3u, e == 9u ? 2u : 8u);
        cv_rect(x + 160, y + 2, 1, h - 4, C_LINE);
        pn_fm(x + 166, w - 168, cy, h / 2 - 6, m * 3 / 4, 512, 0, fb / 2, PN_C(12));
        return 1;
    }
    case 19:                                                 /* FM6: the patch bent: the moved envelope over its own */
        pn_env(x + 2, 112, y, h, 60, 400, 400, TE_MID[0]);
        pn_env(x + 2, 112, y, h, 60, 100 + v[4] * 3 / 4, 200 + v[4] / 3, PN_C(0x10));
        pn_osc(x + 122, w - 124, y + h / 4, h / 4 - 4, WV_SIN, 768, PN_DET(v[6]), 0, TE_MID[0]);
        pn_osc(x + 122, w - 124, y + h / 4, h / 4 - 4, WV_SIN, 768, 0, 0, PN_C(0x40));
        cv_text(x + 122, y + h / 2 + 8, &FONT_S, "PATCH", C_GRAY);
        cv_text(x + 170, y + h / 2 + 8, &FONT_S, ENGINES[9]->edit[7].names ? ENGINES[9]->edit[7].names[clamp(p[7], 0, ENGINES[9]->edit[7].max)] : "", PN_C(0x80));
        return 1;
    case 39:                                                 /* FMX: how its envelopes run; harder: brighter */
        pn_env(x + 2, w / 2 - 6, y, h, 40, 60 + v[4], 260, PN_C(0x10));
        pn_fm(x + w / 2 + 6, w / 2 - 8, y + h / 4, h / 4 - 4, 200 + v[6] / 2, 512, 0, 0, PN_C(0x40));
        pn_osc(x + w / 2 + 6, w / 2 - 8, y + h * 3 / 4, h / 4 - 4, WV_SIN, 768, PN_DET(v[5]), 0, TE_MID[0]);
        pn_osc(x + w / 2 + 6, w / 2 - 8, y + h * 3 / 4, h / 4 - 4, WV_SIN, 768, 0, 0, PN_C(0x20));
        return 1;
    case 20: case 21: {                                      /* PHYS: a bar, a string, a skin, strings that ring along; where it is struck */
        int32_t at = x + 14 + v[4] * (w - 28) / 1024, amp = 6 + v[5] * (h / 2 - 16) / 1024;
        if (v[0] == 0) {
            for (i = 0; i < 5; i++) {
                int32_t l = (h - 14) * (100 - i * (5 + v[1] / 100)) / 100;
                cv_rr(x + 8 + i * (w - 16) / 5, cy - l / 2, (w - 16) / 5 - 5, l, i == v[4] * 5 / 1025 ? PN_C(0xFF) : TE_MID[0]);
                cv_disc(x + 8 + i * (w - 16) / 5 + (w - 16) / 10 - 3, cy - l / 2 + 7, 2, C_BLACK), cv_disc(x + 8 + i * (w - 16) / 5 + (w - 16) / 10 - 3, cy + l / 2 - 7, 2, C_BLACK);
            }
            at = x + 8 + (v[4] * 5 / 1025) * (w - 16) / 5 + (w - 16) / 10 - 3, t = cy;
        } else if (v[0] == 2) {
            for (i = 4; i > 0; i--)
                pn_ring(cx, cy, (w / 2 - 6) * i / 4, (h / 2 - 5) * i / 4, i == 4 ? PN_C(3) : (v[3] > i * 200 ? TE_MID[0] : C_LINE));
            pn_ring(cx, cy, w / 2 - 7, h / 2 - 6, PN_C(3));
            t = cy;
        } else {
            t = cy;
            for (j = 0; j < (v[0] == 3 ? 3 : 1); j++) {
                int32_t yy = v[0] == 3 ? y + h / 6 + j * h / 3 : cy;
                cv_rect(x + 3, yy - 8, 3, 17, TE_MID[0]), cv_rect(x + w - 6, yy - 8, 3, 17, TE_MID[0]);
                pn_string(x + 6, w - 12, yy, v[0] == 3 ? (j == 1 ? amp * 2 / 5 : 3 + v[1] / 200) : amp, 1100 - v[3], j == (v[0] == 3) ? PN_C(0x0F) : TE_MID[0]);
            }
        }
        cv_disc(at, t, 6, C_BLACK), cv_disc(at, t, 4, C_WHITE);   /* the mallet, or the bow over it */
        cv_line(at, t, at + 10, y + 2, PN_C(0x30));
        if (v[6] > 40)
            cv_fat(at - 26, y + 3, at + 26, y + 9, PN_C(0x40));
        return 1;
    }
    case 22: case 23:                                        /* NOISE: its spectrum; its dust */
        pn_bars(x + 2, w - 4, 1024 - (v[1] > 512 ? v[1] - 512 : 512 - v[1]), 0, 60 + v[2] * 7 / 8, v[3] * 3 / 4, 900, page ? 0x10 : 0x0F);
        if (page) {
            for (i = 0; i < v[5] * 60 / 1024; i++)
                cv_rect(x + 2 + (int32_t)face_hash((uint32_t)i) * (w - 8) / 1024, y + (int32_t)face_hash((uint32_t)i + 99u) * (h - 8) / 1024, 3, 3, PN_C(0x20));
            cv_curve_t cu = {.fat = 1};
            for (i = 1; i < w - 4; i++)
                cu_to(&cu, x + 1 + i, cy * 256 - PSIN((uint32_t)i * 50000000u) * v[6] / 1024 * (h / 2 - 6) / 4, ph_hot & 0x40 ? C_WHITE : C_HI);
            cu_end(&cu);
        }
        return 1;
    case 24:                                                 /* HYBRID: from the patch's own filter, up or down */
        pn_filter(x, w, 0, 300 + v[0] * 2 / 5, v[1], 0, v[2] - 512, 7);
        return 1;
    case 25:                                                 /* .. its macros: knobs, each with what it moves */
        for (i = 0; i < 4; i++) {
            const char *to = mac_to[i];
            face_knob(x + 29 + i * 60, y + (h - 16) / 2, v[4 + i], 0, PN_C(0x10u << i));
            cv_text(x + 29 + i * 60 - text_w(&FONT_S, to) / 2, y + h - 15, &FONT_S, to, PN_M(0x10u << i));
        }
        return 1;
    case 26: {                                               /* WAVE: the table's frames, one behind the other; the one played */
        const int16_t (*s)[2];
        for (j = 7; j >= 0; j--) {
            uint32_t f = (uint32_t)j * (WT_NF - 1u) / 7u;
            int32_t ox = x + 4 + j * 5, oy = y + h - 14 - j * (h - 30) / 7, ww = w - 44, py = 0, on = v[1] * 7 / 1024 == j;
            s = v[0] < (int32_t)WT_NALL ? wt_spec((uint32_t)v[0], f) : 0;
            for (i = 0; i <= ww; i += 3) {
                int32_t a = 0, k;
                uint32_t q = (uint32_t)i * (0xFFFFFFFFu / (uint32_t)ww);
                for (k = 0; s && k < 6; k++)                 /* (its first harmonics are enough to know it) */
                    a += (s[k][0] / 32 * PSIN(q * (uint32_t)(k + 1) + 0x40000000u) + s[k][1] / 32 * PSIN(q * (uint32_t)(k + 1))) >> 10;
                a = oy - clamp(a, -1024, 1024) * 13 / 1024;
                if (i)
                    on ? cv_fat(ox + i - 3, py, ox + i, a, PN_C(3)) : cv_line(ox + i - 3, py, ox + i, a, j > v[1] * 7 / 1024 ? TE_DIM[0] : TE_MID[0]);
                py = a;
            }
        }
        return 1;
    }
    case 28: pn_filter(x, w, 0, v[1], v[2], 0, v[3], 14); return 1;   /* ACID */
    case 29:                                                 /* .. sixteenths: DEC, every fourth an accent */
        for (i = 0; i < 4; i++) {
            t = i ? 0 : v[5];
            pn_env(x + 2 + i * w / 4, w / 4 - 4, y + (h - 10) / 3 - t * (h - 10) / 3072, h - (h - 10) / 3 + t * (h - 10) / 3072, 0, v[4], v[7] / 12, i ? PN_C(0x90) : PN_C(0xB0));
        }
        return 1;
    case 30: {                                               /* STRINGS: its three registers, and them all moving */
        static const char *const N[3] = {"16'", "8'", "4'"};
        for (i = 0; i < 3; i++)
            pn_lane((uint32_t)i, 4, N[i], WV_SAW, 384u << i, 0, v[i], 0, 1u << i);
        pn_lane(3, 4, "ENS", WV_SIN, 512, 0, 200 + v[3] * 4 / 5, 0x55555555u, 8);
        return 1;
    }
    case 31:
        pn_filter(x, 136, 0, v[4], v[7], 0, 0, 0x90);
        for (i = 0; i < 3; i++)
            pn_osc(x + 144, w - 146, cy, h / 2 - 8, WV_SIN, 256u + (uint32_t)v[5] / 2u, (uint32_t)i * 0x55555555u, 0, i ? TE_MID[0] : PN_C(0x60));
        return 1;
    case 32:                                                 /* MACRO: a chord, a swarm, harmonics, a mouth */
        if (v[0] == 0)
            for (i = 0; i < 4; i++)
                pn_lane((uint32_t)i, 4, 0, i * 300 < v[2] ? WV_SAW : WV_TRI, pn_semi((int32_t[4]){0, 3 + v[1] / 520, 7, 10 + v[1] / 342}[i]), 0, i < 1 + v[3] * 4 / 1025 + 1 ? 1024 : 400, 0, 0xE);
        else if (v[0] == 1)
            for (i = 6; i >= 0; i--)
                pn_osc(x + 2, w - 4, cy, h / 2 - 6 - i * 3, WV_SAW, 640u + (uint32_t)(i * v[1] / 40), (uint32_t)i * PN_DET(v[2]) / 4u, 0, i ? i & 1 ? TE_DIM[0] : TE_MID[0] : PN_C(0xE));
        else if (v[0] == 2)
            pn_bars(x + 2, w - 4, v[2], v[1] / 2, v[3], 500, 0, 0xE);
        else
            pn_mouth(cx, cy, v[3], h < 90 ? 800 : 1024, PN_C(0xE));
        return 1;
    case 33:                                                 /* .. a low-pass gate: tone and level fall together */
        pn_filter(x, w / 2 - 4, 0, v[4], v[5], 0, 0, 0x30);
        pn_env(x + w / 2 + 4, w / 2 - 6, y, h, 0, v[6], 1024 - v[7], PN_C(0xC0));
        return 1;
    case 34: {                                               /* VPS: the phase bent at D, V; VENV: how far the envelope takes it */
        int32_t k;
        for (k = v[2] == 512 ? 1 : 0; k < 2; k++) {
            cv_curve_t cu = {.fat = k};
            for (i = 0; i < w - 4; i++) {
                int32_t q = i * 2048 / (w - 4) & 1023, d = clamp(v[0], 20, 1004), m = clamp(v[1] * 2 + (k ? 0 : (v[2] - 512) * 2), 0, 3072), l;
                q = q < d ? m * q / d : m + (1024 - m) * (q - d) / (1024 - d);
                l = cy * 256 + PSIN(((uint32_t)q << 22) + 0x40000000u) * (h / 2 - 5) / 4;
                cu_to(&cu, x + 2 + i, l, k ? PN_C(3) : PN_M(4));
            }
            cu_end(&cu);
        }
        return 1;
    }
    case 35:
        pn_filter(x, 128, 0, v[4], v[5], 0, 0, 0x30);
        pn_x += 134, pn_w -= 134;
        pn_lane(0, 2, 0, WV_SAW, 640, 0, 1024, PN_DET(v[6]) + 1u, 0x40);
        pn_lane(1, 2, 0, WV_SIN, 320, 0, v[7], 0, 0x80);
        return 1;
    case 36: case 37:                                        /* TERRAIN */
        if (page)
            pn_w = 122;
        pn_orbit(v);
        if (page)
            pn_filter(x + 130, w - 130, 0, v[6], v[7], 0, 0, 0xC0);
        return 1;
    case 40: case 41: {                                      /* WSEQ: its steps, each its wave, as high as it is tuned */
        static const uint8_t F[10] = {WV_SIN, WV_TRI, WV_SAW, WV_PLS, WV_HALF, WV_ORG, WV_HALF, WV_PLS, WV_STEP, WV_NOI};
        const wseq_seq_t *q = &WSEQ_SEQ[(uint32_t)v[0] % WSEQ_NSEQ];
        int32_t sw, st = v[4] * (q->n - 1) / 1024, top = 1;
        if (page)
            w = 122;
        sw = (w - 2) / q->n;
        for (i = 0; i < q->n; i++)
            top = q->st[i].semi > top ? q->st[i].semi : -q->st[i].semi > top ? -q->st[i].semi : top;
        for (i = 0; i < q->n; i++) {
            const wseq_step_t *s = &q->st[i];
            int32_t yy = y + h - 18 - (top > 1 ? (s->semi < 0 ? 0 : s->semi) * v[5] / 512 * (h - 34) / top : h / 2 - 18);
            uint16_t c = page ? i == st ? PN_C(0x10) : TE_MID[0] : TE_COL[0];
            yy = clamp(yy, y + 14, y + h - 16);
            cv_rr(x + 1 + i * sw, yy - 13, sw - 1, 27, TE_DIM[0]);
            if (s->lvl && sw > 5)
                pn_osc(x + 3 + i * sw, sw - 5, yy, 3 + s->lvl * 7 / 15, F[s->wave % 10u], 256, 0, s->wave == FXW_PULSE ? 500 : 0, page ? c : PN_C(1));
            if (v[2] > 60)                                   /* XFADE: each into the next */
                cv_rect(x + 1 + i * sw + sw - 1 - v[2] * sw / 2048, yy + 16, v[2] * sw / 1024, 2, PN_C(4));
            if (page && i == st)
                for (t = 0; t < 4; t++)
                    cv_rect(x + 1 + i * sw + sw / 2 - t, y + 2 + 3 - t, 2 * t + 1, 1, PN_C(0x10));
        }
        if (page)
            pn_filter(x + 130, pn_w - 130, 0, v[6], v[7], 0, 0, 0xC0);
        return 1;
    }
    case 42:                                                 /* JUNO */
        pn_lane(0, 3, "DCO", DCO[v[0] & 3], 768, v[1], 1024, 0, 3);
        pn_lane(1, 3, "SUB", WV_PLS, 384, 0, v[2], 0, 4);
        pn_lane(2, 3, "NOISE", WV_NOI, 768, 0, v[3], 0, 8);
        return 1;
    case 43: pn_filter(x, w, 0, v[5], v[6], v[4] * 90, 0, 0x70); return 1;
    case 44: case 45:                                        /* VECTOR */
        if (page)
            pn_w = w = 170;
        pn_joy(v);
        if (page) {
            pn_w = 240, pn_filter(x + 176, 62, 0, v[7], 100, 0, 0, 0x80);
        }
        return 1;
    case 46: {                                               /* DRUMS: a kick drum's wave: TUNE, DECAY, TONE; the four parts' levels */
        cv_curve_t cu = {.fat = 1};
        int32_t k = 1024 - 16000 / (v[2] + 120), ev = 1024;
        uint32_t q = 0;
        for (i = 0; i < w - 4; i++) {
            int32_t l = cy * 256 - PSIN(q) * ev / 1024 * (h / 2 - 5) / 4;
            l += i < 10 + v[3] / 24 ? ((int32_t)face_hash((uint32_t)i) - 512) * v[3] / 1024 * 10 : 0;
            cu_to(&cu, x + 2 + i, l, PN_C(14));
            l >>= 8;
            cv_rect(x + 2 + i, l < cy ? l : cy, 1, l < cy ? cy - l : l - cy, TE_DIM[0]);
            q += (uint32_t)(60 + v[1] / 8 + 260 * 24 / (i + 24)) * 1000000u;
            ev = ev * k / 1024;
        }
        cu_end(&cu);
        return 1;
    }
    case 47:
        for (i = 0; i < 4; i++)
            pn_drum((uint32_t)i, x + i * w / 4, w / 4 - 2, v[4 + i], PN_C(0x10u << i));
        return 1;
    case 48: {                                               /* PHAT: the punch falls into the note; the sub under it */
        static const uint8_t B[8] = {WV_SIN, WV_SAW, WV_PLS, WV_SAW, WV_PLS, WV_BELL, WV_SIN, WV_PLS};
        cv_curve_t cu = {.fat = 1};
        int32_t lh = h * 2 / 3, m = y + lh / 2;
        uint32_t q = 0;
        for (i = 0; i < w - 4; i++) {
            int32_t pu = i < 60 ? v[1] * (60 - i) / 60 : 0, l = pn_wave(B[v[0] % 8], q, 200);
            if (v[0] == 3)
                l = (l + pn_wave(WV_SAW, q + (uint32_t)i * 9000000u, 0)) / 2;
            l = clamp(l * (1024 + v[3] * 3) / 1024, -1000, 1000) * (700 + pu / 3) / 1024;
            cu_to(&cu, x + 2 + i, m * 256 - l * (lh / 2 - 3) / 4, i < 50 && (ph_hot & 2) ? C_WHITE : PN_C(9));
            q += (uint32_t)(120 + pu / 3) * 780000u;
        }
        cu_end(&cu);
        pn_lane(2, 3, 0, WV_SIN, 360, 0, v[2], 0, 4);
        return 1;
    }
    case 49:
        pn_filter(x, w * 3 / 5, 0, v[4], v[5], 0, v[6] - 512, 0x70);
        pn_env(x + w * 3 / 5 + 8, w * 2 / 5 - 10, y, h, 0, v[7], 60, PN_C(0xC0));
        return 1;
    case 50: {                                               /* GRAND: the hammer (hard: a small round head) at its string */
        int32_t r = 17 - v[1] * 8 / 1024;
        cv_rect(x + 2, y + 12, 4, 22, TE_MID[0]), cv_rect(x + w - 6, y + 12, 4, 22, TE_MID[0]);
        pn_string(x + 6, w - 12, y + 23, 4 + v[1] * 14 / 1024, v[2], PN_C(4));
        cv_line(x + 34, y + 45 + r, x + 34, y + h - 5, TE_COL[0]), cv_rect(x + 33, y + 44 + r, 4, h - 48 - r > 0 ? h - 48 - r : 0, TE_MID[0]);
        cv_disc(x + 35, y + 42 + r / 2, r, PN_C(2)), cv_disc(x + 35, y + 42 + r / 2, r / 2, TE_DIM[0]);
        for (i = 0; i < 4; i++)                               /* KNOCK: the case answers */
            if (v[3] > i * 256)
                for (t = -6 - i * 4; t <= 6 + i * 4; t++)
                    cv_rect(x + 62 + i * 9 - t * t / (12 + i * 8), y + h - 24 + t / 2, 2, 1, PN_C(8));
        for (i = 0; i < 7; i++)                               /* the keys under them */
            cv_rr(x + w - 100 + i * 14, y + h - 32, 13, 30, i == 3 ? PN_C(1) : TE_MID[0]);
        for (i = 0; i < 6; i++)
            if (i != 2)
                cv_rect(x + w - 91 + i * 14, y + h - 32, 8, 18, C_BLACK);
        return 1;
    }
    case 51: {                                               /* .. from above: how far its lid is open: TONE; its overtones: STIFF, LOW */
        int32_t lx = x + 6, ly = y + h - 16, up = 8 + v[4] * (h - 34) / 1024;
        for (i = 0; i < 88; i++) {                            /* the lid: the wing's curve */
            t = i < 40 ? 0 : (i - 40) * (i - 40) / 110;
            cv_rect(lx + i, ly - up * (88 - i) / 88 - 4 + (88 - i) * t / 200, 1, 3, PN_C(0x10));
        }
        cv_line(lx + 8, ly, lx + 8, ly - up * 80 / 88, TE_MID[0]);   /* (its prop) */
        cv_rr(lx, ly - 2, 90, 9, TE_MID[0]);
        for (i = 0; i < 3; i++)
            cv_rect(lx + 6 + i * 36, ly + 7, 4, 8, TE_MID[0]);
        for (i = 0; i < 12; i++) {                            /* its partials: DETUN doubles them, STIFF drives them apart */
            int32_t px = x + 112 + i * 8 + i * i * v[6] / 1024 / 5, l = (h - 8) * (i < 2 ? 500 + v[7] / 2 : 900 - i * (90 - v[4] / 20)) / 1024;
            l = l < 4 ? 4 : l;
            if (px > x + w - 4)
                break;
            if (v[5] > 30)
                cv_rect(px + 1 + v[5] / 256, y + h - 2 - l * 4 / 5, 2, l * 4 / 5, PN_M(0x20));
            cv_rect(px, y + h - 2 - l, 2, l, PN_C(i < 2 ? 0xC0 : 0x50));
        }
        cv_rect(x + 110, y + h - 2, w - 112, 1, TE_MID[0]);
        return 1;
    }
    case 52: {                                               /* TINES: the tine swings at its pickup: near: it barks; off its middle: bell */
        int32_t px = x + w - 52 - v[1] * 26 / 1024, py = cy - 10 + v[2] * 22 / 1024, by = y + h - 18;
        cy += 8, py += 8;
        cv_rr(x + 4, cy - 9, 18, by - cy + 16, TE_MID[0]);
        cv_rr(x + 20, by, w - 74, 7, TE_MID[0]);              /* the tone bar over the tine */
        for (i = 0; i < 5; i++)
            cv_line(x + 22, cy, px - 14, cy + (i - 2) * (3 + v[1] / 220), i == 2 ? PN_C(2) : TE_DIM[0]);
        cv_fat(x + 22, cy, px - 14, cy, PN_C(1));
        for (i = 0; i < 10; i++)                              /* the pickup: a wedge in its coil */
            cv_rect(px + i, py - i, 1, 2 * i + 1, PN_C(6));
        cv_rr(px + 10, py - 14, 30, 29, TE_MID[0]);
        for (i = 0; i < 6; i++)
            cv_rect(px + 14 + i * 4, py - 13, 1, 27, C_BLACK);
        pn_env(x + 24, w - 30, y, cy - y - 14, 0, v[3], 0, PN_C(8));   /* how long it rings */
        return 1;
    }
    case 53: {                                               /* .. its amp: left and right by turns */
        int32_t r = h / 2 - 10, a = PSIN(0x40000000u) * v[5] / 1024;
        cv_rr(x + 2, y + 2, 4 * r + 24, h - 4, C_LINE), cv_rr(x + 4, y + 4, 4 * r + 20, h - 8, C_BLACK);
        pn_speaker(x + 10 + r, cy, r, 512 + a / 2, PN_C(0x30)), pn_speaker(x + 18 + 3 * r, cy, r, 512 - a / 2, PN_C(0x30));
        x += 4 * r + 32, w -= 4 * r + 34;
        pn_osc(x, w, y + h / 4, (h / 4 - 4) * (100 + v[5] * 9 / 10) / 1024, WV_SIN, 256u + (uint32_t)v[6], 0, 0, PN_C(0x60));
        pn_osc(x, w, y + h / 4, (h / 4 - 4) * (100 + v[5] * 9 / 10) / 1024, WV_SIN, 256u + (uint32_t)v[6], 0x80000000u, 0, TE_MID[0]);
        for (i = 0; i < w; i++) {                             /* TONE: dark to bright */
            t = y + h * 3 / 4 - (v[4] - 512) * (i - w / 2) / 512 * (h / 4 - 6) / (w / 2);
            cv_rect(x + i, t, 1, 2, PN_C(0x10));
        }
        return 1;
    }
    case 54: {                                               /* CLAVI: a string on its pins; two pickups and the mute, a quill, a guitar's hole and frets, or its pickup */
        int32_t b = v[0], sy = y + h / 3;
        cv_rr(x + 2, sy - 12, 5, 25, TE_MID[0]), cv_rr(x + w - 7, sy - 12, 5, 25, TE_MID[0]);
        pn_string(x + 7, w - 14, sy, 5 + (1024 - v[2]) * 12 / 1024, v[1], PN_C(2));
        if (b >= 5) {                                         /* a guitar: the neck, then the hole or a pickup */
            cv_rr(x + 7, sy + 20, w / 2, 24, C_LINE);
            for (i = 0; i < 6; i++)
                cv_rect(x + 14 + i * (w / 2 - 12) / 6, sy + 20, 2, 24, TE_MID[0]);
            t = x + w * 3 / 4;
            if (b < 7)
                cv_disc(t, sy + 32, 19, PN_C(1)), cv_disc(t, sy + 32, 15, C_BLACK);
            else
                for (cv_rr(t - 9, sy + 18, 18, 30, PN_C(1)), i = 0; i < (b == 8 ? 4 : 6); i++)
                    cv_disc(t, sy + 22 + i * (b == 8 ? 7 : 4), 1, C_BLACK);
            for (i = 0; i < 3; i++)
                cv_rect(x + 7, sy + 25 + i * 7, w - 14, 1, TE_MID[0]);
            cv_rr(t - 32, sy + 6 - v[3] * 5 / 1024, 9, 12, PN_C(8));      /* the finger or the pick */
            return 1;
        }
        if (b >= 3) {                                         /* the harpsichord's jacks, one of them up */
            for (i = 0; i < 6; i++)
                cv_rr(x + 14 + i * (w - 34) / 6, sy + (i == 1 ? 6 - v[3] * 5 / 1024 : 18), 9, 30, i == 1 ? PN_C(8) : TE_MID[0]);
        } else {
            for (i = 0; i < 2; i++) {                             /* NECK, BRIDGE: the ones it listens to */
                t = i ? x + w * 3 / 4 : x + w * 2 / 5;
                cv_rr(t - 13, sy + 22, 26, 12, (i ? b != 0 : b != 1) ? PN_C(1) : C_LINE);
                for (j = 0; j < 4; j++)
                    cv_disc(t - 8 + j * 5, sy + 28, 1, C_BLACK);
            }
            cv_rr(x + w - 32, sy - 24 + v[2] * 12 / 1024, 18, 14, PN_C(4));   /* the mute comes down on it */
            cv_rr(x + 14, sy + 14 - v[3] * 6 / 1024, 12, 20, PN_C(8));        /* its tangent: CLICK */
        }
        for (j = w / 20, i = 0; i < j; i++)
            cv_rr(x + 2 + i * (w - 4) / j, y + h - 17, (w - 4) / j - 1, 16, i == 1 ? PN_C(8) : TE_MID[0]);
        return 1;
    }
    case 55: pn_filter(x, w, 0, v[4], v[5], (1024 - v[7]) / 8, v[6] - 512, 0xF0); return 1;
    case 56: case 57: {                                      /* TAPES: a tape a key, over its head */
        if (!page) {
            pn_tape(x + 2, w - 4, y + h / 3, 34, v[1], v[2], 2, 4);
            t = x + w / 2;
            cv_rr(t - 14, y + h / 3 + 18, 28, 14, PN_C(8));
            cv_rect(t - 1, y + h / 3 + 18, 2, 14, C_BLACK);
            for (i = 0; i < 9 && h > 80; i++)                 /* the keys; the one that pulls it */
                cv_rr(x + 4 + i * (w - 8) / 9, y + h - 20, (w - 8) / 9 - 1, 19, i == 4 ? PN_C(1) : TE_MID[0]);
            return 1;
        }
        t = v[7] ? 0 : 1;                                     /* END: eight seconds, then it is over */
        pn_reel(x + 24, cy, 19, TE_MID[0]), pn_reel(x + w - 24, cy, t ? 19 : 13, PN_M(0x80));
        pn_tape(x + 48, w - 96, cy, 18 + v[5] * 22 / 1024, 300, 0, 0x20, 0x20);
        for (i = 0; i < v[6] * 40 / 1024; i++)                /* BREATH: air */
            cv_rect(x + 48 + (int32_t)face_hash((uint32_t)i) * (w - 98) / 1024, y + 2 + (int32_t)face_hash((uint32_t)i + 40u) * 14 / 1024, 2, 2, PN_C(0x40));
        cv_line(x + 52, y + h - 8 + (v[4] - 512) * 8 / 512, x + w - 52, y + h - 8 - (v[4] - 512) * 8 / 512, PN_C(0x10));
        return 1;
    }
    case 58:                                                 /* FIVE */
        pn_lane(0, 2, "OSC A", v[0] == 3 ? WV_SAW : DCO[v[0] & 3], v[0] == 3 ? 1100 : 768, v[4], 1024, v[3] > 20 ? (uint32_t)v[3] * 900000u : 0u, 9);
        pn_lane(1, 2, "OSC B", WV_SAW, pn_semi(p[1]) + (uint32_t)clamp(v[2] - 512, 0, 512) / 8u, 0, v[7], 0, 6);
        return 1;
    case 59:
        pn_filter(x, 136, 0, v[5], v[6], 0, 0, 0x60);
        pn_x += 142, pn_w -= 142;
        pn_lane(0, 2, 0, WV_PLS, 512, v[4], 1024, 0, 0x10);
        pn_lane(1, 2, 0, WV_SAW, 512, 0, v[7], 0, 0x80);
        return 1;
    case 60:                                                 /* OBIE: FAT: four of them */
        pn_lane(0, 2, O[0], DCO[v[0] & 3], 768, v[7], 1024, v[3] ? PN_DET(v[2]) / 2u : 0u, 9);
        pn_lane(1, 2, O[1], DCO[v[0] & 3], pn_semi(p[1]), v[7], 1024, v[3] ? PN_DET(v[2]) : 0u, 7);
        return 1;
    case 61:                                                 /* .. its filter from low to high, by the notch */
        for (i = 0; i < 2; i++) {
            t = clamp(i ? v[6] : 1024 - v[6], 0, 1024);
            pn_y = y + (i ? h - h * t / 1024 : h - h * t / 1024), pn_h = h * t / 1024;
            if (pn_h > 12)
                pn_filter(x, 150, i ? 2u : 0u, v[4], v[5], 0, 0, 0x70);
        }
        pn_y = y, pn_h = h, pn_x += 156, pn_w -= 156;
        pn_lane(0, 1, 0, WV_PLS, 512, v[7], 700, 0, 0x80);
        return 1;
    case 62:                                                 /* BLADE */
        pn_lane(0, 3, "OSC", DCO[v[0] & 3], 768, 0, 1024, PN_DET(v[1]), 3);
        pn_lane(1, 3, "SINE", WV_SIN, 768, 0, v[2], 0, 4);
        cv_text(x + 2, y + h * 5 / 6 - 8, &FONT_S, "SWELL", ph_hot & 8 ? C_WHITE : C_GRAY);
        pn_env(x + 48, w - 50, y + h * 2 / 3 + 2, h / 3 - 2, v[3] * 2, 900, 700, PN_C(8));
        return 1;
    case 63: pn_filter(x, w, 0, v[5], v[6], v[4] * 3 / 4, 0, 0x70); return 1;
    case 64: {                                               /* LINEAR: a recorded attack, then the synth */
        int32_t pk = v[1], len = 14 + v[2] * (w * 3 / 5) / 1024;
        for (i = 0; i < w - 4; i += 2) {
            int32_t l = i < len ? pk * (len - i) / len * (v[0] == 1 ? 300 + (int32_t)face_hash((uint32_t)i) * 7 / 10 : 600 + PSIN((uint32_t)i * (v[0] == 0 || v[0] == 5 ? 900000000u : 500000000u)) / 3) / 1024 : 0;
            if (v[3] > 40)
                l = l * (1024 - v[3] / 2 + PSIN((uint32_t)i * 170000000u) * v[3] / 2048) / 1024;
            t = 280 * (i < 50 ? i * 20 : 1024) / 1024;
            t = t * (h / 2 - 4) / 1024, l = l * (h / 2 - 4) / 1024;
            cv_rect(x + 2 + i, cy - t, 1, 2 * t + 1, TE_MID[0]);
            if (l > 0)
                cv_rect(x + 2 + i, cy - l, 1, 2 * l + 1, PN_C(15));
        }
        return 1;
    }
    case 65:
        pn_filter(x, 116, 0, v[5], v[6], 0, 0, 0x60);
        pn_x += 122, pn_w -= 122;
        pn_lane(0, 1, 0, v[4] == 0 ? WV_SAW : WV_PLS, 512, v[4] == 2 ? 500 : 0, 700, PN_DET(v[7]) + 1u, 0x90);
        return 1;
    case 66:                                                 /* SUPER: seven saws, apart by DETUN, the six as loud as MIX */
        for (i = 6; i >= 0; i--)
            pn_osc(x + 48, w - 50, y + h / 4, (h / 4 - 3) * (i ? v[1] : 1024) / 1024, v[7] ? WV_PLS : WV_SAW, 768, (uint32_t)((i & 1 ? 1 : -1) * (i + 1) / 2) * (uint32_t)(v[0] * 500000), 0, i ? i > 3 ? TE_DIM[0] : TE_MID[0] : PN_C(3));
        cv_text(x + 2, y + h / 4 - 8, &FONT_S, "SAWS", C_GRAY);
        pn_y = y + h / 2, pn_h = h / 2;
        pn_lane(0, 2, "SUB", WV_SIN, 384, 0, v[2], 0, 4);
        pn_lane(1, 2, "NOISE", WV_NOI, 768, 0, v[3], 0, 8);
        return 1;
    case 67: pn_filter(x, w, 0, v[4], v[5], v[6] * 3 / 4, 0, 0x70); return 1;
    case 68: {                                               /* MONO1: its mixer */
        static const char *const N[4] = {"SAW", "PULSE", "SUB", "NOISE"};
        static const uint8_t S[4] = {WV_SAW, WV_PLS, WV_PLS, WV_NOI};
        for (i = 0; i < 4; i++)
            pn_lane((uint32_t)i, 4, N[i], S[i], i == 2 ? v[7] ? 192 : 384 : 768, i == 1 ? v[4] : i == 2 && v[7] == 2 ? 500 : 0, v[i], 0, 1u << i);
        return 1;
    }
    case 69:
        pn_filter(x, 116, 0, v[5], v[6], 0, 0, 0x60);
        pn_x += 122, pn_w -= 122;
        pn_lane(0, 1, 0, WV_PLS, 512, v[4], 700, 0, 0x10);
        return 1;
    case 70: case 71: {                                      /* PIPES: a rank a stop; the wind under them */
        static const char *const N[5] = {"16", "FLUTE", "PRINC", "MIX", "REED"};
        static const uint8_t T[5] = {100, 82, 90, 56, 74}, CN[5] = {3, 4, 4, 6, 4}, CW[5] = {12, 9, 9, 4, 9};
        for (i = 0; i < 5; i++) {
            pn_pipes(x + 2 + i * 48, CN[i], v[i], T[i], CW[i], PN_C(1u << i));
            cv_text(x + 23 + i * 48 - text_w(&FONT_S, N[i]) / 2, y + h - 14, &FONT_S, N[i], ph_hot >> i & 1u ? C_WHITE : C_GRAY);
        }
        if (page) {
            for (i = 0; i < v[6] * 30 / 1024; i++)            /* CHIFF: a puff at the mouths */
                cv_rect(x + 50 + (int32_t)face_hash((uint32_t)i) * 90 / 1024, y + h - 44 + (int32_t)face_hash((uint32_t)i + 7u) * 14 / 1024, 2, 2, ph_hot & 0x40 ? C_WHITE : C_HI);
            pn_osc(x + 2, w - 4, y + 6, 1 + v[7] * 5 / 1024, WV_SIN, 1024, PN_DET(v[5]), 0, PN_M(0x20));
            pn_osc(x + 2, w - 4, y + 6, 1 + v[7] * 5 / 1024, WV_SIN, 1024, 0, 0, PN_C(0x80));
        }
        return 1;
    }
    case 72: {                                               /* MALLET: the bar or the bell it is, and what strikes it where */
        int32_t r = 11 - v[1] * 6 / 1024, px;
        if (v[0] == 8) {                                      /* a bell: its curve */
            for (i = 0; i < h - 16; i++) {
                t = 14 + i * i / 60 + (i > h - 28 ? (i - h + 28) : 0);
                cv_rect(x + 70 - t, y + 8 + i, 2 * t, 1, i > h - 24 ? PN_C(1) : TE_MID[0]);
            }
            cv_rr(x + 65, y + 2, 10, 8, TE_MID[0]);
            px = x + 104 + v[3] * 14 / 1024;
        } else if (v[0] == 7) {                               /* tubes that hang */
            for (i = 0; i < 9; i++)
                cv_rr(x + 6 + i * 14, y + 8, 9, h - 14 - i * 5, i == 4 ? PN_C(1) : TE_MID[0]);
            cv_rect(x + 2, y + 5, 128, 3, TE_DIM[0]);
            px = x + 68;
        } else {
            for (i = 0; i < 9; i++) {                         /* bars, or a kalimba's and a music box's tongues, held at one end */
                t = v[0] == 5 || v[0] == 6 ? 2 * (i < 4 ? 4 - i : i - 4) * 4 : i * 3;
                cv_rr(x + 4 + i * 14, y + 4 + (v[0] >= 5 ? 0 : t), 12, h - 8 - (v[0] >= 5 ? t : 2 * t), i == 4 ? PN_C(1) : TE_MID[0]);
                if (v[0] < 5)
                    cv_rect(x + 9 + i * 14, y + 8 + t, 2, 2, C_BLACK), cv_rect(x + 9 + i * 14, y + h - 10 - t, 2, 2, C_BLACK);
            }
            px = x + 66;
        }
        t = v[0] == 8 ? y + h - 26 : cy + (v[3] - 512) * (h / 2 - 18) / 512;      /* POS: along the bar */
        cv_fat(px, t, px + 34, t + 14 > y + h - 3 ? y + h - 3 : t + 14, TE_DIM[0]);
        cv_disc(px, t, r + 2, C_BLACK), cv_disc(px, t, r, PN_C(ph_hot & 8 ? 8 : 2));      /* MALET: soft and big .. hard and small */
        pn_env(x + 146, w - 148, y + 4, h - 8, 0, v[2], 0, PN_C(4));
        return 1;
    }
    case 73:                                                 /* .. its tubes, as full as TUBE; the discs that turn on top of them: MOTOR */
        for (i = 0; i < 9; i++) {
            int32_t l = h - 26 - i * 4, d = 5 - v[6] * (i & 1 ? 4 : 2) / 1024;
            cv_rect(x + 2 + i * 14, y + 2, 12, 5, i == 4 ? PN_C(0x10) : TE_COL[0]);
            pn_ring(x + 8 + i * 14, y + 14, 5, d < 1 ? 1 : d, PN_C(0x40));
            cv_rr(x + 3 + i * 14, y + 21, 10, l, TE_MID[0]);
            t = v[5] * (l - 4) / 1024;
            cv_rect(x + 5 + i * 14, y + 19 + l - t, 6, t, PN_C(0x20));
        }
        for (i = 0; i < 5; i++) {                             /* its modes: the first, and how loud the others are */
            t = i ? (h / 2 - 8) * (300 + v[4] * 7 / 10) / 1024 * (7 - i) / 6 : h / 2 - 6;
            cv_rect(x + 146 + i * (8 + i * 2), y + h / 2 - 4 - t, 3, t, PN_C(0x10));
        }
        pn_osc(x + 144, w - 146, y + h * 3 / 4, 2 + v[6] * (h / 4 - 6) / 1024, WV_SIN, 256u + (uint32_t)v[7], 0, 0, PN_C(0xC0));
        return 1;
    default:
        return 0;
    }
    /* (the first two filters: how hard they are driven, a wave; TRACK as the keys go up) */
    t = e == 0u || e == 13u || e == 4u ? v[6] : 0;
    {
        cv_curve_t cu = {.fat = 1};
        for (i = 0; i < 60; i++)
            cu_to(&cu, x + w - 63 + i, (y + 14) * 256 - clamp(PSIN((uint32_t)i * 143000000u) * (300 + t * 3) / 1024, -1000, 1000) * 5 / 2, PN_C(0x40));
        cu_end(&cu);
    }
    if (e != 4u)
        for (i = 0; i < 5; i++)
            cv_rr(x + 6 + i * 9, y + 20 - i * v[7] * 4 / 1024, 7, 4, PN_C(0x80));
    return 1;
}

/* ---- the effects: the machine left, what it makes of a sound right */
enum { PM_BOX, PM_RACK, PM_TAPE, PM_AMP, PM_WAH, PM_ROTOR, PM_DISC, PM_TANK, PM_SCREAM, PM_BLACK, PM_BIG, PM_ROUND, PM_TREAD, PM_HEAD, PM_VALVE };
enum { PR_CLIP, PR_BITS, PR_PHASE, PR_COMB, PR_CHOR, PR_FILT, PR_ECHO, PR_ROOM, PR_RING, PR_MOUTH, PR_COMP, PR_BANDS, PR_PUMP, PR_GATE,
       PR_EQ, PR_AM, PR_PAN, PR_ROTOR, PR_SHIFT, PR_OCT, PR_HARM, PR_CLOUD, PR_STUT, PR_WORN, PR_WIDE, PR_NONE };
static const struct { uint8_t mach, pic; const char *name; } FXP[] = {
    {PM_BOX, PR_NONE, "OFF"}, {PM_BOX, PR_CLIP, "DRIVE"}, {PM_BOX, PR_CLIP, "SOFT CLIP"}, {PM_BOX, PR_CLIP, "HARD CLIP"}, {PM_BOX, PR_CLIP, "WAVEFOLDER"},
    {PM_BOX, PR_CLIP, "FUZZ"}, {PM_BOX, PR_BITS, "BITCRUSHER"}, {PM_BOX, PR_PHASE, "PHASER"}, {PM_BOX, PR_COMB, "FLANGER"}, {PM_BOX, PR_CHOR, "CHORUS PEDAL"},
    {PM_RACK, PR_CHOR, "JUNO I"}, {PM_RACK, PR_CHOR, "JUNO II"}, {PM_RACK, PR_CHOR, "JUNO I+II"}, {PM_BOX, PR_FILT, "FILTER"}, {PM_BOX, PR_CHOR, "CHORUS"},
    {PM_RACK, PR_ECHO, "DELAY"}, {PM_RACK, PR_ECHO, "PING-PONG"}, {PM_TAPE, PR_ECHO, "TAPE DELAY"}, {PM_RACK, PR_ROOM, "ROOM"}, {PM_TANK, PR_ROOM, "PLATE"},
    {PM_RACK, PR_ROOM, "HALL"}, {PM_RACK, PR_ROOM, "SHIMMER"},
    {PM_BOX, PR_RING, "RING MODULATOR"}, {PM_BOX, PR_MOUTH, "VOWEL FILTER"}, {PM_SCREAM, PR_CLIP, "GREEN OVERDRIVE"}, {PM_BLACK, PR_CLIP, "RAT DISTORTION"},
    {PM_BIG, PR_CLIP, "BIG FUZZ"}, {PM_ROUND, PR_CLIP, "OCTAVE FUZZ"}, {PM_HEAD, PR_CLIP, "GUITAR AMP"}, {PM_TAPE, PR_CLIP, "TAPE MACHINE"},
    {PM_RACK, PR_COMP, "COMPRESSOR"}, {PM_RACK, PR_BANDS, "MULTIBAND"}, {PM_RACK, PR_PUMP, "PUMP"}, {PM_RACK, PR_GATE, "TRANCE GATE"}, {PM_WAH, PR_FILT, "AUTO WAH"},
    {PM_RACK, PR_FILT, "LADDER FILTER"}, {PM_RACK, PR_COMB, "RESONATOR"}, {PM_RACK, PR_EQ, "TUBE EQ"}, {PM_RACK, PR_EQ, "EXCITER"}, {PM_AMP, PR_AM, "TREMOLO"},
    {PM_BOX, PR_PAN, "AUTO PAN"}, {PM_ROTOR, PR_ROTOR, "ROTARY SPEAKER"}, {PM_RACK, PR_CHOR, "ENSEMBLE"}, {PM_RACK, PR_CHOR, "DIMENSION"},
    {PM_BOX, PR_PHASE, "VIBE"}, {PM_RACK, PR_SHIFT, "FREQ SHIFTER"}, {PM_BOX, PR_OCT, "OCTAVER"}, {PM_RACK, PR_HARM, "HARMONIZER"},
    {PM_TAPE, PR_ECHO, "TAPE ECHO"}, {PM_BOX, PR_ECHO, "ANALOG DELAY"}, {PM_RACK, PR_ECHO, "REVERSE DELAY"}, {PM_TANK, PR_ROOM, "SPRING REVERB"},
    {PM_RACK, PR_ROOM, "GATED REVERB"}, {PM_BOX, PR_CLOUD, "GRAIN CLOUD"}, {PM_RACK, PR_STUT, "STUTTER"}, {PM_DISC, PR_WORN, "OLD RECORD"}, {PM_RACK, PR_WIDE, "STEREO WIDTH"},
    {PM_VALVE, PR_CLIP, "TUBE PREAMP"}, {PM_TREAD, PR_CLIP, "CHAINSAW"},
};
#include "fx_mods.h"                                       /* (the names, also where the effects are modules) */
#define FXM_N3(id, sym, name) [(id) - MOD_FX_FIRST] = name,
/* the modules by their names (a module of yours in the same place is another effect) */
enum { FX_M_RING = FT_MOD1, FX_M_VOWEL, FX_M_TUBES, FX_M_RAT, FX_M_MUFF, FX_M_OCTFZ, FX_M_AMP, FX_M_REEL, FX_M_OPTO, FX_M_OTT, FX_M_PUMP, FX_M_GATE, FX_M_WAH,
       FX_M_LADDR, FX_M_COMB, FX_M_PULTC, FX_M_AIR, FX_M_TREM, FX_M_PAN, FX_M_ROTOR, FX_M_ENSEM, FX_M_DIMEN, FX_M_VIBE, FX_M_SHIFT, FX_M_OCTAV, FX_M_HARMO,
       FX_M_ECHO, FX_M_BBD, FX_M_REVRS, FX_M_SPRNG, FX_M_GATED, FX_M_CLOUD, FX_M_STUTR, FX_M_LOFI, FX_M_WIDE, FX_M_VALVE, FX_M_CHAIN, FX_M_END };
_Static_assert(sizeof FXP / sizeof FXP[0] == FX_M_END, "a picture for every effect");

/* the picture of effect ty, or 0 (none, or not the one we know) */
UI_SMALL static uint32_t pn_fx_known(int32_t ty)
{
    static const char *const M[] = {FX_MODS(FXM_N3)};
    return ty > FT_OFF && ty < (int32_t)NELEM(FXP) && (ty < FT_MOD1 || (M[ty - FT_MOD1] && str_eq(N_FXT[ty], M[ty - FT_MOD1])));
}

/* a tube, w wide, its foot at y1: the hotter (0..1024) the more its plates glow */
UI_SMALL static void pn_tube(int32_t cx, int32_t y0, int32_t y1, int32_t w, int32_t hot, uint32_t on)
{
    int32_t r = w / 2, k = y1 - y0, i;
    uint16_t glow = !on ? C_LINE : hot > 700 ? C_WHITE : hot > 350 ? TE_COL[0] : TE_MID[0];
    cv_disc(cx, y0 + r, r, C_GRAY), cv_rect(cx - r, y0 + r, w + 1, k - r - 4, C_GRAY);
    cv_disc(cx, y0 + r, r - 1, C_BLACK), cv_rect(cx - r + 1, y0 + r, w - 1, k - r - 4, C_BLACK);
    if (on && hot > 200)                                     /* the light it throws on the glass */
        cv_rect(cx - r + 2, y0 + r + 1, w - 3, k - r - 6, hot > 700 ? TE_MID[0] : TE_DIM[0]);
    cv_rect(cx - r / 2, y0 + r, r / 2 * 2 + 1, k - r - 7, C_LINE);
    for (i = cx - r / 2 + 1; i < cx + r / 2; i += 2)
        cv_rect(i, y0 + r + 2, 1, k - r - 11, glow);
    cv_rect(cx - r / 2 - 1, y0 + r - 1, r / 2 * 2 + 3, 1, C_GRAY);
    cv_rect(cx - r + 1, y1 - 4, w - 1, 4, C_LINE);
}
/* the machine, 56 wide at x: its knobs stand as yours do; on: its lamp */
UI_SMALL static void pn_machine(uint32_t m, int32_t x, const int32_t *v, uint32_t on)
{
    int32_t i, y = pn_y, h = pn_h, cx = x + 28, cy = y + h / 2;
    uint16_t body = on ? TE_MID[0] : C_LINE;
    if (m == PM_BOX) {                                       /* a pedal: three knobs, the lamp, the switch */
        cv_rr(x + 5, y, 46, h, body);
        for (i = 0; i < 3; i++)
            pn_mini(x + 14 + i * 14, y + (i == 1 ? 21 : 11), 6, v[i], C_BLACK, PN_C(1u << i));
        cv_disc(cx, y + 36, 2, on ? C_WHERE : C_BLACK);
        cv_disc(cx, y + h - 17, 11, C_BLACK), cv_disc(cx, y + h - 17, 9, C_GRAY), cv_disc(cx, y + h - 17, 6, C_LINE);
        return;
    }
    if (m == PM_SCREAM) {                                    /* the green one: three knobs in a row, a plate for the whole foot */
        cv_rr(x + 6, y, 44, h, body);
        for (i = 0; i < 3; i++)
            pn_mini(x + 14 + i * 14, y + (i == 1 ? 20 : 10), 6, v[i], C_BLACK, PN_C(1u << i));
        cv_disc(cx, y + 8, 2, on ? C_WHERE : C_BLACK);
        cv_rr(x + 10, cy - 1, 36, h / 2 - 4, C_BLACK), cv_rr(x + 12, cy + 1, 32, h / 2 - 8, C_LINE);
        for (i = 0; i < 4; i++)
            cv_rect(x + 15, cy + 5 + i * (h / 2 - 14) / 4, 26, 2, C_BLACK);
        return;
    }
    if (m == PM_BLACK) {                                     /* the black one: a plain steel box, white lines */
        cv_rr(x + 3, y, 50, h, C_GRAY), cv_rr(x + 4, y + 1, 48, h - 2, C_BLACK);
        for (i = 0; i < 3; i++)
            pn_mini(x + 13 + i * 15, y + 12, 6, v[i], C_LINE, PN_C(1u << i));
        cv_rect(x + 8, y + 24, 40, 1, C_GRAY), cv_rect(x + 8, y + 41, 40, 1, C_GRAY);
        for (i = 0; i < 5; i++)                              /* teeth */
            cv_line(x + 9 + i * 8, y + 38, x + 13 + i * 8, y + 28, on ? TE_COL[0] : C_LINE), cv_line(x + 13 + i * 8, y + 28, x + 17 + i * 8, y + 38, on ? TE_COL[0] : C_LINE);
        cv_disc(x + 12, y + h - 14, 2, on ? C_WHERE : C_LINE);
        cv_disc(cx + 6, y + h - 16, 10, C_LINE), cv_disc(cx + 6, y + h - 16, 8, C_GRAY), cv_disc(cx + 6, y + h - 16, 5, C_LINE);
        return;
    }
    if (m == PM_BIG) {                                       /* the big one: wide, three large knobs on a dark face */
        cv_rr(x, y, 56, h, C_GRAY), cv_rr(x + 1, y + 1, 54, h - 2, body), cv_rr(x + 4, y + 4, 48, h / 2 - 2, C_BLACK);
        pn_mini(x + 14, y + 14, 8, v[0], C_LINE, PN_C(1u)), pn_mini(cx, y + h / 2 - 9, 8, v[1], C_LINE, PN_C(2u));
        pn_mini(x + 42, y + 14, 8, v[2], C_LINE, PN_C(4u));
        cv_disc(x + 12, cy + 12, 2, on ? C_WHERE : C_BLACK);
        cv_disc(cx, y + h - 16, 11, C_BLACK), cv_disc(cx, y + h - 16, 9, C_GRAY), cv_disc(cx, y + h - 16, 6, C_LINE);
        return;
    }
    if (m == PM_ROUND) {                                     /* the round one, that smiles */
        int32_t r = h / 2 - 1 < 28 ? h / 2 - 1 : 28;
        cv_disc(cx, cy, r, body), cv_disc(cx, cy, r - 2, C_BLACK), cv_disc(cx, cy, r - 3, body);
        pn_mini(cx - 12, cy - 9, 7, v[0], C_BLACK, PN_C(1u)), pn_mini(cx + 12, cy - 9, 7, v[1], C_BLACK, PN_C(2u));
        pn_mini(cx, cy + 5, 4, v[2], C_BLACK, PN_C(4u));
        for (i = -14; i < 14; i++)
            cv_rect(cx + i, cy + 19 - i * i / 24, 1, 3, C_BLACK);
        cv_disc(cx, cy - 20, 2, on ? C_WHERE : C_BLACK);
        return;
    }
    if (m == PM_TREAD) {                                     /* the metal one: knobs on top, the treadle below */
        cv_rr(x + 5, y, 46, h, C_GRAY), cv_rr(x + 6, y + 1, 44, h - 2, C_BLACK), cv_rr(x + 8, y + 3, 40, h - 6, body);
        cv_rect(x + 8, y + 5, 40, 17, C_BLACK);
        for (i = 0; i < 3; i++)
            pn_mini(x + 15 + i * 13, y + 13, 5, v[i], C_LINE, PN_C(1u << i));
        cv_disc(cx, y + 27, 2, on ? C_WHERE : C_BLACK);
        cv_rr(x + 11, y + 33, 34, h - 40, C_BLACK);
        for (i = 0; i < 4; i++)                              /* a chain's teeth in the rubber */
            cv_line(x + 14 + i * 7, y + h - 14, x + 17 + i * 7, y + 39, C_GRAY), cv_line(x + 17 + i * 7, y + 39, x + 20 + i * 7, y + h - 14, C_GRAY);
        return;
    }
    if (m == PM_HEAD) {                                      /* an amplifier: its tubes glow with GAIN, the cabinet below */
        cv_rr(x, y, 56, h * 2 / 5, body), cv_rr(x + 2, y + 2, 52, h * 2 / 5 - 13, C_BLACK);
        for (i = 0; i < 3; i++)
            pn_tube(x + 12 + i * 16, y + 3, y + h * 2 / 5 - 11, 10, v[1] * (i < 1 + v[0] / 342 ? 1 : 0), on);
        for (i = 0; i < 3; i++)
            pn_mini(x + 12 + i * 16, y + h * 2 / 5 - 5, 4, v[i], C_BLACK, PN_C(1u << i));
        cv_rr(x, y + h * 2 / 5 + 2, 56, h - h * 2 / 5 - 2, body), cv_rr(x + 3, y + h * 2 / 5 + 5, 50, h - h * 2 / 5 - 8, TE_G1);
        pn_speaker(cx, y + h * 7 / 10 + 1, (h * 3 / 5 - 10) / 2, on ? 700 : 100, body);
        return;
    }
    if (m == PM_VALVE) {                                     /* a preamp: one big tube behind its grille */
        cv_rr(x, y, 56, h, body), cv_rr(x + 3, y + 3, 50, h - 24, C_BLACK);
        pn_tube(cx, y + 6, y + h - 24, 26, 220 + v[0] * 3 / 4, on);
        cv_disc(x + 9, y + 9, 2, on ? C_WHERE : C_LINE);
        for (i = 0; i < 3; i++)
            pn_mini(x + 12 + i * 16, y + h - 11, 6, v[i], C_BLACK, PN_C(1u << i));
        return;
    }
    if (m == PM_RACK) {                                      /* a unit of a rack: its window, its knobs */
        cv_rr(x, y + 6, 56, h - 12, body);
        for (i = 0; i < 4; i++)
            cv_disc(i & 1 ? x + 52 : x + 3, i & 2 ? y + h - 11 : y + 10, 1, C_BLACK);
        cv_rr(x + 7, y + 13, 42, h / 2 - 14, C_BLACK);
        for (i = 0; i < 9; i++)
            cv_rect(x + 10 + i * 4, y + 17, 3, h / 2 - 22, i * 114 < v[0] ? PN_C(1) : TE_DIM[0]);
        for (i = 0; i < 3; i++)
            pn_mini(x + 13 + i * 15, y + h - 23, 6, v[i], C_BLACK, PN_C(1u << i));
        cv_rect(x + 45, y + 9, 3, 2, on ? C_WHERE : C_BLACK);
        return;
    }
    if (m == PM_TAPE) {
        cv_rr(x, y + 2, 56, h - 4, body), cv_rr(x + 2, y + 4, 52, h - 28, C_BLACK);
        pn_reel(x + 15, y + 19, 11, body), pn_reel(x + 41, y + 19, 11, body);
        cv_line(x + 6, y + 26, x + 24, y + 42, body), cv_line(x + 50, y + 26, x + 32, y + 42, body);
        cv_rr(x + 22, y + 40, 12, 7, on ? TE_COL[0] : C_LINE);
        for (i = 0; i < 3; i++)
            pn_mini(x + 13 + i * 15, y + h - 12, 6, v[i], C_BLACK, PN_C(1u << i));
        return;
    }
    if (m == PM_AMP) {
        cv_rr(x, y, 56, h, body), cv_rr(x + 3, y + 20, 50, h - 23, TE_G1);
        for (i = 0; i < 3; i++)
            pn_mini(x + 13 + i * 15, y + 10, 6, v[i], C_BLACK, PN_C(1u << i));
        pn_speaker(cx, y + 20 + (h - 23) / 2, (h - 27) / 2, on ? 700 : 100, body);
        return;
    }
    if (m == PM_WAH) {                                       /* the treadle, from the side: BASE tilts it */
        int32_t a = 8 + v[1] * 22 / 1024;
        cv_rr(x + 2, cy + 20, 52, 12, body);
        for (i = 0; i < 48; i++)
            cv_rect(x + 4 + i, cy + 12 - a + (48 - i) * (a - 11) / 24, 1, 6, PN_C(2));
        cv_rect(cx - 2, cy + 2, 5, 18, C_GRAY);
        cv_disc(x + 46, cy + 26, 2, on ? C_WHERE : C_BLACK);
        return;
    }
    if (m == PM_ROTOR) {                                     /* a cabinet: the horn above, the drum below */
        cv_rr(x, y, 56, h, body);
        cv_rr(x + 5, y + 4, 46, h / 2 - 7, C_BLACK), cv_rr(x + 5, cy + 2, 46, h / 2 - 7, C_BLACK);
        cv_fat(x + 10, y + h / 4 + 4, x + 45, y + h / 4 - 4, on ? TE_COL[0] : C_LINE), cv_disc(x + 44, y + h / 4 - 4, 4, on ? TE_COL[0] : C_LINE);
        cv_disc(cx, y + h / 4, 3, C_WHITE);
        cv_rr(x + 13, cy + 8, 30, h / 2 - 19, body), cv_rect(cx - 1, cy + 8, 2, h / 2 - 19, C_BLACK);
        return;
    }
    if (m == PM_DISC) {                                      /* a record under its arm */
        int32_t r = 27;
        cv_disc(cx, cy, r, on ? TE_MID[0] : C_LINE);
        cv_disc(cx, cy, r - 1, C_BLACK);
        for (i = 0; i < 3; i++)
            pn_ring(cx, cy, 22 - i * 4, 22 - i * 4, C_LINE);
        cv_disc(cx, cy, 8, on ? TE_COL[0] : C_LINE), cv_disc(cx, cy, 1, C_BLACK);
        cv_fat(x + 52, y + 2, x + 50, cy - 4, C_GRAY), cv_fat(x + 50, cy - 4, x + 42, cy + 10, C_GRAY);
        return;
    }
    cv_rr(x, y + 4, 56, h - 8, body), cv_rr(x + 3, y + 7, 50, h - 14, C_BLACK);   /* PM_TANK: springs, or a plate, hung in a frame */
    for (i = 0; i < 3; i++) {
        int32_t yy = y + 18 + i * (h - 36) / 2, k;
        cv_curve_t cu = {.fat = 0};
        for (k = 0; k < 44; k++)
            cu_to(&cu, x + 6 + k, yy * 256 + PSIN((uint32_t)k * 900000000u) * 5 / 4, on ? TE_COL[0] : C_LINE);
        cu_end(&cu);
    }
}

UI_SMALL static int32_t pn_soft(int32_t a) { return a * 1000 / ((a < 0 ? -a : a) + 700); }
UI_SMALL static int32_t pn_shape(int32_t ty, int32_t s, const int32_t *v)   /* a sine through distortion ty */
{
    int32_t g = v[0], b = v[1], a = s * (1024 + g * 7) / 1024, m = a < 0 ? -a : a;
    switch (ty) {
    case FT_HARD: case FX_M_RAT: return clamp(a, -900, 900);
    case FT_FOLD: return PSIN((uint32_t)(s * (260 + g)) * 900u);
    case FT_FUZZ: return a > 0 ? (a > 900 ? 900 : a) : (a < -500 ? -500 : a);
    case FX_M_TUBES: return pn_soft(s * (300 + g * 5) / 1024) * 3 / 4 + s / 3;
    case FX_M_MUFF: a = clamp(a * 2, -900, 900); return a - a * (s < 0 ? -s : s) / 2800;
    case FX_M_OCTFZ: a = clamp(a, -900, 900); return a + ((s < 0 ? -s : s) * 2 - 1024 - a) * b / 1200;
    case FX_M_VALVE: m = 100 + b * 7 / 8; return (pn_soft(s * (500 + g * 5) / 1024 + m) - pn_soft(m)) * 5 / 4 + b / 6;
    case FX_M_CHAIN: a = s * (3000 + g * 12) / 1024; return a > 0 ? (a > 950 ? 950 : a) : (a < -760 ? -760 : a);
    case FX_M_AMP: a = pn_soft(s * (700 + b * (2 + g / 170)) / 1024 + 200) - 222; return clamp(a * (1024 + g) / 900, -860, 980);
    default: return a * 1000 / (m + 700) * 9 / 10;
    }
}
/* how loud overtone k (0: the lowest) comes through its TONE, less this many 1/8 of 6 dB */
UI_SMALL static int32_t pn_tone(int32_t ty, int32_t k, const int32_t *v)
{
    switch (ty) {
    case FX_M_TUBES: case FT_SOFT: case FT_HARD: case FT_FOLD: case FT_FUZZ: return k * (1024 - v[1]) / 400;
    case FX_M_RAT: return k * v[1] / 330;
    case FX_M_MUFF: return k < 4 ? k * v[1] / 200 - v[1] * 3 / 512 + 6 : k * (1024 - v[1]) / 400 + 2;
    case FX_M_CHAIN: return k < 2 ? 12 - v[1] / 64 : k < 8 ? 14 - v[2] / 60 : 6 + k;
    case FX_M_OCTFZ: case FX_M_VALVE: case FX_M_AMP: return k * (1024 - v[2]) / 400;
    default: return 0;
    }
}
/* a drive: the wave as it was and as it is now, and at the right the overtones that makes (the first twelve, 48 dB high) */
UI_SMALL static void pn_drive(int32_t ty, const int32_t *v)
{
    int32_t x = pn_x, w = pn_w - 58, h = pn_h, cy = pn_y + h / 2, a = h / 2 - 3, i, k, o, bx = x + w + 9, bh = h - 4;
    int32_t l = ty == FX_M_TUBES || ty == FX_M_RAT || ty == FX_M_MUFF || (ty >= FT_SOFT && ty <= FT_FUZZ) ? 400 + v[2] * 5 / 8 : 1024;
    int16_t f[48];
    cv_curve_t cu = {.fat = 1}, cq = {.fat = 0};
    pn_dots(x, cy, x + w, C_LINE);
    for (i = 0; i < w; i++) {
        int32_t s = PSIN((uint32_t)i * (0xFFFFFFFFu / (uint32_t)w) * 2u);
        cu_to(&cq, x + i, cy * 256 - s * a / 4, TE_MID[0]);
        o = clamp(pn_shape(ty, s, v) * l / 1024, -1024, 1024);
        cu_to(&cu, x + i, cy * 256 - o * a / 4, PN_C(7));
        o = cy - o * a / 1024;
        cv_rect(x + i, o < cy ? o + 1 : cy, 1, o < cy ? cy - o - 1 : o - cy, TE_DIM[0]);
    }
    cu_end(&cq), cu_end(&cu);
    for (i = 0; i < 48; i++)
        f[i] = (int16_t)pn_shape(ty, PSIN((uint32_t)i * 89478485u), v);
    for (k = 0; k < 12; k++) {
        int32_t re = 0, im = 0, db;
        for (i = 0; i < 48; i++) {
            uint32_t q = (uint32_t)(i * (k + 1) % 48) * 89478485u;
            im += f[i] * PSIN(q) >> 10, re += f[i] * PSIN(q + 0x40000000u) >> 10;
        }
        re = re < 0 ? -re : re, im = im < 0 ? -im : im;
        re = re > im ? re + im / 2 : im + re / 2;            /* (its size, near enough); 24 x 1024: all of a full sine */
        db = 0;
        while (re > 1 && db < 120) {                         /* 1/8 of 6 dB each */
            re -= (re + 6) / 12 > 0 ? (re + 6) / 12 : 1, db++;
        }
        db = clamp(db - 48 - pn_tone(ty, k, v), 0, 64);      /* (a full sine: 115) */
        cv_rect(bx + k * 4, pn_y + 2 + bh - 1, 3, 1, C_LINE);
        if (db)
            cv_rect(bx + k * 4, pn_y + 2 + bh - db * bh / 64, 3, db * bh / 64, k & 1 ? PN_M(7) : PN_C(7));
    }
}

UI_SMALL static void pn_result(int32_t ty, uint32_t pic, const int32_t *v)
{
    int32_t x = pn_x, y = pn_y, w = pn_w, h = pn_h, cy = y + h / 2, a = h / 2 - 4, i, j, l, t, py = cy;
    cv_curve_t cu = {.fat = 1}, cq = {.fat = 0};
    switch (pic) {
    case PR_CLIP:
        pn_drive(ty, v);
        return;
    case PR_BITS: case PR_RING: case PR_WORN: case PR_AM:   /* the sound as it was, and as it is now */
        for (i = 0; i < w; i++) {
            int32_t s = PSIN((uint32_t)i * (pic == PR_BITS ? 49000000u : 170000000u)), o = s, e = 1024;
            if (pic == PR_BITS) {
                int32_t st = 3 + (1024 - v[1]) / 60, q = 40 + (1024 - v[0]) * 5 / 8;
                o = PSIN((uint32_t)(i / st * st) * 49000000u);
                o = (o + 1024) / q * q - 1024 + q / 2;
            }
            if (pic == PR_RING)
                e = 1024 - v[1] / 2 + PSIN((uint32_t)i * (30000000u + (uint32_t)v[0] * 60000u)) * v[1] / 2048;
            if (pic == PR_AM) {
                e = PSIN((uint32_t)i * (24000000u + (uint32_t)v[0] * 50000u) + 0x40000000u);
                e = v[2] > 40 ? clamp(e * (1024 + v[2] * 8) / 1024, -1024, 1024) : e;
                e = 1024 - v[1] / 2 + e * v[1] / 2048;
            }
            if (pic == PR_WORN) {
                o = PSIN((uint32_t)i * 80000000u + (uint32_t)PSIN((uint32_t)i * 30000000u) * (uint32_t)v[1] * 1000u) * (1024 - v[0] / 2) / 1024;
                if ((int32_t)face_hash((uint32_t)i) < v[2] / 7)
                    o += ((int32_t)face_hash((uint32_t)i + 5u) - 512) * 3 / 2, e = 1024;
            }
            o = cy * 256 - clamp(o * e / 1024, -1024, 1024) * a / 4;
            {
                if (pic == PR_BITS)
                    cu_to(&cq, x + i, cy * 256 - s * a / 4, TE_MID[0]);
                if (pic == PR_AM || pic == PR_RING) {        /* (the way its level goes) */
                    cv_rect(x + i, cy - e * a / 1024 - 1, 1, 2, PN_M(pic == PR_AM ? 7 : 3));
                    cv_rect(x + i, cy + e * a / 1024, 1, 2, PN_M(pic == PR_AM ? 7 : 3));
                }
                cu_to(&cu, x + i, o, PN_C(7));
            }
        }
        cu_end(&cq), cu_end(&cu);
        return;
    case PR_PHASE: case PR_COMB: case PR_EQ:                 /* what it lets through, low to high */
        for (i = 0; i < w; i++) {
            int32_t q = i * 1024 / w, r = 700;
            if (pic == PR_PHASE)                             /* two dips, or three */
                for (j = 0; j < (ty == FX_M_VIBE ? 3 : 2); j++) {
                    t = q - 260 - j * (ty == FX_M_VIBE ? 230 : 380);
                    t = t < 0 ? -t : t;
                    if (t < 130)
                        r = 700 - (130 - t) * (200 + v[1] / 2) / 130, r += t > 70 ? v[2] * (130 - t) / 200 : 0;
                }
            else if (pic == PR_COMB) {                       /* a row of teeth */
                t = PSIN((uint32_t)i * (ty == FX_M_COMB ? 90000000u + (uint32_t)v[0] * 110000u : 130000000u + (uint32_t)v[1] * 90000u));
                r = 512 + (t > 0 ? t * t / 1024 * (ty == FX_M_COMB ? v[1] : v[2]) / 2048 + t / 4 : t * (ty == FX_M_COMB ? 300 : 200 + v[1] / 4) / 1024);
                r -= ty == FX_M_COMB ? q * (1024 - v[2]) / 2048 : 0;
            } else {
                r = 512 + (q < 300 ? (300 - q) * (ty == FX_M_AIR ? v[1] : v[0]) / 600 : 0);
                t = ty == FX_M_AIR ? 420 + v[2] / 3 : 560;
                r += q > t ? (q - t) * (ty == FX_M_AIR ? v[0] : v[1]) / (1024 - t) / 2 : 0;
            }
            r = (y + h - 2) * 256 - clamp(r, 20, 1024) * (h - 6) / 4;
            cu_to(&cu, x + i, r, PN_C(7));
            r >>= 8;
            t = y + h - 2 - 512 * (h - 6) / 1024;
            if (pic == PR_EQ)
                cv_rect(x + i, r < t ? r : t, 1, r < t ? t - r : r - t, TE_DIM[0]);
            else
                cv_rect(x + i, r, 1, y + h - 1 - r, TE_DIM[0]);
        }
        cu_end(&cu);
        if (pic != PR_COMB) {
            if (pic != PR_EQ)                                /* RATE: they wander */
                pn_osc(x + 4, 50, y + 8, 6, WV_SIN, 200u + (uint32_t)v[0] * 3u / 2u, 0, 0, PN_M(1));
            else
                pn_dots(x, y + h - 2 - 512 * (h - 6) / 1024, x + w, C_GRAY);
        }
        return;
    case PR_CHOR:                                            /* one sound, two or three times, never quite together */
        t = ty == FX_M_ENSEM ? 3 : 2;
        j = ty >= FT_JUNO1 && ty <= FT_JUNO12 ? 300 + (ty - FT_JUNO1) * 300 : ty == FX_M_DIMEN ? 200 + v[0] / 3 : v[1];
        l = ty == FX_M_DIMEN ? v[1] : ty >= FT_JUNO1 && ty <= FT_JUNO12 ? v[0] : 1024;
        for (i = t; i-- > 0;) {
            int32_t lh = (h - 8) / t;
            pn_osc(x, w, y + 4 + lh / 2 + i * lh - (l < 1024 ? (i * 2 - 1) * lh * (1024 - l) / 4096 : 0), lh / 2 - 2, WV_SIN,
                   700u + (ty >= FT_JUNO1 && ty <= FT_JUNO12 ? 0u : (uint32_t)v[0] / 4u), (uint32_t)i * (uint32_t)(200 + j) * 1300000u, 0, i ? PN_M(2) : PN_C(3));
        }
        return;
    case PR_FILT:
        if (ty == FT_FILTER)                                 /* (its CUT: low pass left of the middle, high pass right) */
            pn_filter(x, w, v[0] > 520 ? 2u : 0u, v[0] > 520 ? (v[0] - 512) * 2 : v[0] > 500 ? 1024 : v[0] * 2, v[1], 0, 0, 3);
        else if (ty == FX_M_WAH)
            pn_filter(x, w, 1, v[1] * 3 / 4, v[2], 0, v[0] * 3 / 4, 7);
        else
            pn_filter(x, w, 0, v[0], v[1], 0, v[2] / 3, 7);
        return;
    case PR_ECHO: {                                          /* the sound, then its repeats */
        int32_t gap, col = ty == FX_M_BBD ? 400 : ty == FX_M_ECHO ? 700 : v[2], fb = v[1];
        gap = ty >= FT_DELAY && ty <= FT_TAPE ? 62 >> clamp(v[0], 0, 3) : 14 + v[0] * 42 / 1024;
        gap = gap < 9 ? 9 : gap;
        cv_rect(x, cy, w, 1, C_LINE);
        for (i = 0, l = 1024; x + 4 + i * gap < x + w - 7; i++) {
            int32_t bh = (h - 8) * l / 1024, up = ty == FT_PING && i ? (i & 1 ? 1 : -1) : 0, bx = x + 4 + i * gap;
            uint16_t c = !i ? C_WHITE : i * 1024 / 9 < col ? PN_C(7) : PN_M(7);
            if (bh < 3)
                break;
            if (ty == FX_M_REVRS && i)                       /* backwards: it swells */
                for (j = 0; j < gap - 3; j++)
                    cv_rect(bx - j, cy - bh * (gap - j) / gap / 2, 1, bh * (gap - j) / gap + 1, c);
            else if (ty == FX_M_ECHO && i)                   /* three heads: three close together */
                for (j = 0; j < 1 + v[2] * 3 / 1100; j++)
                    cv_rr(bx + j * gap / 4 - 4, cy - bh * (4 - j) / 8, 3, bh * (4 - j) / 4 + 1, c);
            else
                cv_rr(bx, up ? up > 0 ? cy - bh / 2 - 2 : cy + 3 : cy - bh / 2, 6, up ? bh / 2 : bh + 1, c);
            l = l * (i ? 60 + fb * 15 / 16 : 760) / 1024;
        }
        if (ty == FT_PING)
            cv_text(x + w - 8, y, &FONT_S, "L", C_GRAY), cv_text(x + w - 8, y + h - 16, &FONT_S, "R", C_GRAY);
        return;
    }
    case PR_ROOM: {                                          /* the sound, then the room dying away */
        int32_t size = v[0], damp = ty == FX_M_SPRNG ? 1024 - v[1] : ty == FX_M_GATED ? 1024 - v[2] : v[1];
        int32_t pre = ty < FT_MOD1 ? 8 + v[2] * 30 / 1024 : 8, cut = ty == FX_M_GATED ? pre + 24 + v[1] * (w - 70) / 1024 : w;
        cv_rr(x, y + 2, 4, h - 4, C_WHITE);
        for (i = pre, l = 1024; i < w && i < cut; i += 3) {
            t = (h - 8) * l / 1024 * (560 + (int32_t)face_hash((uint32_t)i + (uint32_t)ty * 77u) * 2 / 5) / 1024;
            if (ty == FX_M_SPRNG)                            /* the springs answer in waves */
                t = t * (1024 - v[2] * 3 / 4 + PSIN((uint32_t)i * (260000000u - (uint32_t)i * 700000u)) * v[2] * 3 / 4 / 1024) / 1024;
            t = t < 1 ? 1 : t;
            cv_rect(x + i, y + h - 3 - t, 2, t, (i - pre) * 1024 / w > 1100 - damp ? PN_M(2) : PN_C(ty == FX_M_GATED ? 3 : 5));
            if (ty == FT_SHIMMER && i > pre + 10 && (i / 3 & 3) == 0)   /* an octave up, rising out of it */
                cv_disc(x + i, y + h - 10 - t - i / 9, 1, C_WHITE);
            l = ty == FX_M_GATED ? l * 1016 / 1024 : l * (ty == FT_ROOM ? 890 + size * 100 / 1024 : 930 + size * 82 / 1024) / 1024;
        }
        if (cut < w)
            cv_rect(x + cut, y + 6, 1, h - 9, PN_C(2));
        cv_rect(x, y + h - 2, w, 1, TE_MID[0]);
        return;
    }
    case PR_MOUTH:
        pn_mouth(x + w / 4 + 6, cy, v[0], 500 + v[1] / 3, PN_C(3));
        pn_x = x + w / 2 + 14, pn_w = w / 2 - 14;
        pn_bars(pn_x, pn_w, 300, 0, 200 + v[0] / 2, 300 + v[2] * 2 / 3, 0, 4);
        return;
    case PR_COMP: {                                          /* a needle: how far it is held down; the curve that does it */
        int32_t cx = x + 46;
        cv_rr(x, y + 4, 92, h - 8, C_LINE), cv_rr(x + 2, y + 6, 88, h - 12, TE_G1);
        for (i = 0; i <= 8; i++) {
            face_hand(cx, y + h - 14, 330 + i * 45, 36, i & 1 ? 40 : 43, 256, i > 5 ? TE_COL[0] : C_GRAY);
        }
        face_hand(cx, y + h - 14, 690 - v[0] * 340 / 1024, 0, 38, 512, PN_C(1)), cv_disc(cx, y + h - 12, 4, TE_MID[0]);
        for (i = 0; i < w - 102; i++) {                       /* in along, out up: PEAK bends it, GAIN lifts it */
            int32_t kx = (w - 102) * (1100 - v[0]) / 1100, o = i < kx ? i : kx + (i - kx) / 5;
            o = (y + h - 4) * 256 - (o * 256 + v[1] * 14 / 4) * (h - 10) / (w - 88);
            cv_rect(x + 102 + i, y + h - 4 - i * (h - 10) / (w - 88), 1, 1, C_GRAY);
            cu_to(&cu, x + 102 + i, o, PN_C(3));
        }
        cu_end(&cu);
        return;
    }
    case PR_BANDS:                                           /* three bands pressed from both sides */
        for (i = 0; i < 3; i++) {
            int32_t bx = x + 4 + i * w / 3, bw = w / 3 - 10, g = a * v[0] / 1400;
            l = (h - 2 * g) * (i == 2 ? 512 + v[2] : 1024) / 1024;
            l = l > h ? h : l;
            cv_rr(bx, cy - l / 2, bw, l, TE_DIM[0]);
            cv_rr(bx, cy - l / 2, bw, 3, PN_C(i == 2 ? 5 : 1)), cv_rr(bx, cy + l / 2 - 3, bw, 3, PN_C(i == 2 ? 5 : 1));
            for (t = 5; t < bw - 4; t += 4)                  /* (what is in it) */
                j = (int32_t)(200 + face_hash((uint32_t)(t + i * 40)) * 4 / 5) * (l / 2 - 6) / 1024, cv_rect(bx + t, cy - j, 2, 2 * j, TE_MID[0]);
            for (j = 0; j < 6; j++) {
                cv_rect(bx + bw / 2 - 5 + j, y + g - 8 + j - (g > 8 ? 0 : 99), 11 - 2 * j, 1, C_GRAY);
                cv_rect(bx + bw / 2 - 5 + j, y + h - g + 7 - j + (g > 8 ? 0 : 99), 11 - 2 * j, 1, C_GRAY);
            }
            cv_rr(bx, y + h - 3, 3 + v[1] * (bw - 3) / 1024, 3, PN_C(2));   /* TIME */
        }
        return;
    case PR_PUMP:                                            /* it ducks on every beat */
        for (i = 0; i < w; i++) {
            int32_t per = w / clamp(2 + v[1] / 220, 2, 6), q = i % per, len = per * (200 + v[2] * 3 / 4) / 1024;
            l = q < len ? 1024 - v[0] + v[0] * q / len * q / len : 1024;
            t = (y + h - 3) * 256 - l * (h - 8) / 4;
            cu_to(&cu, x + i, t, PN_C(7));
            t = (t >> 8) + 1;
            cv_rect(x + i, t, 1, y + h - 2 - t, TE_DIM[0]);
            if (!q)
                cv_rect(x + i, y + h - 2, 4, 2, C_WHITE);
        }
        cu_end(&cu);
        return;
    case PR_GATE: {                                          /* its pattern, sixteen steps */
        static const uint16_t G[8] = {0x5555, 0xFFFF, 0xDDDD, 0xB6DB, 0x7777, 0xEDB6, 0x9249, 0xF5F5};
        for (i = 0; i < 16; i++) {
            int32_t on = G[clamp(v[0] / 128, 0, 7)] >> i & 1, sw = w / 16;
            l = on ? h - 6 : (h - 6) * (1024 - v[2]) / 1024;
            t = on ? 2 + (sw - 3) * v[1] / 1024 : sw - 2;
            cv_rr(x + i * sw, y + h - 3 - l, t, l + 1, on ? PN_C(3) : PN_M(4));
        }
        return;
    }
    case PR_PAN:                                             /* from the left to the right and back */
        cv_text(x, y, &FONT_S, "L", C_GRAY), cv_text(x + w - 8, y, &FONT_S, "R", C_GRAY);
        cv_rect(x + w / 2, y, 1, h, C_LINE);
        for (i = 0; i < h; i++) {
            l = PSIN((uint32_t)i * (40000000u + (uint32_t)v[0] * 60000u));
            l = clamp(l * (1024 + v[2] * 8) / 1024, -1024, 1024);
            l = x + w / 2 + l * v[1] / 1024 * (w / 2 - 14) / 1024;
            if (i)
                cv_fat(py, y + i - 1, l, y + i, PN_C(7));
            py = l;
        }
        cv_disc(py, y + h - 6, 5, C_WHITE);
        return;
    case PR_ROTOR:                                           /* the horn from above, the microphones round it */
        l = v[0] < 340 ? 0 : v[0] < 680 ? 1 : 2;
        t = x + w / 2;
        cv_disc(t, cy, a, C_LINE), cv_disc(t, cy, a - 1, C_BLACK);
        for (i = 0; i < 2 + l * 6; i++) {                     /* (the faster, the more of its way is lit) */
            int32_t dx = PSIN((uint32_t)i * 0x0A000000u + 0x20000000u) * (a - 5) / 1024, dy = PSIN((uint32_t)i * 0x0A000000u - 0x20000000u) * (a - 5) / 1024;
            cv_disc(t + dx, cy + dy, 3, i ? TE_MID[0] : PN_C(1)), cv_disc(t - dx, cy - dy, 3, i ? TE_MID[0] : PN_C(1));
            if (!i)
                cv_fat(t - dx, cy - dy, t + dx, cy + dy, PN_C(1));
        }
        cv_disc(t, cy, 4, C_WHITE);
        for (i = 0; i < 2; i++) {
            int32_t mx = i ? t + a + 10 + v[2] * 24 / 1024 : t - a - 10 - v[2] * 24 / 1024;
            cv_disc(mx, cy, 6, PN_C(4)), cv_rect(i ? mx + 4 : mx - 14, cy - 2, 10, 5, TE_MID[0]);
        }
        return;
    case PR_SHIFT:                                           /* every tone as far up, so none fit any more */
        for (i = 0; i < 8; i++) {
            int32_t bx = x + 6 + i * 20, d = v[0] * 18 / 1024;
            l = (h - 8) * (9 - i) / 10;
            cv_rect(bx, y + h - 3 - l, 2, l, TE_MID[0]);
            if (bx + d < x + w - 4)
                cv_rr(bx + d, y + h - 3 - l, 5, l, PN_C(3));
            if (v[2] > 300 && bx - d > x)                    /* SPREAD: down on the other side */
                cv_rect(bx - d, y + h - 3 - l * 2 / 3, 2, l * 2 / 3, PN_M(4));
        }
        cv_rect(x, y + h - 2, w, 1, TE_MID[0]);
        return;
    case PR_OCT: {
        static const char *const N[3] = {"DRY", "-1", "-2"};
        for (i = 0; i < 3; i++)
            pn_lane((uint32_t)i, 3, N[i], i ? WV_PLS : WV_SIN, 1536u >> i, 0, v[i ? i - 1 : 2], 0, i ? 1u << (i - 1) : 4u);
        return;
    }
    case PR_HARM:
        pn_lane(0, 2, "YOU", WV_TRI, 768, 0, 1024, 0, 0);
        pn_lane(1, 2, pn_say, WV_TRI, pn_semi((v[0] - 512) * 12 / 256), 0, 1024, PN_DET(v[1]), 3);
        return;
    case PR_CLOUD: {
        int32_t q[8] = {0, 512, v[0], 700, 512, 1024, 1024, v[1]};
        pn_cloud(q);
        return;
    }
    case PR_STUT:                                            /* a slice of it, again and again */
        t = 60 - v[0] * 46 / 1024;
        for (i = 0; i < w; i += 3) {
            l = (int32_t)(200 + face_hash((uint32_t)(i < 40 ? i : 40 + (i - 40) % t)) * 4 / 5);
            l = i < 40 ? l : l * (1024 - v[2] * (i - 40) / w) / 1024;
            l = l * a / 1024;
            cv_rect(x + i, cy - l, 2, 2 * l, i < 40 ? TE_MID[0] : PN_C(7));
            if (i >= 40 && (i - 40) % t < 3)
                cv_rect(x + i - 1, y, 1, h, C_WHITE);
        }
        return;
    case PR_WIDE:                                            /* how wide it stands; the bass stays in the middle */
        t = x + w / 2;
        for (i = 0; i < h - 8; i++) {
            int32_t low = i > (h - 8) * (1024 - v[1] / 2) / 1024;
            l = low ? 5 : 5 + (w / 2 - 14) * v[0] / 1024 * (h - 8 - i) / (h - 8);
            cv_rect(t - l, y + i, 2 * l + 1, 1, TE_DIM[0]);
            cv_rect(t - l, y + i, 2, 1, PN_C(low ? 2 : 1)), cv_rect(t + l - 1, y + i, 2, 1, PN_C(low ? 2 : 1));
        }
        cv_disc(t, y + h - 6, 5, C_WHITE);
        cv_text(x, y + h - 16, &FONT_S, "L", C_GRAY), cv_text(x + w - 8, y + h - 16, &FONT_S, "R", C_GRAY);
        return;
    default:
        return;
    }
}

/* page pg's picture under y0, if it has one. e8: the engine's page 0 or 1 (else -1); slot: an effect's (else -1) */
UI_SMALL static int32_t pn_norm(const param_desc_t *d, int32_t v)
{
    if (!d || d->max <= d->min)
        return 0;
    v = clamp(v, d->min, d->max);
    return d->fmt == F_ENUM || d->fmt == F_ONOFF ? v - d->min : (v - d->min) * 1024 / (d->max - d->min);
}
UI_SMALL static int panel_synth(uint32_t page, int32_t x, int32_t w, int32_t y0)
{
    uint32_t e = TSEL->eng_req % NENGINES, i;
    if (e >= NELEM(N_ENGNAME) || is_drum(TSEL) || mod_missing(e) || !str_eq(ENGINES[e]->name, N_ENGNAME[e]))
        return 0;
    for (i = 0; i < 8u; i++)
        pv[i] = pn_norm(track_desc(TSEL, P_E0 + i), TSEL->p[P_E0 + i]);
    ph_hot = ui.hot_t ? 1u << (page * 4u + (ui.hot_col & 3u)) : 0u;
    pn_x = x, pn_w = w, pn_y = y0, pn_h = 98 - y0;
    return pn_synth(e, page);
}
UI_SMALL static const char *fx_long_name(int32_t ty) { return pn_fx_known(ty) ? FXP[ty].name : 0; }
/* slot k's pedal alone, 56 wide at x (FX, the layouts); fx_mini: its first three knobs, small */
UI_SMALL static void fx_knobs(uint32_t k, int32_t *v)
{
    uint32_t i;
    for (i = 0; i < 3u; i++)
        v[i] = pn_norm(fx_desc(song.g[G_FXT(k)], i), song.g[G_FXT(k) + 2u + i]);
    v[3] = pn_norm(&GP[G_FXT(k) + 1u], song.g[G_FXT(k) + 1u]);
}
UI_SMALL static void fx_mach(uint32_t k, int32_t x, int32_t y, int32_t h)
{
    int32_t v[4], ty = song.g[G_FXT(k)];
    fx_knobs(k, v);
    ph_hot = 0, pn_y = y, pn_h = h;
    pn_machine(pn_fx_known(ty) ? FXP[ty].mach : PM_BOX, x, v, song.g[G_FXT(k) + 1u] > 0 && song.g[G_FXM(k)] != FM_BYPASS);
}
UI_SMALL static void fx_mini(uint32_t k, int32_t x, int32_t y, uint16_t c)
{
    int32_t v[4], i;
    fx_knobs(k, v);
    for (i = 0; i < 3; i++) {
        cv_disc(x + i * 16, y, 6, c);
        face_hand(x + i * 16, y, v[i], 1, 5, 384, C_HI);
    }
}
UI_SMALL static int panel_fx(uint32_t k, int32_t y0)
{
    int32_t ty = clamp(song.g[G_FXT(k)], 0, FT_N - 1);
    if (!pn_fx_known(ty) || !fx_have(ty))
        return 0;
    fx_knobs(k, pv);
    {
        const char *u;
        param_format(fx_desc(ty, 0), song.g[G_FXT(k) + 2u], pn_say, &u);
    }
    ph_hot = ui.hot_t ? 1u << (ui.hot_col & 3u) : 0u;
    pn_y = y0, pn_h = 98 - y0;
    pn_machine(FXP[ty].mach, 2, pv, song.g[G_FXT(k) + 1u] > 0 && song.g[G_FXM(k)] != FM_BYPASS);
    pn_x = 66, pn_w = 172;
    pn_result(ty, FXP[ty].pic, pv);
    return 1;
}
