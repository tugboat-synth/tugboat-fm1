/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: the four knobs on every screen: a name, a small picture of what the knob does, its value. The picture goes by the
 * parameter's icon (icons.c): a filter's curve, an envelope's slope, echoes, a wave; a list as its places; else a dial. */
#define KP_W 52
#define KP_H 24
static int32_t kp_zero;                              /* 0..1000: where the value is nothing (a bipolar one: its middle) */
static uint32_t kp_n;                                /* a list: how many */
static uint8_t kp_bar;                               /* a drawbar */
static struct { uint8_t icon, list; int16_t v; } kp_all[4];   /* the four on the screen: a picture can show what its
                                                      * neighbours do to it (an envelope runs over all four) */
UI_SMALL static int32_t kp_by(uint32_t icon, int32_t none)     /* the value of the neighbour with this icon */
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (kp_all[i].icon == icon && !kp_all[i].list && kp_all[i].v >= 0)
            return kp_all[i].v;
    return none;
}
UI_SMALL static uint32_t kp_shape(void)              /* .. the wave one of them has chosen */
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (kp_all[i].icon >= ICON_W_SIN && kp_all[i].icon <= ICON_W_RTRP)
            return kp_all[i].icon;
    return ICON_W_SIN;
}
UI_SMALL static uint32_t kp_sig(void)
{
    uint32_t i, h = 7;
    for (i = 0; i < 4u; i++)
        h = h * 31u + kp_all[i].icon * 101u + (uint32_t)kp_all[i].v;
    return h * 2654435761u >> 16;
}


/* a curve's height, -1000..1000, at q (0..KP_W-1); v 0..1000 */
UI_SMALL static int32_t kp_wave(uint32_t icon, int32_t q, int32_t v)
{
    uint32_t ph = (uint32_t)q * (icon == ICON_RATE ? (uint32_t)(5500 + v * 24) * 15000u : 0xFFFFFFFFu / (KP_W * 2u / 3u));   /* (a wave and a half) */
    int32_t s = osc_sine(ph) * 1000 / 32768, p = (int32_t)(ph >> 22) * 1000 / 1024, y;
    switch (icon) {
    case ICON_W_TRI: case ICON_W_RTRI: return p < 500 ? p * 4 - 1000 : 3000 - p * 4;
    case ICON_W_SAW: return p * 2 - 1000;
    case ICON_W_RSAW: return 1000 - p * 2;
    case ICON_W_SQR: return p < 500 ? 1000 : -1000;
    case ICON_W_PLS: case ICON_W_PWM: case ICON_W_SPLS: return p < 250 ? 1000 : -1000;
    case ICON_PULSE: return p < 60 + v * 44 / 50 ? 1000 : -1000;
    case ICON_W_SH: return (int32_t)(((ph >> 30) + (uint32_t)(q > 34) * 4u) * 1579u % 2000u) - 1000;
    case ICON_NOISE: return (int32_t)((uint32_t)(q / 2 + 3) * 2654435761u >> 21) * (60 + v) / 1060 - (60 + v) * 1000 / 1060;
    case ICON_VIBRATO: return osc_sine((uint32_t)q * 330000000u) / 33 * v / 1000;
    case ICON_DRIVE: case ICON_DIST: y = s * (1000 + v * 7) / 1000; return clamp(y, -1000, 1000);
    case ICON_FOLD: return osc_sine((uint32_t)(s * (250 + v)) * 1100u) * 1000 / 32768;
    case ICON_BITS: y = 125 + v * 7 / 8; return (s + 1000) / y * y - 1000 + (v > 900 ? 500 : 0);
    default: return s;
    }
}

UI_SMALL static void kp_dot(int32_t x, int32_t y, uint16_t c) { cv_rect(x, y, 2, 2, c); }

static void face_hand(int32_t cx, int32_t cy, int32_t v, int32_t r0, int32_t r1, int32_t w, uint16_t c);   /* ui_frame.c */
/* the way from the middle to x, y: 0 down, 256 left, 512 up, 768 right (not a true angle, but it only grows) */
UI_SMALL static int32_t kp_angle(int32_t x, int32_t y)
{
    int32_t s = (x < 0 ? -x : x) + (y < 0 ? -y : y), q = s ? 256 - y * 256 / s : 0;    /* 0 down .. 512 up */
    return x <= 0 ? q : 1024 - q;
}
UI_SMALL static int32_t kp_turn(int32_t v)               /* .. of the value v, 0..1000 over 270 degrees */
{
    uint32_t t = (uint32_t)((v - 500) * 3) << 20;
    return kp_angle(osc_sine(t) >> 4, -(osc_sine(t + 0x40000000u) >> 4));
}

/* a knob from above: a grip with n teeth (r in 1/256 px), its cap lit from the upper left */
UI_SMALL static void cv_knob(int32_t cx, int32_t cy, int32_t r, uint32_t n, uint16_t grip, uint16_t cap)
{
    int32_t x, y, e = (r >> 8) + 1;
    for (y = -e; y <= e; y++)
        for (x = -e; x <= e; x++) {
            int32_t d = (int32_t)cv_sqrt((uint32_t)(x * x + y * y) << 16), in = r - 400;
            int32_t tooth = (int32_t)(((uint32_t)kp_angle(x, y) * n) & 1023u);
            tooth = tooth < 512 ? tooth : 1023 - tooth;    /* 0 a gap .. 511 a tooth */
            cv_mix(cx + x, cy + y, grip, r + 128 - 230 + tooth * 230 / 512 - d);
            cv_mix(cx + x, cy + y, cap, in + 128 - d);
            if (d > in - 300 && d < in + 100 && x + y < 0)  /* the edge that has the light */
                cv_mix(cx + x, cy + y, 0xFFFFu, -(x + y) * 9);
        }
}
#define KN_CAP (C_WHITE ? RGB(44, 44, 50) : TE_G1)              /* (light on paper: what is on it is dark there) */
/* which knob does it: that knob, 15 high, its letter or number on it; icon ICON_KNOB_* */
UI_SMALL static void knob_badge(int32_t x, int32_t y, uint32_t icon, uint16_t c)
{
    cv_knob(x + 7, y + 7, 7 * 256 + 100, 16, RGB(120, 120, 130), KN_CAP);
    cv_icon(x + 2, y + 3, icon, c);
    cv_rect(x + 7, y, 1, 3, c);                             /* its pointer */
}
/* there is more while the page's button is held: a finger pressing it down (the foot; held, the hints take the foot) */
#define HOLD_W 15
UI_SMALL static void hold_badge(int32_t x, int32_t y)
{
    static const uint16_t F[9] = {0x0FE, 0x1FF, 0x1FF, 0x1D5, 0x1D5, 0x1D4, 0x1C0, 0x1C0, 0x080};   /* 11 wide */
    uint32_t r, k;
    cv_rr(x, y + 11, HOLD_W, 5, C_GRAY);                   /* the button */
    for (r = 0; r < 9u; r++)
        for (k = 0; k < 11u; k++)
            if (F[r] >> (10u - k) & 1u)
                cv_rect(x + 3 + (int32_t)k, y + 1 + (int32_t)r, 1, 1, C_HI);
}
/* a line of words with the controls in it as pictures, as everywhere: ~P ~S ~A ~M ~1 .. ~4 a knob, ~- ~+ ~R ~L the buttons OCT-, OCT+, REC,
 * PLAY. Returns where it ends; draw 0: only that */
UI_SMALL static int32_t hint_text(int32_t x, int32_t y, const char *s, uint16_t c, int draw)
{
    static const char K[] = "SAPM1234";
    char b[2] = {0, 0};
    for (; *s; s++) {
        uint32_t k;
        if (*s != '~' || !s[1]) {
            b[0] = *s;
            x = draw ? cv_text(x, y, &FONT_S, b, c) : x + text_w(&FONT_S, b);
            continue;
        }
        s++;
        for (k = 0; k < 8u && K[k] != *s; k++)
            ;
        if (!draw) {
        } else if (k < 8u) {
            knob_badge(x, y, ICON_KNOB_S + k, C_HI);
        } else {                                            /* a button: its cap, what is printed on it */
            cv_rr(x, y + 1, 15, 14, C_LINE);
            if (*s == 'R')
                te_disc(x + 7, y + 8, 4, TE_RED);
            else if (*s == 'L')
                for (k = 0; k < 7u; k++)
                    cv_rect(x + 5 + (int32_t)k, y + 4 + (int32_t)(k * 2u / 3u), 1, 9 - 2 * (int32_t)(k * 2u / 3u), C_HI);
            else {
                cv_rect(x + 4, y + 7, 8, 2, C_HI);
                if (*s == '+')
                    cv_rect(x + 7, y + 4, 2, 8, C_HI);
            }
        }
        x += 16;
    }
    return x;
}

/* the picture, its upper left corner at 0, oy of the canvas; v 0..1000, c the lit colour */
UI_SMALL static void knob_pic(int32_t oy, uint32_t icon, const char *label, int32_t v, uint16_t c)
{
    int32_t i, x, y, b = oy + KP_H - 1, mid = oy + KP_H / 2, z = kp_zero;
    uint16_t dim = TE_DIM[0];
    cv_curve_t cu = {.fat = 1};
    uint32_t wv = icon == ICON_RATE ? kp_shape() : icon;
    if (v < 0) {                                     /* no range: a thing to press, or a choice of its own */
        const uint8_t *p;
        if (kp_n == 2u) {                            /* off, on */
            cv_rr(0, oy + 5, 28, 14, z ? c : C_LINE);
            if (!z)
                cv_rr(1, oy + 6, 26, 12, TE_G1);
            cv_rr(z ? 16 : 2, oy + 7, 10, 10, z ? C_BLACK : C_GRAY);
            return;
        }
        if (kp_n == 1u) {                            /* turn it: it does it */
            for (i = 0; i < 8; i++)
                cv_rect(2 + i, oy + 5 + i, 1, 15 - 2 * i, c);
            return;
        }
        if (icon >= FELUCCA_ICONS_N || icon == ICON_GENERIC)
            return;
        c = INK_LINE(c);
        for (p = ICON_DATA[icon], i = 0; i < ICON_CELL * ICON_CELL; i++) {   /* its icon, twice the size */
            uint32_t a = (p[i >> 2] >> (6u - 2u * ((uint32_t)i & 3u))) & 3u;
            if (a)
                cv_rect(i % ICON_CELL * 2, oy + i / ICON_CELL * 2, 2, 2, a == 3u ? c : dim);
        }
        return;
    }
    if (kp_bar) {                                    /* a drawbar, out as far as it plays */
        x = v * 36 / 1000;
        cv_rect(0, mid - 3, x + 2, 7, dim);
        for (i = 1; i * 36 / 8 < x; i++)
            cv_rect(i * 36 / 8, mid - 3, 1, 7, C_BLACK);
        cv_rect(0, oy + 2, 2, KP_H - 4, C_LINE);
        cv_rr(x + 2, oy + 4, 12, 17, c);
        return;
    }
    switch (icon) {
    case ICON_W_SIN: case ICON_W_TRI: case ICON_W_SAW: case ICON_W_SQR: case ICON_W_PLS: case ICON_W_PWM: case ICON_W_SH:
    case ICON_W_DSIN: case ICON_W_SPLS: case ICON_W_RSAW: case ICON_W_RTRI: case ICON_W_RTRP: case ICON_PULSE: case ICON_NOISE:
    case ICON_RATE: case ICON_VIBRATO: case ICON_DRIVE: case ICON_DIST: case ICON_FOLD: case ICON_BITS:
        if (kp_n && (icon < ICON_W_SIN || icon > ICON_W_RTRP) && icon != ICON_NOISE)
            break;                                   /* (a list: its places) */
        for (x = 0; x < KP_W; x++) {
            y = mid * 256 - kp_wave(wv, icon == ICON_RATE && wv != ICON_W_SIN ? x * (300 + v * 27 / 10) / 1000 : x, v) * (icon == ICON_RATE ? 2 + kp_by(ICON_MOD, 1000) * 8 / 1000 : 10) * 256 / 1000;
            cu_to(&cu, x, y, c);
        }
        cu_end(&cu);
        return;
    case ICON_DETUNE: case ICON_CHORUS:              /* one sound, twice: how far apart */
        if (kp_n)
            break;
        for (i = 0; i < 2; i++) {
            for (x = 0, cu.n = 0; x < KP_W; x++)
                cu_to(&cu, x, mid * 256 - osc_sine((uint32_t)x * 130000000u - (i ? 0u : (uint32_t)v * 2100000u)) * 9 / 128, i ? c : dim);
            cu_end(&cu);
        }
        return;
    case ICON_CUTOFF: case ICON_RESO: {              /* what the filter lets through */
        int32_t cut = kp_by(ICON_CUTOFF, -1), res = kp_by(ICON_RESO, -1), both = cut >= 0 && res >= 0 && !z;
        int32_t hp = str_eq(label, "HPF") || (z && v > z), at, pk = icon == ICON_RESO ? 2 + v * 14 / 1000 : both ? 2 + res * 14 / 1000 : 3;
        if (kp_n)
            break;
        at = icon == ICON_RESO ? (both ? 4 + cut * 42 / 1000 : 26) : z ? (v < z ? v * 50 / z : (v - z) * 44 / (1000 - z)) : 4 + v * 42 / 1000;
        for (x = 0; x < KP_W; x++) {
            int32_t d = hp ? at - x : x - at;
            uint16_t l = both && (icon == ICON_RESO) != (d > -7 && d < 5) ? C_GRAY : c;   /* (its own part lit) */
            y = (oy + 8 + (icon == ICON_RESO || both ? 6 : 0)) * 256;
            if (z && v == z)
                d = -99;
            if (d > 0)
                y += (d * d / 5 + d - pk) * 256 + d * d % 5 * 51;
            else if (d > -6)
                y -= pk * (d + 6) * 256 / 6;
            y = clamp(y, oy * 256, b * 256 - 256);
            cv_rect(x, (y >> 8) + 1, 1, b - (y >> 8), dim);
            cu_to(&cu, x, y, l);
        }
        cu_end(&cu);
        return;
    }
    case ICON_ATTACK: case ICON_DECAY: case ICON_SUSTAIN: case ICON_RELEASE: case ICON_GLIDE: case ICON_FADE: {
        int32_t w = 3 + v * 46 / 1000, sus = kp_by(ICON_SUSTAIN, -1), env = kp_by(ICON_ATTACK, -1) >= 0 && kp_by(ICON_DECAY, -1) >= 0;
        if (kp_n)
            break;
        sus = sus < 0 ? icon == ICON_RELEASE ? 1000 : 0 : sus;
        for (x = 0; x < KP_W; x++) {
            y = 0;                                   /* 0..1000 */
            if (icon == ICON_ATTACK && env)          /* (one line through the four: up at the right edge, down to SUS ..) */
                y = x <= KP_W - 1 - w ? 0 : (x - (KP_W - 1 - w)) * 1000 / w;
            else if (icon == ICON_ATTACK || icon == ICON_FADE)
                y = x < w ? x * 1000 / w : 1000;
            else if (icon == ICON_GLIDE)
                y = x < w ? 250 + x * 600 / w : 850;
            else if (icon == ICON_SUSTAIN)
                y = env ? v : x < 6 ? x * 1000 / 6 : x < 14 ? 1000 - (1000 - v) * (x - 6) / 8 : v;
            else {
                y = x < w ? (w - x) * (w - x) * 1000 / (w * w) : 0;
                y = icon == ICON_RELEASE ? y * sus / 1000 : sus + y * (1000 - sus) / 1000;
            }
            i = icon == ICON_SUSTAIN ? env || x >= 14 : icon == ICON_ATTACK && env ? x >= KP_W - 1 - w : x < w;   /* the part this knob moves */
            y = (b - 1) * 256 - y * (KP_H - 4) * 256 / 1000;
            cv_rect(x, (y >> 8) + 1, 1, b - (y >> 8), i ? dim : C_LINE);
            cu_to(&cu, x, y, i ? c : dim);
        }
        cu_end(&cu);
        return;
    }
    case ICON_DELAY: case ICON_TIME: case ICON_FEEDBACK:   /* the echoes: how far apart, or how many */
        if (kp_n)
            break;
        {
            int32_t tm = icon == ICON_FEEDBACK ? kp_by(ICON_TIME, kp_by(ICON_DELAY, 100)) : v, fb = kp_by(ICON_FEEDBACK, 650);
            i = 5 + tm * 20 / 1000;
            z = icon == ICON_FEEDBACK || fb != 650 ? 100 + fb * 85 / 100 : 650;
        }
        y = KP_H - 2;
        for (x = 0; x < KP_W && y > 0; x += i) {
            cv_rect(x, b - y, 3, y + 1, x ? dim : c);
            if (x)
                cv_rect(x, b - y, 3, 2, c);
            y = y * z / 1000;
        }
        return;
    case ICON_REVERB: case ICON_SIZE: case ICON_DAMP:      /* the room dying away */
        if (kp_n)
            break;
        i = 6 + (icon == ICON_DAMP ? kp_by(ICON_SIZE, v) : v) * 60 / 1000;
        z = kp_by(ICON_DAMP, 0);
        for (x = 0; x < KP_W && x < i; x += 3) {
            y = (KP_H - 2) * (i - x) / i * (i - x) / i;
            y = y * (1000 - z * x / KP_W * 3 / 4) / 1000;   /* (DAMP: the tail duller) */
            cv_rect(x, b - y, 2, y + 1, x < 3 ? c : dim);
            cv_rect(x, b - y, 2, 2, c);
        }
        cv_rect(0, b, KP_W, 1, C_LINE);
        return;
    case ICON_PAN:
        if (kp_n || !z)
            break;
        cv_rect(2, mid, 48, 1, C_GRAY);
        cv_rect(25, mid - 5, 2, 11, C_DIM);
        cv_disc(5 + v * 41 / 1000, mid, 5, c);
        return;
    case ICON_PROB: case ICON_GRAIN:                 /* dots: more of them, likelier */
        if (kp_n)
            break;
        for (i = 0; i < 52; i++)
            kp_dot(i % 13 * 4, oy + 3 + i / 13 * 5, i * 21 % 52 * 1000 / 52 < v ? c : C_LINE);
        return;
    case ICON_LEVEL: case ICON_MIX: case ICON_DRAWBAR: case ICON_SUB: case ICON_ACCENT:
        if (kp_n || z)
            break;
        for (i = 0; i < 13; i++) {                   /* louder to the right */
            y = 3 + i * 19 / 12;
            cv_rect(i * 4, b - y, 3, y + 1, i * 1000 < v * 13 ? c : C_LINE);
        }
        return;
    case ICON_TONE:                                  /* the balance of low and high; an EQ's band */
        if (kp_n)
            break;
        i = str_eq(label, "LOW") ? 0 : str_eq(label, "MID") ? 26 : str_eq(label, "HIGH") ? 51 : -1;
        cv_rect(0, mid, KP_W, 1, C_LINE);
        for (x = 0; x < KP_W; x++) {
            int32_t d = x < i ? i - x : x - i, u = z ? (v - z) * 500 / (v < z ? z : 1000 - z) : v - 500;
            cu_to(&cu, x, mid * 256 - (i < 0 ? u * (x - 26) / 26 : d < 20 ? u * (20 - d) / 20 : 0) * 256 / 50, c);
        }
        cu_end(&cu);
        return;
    default:
        break;
    }
    if (kp_n && kp_n <= 26u) {                       /* a list: its places, the one it stands on */
        int32_t w = KP_W / (int32_t)kp_n, at = (v * ((int32_t)kp_n - 1) + 500) / 1000;
        w = w > 12 ? 12 : w;
        for (i = 0; i < (int32_t)kp_n; i++)
            cv_rect(i * w, i == at ? oy + 4 : mid + 1, w - 1, i == at ? 16 : 7, i == at ? c : C_LINE);
        return;
    }
    if (kp_n) {                                      /* a long one: where in it */
        cv_rect(0, mid, KP_W, 1, C_GRAY);
        cv_rr(v * 46 / 1000, oy + 4, 6, 17, c);
        return;
    }
    {                                                /* a dial, lit from nothing to the value */
        int32_t lo = kp_turn(v < z ? v : z), hi = kp_turn(v < z ? z : v);
        for (y = -12; y <= 12; y++)
            for (x = -12; x <= 12; x++) {
                int32_t d = x * x + y * y, t;
                if (d < 81 || d > 160)
                    continue;
                d = (int32_t)cv_sqrt((uint32_t)d << 16) - 11 * 256;
                t = kp_angle(x, y);
                if (t >= 128 && t <= 896)
                    cv_mix(26 + x, mid + y, t >= lo - 8 && t <= hi + 8 ? c : C_LINE, 384 - (d < 0 ? -d : d));
            }
        cv_knob(26, mid, 8 * 256, 14, RGB(84, 84, 92), KN_CAP);
        face_hand(26, mid, v * 1024 / 1000, 1, 7, 512, c);
    }
}
