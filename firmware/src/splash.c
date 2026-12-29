/* SPDX-License-Identifier: GPL-3.0-only */
/* The boot screen: the Tugboat logo (26.1: vectors, tools/gen_logo.py -> vg_logo.h, drawn by vg.c) and the version.
 * The sea under the boat is a wavetable: it scrolls and goes once through sine, triangle, saw
 * and square, back to the sine, and the boat rides on it. The web pages draw the same (assets/brand/sea.js). */
#define SPL_MS 2000u                                    /* once through the wavetable */
#define SPL_IN 460u                                     /* until here the boat sails in from the left */
#define SPL_OFF 1600u                                   /* from here the boat sails off to the right and the name goes dark; the sea stays (ui_frame.c) */
#define SPL_ROWS 124u                                   /* the boat and the sea (one canvas); the wordmark below */

/* the frames: harmonics 1..8, Q12, softened at the top (sigma factors) so the edges do not ring */
static const int16_t SPL_WT[4][8] = {
    {4096, 0, 0, 0, 0, 0, 0, 0},                        /* sine */
    {3320, 0, -369, 0, 133, 0, -68, 0},                 /* triangle */
    {2555, 1200, 719, 458, 294, 180, 98, 40},           /* saw */
    {5110, 0, 1437, 0, 587, 0, 197, 0},                 /* square */
};

/* the sea's height at the phase a (1024 a turn), pos 0..1023: where in the table; Q12, up is positive */
static int32_t spl_wave(uint32_t a, uint32_t pos)
{
    const int16_t *f0 = SPL_WT[(pos >> 8) & 3u], *f1 = SPL_WT[((pos >> 8) + 1u) & 3u];
    int32_t k = (int32_t)(pos & 255u), h, s = 0;
    for (h = 0; h < 8; h++) {
        int32_t c = f0[h] + (((f1[h] - f0[h]) * k) >> 8);
        s += (c * SINE[(a * (uint32_t)(h + 1)) & 1023u]) >> 15;
    }
    return s;
}

/* the boat on the sea, t of SPL_MS (0: the sea is a sine), in: 0 the boat is there, else how far it still has to come, Q8 */
static void sloop_logo_draw(uint32_t y0, uint32_t t, int32_t in)
{
    static const int16_t MK[3] = VG_SPLASH_MARK;
    uint32_t b, pos = t * 1023u / SPL_MS, ph = 721u + SEA_SPEED(t);
    int32_t x, ys[242], m[6], amp = 10 * MK[2] * 256 / 240, sea = (MK[1] * 240 + 190 * MK[2]) * 256 / 240;
    int32_t th = 11 * MK[2] * 128 / 240, gap = 6 * 256;
    uint32_t mid = ph + 121u * SEA_WAVE / 100u;         /* the boat floats on the wave's fundamental: heave and pitch */
    int32_t fade = t < 200u ? (int32_t)t : 200, up = (SINE[mid & 1023u] * fade / 200) >> 7;
    int32_t out = t > SPL_OFF ? (int32_t)((t - SPL_OFF) * 256u / (SPL_MS - SPL_OFF)) : 0;   /* 0..256 */
    int32_t tilt = -(SINE[(mid + 256u) & 1023u] * 9 * fade / 200) >> 15;
    for (x = 0; x < 242; x++)
        ys[x] = sea - ((spl_wave(ph + (uint32_t)x * SEA_WAVE / 100u, pos) * amp) >> 12);
    uint16_t sea_c = RGB(40, 124, 255);
    sea_ph = ph;
    vg_xform(m, (MK[2] << 16) / 240, SINE[(uint32_t)tilt & 1023u], SINE[((uint32_t)tilt + 256u) & 1023u],
             120 * 4, 176 * 4, (MK[0] + MK[2] / 2) * 16 + out * out * 200 / 4096 - in * 14, (MK[1] * 240 + 176 * MK[2]) / 15 - up / 6);
    for (b = 0; b < SPL_ROWS; b += 42u) {
        cv_band(b, b + 42u > SPL_ROWS ? SPL_ROWS - b : 42u);
        vg_draw_n(VG_MARK, m, VG_MARK_BOAT);
        for (x = 0; x < 240; x++) {                         /* under water nothing shows; then the wave */
            int32_t lo = ys[x], hi = ys[x], e = x < 120 ? x : 239 - x, k;
            for (k = 1; k < 3; k++) {
                if (ys[x + k] < lo) lo = ys[x + k];
                if (ys[x + k] > hi) hi = ys[x + k];
            }
            cv_col(x, lo - th - gap, (int32_t)SPL_ROWS * 256, C_BLACK);
            cv_col(x, lo - th, hi + th, e < 48 ? mix565(C_BLACK, sea_c, e * 256 / 48) : sea_c);
        }
        cv_blit(0, y0 + b);
    }
}

/* the name and the version under it; going (0..256): they sink into the dark, the lowest row first */
static void word_sink(uint32_t y, uint32_t going)
{
    uint32_t r;
    for (r = 0; r < cv_h; r++) {
        int32_t d = (int32_t)(going * 1312u / 256u) - (int32_t)(222u - y - r) * 12;
        cv_dim_row(r, (uint32_t)(256 - (d < 0 ? 0 : d > 256 ? 256 : d) + 4) >> 3);
    }
    cv_blit(0, y);
}
static void sloop_word_draw(uint32_t going)
{
    static const int16_t WD[3] = VG_SPLASH_WORD;
    const char *v = FELUCCA_VERSION;
    if (v[0] == 'T' && v[1] == 'U' && v[7] == ' ')
        v += 8;                                         /* "TUGBOAT 26.1" -> "26.1" under the wordmark */
    cv_begin(240, CV_BAND, C_BLACK);                    /* rows 134 .. 195 */
    uint16_t white = vg_white;
    vg_white = C_WHITE ? white : C_WHITE;               /* (the wordmark on paper: ink) */
    vg_place(VG_WORD, VG_WORD_BOX, WD[0], WD[1] - 128, WD[2], 0, 32768);
    vg_white = white;
    word_sink(134, going);
    cv_begin(240, 16, C_BLACK);
    cv_text(120 - text_w(&FONT_S, v) / 2, 0, &FONT_S, v, C_WHITE ? RGB(196, 196, 204) : C_GRAY);
    word_sink(206, going);
}
/* the boot screen: the logo, the version */
static void sloop_splash(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    sloop_logo_draw(6, 0, 256);                         /* (the boat is still to come) */
    sloop_word_draw(0);
}
/* once through the wavetable, t of SPL_MS */
static void sloop_splash_at(uint32_t t)
{
#if FELUCCA_BENCH
    splash_n++;                                         /* (editor_bench.c) */
#endif
    int32_t in = t < SPL_IN ? (int32_t)((SPL_IN - t) * 256u / SPL_IN) : 0;
    sloop_logo_draw(6, t, in * in >> 8);                /* (slower and slower) */
    if (t > SPL_OFF)
        sloop_word_draw((t - SPL_OFF) * 256u / (SPL_MS - SPL_OFF));
}
