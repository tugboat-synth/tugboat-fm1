/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Small-canvas renderer (no full framebuffer). Draw text/lines into
 * an off-screen strip, then blit it in one DMA transfer. Pixels are stored
 * byte-swapped (the panel takes RGB565 big-endian). */
/* UI_SMALL: the screens', the editor's and the projects' functions (ui*.c, icons.c, editor*.c, project.c, upreset.c,
 * console.c; never the audio path) are compiled for size (clang minsize, as -Oz), as SLOOP 2.7 does. Tugboat 1.2: SLOOP
 * 2.8.3's fixes made the FM-1 image overflow the flash (XIP) by 4.4 KB; this gives it back with nothing taken out. */
#ifndef UI_SMALL
#if defined(__clang__)
#define UI_SMALL __attribute__((minsize))
#else
#define UI_SMALL
#endif
#endif
typedef struct {               /* proportional, see tools/gen_font.py */
    uint8_t h;
    uint8_t pad;               /* bitmap starts this many pixels left of the pen */
    uint8_t first, last;
    uint8_t sh;                /* 1: the bitmaps are another font's, drawn at 2x (L = S at 2x, no copy) */
    const uint8_t *adv;        /* advance per glyph */
    const uint8_t *bw;         /* bitmap width per glyph (starts FONT_PAD left of the pen) */
    const uint16_t *off;       /* byte offset of each glyph */
    const uint8_t *data;
    uint8_t bits;              /* 1 = 1 bit a pixel (a pixel font: glyph rows one after the other, high
                                * bit first, each glyph from a whole byte); 0 = 2 pixels a byte, alpha 0..15 */
} felucca_font_t;
#include "felucca_font.h"

#define CV_MAX (240u * 124u)      /* the graph strip is 240 x 124 */
static uint16_t cv_buf[CV_MAX] __attribute__((section(".pool"), aligned(4)));
/* A strip of half of it or less is drawn in the half that is not on its way to the display: drawing and sending at once */
static uint16_t *cv_px = cv_buf;
static uint8_t cv_half, cv_fly;  /* the half drawn in; those the last blit sends: 1, 2, 3 both */
static uint32_t cv_w, cv_h;
#ifndef FT0                       /* (lcd.c: the bench's clock) */
#define FT0
#define FT1(i)
#endif
static int32_t cv_oy;            /* y offset for graph drawing */
static int32_t cv_by;            /* .. and the canvas's first row, of a picture drawn in bands (cv_band) */
static int32_t cv_ox, cv_x0, cv_x1;   /* x offset, and the columns cv_x0 .. cv_x1 - 1 that may be drawn (a page sliding in: ui_draw.c) */

#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
/* The screen is five steps of one colour, darkest to brightest, plus white.
 * Palettes are picked in the HOME-hold menu (COLOR). */
#ifndef TUGBOAT_SYNTH                             /* (as core.h, included later) */
#define TUGBOAT_SYNTH 1
#endif
#if TUGBOAT_SYNTH
/* what is drawn on and what stands out most on it: black and white, or paper and ink with a light theme (palette_use) */
static uint16_t C_BLACK, C_WHITE = 0xFFFFu;
#else
#define C_BLACK 0x0000u
#define C_WHITE 0xFFFFu              /* accent only: what is being touched / where we are */
#endif
#if TUGBOAT_SYNTH
/* 26.1: one colour for what you can turn (hull yellow), white for what you are turning, WHERE (funnel orange) for the
 * page or key you are on, greys for text, sea blue for the sound itself. Red is recording only */
typedef struct {
    const char *name;
    uint16_t c[5];               /* rules, quiet text, labels, secondary, values */
    uint16_t t[3];               /* the knobs' colour: full, mid, dark */
    uint16_t where, sea[2];      /* where you are; the scope: line, water */
} palette_t;
static const palette_t PALETTES[] = {
    {"HARBOR", {RGB(16, 44, 28), RGB(126, 138, 130), RGB(170, 184, 176), RGB(64, 160, 96), RGB(96, 224, 136)},
     {RGB(96, 224, 136), RGB(44, 136, 76), RGB(14, 62, 32)}, RGB(255, 198, 24), {RGB(40, 124, 255), RGB(12, 34, 76)}},
    {"SIGNAL", {RGB(56, 26, 16), RGB(140, 132, 130), RGB(184, 176, 174), RGB(200, 84, 36), RGB(255, 116, 48)},
     {RGB(255, 116, 48), RGB(170, 72, 26), RGB(84, 34, 10)}, RGB(255, 226, 120), {RGB(40, 124, 255), RGB(12, 34, 76)}},
    {"SEA", {RGB(16, 36, 56), RGB(126, 134, 146), RGB(170, 180, 190), RGB(56, 140, 190), RGB(96, 196, 255)},
     {RGB(96, 196, 255), RGB(48, 116, 170), RGB(18, 52, 86)}, RGB(255, 198, 24), {RGB(40, 210, 190), RGB(8, 52, 56)}},
    {"FOG", {RGB(40, 40, 44), RGB(130, 130, 138), RGB(172, 172, 180), RGB(186, 186, 192), RGB(226, 226, 230)},
     {RGB(226, 226, 230), RGB(140, 140, 146), RGB(66, 66, 72)}, RGB(255, 198, 24), {RGB(170, 180, 196), RGB(40, 44, 54)}},
    {"TUGBOAT", {RGB(52, 44, 20), RGB(134, 134, 142), RGB(176, 176, 184), RGB(200, 156, 24), RGB(255, 198, 24)},
     {RGB(255, 198, 24), RGB(170, 132, 16), RGB(86, 66, 8)}, RGB(255, 98, 26), {RGB(40, 124, 255), RGB(12, 34, 76)}},
};
#else
typedef struct {
    const char *name;
    uint16_t c[5];
} palette_t;
static const palette_t PALETTES[] = {
    {"GREEN", {RGB(0, 40, 12), RGB(0, 84, 30), RGB(16, 140, 54), RGB(56, 200, 92), RGB(120, 255, 146)}},
    {"AMBER", {RGB(60, 26, 0), RGB(110, 50, 0), RGB(170, 82, 0), RGB(225, 120, 8), RGB(255, 166, 40)}},
    {"CYAN", {RGB(0, 30, 50), RGB(0, 62, 96), RGB(16, 112, 160), RGB(56, 172, 222), RGB(140, 222, 255)}},
    {"RED", {RGB(52, 8, 8), RGB(100, 18, 14), RGB(170, 36, 26), RGB(226, 64, 48), RGB(255, 112, 92)}},
    {"MONO", {RGB(40, 40, 40), RGB(80, 80, 80), RGB(130, 130, 130), RGB(186, 186, 186), RGB(226, 226, 226)}},
};
#endif
#define NPALETTES (sizeof(PALETTES) / sizeof(PALETTES[0]))
static uint16_t pal[5];
#define C_LINE pal[0]                /* 1 rules, separators */
#define C_DIM pal[1]                 /* 2 inactive, empty steps, units */
#define C_GRAY pal[2]                /* 3 labels */
#define C_AMB pal[3]                 /* 4 secondary text */
#define C_HI pal[4]                  /* 5 values, curves */

#if TUGBOAT_SYNTH
static uint16_t TE_COL[4], TE_MID[4], TE_DIM[4], C_WHERE, C_SEA, C_DEEP;   /* (the four knobs: one colour) */
static uint16_t TE_G1, TE_G2;
static uint16_t vg_white;            /* (vg.c) */
static uint8_t theme_light;      /* THEME: 0 dark, 1 light; every colour has both (palette_paper) */
/* a level meter: the same in every colour of the screen (darker on paper) */
#define VU_GRN (theme_light ? RGB(0, 140, 50) : RGB(40, 210, 80))
#define VU_YEL (theme_light ? RGB(200, 140, 0) : RGB(255, 210, 0))
#define VU_RED (theme_light ? RGB(210, 20, 30) : RGB(255, 44, 52))
/* On paper a colour is for areas: a thin line of it is darker, a text darker still, and what is written on it is black */
enum { INK_THIN, INK_TYPE };
static uint16_t ink_hi[2], ink_at[2];                   /* .. of what you can turn; of where you are */
static uint16_t on_paper(uint16_t c, uint32_t k)
{
    return C_WHITE ? c : c == TE_COL[0] || c == TE_MID[0] ? ink_hi[k] : c == C_WHERE ? ink_at[k] : c;
}
#else
#define C_WHERE C_WHITE
#define C_SEA pal[4]
#define C_DEEP pal[0]
#define VU_GRN RGB(40, 210, 80)
#define VU_YEL RGB(255, 210, 0)
#define VU_RED RGB(255, 44, 52)
#endif

#if TUGBOAT_SYNTH
/* The theme CUSTOM: one or two colours from the web editor (editor_theme.c), all else worked out from them; kept with the
 * settings (project.c side record). It is COLOR's last one, PAL_CUSTOM, there once it is set */
typedef struct {
    uint8_t set, on, two;        /* there; the one in use (filled in when saved); a second colour chosen */
    uint8_t a[3], b[3];          /* red, green, blue: what you can turn; where you are */
    uint8_t light;               /* theme_light (filled in when saved) */
    uint8_t rsv[2];
} theme_t;
static theme_t theme;
static uint8_t theme_shown;      /* the editor shows colours not kept yet (THEME preview) */
#define PAL_CUSTOM NPALETTES
#define PAL_N (NPALETTES + (theme.set != 0u))

/* readable on black: a contrast of 4.4 at least (WCAG's 4.5, the editor's limit, less the rounding here): luminance
 * 0.17. A channel's light: 0.7 x^2 + 0.3 x^3, within 0.01 of sRGB's */
static uint32_t rgb_light(const uint8_t c[3])                   /* 0..10000 */
{
    static const uint16_t W[3] = {2126, 7152, 722};
    uint32_t i, s = 0;
    for (i = 0; i < 3u; i++) {
        uint32_t x = c[i];
        s += x * x * (1785u + 3u * x) / 16581u * W[i] / 10000u;   /* (255 * 255 * 2550 / 16581 = 10000) */
    }
    return s;
}
static int rgb_readable(const uint8_t c[3]) { return rgb_light(c) >= 1700u; }
static uint16_t rgb_dim(const uint8_t c[3], uint32_t k)         /* k / 256 of a colour */
{
    return RGB(c[0] * k >> 8, c[1] * k >> 8, c[2] * k >> 8);
}
static uint32_t rgb_far(const uint8_t c[3], uint32_t r, uint32_t g, uint32_t b)
{
    return (c[0] > r ? c[0] - r : r - c[0]) + (c[1] > g ? c[1] - g : g - c[1]) + (c[2] > b ? c[2] - b : b - c[2]);
}
UI_SMALL static void theme_make(palette_t *p, const theme_t *t)
{
    const uint8_t *a = t->a;
    p->name = "CUSTOM";
    p->c[0] = rgb_dim(a, 52);
    p->c[1] = RGB(134, 134, 142);                               /* the greys of TUGBOAT */
    p->c[2] = RGB(176, 176, 184);
    p->c[3] = rgb_dim(a, 200);
    p->c[4] = p->t[0] = rgb_dim(a, 256);
    p->t[1] = rgb_dim(a, 170);
    p->t[2] = rgb_dim(a, 85);
    /* no second colour: hull yellow or funnel orange, the one that differs more; so the scope, blue or teal */
    p->where = t->two ? rgb_dim(t->b, 256) :
               rgb_far(a, 255, 198, 24) >= rgb_far(a, 255, 98, 26) ? RGB(255, 198, 24) : RGB(255, 98, 26);
    if (rgb_far(a, 40, 124, 255) >= rgb_far(a, 40, 210, 190))
        p->sea[0] = RGB(40, 124, 255), p->sea[1] = RGB(12, 34, 76);
    else
        p->sea[0] = RGB(40, 210, 190), p->sea[1] = RGB(8, 52, 56);
}
static const char *palette_name(uint32_t i) { return i < NPALETTES ? PALETTES[i].name : "CUSTOM"; }
/* a colour, darker until its light is at most top (0..10000); warm ones go to amber, not to olive */
UI_SMALL static uint16_t rgb_most(uint16_t c, uint32_t top, int amber)
{
    uint8_t x[3] = {(uint8_t)(c >> 11 << 3 | c >> 13), (uint8_t)((c >> 5 & 63u) << 2 | (c >> 9 & 3u)), (uint8_t)((c & 31u) << 3 | (c >> 2 & 7u))}, y[3];
    uint32_t k, i;
    if (amber && x[0] > x[1] && x[1] > x[2])
        x[1] -= (uint8_t)((x[1] - x[2]) / 4);
    for (k = 256u; k > 8u; k -= 4u) {
        for (i = 0; i < 3u; i++)
            y[i] = (uint8_t)(x[i] * k >> 8);
        if (rgb_light(y) <= top)
            break;
    }
    return rgb_dim(x, k);
}
#define PAPER RGB(244, 242, 234)
static uint16_t mix565(uint16_t a, uint16_t b, int32_t k);
/* palette p for the light theme: its own colours on paper. A grey or a pale one is darker there, to stand out */
UI_SMALL static void palette_paper(palette_t *q, const palette_t *p)
{
    uint32_t c = p->t[0], r = c >> 10 & 62u, g = c >> 5 & 63u, b = c << 1 & 62u;
    uint32_t hi = r > g ? r : g, lo = r < g ? r : g, top;
    hi = b > hi ? b : hi, lo = b < lo ? b : lo;
    top = 2400u + (hi - lo) * 160u;
    q->name = p->name;
    q->c[0] = RGB(214, 208, 192), q->c[1] = RGB(112, 110, 112), q->c[2] = RGB(76, 74, 78);
    q->t[0] = q->c[3] = q->c[4] = rgb_most((uint16_t)c, top < 6500u ? top : 6500u, 0);
    q->t[1] = mix565(q->t[0], 0, 12);
    q->t[2] = mix565(q->t[0], PAPER, 128);
    q->where = rgb_most(p->where, 6500u, 0);
    q->sea[0] = rgb_most(p->sea[0], 3000u, 0);
    q->sea[1] = mix565(q->sea[0], 0xFFFFu, 150);
    ink_hi[INK_THIN] = rgb_most(q->t[0], 2200u, 1), ink_hi[INK_TYPE] = rgb_most(q->t[0], 1200u, 1);
    ink_at[INK_THIN] = rgb_most(q->where, 3200u, 1), ink_at[INK_TYPE] = rgb_most(q->where, 1500u, 1);
}
static void palette_use(const palette_t *p)
{
    uint32_t k;
    palette_t q;
    if (theme_light)
        palette_paper(&q, p), p = &q;
    for (k = 0; k < 4u; k++)
        TE_COL[k] = p->t[0], TE_MID[k] = p->t[1], TE_DIM[k] = p->t[2];
    C_WHERE = p->where, C_SEA = p->sea[0], C_DEEP = p->sea[1];
    for (k = 0; k < 5u; k++)
        pal[k] = p->c[k];
    k = theme_light;
    C_BLACK = k ? PAPER : 0u, C_WHITE = k ? 0u : 0xFFFFu;
    TE_G1 = k ? RGB(226, 222, 210) : RGB(26, 26, 30), TE_G2 = k ? RGB(192, 190, 182) : RGB(54, 54, 60);   /* tiles; empty steps, dial tracks */
    vg_white = k ? RGB(186, 190, 204) : 0xF7BEu;         /* (VG_WHITE) */
}
static void theme_use(const theme_t *t)
{
    palette_t p;
    theme_make(&p, t);
    palette_use(&p);
}
static void palette_set(uint32_t i)
{
    theme_shown = 0;
    if (i == PAL_CUSTOM && theme.set)
        theme_use(&theme);
    else
        palette_use(&PALETTES[i % NPALETTES]);
}
#else
#define PAL_N NPALETTES
static const char *palette_name(uint32_t i) { return PALETTES[i % NPALETTES].name; }
static void palette_set(uint32_t i)
{
    uint32_t k;
    for (k = 0; k < 5u; k++)
        pal[k] = PALETTES[i % NPALETTES].c[k];
}
#endif

static inline uint16_t swap16(uint32_t c) { return (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8)); }

static uint16_t mix565(uint16_t a, uint16_t b, int32_t k)              /* a -> b, k 0..256 */
{
    int32_t r = (a >> 11) + ((((b >> 11) - (a >> 11)) * k) >> 8);
    int32_t g = ((a >> 5) & 63) + (((((b >> 5) & 63) - ((a >> 5) & 63)) * k) >> 8);
    int32_t bl = (a & 31) + ((((b & 31) - (a & 31)) * k) >> 8);
    return (uint16_t)(r << 11 | g << 5 | bl);
}

static void cv_begin(uint32_t w, uint32_t h, uint16_t bg)
{
    uint32_t i, n, c = swap16(bg), *p;
    if (w * h > CV_MAX)
        h = CV_MAX / w;
    n = w * h;
    cv_half = n * 2u <= CV_MAX && cv_fly == 1u;
    if (cv_fly == 3u || n * 2u > CV_MAX)
        lcd_sync();                 /* the last blit may still read it */
    cv_px = cv_buf + (cv_half ? CV_MAX / 2u : 0u);
    cv_by = 0;
    cv_w = w;
    cv_h = h;
    cv_ox = cv_x0 = 0, cv_x1 = (int32_t)w;
    p = (uint32_t *)(void *)cv_px, c |= c << 16;
    FT0;
    for (i = (n + 1u) / 2u; i; i--)
        *p++ = c;
    FT1(8);
}
/* rows y .. y + h - 1 of a picture of the whole width: drawn band by band, one is on its way while the next is drawn */
#define CV_BAND (CV_MAX / 480u)                         /* the most rows of one */
static void cv_band(uint32_t y, uint32_t h)
{
    cv_begin(240, h, C_BLACK);
    cv_by = (int32_t)y;
}
/* to the screen. When no row of it changed nothing is sent, and the blit before may still be on its way from the other half:
 * then that one stays noted (else the next picture was drawn over it, and its rows stayed smeared until they changed again) */
static void cv_send(uint32_t x, uint32_t y, uint32_t h, const uint16_t *px)
{
    if (lcd_blit(x, y, cv_w, h, px))
        cv_fly = cv_w * cv_h * 2u > CV_MAX ? 3u : cv_half + 1u;
}

/* 26.1: another screen comes up without a black one between (a full clear takes 31 ms, and was seen as
 * flicker): scr_clear only notes what has to go; what is drawn until the end of the frame covers it, and scr_end (ui_draw.c)
 * blackens the rest */
typedef struct { uint8_t x, y, w, h; } scr_rect_t;
#define SCR_CLEAR 8u
#define SCR_COVER 40u
static scr_rect_t scr_c[SCR_CLEAR], scr_d[SCR_COVER];
static uint8_t scr_nc, scr_nd;                          /* .. to clear, .. drawn since */
static void scr_clear(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    if (!w || !h || x + w > 240u || y + h > 240u)
        return;
    if (w == 240u && h == 240u)                         /* (all of it: also what this frame has drawn so far) */
        scr_nc = scr_nd = 0;
    if (scr_nc < SCR_CLEAR)
        scr_c[scr_nc++] = (scr_rect_t){(uint8_t)x, (uint8_t)y, (uint8_t)w, (uint8_t)h};
}
static void scr_drawn(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    if (!scr_nc || !w || !h)
        return;
    if (scr_nd == SCR_COVER)
        scr_nd--;                                       /* (never on our screens: tests/flicker_test.c) */
    scr_d[scr_nd++] = (scr_rect_t){(uint8_t)x, (uint8_t)y, (uint8_t)w, (uint8_t)h};
}

/* From the logo to the first screen: the logo's sea becomes HOME's wave (ui_frame.c graph_sea) while the parts of the screen slide
 * into their places: the title and the tabs down from the top edge, the four columns out from under them one after the other, the
 * sound's name from the left, the foot from below. What a part has left of its way at p ms: 256 .. 0, quick first, then slow */
enum { SCR_HEAD, SCR_TABS, SCR_COLS, SCR_NAME = SCR_COLS + 4, SCR_FOOT, SCR_PARTS };
#define SCR_SEA 600u                                    /* ms: the sea is HOME's wave */
#define SCR_END 700u                                    /* .. and all is in place */
static uint32_t scr_p = SCR_END, scr_pp = SCR_END, scr_ms;   /* where it is; a frame ago; when */
static int32_t scr_left(uint32_t part, uint32_t p)
{
    static const uint16_t GO[SCR_PARTS][2] = {{40, 240}, {90, 240}, {120, 240}, {160, 240}, {200, 240}, {240, 240}, {420, 250}, {460, 230}};   /* from, for: ms (the columns, then the rest: no frame moves more than the display takes) */
    int32_t q = (int32_t)(p - GO[part][0]) <= 0 ? 256 : p >= (uint32_t)GO[part][0] + GO[part][1] ? 0 : 256 - (int32_t)((p - GO[part][0]) * 256u / GO[part][1]);
    return (q * q >> 8) * q >> 8;
}
static uint32_t sea_ph;                                 /* the logo's sea: its phase at column 0 when the logo ended, 1024 a turn */
#define SEA_WAVE 2386u                                  /* .. a column x 100: a wave is 43 pixels */
#define SEA_SPEED(ms) ((ms) * 1024u / 1100u)            /* .. in time */
static uint32_t scr_part(uint32_t y) { return y < 21u ? SCR_HEAD : y < 37u ? SCR_TABS : y < 98u ? SCR_COLS : y < 222u ? SCR_NAME : SCR_FOOT; }   /* (ui.c's layout) */
static int scr_zone(uint32_t y, uint32_t h)             /* do rows y .. y + h - 1 look different from a frame ago? (always, but on the way) */
{
    uint32_t i = scr_part(y), k = i == SCR_COLS ? SCR_COLS + 4u : i + 1u;
    (void)h;
    if (scr_pp >= SCR_END || i == SCR_NAME)
        return 1;
    for (; i < k; i++)
        if (scr_left(i, scr_p) != scr_left(i, scr_pp))
            return 1;
    return 0;
}
static uint8_t scr_fast;                                /* the display takes a picture every frame (main.c, lcd.c) */
static void cv_dim_row(uint32_t r, uint32_t k)          /* row r, k / 32 of it left (32 steps: all three colours in one multiplication) */
{
    uint32_t i, none = swap16(C_BLACK), back = (C_BLACK | (uint32_t)C_BLACK << 16) & 0x07E0F81Fu;
    for (i = r * cv_w; k < 32u && i < (r + 1u) * cv_w; i++)
        if (cv_px[i] != none) {
            uint32_t c = swap16(cv_px[i]);
            c = (((c | c << 16) & 0x07E0F81Fu) * k + back * (32u - k)) >> 5 & 0x07E0F81Fu;
            cv_px[i] = swap16((c | c >> 16) & 0xFFFFu);
        }
}
static void cv_shift(uint32_t x, uint32_t w, int32_t d)  /* columns x .. x + w - 1 of the canvas d rows up (d < 0: down), black behind them */
{
    int32_t h = (int32_t)cv_h, r, k, s = d < 0 ? -1 : 1;
    for (k = 0; d && k < h; k++) {
        uint16_t *p = cv_px + (uint32_t)(r = d < 0 ? h - 1 - k : k) * cv_w + x;
        uint32_t i;
        if (k + d * s < h)
            for (i = 0; i < w; i++)
                p[i] = p[(int32_t)i + d * (int32_t)cv_w];
        else
            for (i = 0; i < w; i++)
                p[i] = swap16(C_BLACK);
    }
}
static int scr_slot(uint32_t y)                         /* the canvas, on its way to its place at row y; 0: not to be shown yet */
{
    uint32_t i = scr_part(y), k;
    if (cv_w != 240u)
        return !scr_left(i, scr_p);                     /* (a piece of a part: the part itself has it) */
    if (i == SCR_COLS)
        for (k = 0; k < 4u; k++)
            cv_shift(k * 60u, 60u, (int32_t)cv_h * scr_left(SCR_COLS + k, scr_p) >> 8);
    else if (i != SCR_NAME)
        cv_shift(0, 240u, ((int32_t)cv_h * scr_left(i, scr_p) >> 8) * (i == SCR_FOOT ? -1 : 1));
    return 1;
}

static void cv_blit(uint32_t x, uint32_t y)
{
    if (scr_p < SCR_END && !scr_slot(y))
        return;
    scr_drawn(x, y, cv_w, cv_h);
    cv_send(x, y, cv_h, cv_px);
}

/* canvas rows r0 .. cv_h-1 only, to screen row y + r0 */
static void cv_blit_from(uint32_t x, uint32_t y, uint32_t r0)
{
    if (r0 < cv_h) {
        scr_drawn(x, y + r0, cv_w, cv_h - r0);
        cv_send(x, y + r0, cv_h - r0, cv_px + r0 * cv_w);
    }
}

#if TUGBOAT_SYNTH
#define INK_LINE(c) on_paper(c, INK_THIN)
#define INK_TEXT(c, x, y) (C_WHITE ? (c) : ink_text(c, x, y))
/* the colour of a text or an icon on paper; paper-coloured on something: black, but on ink */
static uint16_t cv_under(int32_t x, int32_t y)          /* what is there on the canvas */
{
    y += cv_oy - cv_by, x += cv_ox;
    x = x < 0 ? 0 : x < (int32_t)cv_w ? x : (int32_t)cv_w - 1, y = y < 0 ? 0 : y < (int32_t)cv_h ? y : (int32_t)cv_h - 1;
    return swap16(cv_px[(uint32_t)y * cv_w + (uint32_t)x]);
}
static uint16_t ink_text(uint16_t c, int32_t x, int32_t y)
{
    return c == C_BLACK ? cv_under(x, y) ? 0u : c : on_paper(c, INK_TYPE);
}
#else
#define INK_LINE(c) (c)
#define INK_TEXT(c, x, y) (c)
#endif
static inline void cv_pset(int32_t x, int32_t y, uint16_t c)
{
    y += cv_oy - cv_by, x += cv_ox;
    if (x >= cv_x0 && x < cv_x1 && (uint32_t)y < cv_h)
        cv_px[(uint32_t)y * cv_w + (uint32_t)x] = swap16(c);
}

static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t x1 = x + w + cv_ox, y1 = y + h + cv_oy - cv_by, i;
    uint16_t sc = swap16(c), *p;
    y += cv_oy - cv_by, x += cv_ox;                 /* clipped once, then filled row by row */
    if (x < cv_x0)
        x = cv_x0;
    if (y < 0)
        y = 0;
    if (x1 > cv_x1)
        x1 = cv_x1;
    if (y1 > (int32_t)cv_h)
        y1 = (int32_t)cv_h;
    x1 -= x;
    for (p = cv_px + (uint32_t)y * cv_w + (uint32_t)x; y < y1; y++, p += cv_w)
        for (i = 0; i < x1; i++)
            p[i] = sc;
}

/* column x from y0 to y1 (1/256 pixel), its ends anti-aliased: a wave of these has no steps */
static void cv_col(int32_t x, int32_t y0, int32_t y1, uint16_t c)
{
    int32_t y, end = (int32_t)cv_h * 256;
    uint16_t sc = swap16(c), *p;
    y0 += (cv_oy - cv_by) * 256, y1 += (cv_oy - cv_by) * 256, x += cv_ox;
    if (x < cv_x0 || x >= cv_x1)
        return;
    y0 = y0 < 0 ? 0 : y0, y1 = y1 > end ? end : y1;
    if (y0 >= y1)
        return;
    y = y0 >> 8;
    p = cv_px + (uint32_t)y * cv_w + (uint32_t)x;
    if (y0 & 255) {
        *p = swap16(mix565(swap16(*p), c, (y1 < y * 256 + 256 ? y1 : y * 256 + 256) - y0));
        y++, p += cv_w;
    }
    for (; y * 256 + 256 <= y1; y++, p += cv_w)
        *p = sc;
    if (y * 256 < y1)
        *p = swap16(mix565(swap16(*p), c, y1 - y * 256));
}

/* a filled box with its corner pixels off, as the bootloader's */
UI_SMALL static void cv_rr(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    if (w < 3 || h < 3) {
        cv_rect(x, y, w, h, c);
        return;
    }
    cv_rect(x + 1, y, w - 2, h, c);
    cv_rect(x, y + 1, 1, h - 2, c);
    cv_rect(x + w - 1, y + 1, 1, h - 2, c);
}

/* 26.1: slanted and round shapes know how much of every pixel at their edge they cover, and mix it in. Places are in 1/256
 * pixel where it says so (pixel n is n * 256 .. + 255); level and upright lines on whole pixels stay as sharp as boxes */
static void cv_mix(int32_t x, int32_t y, uint16_t c, int32_t k)     /* k / 256 of the pixel */
{
    y += cv_oy - cv_by, x += cv_ox;
    if (k > 0 && x >= cv_x0 && x < cv_x1 && (uint32_t)y < cv_h) {
        uint16_t *p = cv_px + (uint32_t)y * cv_w + (uint32_t)x;
        *p = swap16(k >= 256 ? c : mix565(swap16(*p), c, k));
    }
}
static uint32_t cv_sqrt(uint32_t v)
{
    uint32_t q = 0, b = 1u << 30;
    while (b > v)
        b >>= 2;
    for (; b; b >>= 2) {
        if (v >= q + b)
            v -= q + b, q = (q >> 1) + b;
        else
            q >>= 1;
    }
    return q;
}
/* a straight stroke, w wide, all in 1/256; its ends reach w / 2 further */
UI_SMALL static void cv_seg(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    c = INK_LINE(c);
    int32_t dx = x1 - x0, dy = y1 - y0, up = (dy < 0 ? -dy : dy) > (dx < 0 ? -dx : dx), s, t, a, i, j;
    if (up)
        t = x0, x0 = y0, y0 = t, t = x1, x1 = y1, y1 = t, t = dx, dx = dy, dy = t;
    if (dx < 0)
        x0 = x1, y0 = y1, dx = -dx, dy = -dy;
    s = dx ? dy * 4096 / dx : 0;                        /* never steeper than 1 */
    a = w + (w * (s * s >> 12) >> 12) * 106 / 256;      /* as high as it is across: w * sqrt(1 + s * s) */
    y0 -= s * (w / 2) >> 12, x0 -= w / 2, x1 = x0 + dx + w;
    for (i = x0 >> 8; i * 256 < x1; i++) {
        int32_t m = i * 256 + 128, yc = y0 + (s * (m - x0) >> 12), h = (a + 256) / 2;
        t = (x1 < m + 128 ? x1 : m + 128) - (x0 > m - 128 ? x0 : m - 128);
        for (j = (yc - h) >> 8; j * 256 - 128 < yc + h; j++) {
            int32_t k = h - (j * 256 + 128 > yc ? j * 256 + 128 - yc : yc - j * 256 - 128);
            k = (k > 256 ? 256 : k > a ? a : k) * t >> 8;
            up ? cv_mix(j, i, c, k) : cv_mix(i, j, c, k);
        }
    }
}
static void cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)   /* 1 pixel, from pixel to pixel */
{
    c = INK_LINE(c);
    if (x0 == x1)
        cv_rect(x0, y0 < y1 ? y0 : y1, 1, (y0 < y1 ? y1 - y0 : y0 - y1) + 1, c);
    else if (y0 == y1)
        cv_rect(x0 < x1 ? x0 : x1, y0, (x0 < x1 ? x1 - x0 : x0 - x1) + 1, 1, c);
    else
        cv_seg(x0 * 256 + 128, y0 * 256 + 128, x1 * 256 + 128, y1 * 256 + 128, 256, c);
}
static void cv_fat(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)    /* 2 pixels: these and the next right and down */
{
    cv_seg(x0 * 256 + 256, y0 * 256 + 256, x1 * 256 + 256, y1 * 256 + 256, 512, c);
}

/* a curve, one point a column from left to right: cu_to(&q, x, y, c) for each, then cu_end(&q). y: its upper edge in 1/256;
 * q = {.fat = 1}: 2 pixels thick, else 1. A column is drawn once the two points after it are known: four slices of it, each
 * from the highest to the lowest place the round pen covers there */
typedef struct { int32_t fat, n, x, y[5]; uint16_t c[5]; } cv_curve_t;
static void cu_column(const cv_curve_t *q)
{
    static const uint8_t PEN[2][4] = {{128, 111, 0, 0}, {255, 248, 222, 169}};
    int32_t p[16], t[4], b[4], i, j, x = q->x - 2, t0 = 0x7FFFFFFF, t1 = -t0, b0 = t0, b1 = t1, reach = q->fat ? 3 : 1;
    int32_t top = (cv_by - cv_oy) * 256, end = top + (int32_t)cv_h * 256;
    if (x + cv_ox < cv_x0 || x + cv_ox >= cv_x1)
        return;
    for (i = 0; i < 5; i++) {
        if (q->y[i] < t0) t0 = q->y[i];
        if (q->y[i] > t1) t1 = q->y[i];
    }
    i = q->fat ? 256 : 128;
    if (t1 + i <= top || t0 - i >= end)                 /* not in this band */
        return;
    if (t0 == t1 && !((t0 - i) & 255)) {                /* level, on whole pixels */
        cv_rect(x, (t0 - i) >> 8, 1, q->fat + 1, q->c[2]);
        return;
    }
    t0 = 0x7FFFFFFF, t1 = -t0;
    for (i = 0; i < 16; i++)
        p[i] = q->y[i >> 2] + ((q->y[(i >> 2) + 1] - q->y[i >> 2]) * ((i & 3) * 2 + 1) >> 3);
    for (i = 0; i < 4; i++) {
        t[i] = 0x7FFFFFFF, b[i] = -0x7FFFFFFF;
        for (j = -reach; j <= reach; j++) {
            int32_t v = p[6 + i + j], h = PEN[q->fat][j < 0 ? -j : j];
            if (v - h < t[i]) t[i] = v - h;
            if (v + h > b[i]) b[i] = v + h;
        }
        if (t[i] < top) t[i] = top;
        if (b[i] > end) b[i] = end;
        if (b[i] < t[i]) b[i] = t[i];
        if (t[i] < t0) t0 = t[i];
        if (t[i] > t1) t1 = t[i];
        if (b[i] < b0) b0 = b[i];
        if (b[i] > b1) b1 = b[i];
    }
    for (j = t0 >> 8; j * 256 < b1; j++) {
        int32_t k = 0;
        if (j * 256 >= t1 && b0 >> 8 > j) {             /* whole pixels in the middle */
            cv_rect(x, j, 1, (b0 >> 8) - j, q->c[2]);
            j = (b0 >> 8) - 1;
            continue;
        }
        for (i = 0; i < 4; i++) {
            int32_t o = (b[i] < j * 256 + 256 ? b[i] : j * 256 + 256) - (t[i] > j * 256 ? t[i] : j * 256);
            k += o > 0 ? o : 0;
        }
        cv_mix(x, j, q->c[2], k >= 1020 ? 256 : k >> 2);   /* (the pen is 255 / 256 high) */
    }
}
static void cu_to(cv_curve_t *q, int32_t x, int32_t y, uint16_t c)
{
    int32_t i;
    c = INK_LINE(c);
    y += q->fat ? 256 : 128;
    if (!q->n)
        for (i = 0; i < 5; i++)
            q->y[i] = y, q->c[i] = c;
    for (i = 0; i < 4; i++)
        q->y[i] = q->y[i + 1], q->c[i] = q->c[i + 1];
    q->y[4] = y, q->c[4] = c, q->x = x;
    if (++q->n > 2)
        cu_column(q);
}
static void cu_end(cv_curve_t *q)
{
    int32_t y = q->y[4] - (q->fat ? 256 : 128);
    if (q->n)
        cu_to(q, q->x + 1, y, q->c[4]), cu_to(q, q->x + 1, y, q->c[4]);
}

/* an ellipse around the middle of pixel cx, cy, half as wide as rx, as high as ry (1/256); line: only an edge so thick, 0: filled */
static int32_t ell_half(int32_t rx, int32_t ry, int32_t v)   /* half its width, v from the middle */
{
    return v >= ry ? 0 : (int32_t)cv_sqrt((uint32_t)(ry * ry - v * v)) * (rx >> 2) / (ry >> 2 ? ry >> 2 : 1);
}
static int32_t ell_cov(int32_t wo, int32_t wi, int32_t k, int32_t j)   /* of pixel j of a row: its widest, its narrowest, its height */
{
    int32_t l = j * 256 - 128;
    return l >= wo ? 0 : l + 256 <= wi ? k : (wo - l < wo - wi + 256 ? (wo - l) * 256 / (wo - wi + 256) : 256) * k >> 8;
}
UI_SMALL static void cv_ell(int32_t cx, int32_t cy, int32_t rx, int32_t ry, int32_t line, uint16_t c)
{
    if (line)
        c = INK_LINE(c);
    int32_t y, j;
    for (y = 0; y * 256 - 128 < ry; y++) {
        int32_t v = y ? y * 256 - 128 : 0, wo = ell_half(rx, ry, v), wi = ell_half(rx, ry, y * 256 + 128);
        int32_t k = ry - v < 256 ? ry - v : 256, ho = 0, hi = 0, hk = 0, s, at = (wi - 128) >> 8;
        if (line && ry - line > v) {
            ho = ell_half(rx - line, ry - line, v), hi = ell_half(rx - line, ry - line, y * 256 + 128);
            hk = ry - line - v < 256 ? ry - line - v : 256;
        }
        if (hk) {
            at = (hi - 128) >> 8;
        } else if (k == 256 && at >= 0) {               /* the whole pixels of the row in one go */
            cv_rect(cx - at, cy - y, 2 * at + 1, 1, c);
            if (y)
                cv_rect(cx - at, cy + y, 2 * at + 1, 1, c);
            at++;
        } else {
            at = 0;
        }
        for (j = at < 0 ? 0 : at; j * 256 - 128 < wo; j++) {
            s = ell_cov(wo, wi, k, j) - (hk ? ell_cov(ho, hi, hk, j) : 0);
            cv_mix(cx + j, cy - y, c, s);
            if (j)
                cv_mix(cx - j, cy - y, c, s);
            if (y) {
                cv_mix(cx + j, cy + y, c, s);
                if (j)
                    cv_mix(cx - j, cy + y, c, s);
            }
        }
    }
}
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    if (r > 2)
        cv_ell(cx, cy, r * 256 + 128, r * 256 + 128, 0, c);
    else if (r >= 0)                                    /* a dot: whole pixels, its corners off */
        cv_rect(cx - r, cy - r + (r > 0), 2 * r + 1, 2 * r + 1 - 2 * (r > 0), c), cv_rect(cx - r + (r > 0), cy - r, 2 * r + 1 - 2 * (r > 0), 2 * r + 1, c);
}

/* glyph index of a character: lower case folds to upper case when the font
 * has none, anything missing (and C1 controls) draws as '?' */
static uint32_t glyph(const felucca_font_t *f, uint32_t ch)
{
    if (ch >= 'a' && ch <= 'z' && f->last < 'a')
        ch -= 32u;
    if (ch < f->first || ch > f->last || (ch >= 127u && ch < 160u))
        ch = '?';
    return ch - f->first;
}

/* text, alpha-blended onto black with colour c; returns the end x */
static int32_t cv_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    uint16_t ramp[16];
    c = INK_TEXT(c, x, y);
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u, a;
    for (a = 0; a < 16u; a++)
        ramp[a] = (uint16_t)(((r * a / 15u) << 11) | ((g * a / 15u) << 5) | (b * a / 15u));
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w, bpr;
        const uint8_t *gd;
        w = f->bw[gi];
        gd = f->data + f->off[gi];
        if (f->bits == 1u) {                           /* on / off pixels: full colour where a bit is set */
            uint32_t sw = w >> f->sh;
            for (gy = 0; gy < f->h; gy++)
                for (gx = 0; gx < w; gx++) {
                    uint32_t i = (gy >> f->sh) * sw + (gx >> f->sh);
                    if ((gd[i >> 3] >> (7u - (i & 7u))) & 1u)
                        cv_pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, ramp[15]);
                }
            x += f->adv[gi];
            continue;
        }
        bpr = ((w >> f->sh) + 1u) / 2u;
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t sx = gx >> f->sh, v = gd[(gy >> f->sh) * bpr + sx / 2u];
                v = (sx & 1u) ? (v & 15u) : (v >> 4);
                if (v)
                    cv_pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, ramp[v]);
            }
        x += f->adv[gi];
    }
    return x;
}

static int32_t text_w(const felucca_font_t *f, const char *s)
{
    int32_t w = 0;
    for (; *s; s++)
        w += f->adv[glyph(f, (uint8_t)*s)];
    return w;
}

/* one-shot: text in a box, cleared to black, blitted */
static void draw_text_box(uint32_t x, uint32_t y, uint32_t w, const felucca_font_t *f, const char *s,
                          uint16_t c, int align)
{
    int32_t tw = text_w(f, s), tx = 0;
    cv_begin(w, f->h, C_BLACK);
    if (align == 1)
        tx = ((int32_t)w - tw) / 2;
    else if (align == 2)
        tx = (int32_t)w - tw;
    cv_text(tx, 0, f, s, c);
    cv_blit(x, y);
    lcd_sync();                     /* one-shots (boot, crash, UBOOT, update) finish here */
}
