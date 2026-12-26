/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: the frame every screen of the instrument shares:
 *   rows   0..19  the button and its page (or what the keys do while a button is held); playing, tempo, battery
 *         24..69  KNOB 1..4: name, value, position (ui_draw.c draw_column)
 *         74..97  the readout: the knob turned last, name and value, always in this place
 *         98..197 one picture
 *        200..239 the pages of this button (the one shown lit), the ones before and after, the sound; a message
 * Colours: gfx.c. */
#ifndef UI_SMALL
#define UI_SMALL                                   /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
static uint32_t key_of_white(uint32_t w);                /* ui_layers.c */
static const char *const FAM_NAME[FAM_COUNT] = {"", "ENV", "LFO", "FX", "SEL", "EDIT", "GLO", "SAVE", "ARP", "SEQ", ""};

/* a key: its lower corner pixels off (gfx.c cv_rr: all four) */
UI_SMALL static void cv_key(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, h - 1, c);
    cv_rect(x + 1, y + h - 1, w - 2, 1, c);
}

/* a page's name; the engine's own pages have the engine's */
UI_SMALL static const char *page_name(const page_t *pg)
{
    const char *t = pg->scope == SC_ENGINE ? ENGINES[TSEL->eng_req % NENGINES]->page_title[pg->id[0] != P_E0] : 0;
    return t ? t : pg->title;
}
/* the pages of family fam, in order; returns how many, *at the one shown (or 0xFF) */
UI_SMALL static uint32_t fam_pages(uint32_t fam, uint8_t *idx, uint32_t cap, uint32_t *at)
{
    uint32_t i, n = 0;
    *at = 0xFFu;
    for (i = 0; i < NPAGES && n < cap; i++)
        if (PAGES[i].fam == fam && !page_hidden(i)) {
            if (i == ui.page)
                *at = n;
            idx[n++] = (uint8_t)i;
        }
    return n;
}
UI_SMALL static void text_r(int32_t x, int32_t y, const char *s, uint16_t c) { cv_text(x - text_w(&FONT_S, s), y, &FONT_S, s, c); }

/* a, then b lit: "FX" "DELAY" (a page named as its button: once) */
UI_SMALL static void frame_head(const char *a, const char *b)
{
    char t[8];
    uint32_t i, rec = song.rec != 0u || rec_wait;
    uint32_t sig = str_hash(str_hash(7u + (uint32_t)song.playing * 3u + rec * 5u + (ui.bpm_t != 0) * 31u, a), b) +
                   (uint32_t)song.g[G_BPM] * 101u + (uint32_t)batt_shown() * 7777u + (ly_lock != LY_PLAY) * 99991u;
    int32_t x = 4, k, lvl = batt_shown();
    if (!ui.force && sig == ui.head_sig)
        return;
    ui.head_sig = sig;
    cv_begin(240, H_HEAD, C_BLACK);
    for (i = 0; a[i] && a[i] == b[i]; i++)
        ;
    if (ui.home && !ui.menu && ui.layer == LY_PLAY) {    /* HOME: the tug */
        int32_t m[6];
        vg_xform(m, (25 << 16) / 240, 0, 32768, 120 * 4, 176 * 4, 14 * 16, 17 * 16);
        vg_draw_n(VG_MARK, m, VG_MARK_BOAT);
        x = 30;
    }
    if (a[i])                                           /* ("ENV" "ENV 2": once) */
        x = cv_text(x, 1, &FONT_S, a, C_GRAY) + 8;
    x = cv_text(x, 1, &FONT_S, b, C_HI);
    if (ly_lock != LY_PLAY)
        cv_text(x + 8, 1, &FONT_S, "LOCK", C_WHERE);
    if (rec)
        te_disc(156, 9, 4, TE_RED);
    if (song.playing)
        for (i = 0; i < 5u; i++)
            cv_rect(168 + (int32_t)i * 2, 4 + (int32_t)i, 2, 10 - 2 * (int32_t)i, C_HI);
    else
        cv_rr(168, 5, 8, 8, C_DIM);
    fmt_int(t, song.g[G_BPM]);
    text_r(208, 1, t, ui.bpm_t ? C_WHITE : C_GRAY);
    cv_rr(217, 4, 17, 9, C_GRAY);
    cv_rr(218, 5, 15, 7, C_BLACK);
    cv_rect(234, 6, 2, 5, C_GRAY);
    for (k = 0; k < lvl; k++)
        cv_rect(219 + k * 5, 6, 3, 5, lvl == 1 && batt_level() <= 1 ? C_WHERE : C_HI);
    cv_blit(0, Y_HEAD);
}

/* the last two lines. hint: instead of the pages before / after */
UI_SMALL static void frame_foot(uint32_t n, uint32_t at, const char *prev, const char *next, const char *hint)
{
    char nm[20], fl[16];
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    uint32_t i, sig;
    int32_t x;
    nm[0] = fl[0] = 0;
    if (user_of(TSEL) < UP_SLOTS)
        up_name(user_of(TSEL), nm);
    else if (e->npresets)
        str_cpy(nm, preset_name(TSEL->eng_req, TSEL->preset), sizeof nm);
    if (ui.home && ui.layer == LY_PLAY)                 /* (HOME has the sound's name large: its engine here) */
        str_cpy(nm, engine_title(e->name), sizeof nm);
    if (TSEL->p[P_AMODE])
        str_cpy(fl, TSEL->p[P_AHOLD] ? "ARP H " : "ARP ", sizeof fl);
    else if (TSEL->p[P_AHOLD])
        str_cpy(fl, "HOLD ", sizeof fl);
    if (TSEL->p[P_CHORD])
        str_cpy(fl + str_len(fl), "CH ", 4);
    if (song.octave) {
        str_cpy(fl + str_len(fl), "OCT", 4);
        str_cpy(fl + str_len(fl), song.octave > 0 ? "+" : "", 2);
        fmt_int(fl + str_len(fl), song.octave);
    }
    sig = str_hash(str_hash(str_hash(str_hash(str_hash(n * 31u + at, prev), next), hint), nm), fl) +
          (ui.msg_t ? str_hash(7u, ui.msg) : 0u);
    if (!ui.force && sig == ui.foot_sig)
        return;
    ui.foot_sig = sig;
    cv_begin(240, 40, C_BLACK);
    for (i = 0; i < n; i++) {                           /* a segment a page */
        int32_t a = (int32_t)(i * 240u / n), b = (int32_t)((i + 1u) * 240u / n) - (n > 1u ? 2 : 0);
        cv_rr(a, i == at ? 0 : 1, b - a, i == at ? 3 : 1, i == at ? C_WHERE : C_LINE);
    }
    if (hint[0]) {
        cv_text(4, 5, &FONT_S, hint, C_DIM);
    } else {
        if (prev[0]) {
            x = cv_text(4, 5, &FONT_S, "< ", C_DIM);
            cv_text(x, 5, &FONT_S, prev, C_DIM);
        }
        if (next[0]) {
            text_r(236, 5, " >", C_DIM);
            text_r(236 - text_w(&FONT_S, " >"), 5, next, C_DIM);
        }
    }
    if (ui.msg_t) {
        cv_text(4, 22, &FONT_S, ui.msg, C_WHITE);
    } else {
        x = 236 - text_w(&FONT_S, fl);
        while (nm[0] && text_w(&FONT_S, nm) > x - 26)
            nm[str_len(nm) - 1u] = 0;
        if (FELUCCA_ICONS)
            cv_icon(4, 24, engine_icon(e->name), C_GRAY);
        cv_text(20, 22, &FONT_S, nm, C_GRAY);
        cv_text(x, 22, &FONT_S, fl, C_HI);
    }
    cv_blit(0, 200);
}

/* the readout: the column turned last (large); drawn into the top G_OY rows of the graph strip */
UI_SMALL static void readout(void)
{
    uint32_t c = ui.hot_col & 3u;
    int32_t x = 236;
    if (!ui.big_l[c][0])
        for (c = 0; c < 3u && !ui.big_l[c][0]; c++)
            ;
    if (!ui.big_l[c][0])
        return;
    if (ui.big_u[c][0]) {
        text_r(x, 6, ui.big_u[c], C_GRAY);
        x -= text_w(&FONT_S, ui.big_u[c]) + 4;
    }
    cv_text(x - text_w(&FONT_L, ui.big_v[c]), -4, &FONT_L, ui.big_v[c], ui.hot_t ? C_WHITE : C_HI);
    cv_text(4, 6, &FONT_S, ui.big_l[c], C_GRAY);
}

/* ---- the pictures of the gear a sound comes from (26.1; the editor's racks have the same: FACES). A row of FACE: from the
 * column with this label on, n columns are one picture; eng 0: any engine but the ones with faders, or an effect's page. The
 * other values are knobs, or faders where the real thing has them. v: 0..1024, by column */
enum { FP_FILT, FP_JOY, FP_ORBIT, FP_MOUTH, FP_VPS, FP_CZ, FP_CHIP, FP_CLOUD, FP_STRING, FP_FM, FP_TAPE, FP_DECAY, FP_CHOR, FP_EQ, FP_VU };
static const struct {
    const char *eng, *label;
    uint8_t n, pic;
} FACE[] = {
    {"VECTOR", "X", 2, FP_JOY}, {"TERRAIN", "X", 2, FP_ORBIT}, {"VOICE", "VOWEL", 2, FP_MOUTH}, {"VPS", "D", 2, FP_VPS},
    {"PHASE", "DCW", 2, FP_CZ}, {"LOFI", "DUTY", 2, FP_CHIP}, {"GRAIN", "POS", 3, FP_CLOUD}, {"PHYS", "POS", 2, FP_STRING},
    {"DIGITAL", "IDX", 2, FP_FM}, {0, "CUT", 2, FP_FILT},
}, FACE_G[] = {{0, "FDBK", 3, FP_TAPE}, {0, "SIZE", 3, FP_DECAY}, {0, "RATE", 2, FP_CHOR}, {0, "LOW", 3, FP_EQ}, {0, "COMP", 1, FP_VU}};
static const char *const FACE_FADER[] = {"JUNO", "STRINGS", "DIGITAL", "FM6", "FMX", "PHASE"};

UI_SMALL static uint32_t face_fader(const char *eng)
{
    uint32_t i;
    for (i = 0; i < sizeof FACE_FADER / sizeof FACE_FADER[0]; i++)
        if (str_eq(eng, FACE_FADER[i]))
            return 1;
    return 0;
}

static uint32_t face_hash(uint32_t i)                   /* 0..1023, always the same */
{
    i = (i + 1u) * 2654435761u;
    i = (i ^ (i >> 15)) * 2246822519u;
    return (i ^ (i >> 13)) >> 22;
}

UI_SMALL static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t y, w = r;
    for (y = 0; y <= r; y++) {
        while (w * w + y * y > r * r + r)
            w--;
        cv_rect(cx - w, cy - y, 2 * w + 1, 1, c);
        cv_rect(cx - w, cy + y, 2 * w + 1, 1, c);
    }
}

UI_SMALL static void cv_fat(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    cv_line(x0, y0, x1, y1, c);
    cv_line(x0 + 1, y0, x1 + 1, y1, c);
    cv_line(x0, y0 + 1, x1, y1 + 1, c);
}

/* v 0..1024 over 270 degrees, up in the middle: where at r it points */
UI_SMALL static void face_at(int32_t v, int32_t r, int32_t *x, int32_t *y)
{
    uint32_t a = (uint32_t)((v - 512) * 3) << 20;           /* (0.75 of a turn) */
    *x = (osc_sine(a) * r + 16384) >> 15;
    *y = -((osc_sine(a + 0x40000000u) * r + 16384) >> 15);
}

/* a knob: its scale lit up to the value (from zero, where there are values below) */
UI_SMALL static void face_knob(int32_t cx, int32_t cy, int32_t v, int32_t z, uint16_t col)
{
    int32_t i, x0, y0, x1, y1;
    for (i = 0; i <= 20; i++) {
        int32_t a = i * 1024 / 20, lit = v < z ? a >= v && a <= z : a >= z && a <= v;
        face_at(a, 24, &x0, &y0);
        face_at(a, 28, &x1, &y1);
        if (lit)
            cv_fat(cx + x0, cy + y0, cx + x1, cy + y1, col);
        else
            cv_line(cx + x0, cy + y0, cx + x1, cy + y1, C_DIM);
    }
    cv_disc(cx, cy, 21, C_LINE);
    cv_disc(cx, cy, 19, TE_G1);
    face_at(v, 8, &x0, &y0);
    face_at(v, 17, &x1, &y1);
    cv_fat(cx + x0, cy + y0, cx + x1, cy + y1, col);
}

/* one height of a picture's curve, -1024..1024, at q (0..1024) of its width */
UI_SMALL static int32_t face_curve(uint32_t pic, int32_t q, const int32_t *v)
{
    int32_t y = q * 2 & 1023, d, m;
    switch (pic) {
    case FP_FILT:                                    /* flat, the peak at CUT as high as RES, down */
        d = q - 60 - v[0] * 7 / 8;
        m = 150 + v[1] * 3 / 4;
        if (d < -170)
            return 150;
        if (d <= 0)
            return 150 + (m - 150) * (d + 170) / 170 * (d + 170) / 170;
        y = m - d * d / 40 - d * 2;
        return y < -1024 ? -1024 : y;
    case FP_VPS:                                     /* the phase bent at D, V */
        d = clamp(v[0], 20, 1004);
        m = v[1] * 2;
        y = y < d ? m * y / d : m + (1024 - m) * (y - d) / (1024 - d);
        return -(osc_sine(((uint32_t)y << 22) + 0x40000000u) >> 5);
    case FP_CZ:                                      /* a cosine squeezed: DCW */
        d = 512 - v[0] * 15 / 32;
        y = y < d ? y * 512 / d : 512 + (y - d) * 512 / (1024 - d);
        return -(osc_sine(((uint32_t)y << 22) + 0x40000000u) >> 5);
    case FP_FM:
        return osc_sine(((uint32_t)y << 22) + (uint32_t)((osc_sine((uint32_t)y << 23) >> 5) * (v[0] / 8)) * 22000u) >> 5;
    case FP_STRING:
        m = clamp(v[0], 60, 964);
        return (300 + v[1] * 5 / 8) * (q < m ? q * 1024 / m : (1024 - q) * 1024 / (1024 - m)) / 1024;
    case FP_EQ:                                      /* three bands, a middle at 512 */
        y = (v[0] - 512) * (q < 200 ? 200 : q < 440 ? 440 - q : 0) / 120;
        y += (v[1] - 512) * (q > 280 && q < 744 ? (q < 512 ? q - 280 : 744 - q) : 0) / 120;
        y += (v[2] - 512) * (q > 824 ? 200 : q > 584 ? q - 584 : 0) / 120;
        return y;
    }
    return 0;
}

/* x, y, w, h: the picture's place; v: its values; c: its colour (white while one of its knobs turns) */
UI_SMALL static void face_pic(uint32_t pic, int32_t x, int32_t y, int32_t w, int32_t h, const int32_t *v, uint16_t c)
{
    static const uint8_t LIPS[5][2] = {{37, 31}, {42, 17}, {47, 8}, {24, 26}, {15, 13}};   /* A E I O U: half width, height */
    int32_t i, j, cx = x + w / 2, cy = y + h / 2, a, b, px = 0, py = 0;
    uint16_t dim = TE_DIM[0], mid = TE_MID[0];
    cv_rr(x, y, w, h, C_LINE);
    cv_rr(x + 1, y + 1, w - 2, h - 2, C_BLACK);
    switch (pic) {
    case FP_JOY:                                     /* the stick in its well, the four waves around */
        for (i = 0; i < 4; i++) {
            char s[2] = {(char)('A' + i), 0};
            cv_text(i & 1 ? x + w - 14 : x + 6, i & 2 ? y + h - 18 : y + 2, &FONT_S, s, C_GRAY);
        }
        cv_disc(cx, cy, 44, C_LINE);
        cv_disc(cx, cy, 42, TE_G1);
        a = cx + (v[0] - 512) * 26 / 512;
        b = cy + (v[1] - 512) * 26 / 512;
        for (i = -3; i <= 3; i++)
            cv_line(cx + i, cy, a + i, b, mid);
        cv_disc(a, b, 13, C_BLACK);
        cv_disc(a, b, 11, c);
        cv_disc(a - 3, b - 3, 3, C_WHITE);
        return;
    case FP_ORBIT:                                   /* the land's lines, the orbit over it */
        for (j = 0; j < 2; j++)
            for (i = 0; i < 4; i++) {
                int32_t r = 8 + i * 10;
                for (a = 0; a <= 32; a++) {
                    uint32_t p = (uint32_t)a << 27;
                    int32_t e = r + (r * (osc_sine(p * 3u + (uint32_t)j * 0x50000000u) >> 8) >> 10);
                    int32_t x1 = x + (j ? 84 : 36) + (e * 5 / 4 * (osc_sine(p) >> 5) >> 10), y1 = y + (j ? 34 : 60) + (e * (osc_sine(p + 0x40000000u) >> 5) >> 10);
                    if (a && x1 > x && x1 < x + w && px > x && px < x + w && y1 > y && y1 < y + h - 1 && py > y && py < y + h - 1)
                        cv_line(px, py, x1, y1, dim);
                    px = x1, py = y1;
                }
            }
        a = x + 10 + v[0] * (w - 20) / 1024;
        b = y + h - 10 - v[1] * (h - 20) / 1024;
        cv_line(x + 1, b, x + w - 2, b, mid);
        cv_line(a, y + 1, a, y + h - 2, mid);
        cv_disc(a, b, 6, C_BLACK);
        cv_disc(a, b, 4, c);
        return;
    case FP_MOUTH:
        i = v[0] * 4 / 1024;
        i = i > 3 ? 3 : i;
        j = v[0] * 4 - i * 1024;
        a = LIPS[i][0] + (LIPS[i + 1][0] - LIPS[i][0]) * j / 1024;
        b = LIPS[i][1] + (LIPS[i + 1][1] - LIPS[i][1]) * j / 1024;
        for (i = -a - 7; i <= a + 7; i++) {          /* the lips, the mouth open in them */
            int32_t o = a + 7, l = (b + 9) * (o * o - i * i) / (o * o), n = i > -a && i < a ? b * (a * a - i * i) / (a * a) : 0;
            cv_rect(cx + i, cy - l, 1, 2 * l + 1, c);
            if (n > 0)
                cv_rect(cx + i, cy - n, 1, 2 * n + 1, C_BLACK);
            if (n > 9)
                cv_rect(cx + i, cy - n, 1, n / 3, C_WHITE);   /* teeth */
        }
        return;
    case FP_CHIP:                                    /* a handheld's screen: a pulse in big pixels, DUTY; CRUSH: bigger */
        b = 3 + v[1] / 256;
        for (i = 0; i < w - 12; i += b) {
            int32_t p = (i * 1024 * 2 / (w - 12)) & 1023, up = p < 60 + v[0] * 7 / 8;
            cv_rect(x + 6 + i, up ? y + 22 : y + h - 26, b - 1, b - 1, c);
            if (i && up != px)
                for (j = y + 22; j < y + h - 26; j += b)
                    cv_rect(x + 6 + i, j, b - 1, b - 1, c);
            px = up;
        }
        return;
    case FP_CLOUD:                                   /* the grains: POS, SIZE, DENS */
        a = x + 12 + v[0] * (w - 24) / 1024;
        cv_rect(a, y + 1, 1, h - 2, mid);
        for (i = 0; i < 5 + v[2] * 50 / 1024; i++) {
            int32_t r = 1 + v[1] * 6 / 1024 * (512 + (int32_t)face_hash((uint32_t)i + 77u) / 2) / 1024;
            int32_t gx = a + ((int32_t)face_hash((uint32_t)i) - 512) * 40 / 512, gy = y + 9 + (int32_t)face_hash((uint32_t)i + 300u) * (h - 18) / 1024;
            if (gx > x + r + 1 && gx < x + w - r - 2)
                cv_disc(gx, gy, r, i % 3 ? mid : c);
        }
        return;
    case FP_TAPE:                                    /* a tape echo: two reels, the repeats on the tape: FDBK COLOR MIX */
        for (i = 0; i < 2; i++) {
            a = i ? x + w - 24 : x + 24;
            cv_disc(a, cy, 19, mid);
            cv_disc(a, cy, 17, TE_G1);
            for (j = 0; j < 3; j++) {
                face_at(j * 455, 15, &px, &py);
                cv_fat(a, cy, a + px, cy + py, mid);
            }
            cv_disc(a, cy, 4, mid);
        }
        cv_rect(x + 24, cy - 21, w - 48, 2, mid);
        cv_rect(x + 24, cy + 20, w - 48, 2, mid);
        for (i = 0, a = 1024; i < 8; i++) {
            j = 1 + 28 * a / 1024;
            if (i)
                j = 1 + (j - 1) * (256 + v[2] * 3 / 4) / 1024;
            cv_rect(x + 52 + i * 10, cy - j / 2, 5, j, i ? v[1] > i * 120 ? c : mid : C_WHITE);
            a = a * v[0] / 1024;
        }
        return;
    case FP_DECAY:                                   /* a room's answer: SIZE DAMP PRE */
        b = 10 + v[2] * 40 / 1024;
        cv_rect(x + 6, y + 8, 3, h - 14, C_WHITE);
        for (i = b, a = 1024; i < w - 14; i += 4) {
            j = (h - 20) * a / 1024 * (614 + (int32_t)face_hash((uint32_t)i) * 2 / 5) / 1024;
            cv_rect(x + 6 + i, y + h - 6 - j, 2, j, (i - b) * 1024 / w > 1024 - v[1] ? dim : c);
            a = a * (900 + v[0] * 110 / 1024) / 1024;
        }
        return;
    case FP_CHOR:                                    /* one sound, twice, never quite together */
        for (j = 0; j < 2; j++)
            for (i = 0; i < w - 8; i++) {
                uint32_t p = (uint32_t)i * 0x02200000u * (uint32_t)(1 + v[0] / 256);
                int32_t yy = cy + (j ? 1 : -1) * (5 + v[1] * 14 / 1024) + (osc_sine(p + (j ? 0x80000000u : 0u)) * (3 + v[1] * 14 / 1024) >> 15);
                if (i)
                    cv_fat(px, py, x + 4 + i, yy, j ? mid : c);
                px = x + 4 + i, py = yy;
            }
        return;
    case FP_VU:                                      /* a needle */
        for (i = 0; i <= 8; i++) {
            face_at(360 + i * 38, 32, &a, &b);
            face_at(360 + i * 38, i & 3 ? 35 : 38, &px, &py);
            cv_line(cx + a, y + 60 + b, cx + px, y + 60 + py, i > 5 ? c : C_GRAY);
        }
        face_at(360 + v[0] * 304 / 1024, 33, &a, &b);
        cv_fat(cx, y + 60, cx + a, y + 60 + b, c);
        cv_disc(cx, y + 62, 6, mid);
        cv_text(cx - text_w(&FONT_S, "COMP") / 2, y + h - 20, &FONT_S, "COMP", C_DIM);
        return;
    }
    if (pic != FP_FILT)                              /* the curves */
        cv_rect(x + 1, cy, w - 2, 1, dim);
    a = pic == FP_STRING ? h * 3 / 4 - 4 : h / 2 - 6;
    b = pic == FP_STRING ? y + h - 8 : cy;
    for (i = 0; i < w - 4; i++) {
        int32_t yy = clamp(b - face_curve(pic, i * 1024 / (w - 5), v) * a / 1024, y + 2, y + h - 4);
        if (pic == FP_FILT)
            cv_rect(x + 2 + i, yy, 1, y + h - 2 - yy, dim);
        if (i)
            cv_fat(px, py, x + 2 + i, yy, c);
        px = x + 2 + i, py = yy;
    }
    if (pic == FP_STRING)                            /* where it is struck */
        cv_disc(x + 2 + clamp(v[0], 60, 964) * (w - 5) / 1024, y + h - 8 - (300 + v[1] * 5 / 8) * a / 1024, 4, C_WHITE);
}

/* the picture that starts at column c (0: none; a list or an empty column in it: none) */
UI_SMALL static uint32_t face_pick(const page_t *pg, uint32_t c, uint32_t *pic, int32_t *v)
{
    uint32_t g = pg->scope == SC_GLOBAL, i, k, cnt = g ? sizeof FACE_G / sizeof FACE_G[0] : sizeof FACE / sizeof FACE[0];
    const char *eng = pg->scope == SC_ENGINE ? ENGINES[TSEL->eng_req % NENGINES]->name : "";
    int16_t *vp;
    const param_desc_t *d = page_desc(pg, c, &vp);
    if (!d || !vp || !d->label || pg->fam == FAM_GLO || (!g && pg->scope != SC_ENGINE && pg->fam != FAM_FX))
        return 0;
    for (i = 0; i < cnt; i++) {
        const char *l = g ? FACE_G[i].label : FACE[i].label, *e = g ? 0 : FACE[i].eng;
        uint32_t n = g ? FACE_G[i].n : FACE[i].n;
        if (!str_eq(d->label, l) || (e ? !str_eq(e, eng) : !g && face_fader(eng)) || c + n > 4u)
            continue;
        for (k = 0; k < n; k++) {
            d = page_desc(pg, c + k, &vp);
            if (!d || !vp || !d->label || d->label[0] == '-' || d->max <= d->min || (d->fmt == F_ENUM && d->names))
                return 0;
            v[k] = (*vp - d->min) * 1024 / (d->max - d->min);
        }
        if (!g && !e && !str_eq(d->label, "RES"))
            return 0;
        *pic = g ? FACE_G[i].pic : FACE[i].pic;
        return n;
    }
    return 0;
}

/* the standard picture: under each knob its choices (the one set lit), a knob or a fader; some together
 * are a picture (FACE); a page whose type ALGORITHM turns has
 * it as the first line. cv_oy G_OY: 100 rows */
UI_SMALL static void graph_std(const page_t *pg)
{
    int16_t *vp;
    uint32_t c, id = 0, i;
    const param_desc_t *d = page_alg(pg, &vp, &id);
    int32_t y0 = 2, fv[4];
    uint32_t knob = pg->fam == FAM_FX || (pg->scope == SC_ENGINE && !face_fader(ENGINES[TSEL->eng_req % NENGINES]->name)), n, pic = 0;
    for (c = 0; d && c < 4u; c++)
        if (page_id(pg, c) == id)
            d = 0;                                      /* (on a knob already: its list shows it) */
    if (d) {
        char v[12];
        const char *u;
        int32_t x = cv_text(4, 2, &FONT_S, "ALGORITHM", C_DIM);
        param_format(d, *vp, v, &u);
        cv_text(x + 8, 2, &FONT_S, d->fmt == F_ENUM && d->names ? desc_name(d, *vp) : v, ui.alg_t ? C_WHITE : C_HI);
        y0 = 22;
    }
    for (c = 0; c < 4u; c++) {
        int32_t x = 2 + (int32_t)c * 60, hot = c == ui.hot_col && ui.hot_t != 0;
        uint16_t col = hot ? C_WHITE : TE_COL[c];
        n = face_pick(pg, c, &pic, fv);
        if (n) {
            face_pic(pic, x, y0, (int32_t)n * 60 - 4, 98 - y0, fv, ui.hot_t && ui.hot_col >= c && ui.hot_col < c + n ? C_WHITE : TE_COL[c]);
            c += n - 1u;
            continue;
        }
        d = page_desc(pg, c, &vp);
        if (!d || !vp || !d->label || d->label[0] == '-' || d->max <= d->min)
            continue;
        if (d->names == N_GO) {                         /* an action: a turn to the right does it */
            cv_text(x + 2, y0 + 20, &FONT_S, "TURN", col);
            for (i = 0; i < 7u; i++)
                cv_rect(x + 40 + (int32_t)i, y0 + 21 + (int32_t)i, 1, 14 - 2 * (int32_t)i, col);
        } else if (d->fmt == F_ENUM && d->names) {      /* a list, scrolled to the one set */
            int32_t rows = (100 - y0) / 16, cnt = d->max - d->min + 1, cur = *vp - d->min;
            int32_t first = clamp(cur - rows / 2, 0, cnt > rows ? cnt - rows : 0);
            for (i = 0; (int32_t)i < rows && first + (int32_t)i < cnt; i++) {
                int32_t y = y0 + (int32_t)i * 16, s = first + (int32_t)i == cur;
                char v[12];
                fit(v, d->names[first + (int32_t)i], &FONT_S, 54);
                if (s)
                    cv_rr(x, y, 56, 16, col);
                cv_text(x + 2, y, &FONT_S, v, s ? C_BLACK : C_DIM);
            }
        } else if (knob) {
            int32_t r = d->max - d->min;
            face_knob(x + 28, y0 + (98 - y0) / 2, (*vp - d->min) * 1024 / r, d->min < 0 && d->max > 0 ? -d->min * 1024 / r : 0, col);
        } else {                                        /* a fader; the values with a middle from there */
            int32_t h = 96 - y0, v = (*vp - d->min) * h / (d->max - d->min), z = d->min < 0 && d->max > 0 ? -d->min * h / (d->max - d->min) : 0;
            int32_t lo = v < z ? v : z, hi = v < z ? z : v;
            cv_rect(x + 27, y0, 2, h, C_LINE);
            for (i = 0; i <= 10u; i++) {                /* (its scale) */
                cv_rect(x + 9, y0 + (int32_t)i * (h - 1) / 10, 4, 1, C_DIM);
                cv_rect(x + 43, y0 + (int32_t)i * (h - 1) / 10, 4, 1, C_DIM);
            }
            cv_rect(x + 26, y0 + h - hi, 4, hi - lo, TE_MID[c]);
            if (z)
                cv_rect(x + 20, y0 + h - z, 16, 1, C_DIM);
            cv_rr(x + 17, y0 + h - v - 2, 22, 5, col);
        }
    }
}

/* the keybed: 16 white keys 15 apart, 11 black, h high from y; root: that note where you are, scale: a mask of the notes in
 * it (0 = C), the rest dark */
static const uint8_t KB_BLACK_AT[11] = {1, 2, 3, 5, 6, 8, 9, 10, 12, 13, 15};   /* left of white key .. */
static const uint8_t KM_BLACK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
UI_SMALL static void graph_keys(int32_t y, int32_t h)
{
    uint32_t i, k, root = (uint32_t)TSEL->p[P_ROOT] % 12u, mask = SCALE_MASK[clamp(TSEL->p[P_SCALE], 0, NSCALES - 1)];
    for (i = 0; i < 27u; i++) {
        uint32_t wk = i < 16u, pc, in, held;
        int32_t x = wk ? (int32_t)i * 15 : KB_BLACK_AT[i - 16u] * 15 - 6;
        uint16_t c;
        k = wk ? key_of_white(i) : KM_BLACK[i - 16u];
        pc = (53u + k) % 12u;
        in = (mask >> ((pc + 12u - root) % 12u)) & 1u;
        held = (fm1_in.notes >> k) & 1u;
        c = held ? C_WHITE : pc == root ? C_WHERE : in ? TE_COL[0] : wk ? TE_G2 : TE_G1;
        if (!wk)
            cv_rect(x - 1, y, 13, h * 3 / 5 + 2, C_BLACK);
        cv_key(x, y, wk ? 14 : 11, wk ? h : h * 3 / 5, c);
        if (wk && in)
            cv_text(x + 3, y + h - 17, &FONT_S, N_NOTE[pc], C_BLACK);
    }
}

/* the organ's drawbars as it plays them (eng_drawbar.c): the ones SUB, BODY and TOP move; those of the knob turned white */
UI_SMALL static void graph_organ(void)
{
    static const char *const FT[9] = {"16", "5+", "8", "4", "2+", "2", "1+", "1+", "1"};   /* feet, + a third or more */
    int32_t i, j, turned = ui.hot_t ? (int32_t)ui.hot_col : -1;
    for (i = 0; i < 9; i++) {
        int32_t v = drw_level(TSEL->p, (uint32_t)i), x = 5 + i * 26, y = 6 + v * 7, g = i < 2 ? 1 : i < 4 ? 2 : 3;
        uint16_t c = turned == g || turned == 0 ? C_WHITE : TE_COL[0];
        if (ui.home) {                                 /* HOME's group: its four bright, the one turned white */
            int32_t k = i + 1 - home_bars();
            c = k < 0 || k > 3 ? TE_MID[0] : k == turned ? C_WHITE : TE_COL[0];
        }
        char b[2] = {(char)('0' + v), 0};
        cv_rect(x + 5, 6, 10, y - 6, TE_DIM[0]);
        for (j = 1; j < v; j++)
            cv_rect(x + 5, 6 + j * 7, 10, 1, C_BLACK);
        cv_rect(x, 4, 20, 2, TE_MID[0]);
        cv_rr(x, y, 20, 20, c);
        cv_text(x + 6, y + 2, &FONT_S, b, C_BLACK);
        cv_text(x + 10 - text_w(&FONT_S, FT[i]) / 2, 84, &FONT_S, FT[i], C_DIM);
    }
}

/* HOME's picture: the sound's name large, its kind and place, the scope as the sea. cv_oy 0 */
UI_SMALL static void graph_sea(void)
{
    static int16_t snap[SCOPE_N];
    char name[24], b[24];
    uint32_t total = 0, cur = preset_pos(&total), i, trig;
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    const felucca_font_t *f = &FONT_L;
    int32_t x, py = 0, peak = 1500, y;
    name[0] = 0;
    if (user_of(TSEL) < UP_SLOTS)
        up_name(user_of(TSEL), name);
    else if (e->npresets)
        str_cpy(name, preset_name(TSEL->eng_req, TSEL->preset), sizeof name);
    if (text_w(f, name) > 236)
        f = &FONT_S;
    cv_text(4, f == &FONT_L ? -2 : 8, f, name, C_WHITE);
    x = cv_text(4, 32, &FONT_S, preset_kind(cur), C_HI);
    fmt_int(b, (int32_t)cur + 1);
    str_cpy(b + str_len(b), "/", 4);
    fmt_int(b + str_len(b), (int32_t)total);
    x = cv_text(x + 8, 32, &FONT_S, b, C_DIM);
    if (hist_cmp_on)                                    /* (0.7) COMPARE: the sound as loaded; else edited since */
        cv_text(x + 8, 32, &FONT_S, "ORIG", C_WHERE);
    else if (hist_edited)
        cv_text(x + 8, 32, &FONT_S, "EDITED", C_WHERE);
    scope_snap(snap, 0);
    for (i = 0; i < SCOPE_N; i++) {
        int32_t a = snap[i] < 0 ? -snap[i] : snap[i];
        peak = a > peak ? a : peak;
    }
    trig = scope_trig(snap);
#define SEA_Y(q) (90 - snap[trig + (uint32_t)(q)] * 30 / peak)
    for (x = 0; x < 240; x++) {                         /* the water */
        y = SEA_Y(x);
        cv_rect(x, y, 1, 124 - y, C_DEEP);
    }
    for (x = 0; x < 240; x++) {
        y = SEA_Y(x);
        if (x) {
            cv_line(x - 1, py, x, y, C_SEA);
            cv_line(x - 1, py + 1, x, y + 1, C_SEA);
        }
        py = y;
    }
#undef SEA_Y
}

/* CHORD: BUILD (seq.c chord_build_notes): the left hand's seven keys and what they are, the chord held now or last */
static uint8_t bc_root = 0xFF, bc_mods;
UI_SMALL static uint32_t build_sig(void)
{
    uint32_t k, m = chord_mods();
    for (k = 7; k < 27u; k++)
        if (kb_kind[k] == KS_NOTE) {
            bc_root = kb_root[k] % 12u;
            bc_mods = (uint8_t)m;
        }
    return 1u + m + bc_root * 256u + bc_mods * 65536u;
}
UI_SMALL static void graph_build(void)
{
    static const char *const W[4] = {"MAJ", "MIN", "SUS", "DIM"}, *const B[3] = {"7", "M7", "9"};
    uint32_t i, m = chord_mods();
    int32_t x;
    if (bc_root > 11u) {
        cv_text(4, 4, &FONT_S, "LEFT HAND: THE KIND", C_HI);
    } else {
        uint32_t c = bc_mods, s = c & (CB_7 | CB_M7);
        x = cv_text(4, -4, &FONT_L, N_NOTE[bc_root], C_WHITE) + 8;
        if (c & (CB_DIM | CB_SUS | CB_MIN))
            x = cv_text(x, -4, &FONT_L, c & CB_SUS ? "SUS" : c & CB_DIM ? "DIM" : "MIN", C_HI) + 8;
        if (s)
            x = cv_text(x, -4, &FONT_L, s == CB_7 ? "7" : s == CB_M7 ? "M7" : "6", C_HI) + 8;
        if (c & CB_9)
            cv_text(x, -4, &FONT_L, "9", C_HI);
    }
    for (i = 0; i < 4u; i++) {
        int on = (int)(m >> (2u * i)) & 1;
        cv_key(4 + (int32_t)i * 36, 26, 34, 70, on ? C_WHERE : TE_COL[0]);
        cv_text(9 + (int32_t)i * 36, 77, &FONT_S, W[i], C_BLACK);
    }
    for (i = 0; i < 3u; i++) {
        int on = (int)(m >> (2u * i + 1u)) & 1;
        x = 27 + (int32_t)i * 36;
        cv_rect(x - 1, 26, 26, 42, C_BLACK);
        cv_key(x, 26, 24, 40, on ? C_WHERE : TE_G1);
        cv_text(x + (B[i][1] ? 4 : 8), 42, &FONT_S, B[i], on ? C_BLACK : C_HI);
    }
    cv_text(156, 30, &FONT_S, "HOLD, THEN", C_GRAY);
    cv_text(156, 48, &FONT_S, "A ROOT ON", C_GRAY);
    cv_text(156, 66, &FONT_S, "THE REST", C_GRAY);
}

/* the loop (looper.c): what it does now, a lane a layer, where it plays. cv_oy 0 */
UI_SMALL static uint32_t loop_state(void)               /* 0 none 1 armed 2 the first take 3 layering 4 playing 5 stopped */
{
    return ft_on || lp_first ? 2u : rec_wait ? 1u : lp_empty() ? 0u : !song.playing ? 5u : song.rec ? 3u : 4u;
}
UI_SMALL static uint32_t loop_sig(void)
{
    uint32_t st = loop_state(), x = st == 2u ? ft_on ? ft_t * CTL / (FS / 4u) : lp_clock() / (LP_TPB / 4u) : st >= 3u && lp_len ? lp_pos() * 236u / lp_len : 0u;
    return st + x * 8u + lp_n * 65537u + lp_top * 7919u + lp_cnt * 104729u + (st == 1u ? (fm1_ms / 250u & 1u) * 31u : 0u) +
           (uint32_t)song.g[G_BPM] * 3571u + (ui.hot_t ? 1000003u * (1u + ui.hot_col) + (uint32_t)lp_level * 257u + (uint32_t)lp_quant * 17u : 0u);
}
UI_SMALL static void graph_loop(void)
{
    static const char *const ST[6] = {"EMPTY", "READY", "TAKE", "LAYER", "PLAYS", "STOPPED"};
    static const char *const HOW[2][3] = {{"PRESS REC AND PLAY.", "REC AGAIN, ON THE ONE:", "IT LOOPS, IN YOUR TEMPO."},
                                          {"PLAY: THE FIRST NOTE", "STARTS IT. REC ON THE ONE", "CLOSES IT."}};
    uint32_t st = loop_state(), n = lp_n, i, l;
    int32_t h, px;
    char b[16];
    if (ui.hot_t)
        readout();
    else
        cv_text(4, -4, &FONT_L, ST[st], st == 1u ? ((fm1_ms / 250u) & 1u ? TE_RED : C_GRAY) : st == 2u || st == 3u ? TE_RED : C_WHITE);
    if (!ui.hot_t && st >= 2u) {                        /* how long, how many */
        uint32_t bars = lp_len / LP_BAR, bpm = 0;
        if (st == 2u)
            bars = ft_on ? ft_fit(ft_t, &bpm) : (lp_clock() - lp_a0) / LP_BAR + 1u;
        if (bars) {
            fmt_int(b, (int32_t)bars);
            str_cpy(b + str_len(b), bars == 1u ? " BAR" : " BARS", 6);
            if (bpm) {
                str_cpy(b + str_len(b), " ", 2);
                fmt_int(b + str_len(b), (int32_t)bpm);
            }
            text_r(236, -2, b, C_HI);
        }
        if (st > 2u) {
            fmt_int(b, (int32_t)n);
            str_cpy(b + str_len(b), n == 1u ? " LAYER" : " LAYERS", 8);
            text_r(236, 12, b, C_GRAY);
        }
    }
    if (st < 2u && !(st == 1u && n)) {
        for (i = 0; i < 3u; i++)
            cv_text(4, 44 + (int32_t)i * 18, &FONT_S, HOW[st][i], i ? C_GRAY : C_HI);
        return;
    }
    if (st == 2u) {                                     /* the first take: a light a beat, no end known yet */
        uint32_t secs = ft_on ? ft_t * CTL / FS : 0u;
        cv_rr(0, 34, 240, 60, C_DEEP);
        for (i = 0; i < lp_cnt; i++) {                  /* the notes so far, over the time so far */
            uint32_t T = ft_on ? ft_t : lp_clock() - lp_a0;
            cv_rect(3 + (int32_t)((uint32_t)lp_ev[i].t * 230u / (T ? T : 1u)) % 232, 90 - (lp_ev[i].note % 26) * 2, 3, 3, TE_RED);
        }
        if (ft_on) {
            fmt_int(b, (int32_t)secs);
            str_cpy(b + str_len(b), " S", 3);
            text_r(236, 12, b, C_GRAY);
        }
        cv_text(4, 104, &FONT_S, "REC ON THE ONE CLOSES IT", C_HI);
        return;
    }
    h = n > 4u ? 88 / (int32_t)n : 22;
    px = lp_len ? 2 + (int32_t)(lp_pos() * 236u / lp_len) : 2;
    for (l = 0; l < n; l++) {
        int32_t y = 34 + (int32_t)l * h, lo = 127, hi = 0;
        uint16_t c = st == 3u && lp_dub && l + 1u == n ? TE_RED : l + 1u == n ? TE_COL[0] : TE_MID[0];
        cv_rr(0, y, 240, h - (h > 6 ? 2 : 1), C_DEEP);
        for (i = 0; i < lp_cnt; i++)
            if (lp_ev[i].lay == l) {
                lo = lp_ev[i].note < lo ? lp_ev[i].note : lo;
                hi = lp_ev[i].note > hi ? lp_ev[i].note : hi;
            }
        for (i = 0; i < lp_cnt; i++)
            if (lp_ev[i].lay == l) {
                int32_t x = 2 + (int32_t)(lp_ev[i].t * 236u / lp_len), w = lp_ev[i].d == LP_OPEN ? 3 : (int32_t)(lp_ev[i].d * 236u / lp_len);
                int32_t room = h > 9 ? h - 8 : 0, yy = y + 2 + (hi > lo ? (hi - lp_ev[i].note) * room / (hi - lo) : room / 2);
                w = w < 2 ? 2 : w;
                if (x + w > 238) {                      /* (over the end: on from the top) */
                    cv_rect(2, yy, x + w - 238, h > 6 ? 3 : 2, c);
                    w = 238 - x;
                }
                cv_rect(x, yy, w, h > 6 ? 3 : 2, c);
            }
    }
    if (st != 5u)
        cv_rect(px, 32, 2, 90, C_WHITE);
}
