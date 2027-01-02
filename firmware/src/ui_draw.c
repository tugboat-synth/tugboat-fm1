/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca UI drawing: status bar (top), columns + gauges, graphs, focus readout,
 * footer (steps + engine / preset / page). */
#ifndef UI_SMALL
#define UI_SMALL                                   /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
static void draw_menu(void);
static uint32_t str_hash(uint32_t h, const char *s);

/* --------------------------------------------------------- drawing --- */
UI_SMALL static int is_eng_name(const char *s)                 /* one of the ENGINES[]->name strings */
{
    uint32_t e;
    for (e = 0; e < NENGINES; e++)
        if (s == ENGINES[e]->name)
            return 1;
    return 0;
}

/* at most 5 characters, and no wider than maxw */
UI_SMALL static void fit(char *d, const char *src, const felucca_font_t *f, int32_t maxw)
{
    str_cpy(d, src, is_eng_name(src) ? 8 : TUGBOAT_SYNTH && maxw >= 56 ? 8 : TUGBOAT_SYNTH && maxw >= 54 ? 7 : 6);   /* engine names are kept whole */
    while (d[0] && text_w(f, d) > maxw)
        d[str_len(d) - 1u] = 0;
}

UI_SMALL static int32_t batt_level(void)                         /* ADC ch3 thresholds */
{
    return song.batt_raw >= 591 ? 3 : song.batt_raw >= 561 ? 2 : song.batt_raw >= 531 ? 1 : 0;
}
/* charging (a USB host powers us; there is no charger status line): bars fill 1, 2, 3
 * every 0.6 s, so the header is redrawn twice a second at most; else the level */
UI_SMALL static int32_t batt_shown(void)
{
    if (usb.config && !usb.suspended)
        return 1 + (int32_t)((fm1_ms / 600u) % 3u);
    return batt_level();
}

/* top bar: transport, BPM, octave | USB, battery, CPU; messages replace it */
UI_SMALL static void draw_head(void)
{
    char b[16];
    uint32_t i;
    int32_t x;
    uint32_t rec = (song.rec >> song.sel) & 1u ? 2u : song.rec != 0u;   /* 2 the selected track armed, 1 another */
    uint32_t sig = (uint32_t)song.playing * 3u + rec * 5u + (uint32_t)(song.octave + 8) * 11u + song.sel * 13131u +
                   (uint32_t)TSEL->p[P_AMODE] * 7u + (uint32_t)TSEL->p[P_AHOLD] * 17u +
                   (ui.msg_t ? str_hash(7u, ui.msg) : 0u) + (uint32_t)song.g[G_BPM] * 101u + (ui.bpm_t != 0) * 31u +
                   (uint32_t)batt_shown() * 7777u + (usb.config && !usb.suspended) * 99991u;
    if (!ui.force && sig == ui.head_sig)
        return;
    ui.head_sig = sig;
    cv_begin(240, H_HEAD, C_BLACK);
    if (ui.msg_t) {
        cv_text(4, 1, &FONT_S, ui.msg, C_HI);
        cv_blit(0, Y_HEAD);
        return;
    }
    if (song.playing) {                               /* > play, square stop */
        for (i = 0; i < 5u; i++)
            cv_rect(4 + (int32_t)i * 2, 4 + (int32_t)i, 2, 10 - 2 * (int32_t)i, C_WHITE);
    } else {
        cv_rect(4, 5, 8, 8, C_HI);
    }
    if (rec)                                          /* recording armed: white = this track, gray = another */
        te_disc(21, 9, 4, rec == 2u ? TE_RED : C_GRAY);
    fmt_int(b, song.g[G_BPM]);
    x = 32;
    if (FELUCCA_ICONS) {                              /* metronome, then the BPM */
        cv_icon(x, 2, ICON_TEMPO, C_GRAY);
        x += 14;
    }
    x = cv_text(x, 1, &FONT_S, b, ui.bpm_t ? C_WHITE : C_HI);   /* white while SELECT turns it */
    if (song.octave) {
        str_cpy(b, song.octave > 0 ? "+" : "", 4);
        fmt_int(b + str_len(b), song.octave);
        cv_text(x + 12, 1, &FONT_S, "OCT", C_GRAY);
        cv_text(x + 40, 1, &FONT_S, b, C_HI);
    }
    if (TUGBOAT_SYNTH) {                              /* Tugboat: no tracks; the arpeggiator when it runs */
        if (TSEL->p[P_AMODE])
            cv_text(150, 1, &FONT_S, TSEL->p[P_AHOLD] ? "ARP H" : "ARP", C_HI);
        else if (TSEL->p[P_AHOLD])                    /* (0.7) KBD HOLD: the notes held */
            cv_text(150, 1, &FONT_S, "HOLD", C_HI);
    } else if (FELUCCA_ICONS) {                       /* the selected track: tape + number */
        cv_icon(156, 2, ICON_TAPE, C_GRAY);
        b[0] = (char)('1' + song.sel);
        b[1] = 0;
        cv_rect(168, 2, 12, 16, TE_COL[song.sel & 3u]);
        cv_text(170, 1, &FONT_S, b, C_BLACK);
    } else {
        b[0] = 'T';
        b[1] = (char)('1' + song.sel);
        b[2] = 0;
        cv_text(158, 1, &FONT_S, b, C_HI);
    }
    {   /* battery, 3 bars; USB when a host is there */
        int32_t lvl = batt_shown(), k;
        int32_t bx = 236 - 19;                          /* right edge (the CPU figure is in the console) */
        cv_rect(bx, 4, 17, 1, C_GRAY);
        cv_rect(bx, 12, 17, 1, C_GRAY);
        cv_rect(bx, 4, 1, 9, C_GRAY);
        cv_rect(bx + 16, 4, 1, 9, C_GRAY);
        cv_rect(bx + 17, 6, 2, 5, C_GRAY);
        for (k = 0; k < lvl; k++)
            cv_rect(bx + 2 + k * 5, 6, 3, 5, lvl == 1 && batt_level() <= 1 ? C_WHITE : C_HI);
        if (usb.config && !usb.suspended)
            cv_text(bx - 28, 1, &FONT_S, "USB", C_DIM);
    }
    cv_blit(0, Y_HEAD);
}
UI_SMALL static void scr_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    scr_drawn(x, y, w, h);
    lcd_fill(x, y, w, h, c);
}
/* the end of a frame: what was to be cleared and nothing was drawn on turns black (gfx.c scr_clear), band by band */
UI_SMALL static void scr_end(void)
{
    uint32_t y0 = 0, y1, i, k;
    for (; scr_nc && y0 < 240u; y0 = y1) {
        for (y1 = 240u, i = 0; i < scr_nc + scr_nd; i++) {   /* a band: down to the next edge */
            const scr_rect_t *q = i < scr_nc ? &scr_c[i] : &scr_d[i - scr_nc];
            uint32_t a = q->y, b = a + q->h;
            y1 = a > y0 && a < y1 ? a : b > y0 && b < y1 ? b : y1;
        }
        for (k = 0; k < scr_nc; k++) {
            uint32_t x = scr_c[k].x, end = x + scr_c[k].w;
            if (scr_c[k].y > y0 || (uint32_t)scr_c[k].y + scr_c[k].h <= y0)
                continue;
            while (x < end) {
                uint32_t to = end, at = x;
                for (i = 0; i < scr_nd; i++) {
                    const scr_rect_t *q = &scr_d[i];
                    if (q->y > y0 || (uint32_t)q->y + q->h <= y0 || (uint32_t)q->x + q->w <= x)
                        continue;
                    if (q->x <= x)
                        x = (uint32_t)q->x + q->w, i = ~0u, to = end;   /* (drawn: on behind it) */
                    else if (q->x < to)
                        to = q->x;
                }
                if (x > at && x >= end)
                    break;
                lcd_fill(x, y0, to - x, y1 - y0, C_BLACK);
                x = to;
            }
        }
    }
    scr_nc = scr_nd = 0;
}
/* full redraw: the strips (head, columns, graph, foot) cover the rest, so only
 * the space between them is cleared, then the rules are drawn */
UI_SMALL static void sep_draw(void)                       /* the lines between the columns */
{
    uint32_t i;
    for (i = 1; i < 4u; i++)
        scr_fill(i * 60u - 1u, Y_LABEL + 2, 1, Y_SEP_END - Y_LABEL - 2, C_LINE);
}
UI_SMALL static void draw_frame(void)
{
    uint32_t i;
    scr_clear(0, H_HEAD, 240, Y_LABEL - H_HEAD);
    scr_clear(0, Y_SEP_END, 240, Y_GRAPH - Y_SEP_END);
    if (!TUGBOAT_SYNTH)
        scr_clear(0, Y_GRAPH + H_GRAPH, 240, Y_FOOT - Y_GRAPH - H_GRAPH);
    scr_clear(0, Y_LABEL, 240, Y_SEP_END - Y_LABEL);    /* (between the columns) */
    scr_fill(0, H_HEAD, 240, 1, C_LINE);
    if (!TUGBOAT_SYNTH)                                 /* (ui_frame.c: the pages' line) */
        scr_fill(0, Y_FOOT - 2, 240, 1, C_LINE);
    if (TUGBOAT_SYNTH) {
        sep_draw();
        return;
    }
    for (i = 1; i < 4u; i++)
        scr_fill(i * 60u - 1u, TUGBOAT_SYNTH ? Y_LABEL + 2 : H_HEAD + 4, 1, Y_SEP_END - (TUGBOAT_SYNTH ? Y_LABEL + 2 : H_HEAD + 4), C_LINE);
}

static void readout(void);                              /* ui_frame.c */
static void graph_std(const page_t *pg);
static void home_title(void);
static int home_panel(void);
static void graph_organ(void);
static void graph_sea(void);
static void graph_keys(int32_t y, int32_t h);
static void text_r(int32_t x, int32_t y, const char *s, uint16_t c);
static void frame_head(const char *a, const char *b);
static void tabs_tick(uint32_t forced);
static void frame_foot(uint32_t n, uint32_t at, const uint16_t *ic, const char *tab, const char *hint);
#if TUGBOAT_SYNTH
/* From one of a button's pages (HOME: groups) to the next the four columns and the picture slide with the lit tab, the old page
 * out as the new one comes in: both are drawn, the old one with the state it had. Pictures that are (nearly) the same stay */
#define SLIDE_MS 200u
static struct {
    uint8_t home, page, hg, on, still, look, full, cols;            /* .. the page shown; sliding; its picture stays; drawing columns */
    uint8_t o_home, o_page, o_hg;                       /* the one going out */
    int8_t dir;
    uint32_t frame, t0, t1;                             /* the last frame that drew a page; since when the columns slide, the picture */
    int32_t x, ox;                                      /* how far (0..240); the page being drawn starts here */
    uint32_t used;                                      /* the packed pictures are good while wt_used is this */
    uint16_t at[4], len, npal;                          /* where in wt_f: the new and the old picture, the new and the old columns (0xFFFF: it did not fit); taken; colours */
} slide;
UI_SMALL static void slide_page(int old)                 /* the old page's state in, or the new one's back */
{
    ui.home = old ? slide.o_home : slide.home, ui.page = old ? slide.o_page : slide.page, hg_n = old ? slide.o_hg : slide.hg;
    slide.ox = slide.dir * (old ? -slide.x : 240 - slide.x);
}
UI_SMALL static void slide_clip(int32_t x, int32_t w)    /* only x .. x + w - 1 of the page being drawn, its left end at 0 */
{
    cv_ox = slide.ox + x;
    cv_x0 = cv_ox < 0 ? 0 : cv_ox, cv_x1 = cv_ox + w > 240 ? 240 : cv_ox + w;
    if (cv_x1 < cv_x0)
        cv_x1 = cv_x0;
}
#endif
/* one column: [icon] LABEL / value unit / gauge, redrawn only when it changed.
 * ratio: 0..1000 for the gauge, -1 = no gauge. icon: ICON_* (icons.c), ICON_AUTO = by label */
#if TUGBOAT_SYNTH
#include "ui_knob.c"                                    /* 26.1: the knobs' pictures */
#define LABEL_X 0
#else
#define LABEL_X (FELUCCA_ICONS ? ICON_CELL + ICON_GAP : 0)
#endif
UI_SMALL static void draw_column(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc,
                        int32_t ratio, uint32_t icon)
{
    char l[8], v[8], u[8], key[36];
    int32_t x, gw = 52, fx;
    if (icon == ICON_AUTO)
        icon = icon_for_label(label);
    fit(l, label, &FONT_S, 54 - LABEL_X);
    fit(v, val, &FONT_S, TUGBOAT_SYNTH || is_eng_name(val) ? 58 : 40);   /* engine names whole */
    fit(u, unit, &FONT_S, 54 - text_w(&FONT_S, v) - 3);
    str_cpy(key, l, 8);                                 /* cache key: texts + colour + gauge */
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), v, 8);
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), u, 8);
    {
        uint32_t n = str_len(key);
        key[n] = (char)('A' + (vc == C_WHITE) + (vc == C_DIM) * 2);
        key[n + 1] = (char)(' ' + (ratio < 0 ? 0 : 1 + ratio / 20));
        key[n + 2] = (char)(icon == ICON_NONE ? '~' : '!' + icon % 90u);   /* same label, other icon */
#if TUGBOAT_SYNTH
        key[n + 3] = (char)('0' + (kp_sig() & 63u));        /* (what its neighbours show: ui_knob.c) */
        key[n + 4] = (char)('0' + (kp_sig() >> 6 & 63u));
        n += 2u;
#endif
        key[n + 3] = 0;
    }
    if (c < 4u) {                                       /* (the big values: their own fit) */
        str_cpy(ui.big_l[c], l, 8);
        fit(ui.big_v[c], val, &FONT_L, 112 - (unit[0] ? 4 : 0));
        str_cpy(ui.big_u[c], unit, 8);
        ui.big_c[c] = vc;
    }
    if (c == ui.hot_col) {
        str_cpy(ui.focus_l, l, 8);
        str_cpy(ui.focus_v, v, 8);
        str_cpy(ui.focus_u, u, 8);
    }
#if TUGBOAT_SYNTH
    if (slide.cols) {
        slide_clip((int32_t)c * 60 + 4, 55);
        if (cv_x1 <= cv_x0)
            return;                                     /* (out of sight) */
    } else
#endif
    {
        if (!ui.force && str_eq(key, ui.col[c]))
            return;
        str_cpy(ui.col[c], key, sizeof ui.col[c]);
        cv_begin(55, Y_SEP_END - Y_LABEL, C_BLACK);     /* x 4..58: the rule at 59 stays */
    }
#if TUGBOAT_SYNTH
    (void)gw, (void)fx;
    cv_text(0, 0, &FONT_S, l, C_GRAY);
    if (l[0])
        knob_pic(Y_PIC - Y_LABEL, icon, l, ratio, vc);
    x = cv_text(0, Y_VALUE - Y_LABEL, &FONT_S, v, vc);
    cv_text(x + 3, Y_VALUE - Y_LABEL, &FONT_S, u, C_DIM);
    if (slide.cols)
        return;
#else
    if (FELUCCA_ICONS && icon != ICON_NONE && l[0])
        cv_icon(0, 1, icon, TE_COL[c & 3u]);            /* icon rows 1..10 = the label's cap height */
    x = l[0] && (!TUGBOAT_SYNTH || icon != ICON_NONE) ? LABEL_X : 0;
    if (x && x + text_w(&FONT_S, l) > 52)               /* (five letters: clear of the rule) */
        x = 12;
    cv_text(x, 0, &FONT_S, l, C_GRAY);
    x = cv_text(0, Y_VALUE - Y_LABEL, &FONT_S, v, vc);
    cv_text(x + 3, Y_VALUE - Y_LABEL, &FONT_S, u, C_DIM);
    if (ratio >= 0) {                                   /* gauge: track, fill, 1 px end line */
        int32_t gy = Y_GAUGE - Y_LABEL;
        fx = ratio * gw / 1000;
        cv_rect(0, gy + 1, gw, 1, C_LINE);
        cv_rect(0, gy, fx, 3, vc == C_DIM ? C_DIM : TE_DIM[c & 3u]);
        cv_rect(fx, gy - 1, 1, 5, vc == C_DIM ? C_HI : vc);
    }
#endif
    cv_blit(c * 60u + 4u, Y_LABEL);
}

/* Matches voice.c: attack is linear, decay and release are exponential
 * (env += (target - env) * k each tick, ~99 % after the set time). Time
 * axis is the parameter value (the times themselves are exponential). */
UI_SMALL static void graph_adsr(const track_t *t, uint16_t c)
{
    const uint8_t *id = ui.home ? PAGES[0].id : cur_page()->id;          /* (26.1: ENV 2 too; HOME: ENV) */
    int32_t a = 4 + t->p[id[0]] * 50 / 127, d = 6 + t->p[id[1]] * 50 / 127, r = 6 + t->p[id[3]] * 60 / 127;
    int32_t top = 8, bot = 90, sus = t->p[id[2]] * 1000 / 127;           /* 0..1000 */
    int32_t x0 = 6, x1 = x0 + a, x3 = 232 - r, i, px, py;             /* (y in 1/256) */
    int32_t e = 32768;                                                  /* exp(-4.6 u), Q15 */
#define EGY(lvl) (bot * 256 - (lvl) * (bot - top) * 256 / 1000)
#if TUGBOAT_SYNTH                                          /* (26.1) filled, the part whose knob turns white */
#define EGL(ax, ay, bx, by, k) do { \
        int32_t q_; \
        for (q_ = (ax); q_ < (bx); q_++) { \
            int32_t yy_ = (ay) + ((by) - (ay)) * (q_ - (ax)) / ((bx) - (ax)); \
            cv_rect(q_, (yy_ >> 8) + 1, 1, bot - (yy_ >> 8) - 1, TE_DIM[0]); \
            cu_to(&cu, q_, yy_, ui.hot_t && ui.hot_col == (k) ? C_WHITE : c); \
        } \
    } while (0)
    cv_curve_t cu = {.fat = 1};
#else
#define EGL(ax, ay, bx, by, k) cv_line(ax, (ay) >> 8, bx, (by) >> 8, c)
#endif
    EGL(x0, bot * 256, x1, top * 256, 0u);                                          /* attack: linear */
    px = x1;
    py = top * 256;
    for (i = 1; i <= d; i++) {                                          /* decay: exponential to SUS */
        int32_t lvl;
        e = (e * (32768 - 150733 / d)) >> 15;           /* k^d = exp(-4.6) */
        lvl = sus + ((1000 - sus) * e >> 15);
        EGL(px, py, x1 + i, EGY(lvl), 1u);
        px = x1 + i;
        py = EGY(lvl);
    }
    EGL(px, py, x3, EGY(sus), 2u);                                    /* sustain */
    px = x3;
    py = EGY(sus);
    e = 32768;
    for (i = 1; i <= r; i++) {                                          /* release: exponential to 0 */
        e = (e * (32768 - 150733 / r)) >> 15;
        EGL(px, py, x3 + i, EGY(sus * e >> 15), 3u);
        px = x3 + i;
        py = EGY(sus * e >> 15);
    }
#if TUGBOAT_SYNTH
    cu_end(&cu);
#endif
    cv_line(0, bot + 1, 239, bot + 1, C_LINE);
#undef EGL
#undef EGY
}

UI_SMALL static void graph_lfo(const track_t *t, uint16_t c)
{
    int32_t x;
    cv_curve_t cu = {.fat = TUGBOAT_SYNTH};
    const uint8_t *id = cur_page()->id;              /* (26.1: LFO 2, 3 too) */
    int main_ = !TUGBOAT_SYNTH || id[0] == P_LRATE;
    uint32_t ph = main_ ? (uint32_t)t->p[P_LPHASE] << 25 : 0u;
    uint32_t per = TUGBOAT_SYNTH ? (uint32_t)(150 - t->p[id[0]]) : 120u;   /* faster: closer together */
    for (x = 0; x < 240; x++) {                      /* (lfo_wave only reads the track) */
        uint32_t q = ph + (uint32_t)x * (0xFFFFFFFFu / per);
        int32_t y = -(main_ ? lfo_wave((track_t *)t, q) : lfo_wave_n(t->p[id[1]], q, 0)) * 38 / 128;
        if (t->p[id[1]] == 4)
            y = -((int32_t)(((uint32_t)x * 6u / per * 2654435761u) >> 16) - 32768) * 38 / 128;
#if TUGBOAT_SYNTH
        if (main_ && x < t->p[P_LFADE])                  /* FADE: it grows in */
            y = y * x / t->p[P_LFADE];
#endif
        cu_to(&cu, x, 50 * 256 + y, c);
    }
    cu_end(&cu);
    cv_line(0, 50, 239, 50, C_LINE);
}

UI_SMALL static void graph_steps(const track_t *t, uint16_t c)
{
    uint32_t i, len = (uint32_t)t->p[P_SLEN];
    for (i = 0; i < NSTEP; i++) {                    /* 4 rows of 16 thin bars */
        int32_t x = 6 + (int32_t)(i % 16u) * 14 + (int32_t)(i % 16u) / 4 * 4, y = 6 + (int32_t)(i / 16u) * 24;
        const step_t *st = &t->step[i];
        if (i >= len)
            continue;
        if (step_on(st))
            cv_rect(x, y, 1, 14, c);
        else if (st->time == ST_TIE)
            cv_rect(x, y + 6, 1, 8, C_DIM);
        else
            cv_rect(x, y + 13, 1, 1, C_DIM);
        if (st->flags & SF_ACCENT)
            cv_rect(x - 1, y - 2, 3, 1, c);
        if ((song.playing && i == t->seq_idx) || i == ui.cursor)
            cv_rect(x - 1, y + 16, 3, 3, C_WHITE);
    }
}
/* (1.0, after SLOOP 2.7.2) SEQ > NOTES: the pattern as a piano roll (cv_oy 0, the whole strip). Each note a bar as
 * long as its step and TIEs, its FORCE as its fill (GHOST dark, SOFT hollow, NORM / HARD full, ACC a white cap), a
 * SLIDE's line to the next; the note under edit outlined in white, its name over it; the C rows named on the left, the
 * beats ruled; the playhead a line. The rows follow the note under edit when the pattern spans more than 18 semitones */
UI_SMALL static void graph_roll(const track_t *t, uint16_t c)
{
    uint32_t len = trk_len(t), nv = NV_ZOOM[clamp(1 + (int8_t)ui.zoom, 0, 3)], v0, i, j;
    int32_t lo = 127, hi = 0, x0 = 22, w = 240 - 22 - 2, top = 14, bot = H_GRAPH - 4, rh, sel_note = last_note, cx;
    const step_t *cs = &t->step[ui.cursor];
    char b[12];
    if (nv > len)
        nv = len;
    v0 = ui.cursor / nv * nv;
    for (i = 0; i < len; i++)
        for (j = 0; j < t->step[i].n; j++) {
            if (t->step[i].note[j] < lo) lo = t->step[i].note[j];
            if (t->step[i].note[j] > hi) hi = t->step[i].note[j];
        }
    if (step_on(cs))
        sel_note = cs->note[ui.note_k % cs->n];
    if (lo > hi)
        lo = hi = sel_note;
    if (hi - lo < 11) {                                 /* (an octave at least: rows of a sane height) */
        lo = clamp((lo + hi) / 2 - 6, 0, 115);
        hi = lo + 11;
    }
    if (hi - lo > 17) {                                 /* (a wide pattern: 18 rows around the note under edit) */
        lo = clamp(sel_note - 8, lo, hi - 17);
        hi = lo + 17;
    }
    lo = clamp(lo - 1, 0, 127), hi = clamp(hi + 1, 0, 127);
    rh = (bot - top) / (hi - lo + 1);
    fmt_int(b, (int32_t)v0 + 1);
    str_cpy(b + str_len(b), "-", 2);
    fmt_int(b + str_len(b), (int32_t)(v0 + nv > len ? len : v0 + nv));
    cv_text(2, 0, &FONT_S, b, C_GRAY);
    str_cpy(b, "ZOOM ", 12);
    fmt_int(b + 5, (int32_t)nv);
    cv_text(238 - text_w(&FONT_S, b), 0, &FONT_S, b, C_DIM);
    for (i = (uint32_t)lo; i <= (uint32_t)hi; i++) {    /* rows: the black keys' bands, the C's ruled and named */
        int32_t y = bot - ((int32_t)i - lo + 1) * rh;
        uint32_t pc = i % 12u;
        if ((0x54Au >> pc) & 1u)
            cv_rect(x0, y, w, rh, TE_G1);
        if (!pc) {
            note_name(b, i);
            cv_text(0, y + rh / 2 - 6, &FONT_S, b, C_DIM);
            cv_rect(x0, y + rh - 1, w, 1, C_GRAY);
        }
    }
    for (i = 0; i <= nv; i++)                           /* the beats (4 steps), a tick on each step */
        if (i % 4u == 0u)
            cv_rect(x0 + (int32_t)i * w / (int32_t)nv, top, 1, bot - top, i % 16u ? C_DIM : C_GRAY);
        else if (nv <= 32u)
            cv_rect(x0 + (int32_t)i * w / (int32_t)nv, bot + 1, 1, 2, C_DIM);
    for (i = 0; i < len; i++) {                         /* the notes (one starting before the view: its part in it) */
        const step_t *st = &t->step[i];
        uint32_t n = note_len(t, i), f;
        int32_t xa, xb, y;
        if (!step_on(st) || i + n <= v0 || i >= v0 + nv)
            continue;
        xa = x0 + ((int32_t)i - (int32_t)v0) * w / (int32_t)nv + 1;
        xb = x0 + ((int32_t)(i + n) - (int32_t)v0) * w / (int32_t)nv - 1;
        xa = xa < x0 ? x0 : xa;
        xb = xb > x0 + w ? x0 + w : xb;
        for (j = 0; j < st->n; j++) {
            if (st->note[j] < lo || st->note[j] > hi)
                continue;
            y = bot - ((int32_t)st->note[j] - lo + 1) * rh + 1;
            f = note_force(st, j);
            cv_rect(xa, y, xb - xa, rh - 1, f ? c : TE_DIM[song.sel & 3u]);
            if (f == 1u && rh > 4)                      /* SOFT: hollow */
                cv_rect(xa + 1, y + 1, xb - xa - 2, rh - 3, C_BLACK);
            if (f == 4u)                                /* ACC: a white cap */
                cv_rect(xa, y, xb - xa, 2, C_WHITE);
            if ((st->flags & SF_SLIDE) && j == 0u)
                cv_rect(xb, y + rh / 2 - 1, 4, 2, c);
            if (i == ui.cursor && j == ui.note_k % st->n) {   /* the note under edit */
                cv_rect(xa - 2, y - 2, xb - xa + 4, 1, C_WHITE), cv_rect(xa - 2, y + rh - 1, xb - xa + 4, 1, C_WHITE);
                cv_rect(xa - 2, y - 2, 1, rh + 2, C_WHITE), cv_rect(xb + 1, y - 2, 1, rh + 2, C_WHITE);
                note_name(b, st->note[j]);
                cv_text(xa, y - 15 < top ? y + rh + 1 : y - 15, &FONT_S, b, C_WHITE);
            }
        }
    }
    cx = x0 + ((int32_t)ui.cursor - (int32_t)v0) * w / (int32_t)nv;
    if (!step_on(cs) && sel_note >= lo && sel_note <= hi) {   /* an empty step: a frame where a note would go */
        int32_t y = bot - (sel_note - lo + 1) * rh + 1, xw = w / (int32_t)nv - 2;
        cv_rect(cx + 1, y - 1, xw, 1, C_WHITE), cv_rect(cx + 1, y + rh - 1, xw, 1, C_WHITE);
        cv_rect(cx + 1, y - 1, 1, rh, C_WHITE), cv_rect(cx + xw, y - 1, 1, rh, C_WHITE);
    }
    if (song.playing && t->seq_idx >= v0 && t->seq_idx < v0 + nv) {   /* the playhead */
        int32_t x = x0 + ((int32_t)t->seq_idx - (int32_t)v0) * w / (int32_t)nv;
        cv_rect(x, top, 1, bot - top, C_HI);
        cv_rect(x - 2, top, 5, 2, C_HI);
    }
    if (ui.sheet) {                                     /* OCT+ held: the note's sheet */
        char nu[8];
        const char *val[6] = {cs->flags & SF_SLIDE ? "ON" : "OFF", nu, FILL_N[step_fill(t, ui.cursor) % 3u], "", "", ""};
        fmt_int(nu, t->micro[ui.cursor]);
        if (t->micro[ui.cursor] > 0) { nu[0] = '+'; fmt_int(nu + 1, t->micro[ui.cursor]); }
        sheet_draw(112, 6, SHEET_N, val, ui.sheet - 1u, TE_DIM[song.sel & 3u]);
    }
}
UI_SMALL static void graph_scale(const track_t *t, uint16_t c)
{
    static const uint8_t BLACK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    uint32_t i, mask = scale_mask(t);
    for (i = 0; i < 12u; i++) {
        uint32_t deg = (i + 12u - (uint32_t)t->p[P_ROOT]) % 12u;
        int32_t x = 6 + (int32_t)i * 19;
        uint16_t col = (mask >> deg) & 1u ? (deg == 0u ? C_WHITE : c) : C_DIM;
        cv_rect(x, BLACK[i] ? 10 : 40, 16, 1, col);
        cv_rect(x + 7, BLACK[i] ? 10 : 40, 1, 40, col);
    }
}

UI_SMALL static void graph_fx(const track_t *t, uint16_t c)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t h = t->p[P_DIST + i] * 80 / 127, x = (int32_t)i * 60 + 28;
        cv_rect(x, 10, 1, 80, C_LINE);
        cv_rect(x, 90 - h, 1, h, c);
        cv_rect(x - 3, 90 - h, 7, 1, c);
    }
}
/* SLICER page: the pattern's 16 steps, a 'x' step a full bar; a '.' step: GATE a bar as high as
 * it stays open (DEPTH), STUT hatched (it repeats the last 'x'); the step playing underlined.
 * Grey when the SLICER is OFF. */
UI_SMALL static void graph_slicer(const track_t *t, uint16_t c)
{
    uint32_t i, pat = sl_pattern(t), mode = (uint32_t)t->p[P_SLCR], cur = sl[t - trk].idx;
    int32_t open = 70 - t->p[P_SLDEPTH] * 70 / 127;      /* px a closed GATE step keeps */
    uint16_t col = mode == SL_OFF ? C_DIM : c;
    for (i = 0; i < 16u; i++) {
        int32_t x = 4 + (int32_t)i * 14 + (int32_t)(i / 4u) * 2, y;
        if ((pat >> i) & 1u) {
            cv_rect(x, 10, 11, 70, col);
        } else if (mode == SL_STUT) {
            for (y = 10; y < 80; y += 4)
                cv_rect(x, y, 11, 1, col);
        } else {
            cv_rect(x, 79, 11, 1, C_LINE);
            if (open)
                cv_rect(x, 80 - open, 11, open, C_DIM);
        }
        if (mode != SL_OFF && i == cur)
            cv_rect(x, 85, 11, 3, C_WHITE);
    }
}
UI_SMALL static uint32_t steps_hash(const track_t *t)
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < NSTEP; i++) {
        const step_t *st = &t->step[i];
        h = (h ^ (st->note[0] + st->n * 128u + st->time * 1024u + st->flags * 4096u + st->note[1] * 65536u)) *
            16777619u;
    }
    return h;
}

UI_SMALL static uint32_t str_hash(uint32_t h, const char *s)
{
    while (*s)
        h = (h ^ (uint8_t)*s++) * 16777619u;
    return h;
}

#if TUGBOAT_SYNTH
static uint32_t loop_sig(void);                       /* ui_frame.c */
static void graph_loop(void);
static uint32_t build_sig(void);
static uint32_t set_sig(void);                        /* ui_menu.c: the settings' pages */
static void graph_set(const page_t *pg);
static const char *mi_name(uint32_t i);
static void graph_build(void);
static void loop_screen(const char *title, const char *hint);   /* ui_keys.c */
#endif
/* a page drawn with its values large (graph_big) */
UI_SMALL static int big_page(const page_t *pg) { return pg->graph == GR_NONE && pg->scope != SC_SONG && pg->scope != SC_DRUM; }
UI_SMALL static uint32_t graph_signature(void)
{
    const page_t *pg = cur_page();
    const track_t *t = TSEL;
    uint32_t h = 2166136261u, i;
    if (ui.hot_t && settings.zoom)
        h = str_hash(str_hash(str_hash(h ^ 0x5555u, ui.focus_v), ui.focus_l), ui.focus_u);
    if (TUGBOAT_SYNTH)                               /* (the readout) */
        h ^= (ui.hot_col + 1u) * 40503u + (ui.hot_t != 0) * 977u + (ui.alg_t != 0) * 31337u;
    if (!ui.home && (TUGBOAT_SYNTH || big_page(pg)))   /* the big values: as the columns show them */
        for (i = 0; i < 4u; i++)
            h = str_hash(str_hash(str_hash(h ^ ui.big_c[i] * 31u, ui.big_v[i]), ui.big_l[i]), ui.big_u[i]);
#if TUGBOAT_SYNTH
    if (ui.brw_t)                     /* (the list of sounds, of synths) */
        return h ^ (0x5A17u + ui.brw_eng * 977u + (find_by * 512u + find_group()) * 131071u + TSEL->eng_req * 65599u + (uint32_t)TSEL->preset * 7919u + TSEL->user * 257u);
#endif
    if (ui.home)
    {
#if TUGBOAT_SYNTH
        if (home_bars())                              /* (the drawbars: when one moves) */
            return h ^ ((uint32_t)t->p[P_E0] * 3u + (uint32_t)t->p[P_E1] * 1009u + (uint32_t)t->p[P_E2] * 65537u + (uint32_t)t->p[P_E3] * 999983u) ^
                   ((uint32_t)home_bars() << 28);
#endif
#if TUGBOAT_SYNTH
        if (home_group() && !is_drum(t)) {   /* (a group's picture: when a value moves) */
            for (i = 0; i < P_COUNT; i++)
                h = (h ^ (uint32_t)t->p[i]) * 16777619u;
            return h ^ fxs_sig() ^ (home_group() << 28) ^ (TSEL->eng_req * 65599u + (uint32_t)TSEL->preset * 7u + TSEL->user * 257u);
        }
#endif
        return h ^ (scr_fast ? ui.frame : ui.frame / 2u);   /* scope: every frame where the display is quick enough */
    }
    h ^= (uint32_t)pg->graph * 131u + TSEL->eng_req + song.sel * 7777u;
    for (i = 0; i < P_COUNT; i++)
        h = (h ^ (uint32_t)t->p[i]) * 16777619u;
    if (pg->alg && pg->scope == SC_GLOBAL)
        h ^= (uint32_t)song.g[pg->alg - 1u] * 65599u;
    h ^= (uint32_t)TSEL->preset * 7u + (uint32_t)song.g[G_SLOT] * 13u + TSEL->user * 257u + up_gen * 7919u + ui.uslot * 104729u;
#if TUGBOAT_SYNTH
    if (pg->scope == SC_SYN)                         /* the layer's sound, A and B */
        h ^= syn_sig() * 2246822519u;
#endif
#if TUGBOAT_SYNTH
    if (pg->graph == GR_SET)
        h ^= set_sig();
    if (pg->fam == FAM_GLO && song.playing)          /* (TEMPO: the beat) */
        h ^= (clk_beat + 1u) * 40503u;
    if (pg->graph == GR_SCALE)
        h ^= fm1_in.notes * 40503u;
    if (pg->graph == GR_SCALE && chord_build(t))
        h ^= build_sig() * 2654435761u;
    if (pg->graph == GR_PADS)                        /* (its drums sounding) */
        for (i = 0; i < NVOICE; i++)
            h = h * 31u + (PADS->v[i].active ? PADS->v[i].note : 0u);
    if (pg->graph == GR_LOOP)
        h ^= loop_sig() * 2654435761u;
#endif
    if (pg->graph == GR_BROWSE) {                    /* (0.7) the favourites: the PRESETS list and its FAV column */
        uint32_t q;
        for (q = 0; q < FAV_N; q++)
            h = h * 31u + fav[q];
        h ^= (uint32_t)(fav_at + 1) * 2654435761u + br_eng * 40503u;
    }
    if (pg->graph == GR_SLCR && t->p[P_SLCR])        /* the SLICER's step playing */
        h ^= (sl[song.sel].idx + 1u) * 2654435761u;
    if (pg->graph == GR_SLOTS)                       /* (a checksum over each slot) */
        for (i = 0; i < 4u; i++)
            h ^= (uint32_t)project_used(i) << (20u + i);
    if (pg->graph == GR_STEPS || pg->graph == GR_ROLL) {
        uint32_t ph = song.playing ? t->seq_idx : 0xFFFFu;
        if (pg->graph == GR_ROLL)                    /* (1.0 NOTES: the note under edit, the zoom, the sheet) */
            h ^= ui.note_k * 104729u + ui.zoom * 7u + ui.sheet * 977u + (uint32_t)t->micro[ui.cursor] * 31337u +
                 step_fill(t, ui.cursor) * 3u + last_note * 65537u;
        h ^= steps_hash(t) + ph * 31u + ui.cursor * 7919u;
    }
    return h;
}
/* preset browser: the list by kind (ui.c BANK), the current one in white */
#if TUGBOAT_SYNTH
/* the groups ALGORITHM turns, the one now in the middle: its icon and whole name (EDIT > SYNTH: the synths) */
/* a list's way to its new line: what is left of it in pixels. A long list rolls under the lit bar; in a short one the bar goes */
static struct { uint32_t key, at; int32_t off; } lroll;
UI_SMALL static int32_t list_roll(uint32_t key, uint32_t at, uint32_t n, uint32_t round)
{
    int32_t d = (int32_t)at - (int32_t)lroll.at;
    if (round && d > (int32_t)n / 2)                    /* (over the end: the short way) */
        d -= (int32_t)n;
    else if (round && d < -(int32_t)n / 2)
        d += (int32_t)n;
    if (key != lroll.key)                               /* another list, or it was away (draw_graph) */
        lroll.off = 0;
    else
        lroll.off += d * 17;
    lroll.off = round ? clamp(lroll.off, -34, 34) : lroll.off;   /* (turned fast: two lines behind at most) */
    lroll.key = key, lroll.at = at;
    lroll.off = lroll.off > 1 || lroll.off < -1 ? lroll.off / 2 : 0;
    return lroll.off;
}
/* a line of a list, the same on every page: its icon, its name, what it is at the right; the one in use lit */
UI_SMALL static void list_line(int32_t row, int lit, int32_t icon, const char *s, const char *right, int there)
{
    int32_t y = 4 + row * 17;
    if (lit)
        cv_rr(0, y, 240, 17, C_LINE);
    if (icon >= 0)
        cv_icon(6, y + 2, (uint32_t)icon, !there ? C_DIM : lit ? C_WHITE : C_GRAY);
    cv_text(icon >= 0 ? 26 : 6, y, &FONT_S, s, !there ? C_DIM : lit ? C_WHITE : C_GRAY);
    cv_text(236 - text_w(&FONT_S, right), y, &FONT_S, right, lit && there ? C_GRAY : C_DIM);
}
UI_SMALL static void list_knob(int32_t row, uint32_t k, const char *s)
{
    knob_badge(4, 5 + row * 17, ICON_KNOB_1 + k, C_HI);
    cv_text(26, 4 + row * 17, &FONT_S, s, C_GRAY);
}
UI_SMALL static void graph_engines(uint32_t by)
{
    uint8_t l[NENGINES];
    uint32_t at, n = find_groups(by, l, &at);
    int32_t row, off = list_roll(1u + by * 4u + n * 64u, at, n, n > 6u);
    cv_rr(0, 4 + (n > 6u ? 3 * 17 : (int32_t)at * 17 - off), 240, 17, C_LINE);
    for (row = -5; row <= 5; row++) {
        int32_t y = 4 + (row + 3) * 17 + (n > 6u ? off : 0), e = n > 6u ? (int32_t)((at + n * 8u + (uint32_t)(row + 8) - 8u) % n) : row + 3;
        int lit = e == (int32_t)at;
        if (e < 0 || e >= (int32_t)n || (n > 6u && (y < -13 || y > 119)))
            continue;
        cv_icon(6, y + 2, find_icon(by, l[e]), lit ? C_HI : C_GRAY);
        cv_text(26, y, &FONT_S, by ? find_name(l[e]) : engine_title(ENGINES[l[e]]->name), lit ? C_WHITE : C_GRAY);
    }
}
#endif
UI_SMALL static void graph_browse(void)
{
    uint32_t total, cur = preset_pos(&total), e, k, pos, cnt = br_count(&pos), first = cur;
    int32_t row, r0 = -3, r1 = 3;
    if (!total || !cnt)
        return;
    if (cnt < 7u) {                                  /* (1.0, a short filter: its sounds once, from the first) */
        first = br_walk(total - 1u, 1);
        r0 = -3, r1 = (int32_t)cnt - 4;
    }
    for (row = r0; row <= r1; row++) {
        int32_t y = 4 + (row + 3) * 17;
        char tag[5], nm[13];
        uint32_t n = cnt < 7u ? br_walk(first, row + 3) : br_walk(cur, row);
        int sel = n == cur;
        e = preset_at(n, &k);
        if (e == NENGINES) {                             /* user preset: "U07" and its name */
            up_slot_label(tag, k);
            up_name(k, nm);
        } else {                                         /* its kind: BASS, KEYS, PAD... */
            str_cpy(tag, preset_kind(n), sizeof tag);
            str_cpy(nm, preset_name(e, k), sizeof nm);
        }
#if TUGBOAT_SYNTH                                       /* as every list: the line lit, its kind's icon first, its synth's last */
        if (sel)
            cv_rr(0, y, 240, 17, C_LINE);
        cv_icon(6, y + 2, kind_icon(preset_kind(n)), sel ? C_WHITE : C_DIM);
        cv_text(26, y, &FONT_S, nm, sel ? C_WHITE : C_GRAY);
        if (e < NENGINES)
            cv_icon(222, y + 2, engine_icon(ENGINES[e]->name), sel ? C_WHITE : C_DIM);
        else
            cv_text(236 - text_w(&FONT_S, tag), y, &FONT_S, tag, sel ? C_GRAY : C_DIM);
#else
        if (sel)
            cv_rect(4, y + 6, 3, 3, C_WHITE);
        cv_text(14, y, &FONT_S, tag, sel ? C_GRAY : C_DIM);
        cv_text(54, y, &FONT_S, nm, sel ? C_WHITE : C_GRAY);
#endif
    }
}

#if TUGBOAT_SYNTH
/* any page while PRESETS turns: this synth's sounds; the one playing stays in the middle when they do not all fit */
UI_SMALL static void graph_near(void)
{
    uint32_t at, pos, cnt = find_sounds(~0u, &at, &pos), e, k, cur = pos;
    int32_t row, off = list_roll(2u + find_by * 4u + (find_group() + cnt * 64u) * 64u, cur, cnt, cnt > 7u);
    if (cur < cnt)
        cv_rr(0, 4 + (cnt > 7u ? 3 * 17 : (int32_t)cur * 17 - off), 240, 17, C_LINE);
    for (row = cnt > 7u ? -2 : 0; row < (cnt > 7u ? 9 : (int32_t)cnt); row++) {
        int32_t y = 4 + row * 17 + (cnt > 7u ? off : 0);
        char nm[13], no[8];
        uint32_t b[FAV_N], nf = fav_list(b);
        uint32_t p = cnt <= 7u ? (uint32_t)row : (cur + cnt * 2u + (uint32_t)(row + 2) - 5u) % cnt, n;
        uint16_t c = p == cur ? C_WHITE : C_GRAY;
        if (y < -13 || y > 119)
            continue;
        find_sounds(p, &n, &pos);
        e = preset_at(n, &k);
        if (e == NENGINES)
            up_name(k, nm);
        else
            str_cpy(nm, preset_name(e, k), sizeof nm);
        fmt_int(no, (int32_t)p + 1);
        cv_icon(6, y + 2, kind_icon(base_kind(n < nf ? b[n] : n - nf)), c);   /* (a favourite: what it is) */
        cv_text(26, y, &FONT_S, nm, c);
        if (find_by == FB_SYNTH)
            cv_text(236 - text_w(&FONT_S, no), y, &FONT_S, no, p == cur ? C_GRAY : C_DIM);
        else                                          /* (sounds of every synth: whose) */
            cv_icon(222, y + 2, engine_icon(ENGINES[find_synth(n) % NENGINES]->name), p == cur ? C_WHITE : C_DIM);
    }
}
#endif

/* user preset slots around the selected one: "U07  NAME" / EMPTY, the selected one in white */
UI_SMALL static void graph_user(void)
{
    int32_t row, first = clamp((int32_t)ui.uslot - 3, 0, UP_SLOTS - 7);
    for (row = 0; row < 7; row++) {
        uint32_t k = (uint32_t)(first + row);
        int32_t y = 4 + row * 17;
        char tag[4], nm[13];
        int sel = k == ui.uslot, used = up_used(k);
        up_slot_label(tag, k);
        if (used)
            up_name(k, nm);
        else
            str_cpy(nm, "EMPTY", sizeof nm);
        if (sel)
            cv_rr(0, y, 240, 17, C_LINE);
        cv_text(6, y, &FONT_S, tag, sel ? C_WHITE : C_GRAY);
        cv_text(46, y, &FONT_S, nm, used ? (sel ? C_WHITE : C_HI) : C_DIM);
    }
}

/* project slots: used / empty, the selected one in white */
UI_SMALL static void graph_slots(void)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t y = 8 + (int32_t)i * 26;
        char b[4];
        int sel = (int32_t)i + 1 == song.g[G_SLOT];
        b[0] = (char)('1' + i);
        b[1] = 0;
        if (sel)
            cv_rect(4, y + 6, 3, 3, C_WHITE);
        cv_text(14, y, &FONT_S, b, sel ? C_WHITE : C_GRAY);
        cv_text(40, y, &FONT_S, project_used(i) ? "USED" : "EMPTY", project_used(i) ? (sel ? C_WHITE : C_HI) : C_DIM);
    }
}

/* TRACKS page: four channel strips (mixer style), one under each column: number +
 * REC / ARM / MUTE, the sound's short name, then a level fader with the output meter
 * (note activity), the pattern over its LEN (time running down; bar width = notes in
 * the step) and the play head. The selected track is drawn bright. Every part is
 * its own small canvas with its own signature: while the transport runs only the
 * head markers and the meters move. (No ZOOM focus here.) */
#define TS_HEAD_Y (Y_GRAPH + 2)
#define TS_NAME_Y (Y_GRAPH + 20)
#define TS_Y (Y_GRAPH + 38)
#define TS_H 84                                      /* body: rows Y_GRAPH + 38 .. + 121 */
static struct {
    uint32_t head[NTRK], name[NTRK], fader[NTRK], ov[NTRK], mark[NTRK];
    uint8_t meter[NTRK];
} ts;

UI_SMALL static int32_t meter_px(int32_t a)                   /* |sample| (Q15) -> px: 6 dB = TS_H / 10 */
{
    int32_t lg = 0, v;
    if (a < 64)
        return 0;
    while ((a >> lg) > 1)
        lg++;
    v = lg * 8 + (((a << 3) >> lg) & 7);             /* 8 log2(a): 48 (-54 dB) .. 128 (+6 dB) */
    return clamp((v - 48) * (TS_H - 2) / 80, 0, TS_H - 2);
}

UI_SMALL static uint32_t trk_level(uint32_t c)                /* LEVEL 0..127 (the drum track: GLO > DRUMS LEVEL) */
{
    return (uint32_t)(c == TRK_DRUM ? song.g[G_DRLVL] : trk[c].p[P_LEVEL]) & 127u;
}

UI_SMALL static void trk_short_name(uint32_t c, char *b)      /* the track's sound, b holds 13 */
{
    const track_t *t = &trk[c];
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    if (c == TRK_DRUM)
        str_cpy(b, "DRUM", 13);
    else if (user_of(t) < UP_SLOTS)
        up_name(user_of(t), b);
    else if (e->npresets)
        str_cpy(b, preset_name(t->eng_req, t->preset), 13);
    else
        str_cpy(b, e->name, 13);
}

UI_SMALL static void draw_tracks(void)
{
    uint32_t c;
    if (ui.force) {
        scr_clear(0, Y_GRAPH, 240, H_GRAPH);
        for (c = 0; c < NTRK; c++)
            ts.meter[c] = 0;
    }
    for (c = 0; c < NTRK; c++) {
        track_t *t = &trk[c];
        uint32_t x0 = c * 60u + 4u, sel = c == song.sel, lvl = trk_level(c), mute = !lvl || t->p[P_MUTE];
        uint32_t arm = (song.rec >> c) & 1u, st = arm ? (song.playing ? 1u : 2u) : mute ? 3u : 0u, sig;
        uint32_t len = t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u, row = 0xFFFFu;
        int32_t pk, m;
        char b[16];
        if (c == TRK_DRUM) {
            pk = drums.peak;
            drums.peak = 0;
        } else {
            pk = t->peak;
            t->peak = 0;
        }
        /* head: number (white = selected), REC / ARM / MUTE */
        sig = 1u + sel + st * 2u;
        if (ui.force || sig != ts.head[c]) {
            ts.head[c] = sig;
            b[0] = (char)('1' + c);
            b[1] = 0;
            cv_begin(54, 16, C_BLACK);
            cv_text(0, 0, &FONT_S, b, sel ? C_WHITE : C_GRAY);
            if (sel)
                cv_rect(0, 15, 8, 1, C_WHITE);
            if (st == 1u || st == 2u) {
                cv_rect(14, 5, 6, 6, st == 1u ? C_WHITE : C_AMB);
                cv_text(24, 0, &FONT_S, st == 1u ? "REC" : "ARM", st == 1u ? C_WHITE : C_AMB);
            } else if (st) {
                cv_text(14, 0, &FONT_S, "MUTE", C_DIM);
            }
            cv_blit(x0, TS_HEAD_Y);
        }
        /* the sound: preset name (user preset, DRUM), cut to the column */
        trk_short_name(c, b);
        while (b[0] && text_w(&FONT_S, b) > 54)
            b[str_len(b) - 1u] = 0;
        sig = str_hash(2u + sel, b);
        if (ui.force || sig != ts.name[c]) {
            ts.name[c] = sig;
            cv_begin(54, 16, C_BLACK);
            cv_text(0, 0, &FONT_S, b, sel ? C_HI : C_DIM);
            cv_blit(x0, TS_NAME_Y);
        }
        /* fader (LEVEL) + meter of the output */
        m = mute ? 0 : meter_px(pk);
        if (m < ts.meter[c] - 3)
            m = ts.meter[c] - 3;                     /* falls ~20 dB/s */
        ts.meter[c] = (uint8_t)(m < 0 ? 0 : m);
        sig = 1u + lvl + ts.meter[c] * 128u + sel * 65536u + (sel && ui.hot_t && ui.hot_col == 1u) * 131072u +
              (t->p[P_MUTE] != 0) * 262144u;
        if (ui.force || sig != ts.fader[c]) {
            int32_t fy = (int32_t)(TS_H - 2u) - (int32_t)lvl * (TS_H - 4) / 127;
            ts.fader[c] = sig;
            cv_begin(12, TS_H, C_BLACK);
            cv_rect(3, 0, 1, TS_H, C_LINE);
            if (lvl) {
                cv_rect(2, fy, 3, TS_H - fy, C_DIM);
                cv_rect(0, fy - 1, 7, 2, (sig & 131072u) ? C_WHITE : sel ? C_HI : C_GRAY);
            } else {
                cv_rect(0, TS_H - 2, 7, 2, C_DIM);
            }
            if (ts.meter[c])
                cv_rect(9, TS_H - ts.meter[c], 3, ts.meter[c], C_AMB);
            cv_blit(x0, TS_Y);
        }
        /* the pattern: one band per step over LEN, a note step as wide as its notes */
        sig = steps_hash(t) * 31u + len * 7u + sel;
        if (ui.force || sig != ts.ov[c]) {
            uint32_t i;
            ts.ov[c] = sig;
            cv_begin(34, TS_H, C_BLACK);
            cv_rect(17, 0, 1, TS_H, C_LINE);
            for (i = 0; i < len; i++) {
                const step_t *s = &t->step[i];
                int32_t r0 = (int32_t)(i * TS_H / len), r1 = (int32_t)((i + 1u) * TS_H / len), h = r1 - r0;
                if (h > 2)
                    h--;                             /* a gap between steps when there is room */
                if (h < 1)
                    h = 1;
                if (step_on(s)) {
                    int32_t w = 2 + 6 * (int32_t)s->n;
                    cv_rect(17 - w / 2, r0, w, h, (s->flags & SF_ACCENT) && sel ? C_WHITE : sel ? C_HI : C_GRAY);
                } else if (s->time == ST_TIE) {
                    cv_rect(16, r0, 3, r1 - r0, C_DIM);
                }
            }
            cv_blit(x0 + 14u, TS_Y);
        }
        /* play head: a small arrow right of the pattern (white while recording) */
        if (song.playing)
            row = ((t->seq_idx % len) * 2u + 1u) * TS_H / (2u * len);
        sig = 1u + row + (st == 1u) * 65536u;
        if (ui.force || sig != ts.mark[c]) {
            int32_t i;
            ts.mark[c] = sig;
            cv_begin(5, TS_H, C_BLACK);
            if (row != 0xFFFFu)
                for (i = -2; i <= 2; i++) {
                    int32_t w = 5 - 2 * (i < 0 ? -i : i);
                    cv_rect(5 - w, (int32_t)row + i, w, 1, st == 1u ? C_WHITE : C_AMB);
                }
            cv_blit(x0 + 49u, TS_Y);
        }
    }
}

/* the scope's last SCOPE_N samples, oldest first, left (and right: r). The audio ISR writes into the ring while
 * the UI reads it: the write position is read just before the copy and the copy made again if the ISR ran during
 * it (clipper-fm1 #45: a position read early, then a block written over the oldest samples, put newer samples in
 * front of older ones, a jump 1/4 to 1/2 across the scope) */
#ifndef SCOPE_TEST_HOOK
#define SCOPE_TEST_HOOK(i)
#endif
UI_SMALL static void scope_snap(int16_t *l, int16_t *r)
{
    uint32_t w, i, k = 0;
    do {
        w = scope_w;
        for (i = 0; i < SCOPE_N; i++) {
            SCOPE_TEST_HOOK(i);
            l[i] = scope_buf[(w + i) & (SCOPE_N - 1u)];
            if (r)
                r[i] = scope_bufr[(w + i) & (SCOPE_N - 1u)];
        }
    } while (scope_w != w && ++k < 4u);
}

/* where the 240 samples drawn start: a rising zero crossing stands still in the middle of the screen (26.1; it was at
 * the left edge). Silence or no crossing: the middle of the snapshot */
#define SCOPE_MID 120u
UI_SMALL static uint32_t scope_trig(const int16_t *s)
{
    uint32_t i;
    for (i = SCOPE_MID; i + (240u - SCOPE_MID) <= SCOPE_N; i++)
        if (s[i - 1u] < 0 && s[i] >= 0)
            return i - SCOPE_MID;
    return (SCOPE_N - 240u) / 2u;
}

/* oscilloscope of the output, a rising zero crossing in the middle */
UI_SMALL static void graph_scope(uint16_t c)
{
    static int16_t snap[SCOPE_N];
    uint32_t i, trig;
    int32_t py = 50, x, peak = 1500;
    scope_snap(snap, 0);
    for (i = 0; i < SCOPE_N; i++) {
        if (snap[i] > peak)
            peak = snap[i];
        else if (-snap[i] > peak)
            peak = -snap[i];
    }
    trig = scope_trig(snap);
    cv_line(0, 50, 239, 50, C_LINE);
    for (x = 0; x < 240; x++) {
        int32_t y = 50 - snap[trig + (uint32_t)x] * 44 / peak;   /* auto-scaled */
        if (x)
            cv_line(x - 1, py, x, y, c);
        py = y;
    }
}

static uint32_t preset_pos(uint32_t *total);
static const char *preset_kind(uint32_t n);
/* SLOOP 2.4: a page without a graph (EDIT, VOICE, the DEST pages, GLOBAL, MASTER, SYSTEM...): its values
 * large in the empty space, 2 x 2 as the knobs (KNOB 1 2 / KNOB 3 4), the one turned in white; one value
 * alone (FILTER) across the width. The columns (draw_columns, drawn first) fill ui.big_* */
UI_SMALL static void graph_big(void)
{
    uint32_t c, n = 0;
    for (c = 0; c < 4u; c++)
        n += ui.big_l[c][0] != 0;
    if (n > 1u) {
        cv_rect(119, 6, 1, 112, C_LINE);
        cv_rect(6, 62, 228, 1, C_LINE);
    }
    for (c = 0; c < 4u; c++) {
        int32_t x0 = c & 1u ? 126 : 6, y0 = c & 2u ? 64 : 2, x;
        if (!ui.big_l[c][0])
            continue;
        if (n == 1u) {                                  /* one value: in the middle */
            x0 = (240 - text_w(&FONT_L, ui.big_v[c]) - (ui.big_u[c][0] ? text_w(&FONT_S, ui.big_u[c]) + 4 : 0)) / 2;
            y0 = 30;
        }
        cv_text(x0, y0 + 2, &FONT_S, ui.big_l[c], TE_COL[c & 3u]);
        x = cv_text(x0, y0 + 20, &FONT_L, ui.big_v[c], ui.big_c[c] == C_DIM ? C_DIM : ui.big_c[c] == C_WHITE ? C_WHITE : C_HI);
        if (ui.big_u[c][0])
            cv_text(x + 4, y0 + 34, &FONT_S, ui.big_u[c], C_GRAY);
    }
}

/* the page's picture into the canvas */
UI_SMALL static void graph_content(void)
{
    const page_t *pg = cur_page();
    const track_t *t = TSEL;
    uint16_t c = TE_COL[song.sel & 3u];               /* LIVE: the curves in the track's colour */
    uint32_t drum_note = !ui.home && is_drum(t) && !page_for_drum(pg);
    FT0;
    cv_oy = G_OY;
#if TUGBOAT_SYNTH
    if (ui.brw_t) {
        cv_oy = 0;
        if (ui.brw_eng)
            graph_engines(find_by);
        else
            graph_near();
    } else if (ui.home) {
        if (home_bars()) {
            graph_organ();
        } else if (home_panel()) {
            cv_oy = 0;
            home_title();
        } else {
            cv_oy = 0;
            home_title();
            graph_sea();
        }
    } else
#endif
    if (ui.home) {
        graph_scope(c);
    } else if (drum_note) {                          /* a page the drum track has no use for */
        static const char *const L[2] = {"DRUM TRACK", "SEQ  TRACKS  GLO DRUMS"};
        cv_text((240 - text_w(&FONT_S, L[0])) / 2, 26, &FONT_S, L[0], C_HI);
        cv_text((240 - text_w(&FONT_S, L[1])) / 2, 52, &FONT_S, L[1], C_DIM);
    } else {
        switch (pg->graph) {
        case GR_ADSR:
            graph_adsr(t, c);
            break;
        case GR_LFO:
            graph_lfo(t, c);
            break;
        case GR_STEPS:
            graph_steps(t, c);
            break;
        case GR_ROLL:
            cv_oy = 0;
            graph_roll(t, c);
            break;
        case GR_SCALE:
#if TUGBOAT_SYNTH
            if (chord_build(t))
                graph_build();
            else
                graph_keys(8, 84);                      /* (26.1) the keybed, the scale's notes lit */
#else
            graph_scale(t, c);
#endif
            break;
        case GR_FX:
            if (TUGBOAT_SYNTH)
                graph_std(pg);
            else
                graph_fx(t, c);
            break;
        case GR_SLCR:
            graph_slicer(t, c);
            break;
        case GR_BROWSE:
            cv_oy = 0;
            graph_browse();
            break;
        case GR_SLOTS:
            cv_oy = 0;
            graph_slots();
            break;
        case GR_USER:
            cv_oy = 0;
            graph_user();
            break;
#if TUGBOAT_SYNTH
        case GR_ENGS:
            cv_oy = 0;
            graph_engines(FB_SYNTH);
            break;
        case GR_LOOP:
            cv_oy = 0;
            graph_loop();
            break;
        case GR_SET:
            graph_set(pg);
            break;
        case GR_PADS:
            graph_pads();
            break;
        case GR_LAYER:
            graph_layer();
            break;
        case GR_MORPH:
            graph_morph();
            break;
        case GR_FMX:
            graph_fmx();
            break;
        case GR_MATRIX:
            graph_matrix();
            break;
        case GR_ROUTE:
            graph_route();
            break;
        case GR_HIST:
            graph_hist();
            break;
        case GR_MSEQ:
            graph_mseq();
            break;
#endif
        default:
            if (TUGBOAT_SYNTH) {
                if (pg->scope == SC_ENGINE && pg->id[0] == P_E0 && TSEL->eng_req == 7u /* DRAWBAR */ && !mod_missing(7u))
                    graph_organ();
                else
                    graph_std(pg);
            } else if (big_page(pg)) {
                cv_oy = 0;
                graph_big();
            }
            break;
        }
    }
#if TUGBOAT_SYNTH                                       /* (26.1) the value turned last: always there, always in its place */
    if (!ui.home && !ui.brw_t && pg->graph != GR_BROWSE && pg->graph != GR_SLOTS && pg->graph != GR_USER && pg->graph != GR_ROLL && pg->graph != GR_LOOP && pg->graph != GR_ENGS) {
        cv_oy = 0;
        readout();
    }
#endif
    FT1(4);
}
UI_SMALL static void draw_graph(void)
{
    const page_t *pg = cur_page();
    const track_t *t = TSEL;
    uint16_t c = TE_COL[song.sel & 3u];               /* LIVE: the curves in the track's colour */
    uint32_t sig, top, drum_note = !ui.home && is_drum(t) && !page_for_drum(pg);
    if (!ui.home && pg->graph == GR_TRK) {
        draw_tracks();
        ui.graph_top = 1;                            /* the next graph draws its top rows again */
        return;
    }
    sig = graph_signature();
#if TUGBOAT_SYNTH
    if (!ui.brw_t && (ui.home || pg->graph != GR_ENGS))
        lroll.key = 0, lroll.off = 0;
    sig ^= (uint32_t)lroll.off * 2654435761u;           /* (a list on its way: every frame) */
#endif
    if (!(ui.force && scr_zone(Y_GRAPH, H_GRAPH)) && sig == ui.graph_sig)
        return;
    ui.graph_sig = sig;
#if TUGBOAT_SYNTH
    if (!ui.home || scr_p < SCR_END) {                  /* two halves: one is on its way to the display while the next is drawn */
        for (top = 0; top < H_GRAPH; top += CV_BAND) {
            cv_band(top, CV_BAND);
            graph_content();
            cv_oy = 0;
            cv_blit(0, Y_GRAPH + top);
        }
        return;
    }
#endif
    cv_begin(240, H_GRAPH, C_BLACK);
    graph_content();
#if TUGBOAT_SYNTH
    cv_oy = 0;
    cv_blit(0, Y_GRAPH);
    return;
#endif
    top = (ui.home && TUGBOAT_SYNTH) || (!ui.home && !drum_note && (pg->graph == GR_BROWSE || pg->graph == GR_SLOTS || pg->graph == GR_USER ||
                                     pg->graph == GR_ROLL || big_page(pg)));   /* these draw from the top */
    cv_oy = 0;
    if (ui.hot_t && settings.zoom && !(top && (big_page(pg) || pg->graph == GR_ROLL) && !drum_note)) {   /* (the big values show it already) */                 /* focus (menu ZOOM): the touched value, large and white */
        int32_t x;
        top = 1;
        cv_rect(0, 0, 150, 50, C_BLACK);
        cv_text(4, 0, &FONT_S, ui.focus_l, C_GRAY);
        x = cv_text(4, 16, &FONT_L, ui.focus_v, C_WHITE);
        cv_text(x + 4, 30, &FONT_S, ui.focus_u, C_DIM);
    }
    /* graphs keep out of the top G_OY rows: skip them unless something is (or was) there */
    cv_blit_from(0, Y_GRAPH, top || ui.graph_top || ui.force ? 0u : G_OY);
    ui.graph_top = (uint8_t)top;
}

UI_SMALL static void draw_foot(void)
{
    char s[48], pn[16], en[10], ti[20];
    const track_t *t = TSEL;
    uint32_t sig;
    const page_t *pg = cur_page();
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    const char *ename = is_drum(t) ? "DRUM" : e->name;
    int32_t x;
    pn[0] = 0;
    if (is_drum(t))
        str_cpy(pn, DRUM_KIT_NAMES[drum_kit()], sizeof pn);
    else if (user_of(t) < UP_SLOTS)
        up_name(user_of(t), pn);                       /* a user preset */
    else if (e->npresets)
        str_cpy(pn, preset_name(TSEL->eng_req, TSEL->preset), sizeof pn);
    if (ui.home) {
        str_cpy(ti, "HOME", sizeof ti);
    } else {                                           /* page title + number in its family: "ENV DEST 2/2" */
        uint32_t i, n = 0, k = 0;
        const char *pt = pg->scope == SC_ENGINE ? e->page_title[pg->id[0] != P_E0] : 0;   /* EDIT: the engine's */
        for (i = 0; i < NPAGES; i++)
            if (PAGES[i].fam == pg->fam && !page_hidden(i)) {
                n++;
                if (i == ui.page)
                    k = n;
            }
        str_cpy(ti, pt ? pt : pg->title, 10);
        if (n > 1) {
            str_cpy(ti + str_len(ti), " ", 4);
            fmt_int(ti + str_len(ti), (int32_t)k);
            str_cpy(ti + str_len(ti), "/", 4);
            fmt_int(ti + str_len(ti), (int32_t)n);
        }
    }
    str_cpy(s, ename, sizeof s);
    s[str_len(s) + 1u] = 0;
    s[str_len(s)] = (char)('1' + song.sel);
    str_cpy(s + str_len(s), pn, 16);
    str_cpy(s + str_len(s), ti, sizeof ti);
    {   /* step markers: the playhead only when it is in the shown bank, the cursor only in SEQ */
        uint32_t ph = song.playing && t->seq_idx / 16u == ui.bank ? t->seq_idx : 0xFFu;
        sig = str_hash(0x9E3779B9u, s) + ph * 97u + (song.seq_mode ? ui.cursor : 0xFFu) * 3001u + steps_hash(t) +
              ui.bank * 7u + (uint32_t)t->p[P_SLEN] * 13u;
    }
    if (!ui.force && sig == ui.foot_sig)
        return;
    ui.foot_sig = sig;
    cv_begin(240, H_FOOT, C_BLACK);
    {
        uint32_t i;
        for (i = 0; i < 16u; i++) {                   /* row 1: the cursor's bank as 16 thin bars */
            uint32_t si = ui.bank * 16u + i;
            int32_t sx = 6 + (int32_t)i * 14 + (int32_t)(i / 4u) * 4;
            const step_t *st = &t->step[si];
            if (si >= (uint32_t)t->p[P_SLEN])
                continue;
            if (step_on(st))
                cv_rect(sx, 2, 2, 9, TE_COL[song.sel & 3u]);
            else
                cv_rect(sx, 10, 1, 1, C_DIM);
            if ((song.playing && si == t->seq_idx) || (song.seq_mode && si == ui.cursor))
                cv_rect(sx - 1, 13, 3, 3, C_WHITE);
        }
    }
    x = 4;
    if (FELUCCA_ICONS) {                              /* row 2: engine icon + name, preset, page */
        cv_icon(x, 21, engine_icon(ename), C_GRAY);
        x += 14;
    }
    fit(en, ename, &FONT_S, 90 - (x - 4));
    x = cv_text(x, 20, &FONT_S, en, C_HI);
    {
        char pf[16];
        int32_t room = 236 - text_w(&FONT_S, ti) - 10 - (x + 10);
        str_cpy(pf, pn, sizeof pf);
        while (pf[0] && text_w(&FONT_S, pf) > room)
            pf[str_len(pf) - 1u] = 0;
        cv_text(x + 10, 20, &FONT_S, pf, C_AMB);
    }
    cv_text(236 - text_w(&FONT_S, ti), 20, &FONT_S, ti, C_GRAY);
    cv_blit(0, Y_FOOT);
}
#if TUGBOAT_SYNTH
/* a parameter in column c: what its picture needs to know (ui_knob.c) */
UI_SMALL static void column_of(uint32_t c, const param_desc_t *d, const int16_t *vp, const char *val, const char *unit)
{
    int32_t r = RATIO(d, *vp);
    uint32_t icon = param_icon(d, *vp);
    if (fx_empty(vp)) {
        if (val)
            draw_column(c, d->label, "EMPTY", "", C_DIM, -1, ICON_NONE);
        return;
    }
    kp_n = d->fmt == F_ENUM || d->fmt == F_ONOFF ? (uint32_t)(d->max - d->min + 1) : 0u;
    kp_zero = kp_n == 2u ? *vp != d->min : d->min < 0 && d->max > 0 ? -d->min * 1000 / (d->max - d->min) : d->fmt == F_CDB ? 500 : 0;
    kp_bar = (uint8_t)home_col_bar(vp);
    if (DESC_GO(d))
        kp_n = 1;                                       /* (turned, it does it) */
    if (mac_of(d) >= 0) {                               /* a macro: the picture of what it moves */
        icon = icon_for_label(mac_to[mac_of(d)]);
        if (icon == ICON_CUTOFF || icon == ICON_RESO)
            kp_zero = 0;
    }
    if (str_eq(d->label, "SYNTH"))
        icon = engine_icon(ENGINES[TSEL->eng_req % NENGINES]->name), kp_n = 0, r = -1;
    if (val)
        draw_column(c, d->label, val, unit, VAL(c), kp_n == 1u || kp_n == 2u ? -1 : r, icon);
    else                                                /* (first round: what the other three look at) */
        kp_all[c & 3u].icon = (uint8_t)icon, kp_all[c & 3u].list = kp_n != 0u, kp_all[c & 3u].v = (int16_t)r;
    kp_n = 0, kp_zero = 0, kp_bar = 0;
}
#endif
UI_SMALL static void draw_columns(void)
{
    uint32_t c;
    char val[12];
    const char *unit;
#if TUGBOAT_SYNTH
    for (c = 0; c < 4u; c++) {
        int16_t *vp = 0;
        const param_desc_t *d = ui.home ? home_param(c, &vp) : page_desc(cur_page(), c, &vp);
        kp_all[c].icon = ICON_NONE, kp_all[c].list = 0, kp_all[c].v = -1;
        if (d && vp && d->label[0])
            column_of(c, d, vp, 0, 0);
    }
#endif
    if (ui.home) {
        for (c = 0; c < 4u; c++) {
            int16_t *vp;
            const param_desc_t *d = home_param(c, &vp);
            if (!d->label[0]) {
                draw_column(c, "", "", "", C_HI, -1, ICON_AUTO);
                continue;
            }
            param_format(d, *vp, val, &unit);
#if TUGBOAT_SYNTH
            column_of(c, d, vp, val, unit);
#else
            draw_column(c, d->label, val, unit, VAL(c), RATIO(d, *vp), param_icon(d, *vp));
#endif
        }
        return;
    }
    if (is_drum(TSEL) && !page_for_drum(cur_page())) {   /* "DRUM TRACK" (the graph says so) */
        for (c = 0; c < 4u; c++)
            draw_column(c, "", "", "", C_HI, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->scope == SC_TRK) {                 /* TRACK LEVEL LEN PAN of the selected track */
        const track_t *t = TSEL;
        uint32_t lvl = trk_level(song.sel);
        fmt_int(val, (int32_t)song.sel + 1);
        draw_column(0, "TRACK", val, "/4", VAL(0u), (int32_t)song.sel * 1000 / (NTRK - 1), ICON_AUTO);
        if (!lvl || t->p[P_MUTE]) {                    /* (MUTE: a turn of KNOB 2 unmutes, tracks_edit) */
            str_cpy(val, "MUTE", 12);
            unit = "";
        } else if (is_drum(t)) {
            fmt_int(val, (int32_t)lvl);
            unit = "";
        } else {
            param_format(&TP[P_LEVEL], (int32_t)lvl, val, &unit);
        }
        draw_column(1, "LEVEL", val, unit, lvl && !t->p[P_MUTE] ? VAL(1u) : C_DIM, (int32_t)lvl * 1000 / 127, ICON_AUTO);
        param_format(&TP[P_SLEN], t->p[P_SLEN], val, &unit);
        draw_column(2, "LEN", val, unit, VAL(2u), RATIO(&TP[P_SLEN], t->p[P_SLEN]), ICON_AUTO);
        param_format(&TP[P_PAN], t->p[P_PAN], val, &unit);
        draw_column(3, "PAN", val, unit, VAL(3u), RATIO(&TP[P_PAN], t->p[P_PAN]), param_icon(&TP[P_PAN], t->p[P_PAN]));
        return;
    }
    if (cur_page()->graph == GR_BROWSE) {
        uint32_t total, cur = preset_pos(&total);
        char u[8];
        fmt_int(val, (int32_t)cur + 1);
        str_cpy(u, "/", 8);
        fmt_int(u + 1, (int32_t)total);
        if (TUGBOAT_SYNTH && br_eng == BR_ALL)
            u[0] = 0;                               /* (of how many: HOME's foot; both do not fit) */
        if (br_eng != BR_ALL) {                          /* (1.0) the place in the engine's sounds */
            uint32_t pos, c = br_count(&pos);
            fmt_int(val, (int32_t)pos + 1);
            fmt_int(u + 1, (int32_t)c);
        }
        draw_column(0, "No.", val, u, VAL(0u), -1, ICON_NONE);
        draw_column(1, "ENG", br_eng == BR_ALL ? "ALL" : br_eng == NENGINES ? "USER" : eng_label(br_eng), "", VAL(1u), -1,
                    br_eng < NENGINES ? engine_icon(ENGINES[br_eng]->name) : ICON_NONE);   /* (1.0: the filter) */
        if (TUGBOAT_SYNTH)
            draw_column(2, "KIND", preset_kind(cur), "", VAL(2u), -1, kind_icon(preset_kind(cur)));   /* (26.1) KNOB 3 */
        else
            draw_column(2, "", "", "", C_HI, -1, ICON_AUTO);
        draw_column(3, "FAV", fav_has(fav_key()) ? "ON" : "--", "", VAL(3u), -1,
                    TUGBOAT_SYNTH && fav_has(fav_key()) ? ICON_K_FAV : ICON_NONE);   /* (0.7) KNOB 4 */
        return;
    }
    if (cur_page()->graph == GR_USER) {                  /* SLOT, then three GO buttons */
        int used = up_used(ui.uslot);
        up_slot_label(val, ui.uslot);
        draw_column(0, "SLOT", val, "", VAL(0u), (int32_t)ui.uslot * 1000 / (int32_t)(UP_SLOTS - 1u), ICON_AUTO);
        draw_column(1, "LOAD", TUGBOAT_SYNTH ? "TURN" : "--", "", used ? C_HI : C_DIM, -1, ICON_AUTO);
        draw_column(2, "ERASE", TUGBOAT_SYNTH ? "TURN" : "--", "", used ? C_HI : C_DIM, -1, ICON_AUTO);
        draw_column(3, "SAVE", TUGBOAT_SYNTH ? "TURN" : "--", "", C_HI, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->scope == SC_STEP) {                 /* (1.0, SLOOP 2.7.2) NOTES: NOTE PITCH LEN FORCE of the note under edit */
        const step_t *st = &TSEL->step[ui.cursor];
        char sn[8], sl[8], u[8], ln[8];
        int on = step_on(st);
        uint32_t k = on ? ui.note_k % st->n : 0u;
        fmt_int(sn, (int32_t)ui.cursor + 1);
        str_cpy(sl, "/", 8);
        fmt_int(sl + 1, TSEL->p[P_SLEN]);
        draw_column(0, "NOTE", sn, sl, VAL(0u), -1, ICON_AUTO);
        u[0] = 0;
        if (on) {
            note_name(val, st->note[k]);
            if (st->n > 1u) {                             /* a chord: which of its notes */
                fmt_int(u, (int32_t)k + 1);
                str_cpy(u + str_len(u), "/", 2);
                fmt_int(u + str_len(u), st->n);
            }
        } else {
            str_cpy(val, "--", 12);
        }
        draw_column(1, "PITCH", val, u, on ? VAL(1u) : C_DIM, -1, ICON_AUTO);
        if (on)
            fmt_int(ln, (int32_t)note_span(TSEL, ui.cursor));
        else
            str_cpy(ln, "--", 8);
        draw_column(2, "LEN", ln, on ? "STEP" : "", on ? VAL(2u) : C_DIM, -1, ICON_AUTO);
        draw_column(3, "FORCE", on ? FORCE_N[note_force(st, k)] : "--", "", on ? VAL(3u) : C_DIM, -1, ICON_AUTO);
        return;
    }
    for (c = 0; c < 4u; c++) {
        int16_t *vp;
        const param_desc_t *d = page_desc(cur_page(), c, &vp);
        if (!d || !d->label || d->label[0] == '-') {
            draw_column(c, "", "", "", C_HI, -1, ICON_AUTO);
            continue;
        }
        if (cur_page()->id[c] == G_INFO && cur_page()->scope == SC_GLOBAL && (fm1_ms / 1500u) % 3u) {
            /* 0.5.1, the crackle hunt: the column turns CPU (or USB) -> LATE -> PEAK every 1.5 s. LATE: audio halves
             * rendered too late since power-on (each one a click); PEAK: the worst half of the last 4.5 s, % of its
             * time (render + the USB audio nested in it; over 100: late) */
            static uint8_t peak_shown;
            if ((fm1_ms / 1500u) % 3u == 1u) {
                fmt_int(val, (int32_t)diag_late);
                draw_column(c, "LATE", val, "", diag_late ? C_HI : VAL(c), -1, ICON_AUTO);
                peak_shown = 0;
            } else {
                static uint32_t pk;
                if (!peak_shown)
                    pk = diag_peak, diag_peak = 0, peak_shown = 1;   /* (one window's worth, then afresh) */
                fmt_int(val, (int32_t)pk);
                draw_column(c, "PEAK", val, "%", VAL(c), -1, ICON_AUTO);
            }
            continue;
        }
        if (cur_page()->id[c] == G_INFO && cur_page()->scope == SC_GLOBAL && !usb.config) {   /* not connected: the
                                                       * USB status instead of the CPU (2.4: MIDI is MIDI OUT, ROUT is IN) */
            str_cpy(val, !usb.up ? "OFF" : usb.config ? "MIDI" : usb.setups ? "ENUM" : usb.sof_seen ? "BUS" : "WAIT", 12);
            unit = "USB";
            draw_column(c, "USB", val, unit, C_HI, -1, ICON_AUTO);
            continue;
        }
        if (cur_page()->id[c] == G_INFO && cur_page()->scope == SC_GLOBAL) {
            fmt_int(val, (int32_t)(song.cpu_q8 * 100u / 256u));
            unit = "%";
        } else {
            param_format(d, *vp, val, &unit);
        }
        const char *whole = d->fmt == F_ENUM && d->names ? desc_name(d, *vp) : val;
#if TUGBOAT_SYNTH
        column_of(c, d, vp, whole, unit);
#else
        draw_column(c, d->label, is_eng_name(whole) ? whole : val, unit, VAL(c), d->fmt == F_ENUM && d->max < 2 ? -1 : RATIO(d, *vp),
                    param_icon(d, *vp));
#endif
    }
}

#if TUGBOAT_SYNTH
/* A page's picture and its columns are drawn once as it starts to slide and packed into scratch RAM free at that time; from
 * there they only move. What does not fit is drawn every frame. A row is runs of one colour, a byte 16 colour + length when both
 * are under 15 / 16; length 0: it follows as a byte; colour 15: so do both; 0xFF: the row above again */
static uint16_t slide_pal[256] __attribute__((section(".lowram")));
UI_SMALL static void slide_pack(uint32_t k, uint32_t y0)
{
    uint8_t *q = (uint8_t *)wt_f;
    uint32_t n = slide.len, x, y, x0, c, i = 0;
    for (y = y0; y < cv_h; y++) {
        const uint16_t *p = cv_px + y * 240u;
        if (y > y0 && n < sizeof wt_f && !memcmp(p, p - 240, 480u)) {
            q[n++] = 0xFFu;
            continue;
        }
        for (x = 0; x < 240u;) {
            for (x0 = x, c = p[x]; x < 240u && p[x] == c; x++)
                ;
            if (i >= slide.npal || slide_pal[i] != c)
                for (i = 0; i < slide.npal && slide_pal[i] != c; i++)
                    ;
            if (i >= 256u || n + 3u > sizeof wt_f)
                return;
            if (i == slide.npal)
                slide_pal[slide.npal++] = (uint16_t)c;
            x0 = x - x0;
            if (i < 15u && x0 < 16u) {
                q[n++] = (uint8_t)(i << 4 | x0);
            } else {
                q[n++] = (uint8_t)((i < 15u ? i : 15u) << 4);
                q[n++] = (uint8_t)x0;
                if (i >= 15u)
                    q[n++] = (uint8_t)i;
            }
        }
    }
    slide.at[k] = slide.len;
    slide.len = (uint16_t)n;
}
static int slide_unpack(uint32_t k, int32_t y0)          /* into the band, where the clip is; 0: it is not there */
{
    const uint8_t *q = (const uint8_t *)wt_f + slide.at[k], *run = q, *r;
    int32_t y;
    if (slide.at[k] == 0xFFFFu || slide.used != wt_used)
        return 0;
    for (y = y0; y < cv_by + (int32_t)cv_h; y++) {
        int32_t x = cv_ox, end = cv_ox + 240;
        uint16_t *p = cv_px + (y - cv_by) * 240;
        int skip = y < cv_by;
        if (*q == 0xFFu)
            q++, r = run;
        else
            r = run = q;
        if (skip && r != q)
            continue;
        while (x < end) {
            uint32_t i = *r >> 4, n = *r++ & 15u;
            int32_t a = x, e;
            if (!n) {
                n = *r++;
                if (i == 15u)
                    i = *r++;
            }
            e = x += (int32_t)n;
            if (skip)
                continue;
            if (a < cv_x0)
                a = cv_x0;
            if (e > cv_x1)
                e = cv_x1;
            if (a < e) {
                uint16_t c = slide_pal[i];
                do
                    p[a] = c;
                while (++a < e);
            }
        }
        if (run == q)
            q = r;
    }
    return 1;
}
/* how much is drawn in each sixteenth of the picture: enough to tell one from another */
UI_SMALL static void slide_ink(uint32_t *n)
{
    uint32_t i, x, y;
    for (i = 0; i < 16u; i++)
        for (n[i] = 0, y = i / 8u * 50u + G_OY; y < i / 8u * 50u + G_OY + 50u; y += 3u)
            for (x = (i & 7u) * 30u; x < (i & 7u) * 30u + 30u; x += 2u)
                n[i] += cv_px[y * 240u + x] != 0;
}
/* a picture that also uses the value's place above it (else that changes at once and only the rest slides) */
UI_SMALL static uint32_t slide_full(void)
{
    uint32_t g = cur_page()->graph;
    return !ui.home && (g == GR_BROWSE || g == GR_SLOTS || g == GR_USER || g == GR_ROLL || g == GR_ENGS || g == GR_LOOP);
}
/* does the page change with this frame, and by a tab? */
UI_SMALL static int32_t slide_way(uint32_t t)            /* 0 .. 240, t ms after it began: quick off, slow in */
{
    int32_t q = t < SLIDE_MS ? (int32_t)(256u - t * 256u / SLIDE_MS) : 0, x = 240 - 240 * (q * q >> 8) * q / 65536;
    return x > 238 ? 240 : x;
}
UI_SMALL static void slide_tick(void)
{
    uint32_t hg = home_group();
    int same = slide.home == ui.home && !ui.brw_t, d = !same ? 0 : ui.home ? (int)hg - slide.hg :
            slide.page != ui.page && PAGES[slide.page].fam == cur_page()->fam ? (int)ui.page - slide.page : 0;
    if (d && scr_fast && slide.frame + 1u == ui.frame && !ui.menu) {
        slide.o_home = slide.home, slide.o_page = slide.page, slide.o_hg = slide.hg;
        slide.dir = d > 0 ? 1 : -1, slide.on = 1, slide.t0 = slide.t1 = fm1_ms - 16u;
        slide.still = 3, slide.len = slide.npal = 0, slide.used = wt_used;
        slide.at[0] = slide.at[1] = slide.at[2] = slide.at[3] = 0xFFFFu;   /* (two frames to look at the two pictures) */
    } else if (slide.on) {
        if (!same || d || slide.page != ui.page || (slide.still < 2u && fm1_ms - slide.t1 >= SLIDE_MS)) {
            slide.on = 0;                               /* there: from now on as it changes */
            ui.col[0][0] = ui.col[1][0] = ui.col[2][0] = ui.col[3][0] = 0;
            ui.graph_sig = ~graph_signature();
        } else if (slide.still == 3u) {
            slide.still = 2;
        } else if (slide.still == 2u) {
            slide.still = slide.look, slide.t1 = fm1_ms - 16u;
        }
    }
    slide.home = ui.home, slide.page = ui.page, slide.hg = (uint8_t)hg, slide.frame = ui.frame;
}
UI_SMALL static void cols_strip(void)                    /* the four columns in one strip: both pages' while sliding */
{
    uint32_t i;
    int old;
    slide.cols = 1;
    cv_begin(240, Y_SEP_END - Y_LABEL, C_BLACK);
    FT0;
    if (!slide.on)
        slide.ox = 0, draw_columns();
    else
        for (old = 3; old >= 0; old--) {                /* (the first frame packs the old ones, the second the new ones: 3, 2; 1, 0 put them in place) */
            if (old > 1 && slide.still != (uint32_t)old)
                continue;
            slide_page(old & 1);
            if (old > 1)
                slide.ox = 0, draw_columns(), slide_pack((uint32_t)old, 0), cv_begin(240, Y_SEP_END - Y_LABEL, C_BLACK);
            else if (slide_clip(0, 240), cv_x1 > cv_x0 && !slide_unpack(2u + (uint32_t)old, 0))
                draw_columns();
        }
    FT1(5);
    slide.cols = 0;
    cv_ox = cv_x0 = 0, cv_x1 = 240;
    for (i = 1; i < 4u; i++)
        cv_rect((int32_t)i * 60 - 1, 2, 1, Y_SEP_END - Y_LABEL - 2, C_LINE);
    cv_blit(0, Y_LABEL);
}
UI_SMALL static void slide_draw(void)
{
    static uint32_t ink[16];
    int old;
    uint32_t y, h, i;
    slide.x = slide_way(fm1_ms - slide.t0);
    cols_strip();
    if (slide.still > 1u) {
        old = slide.still == 3u;
        slide_page(old);
        if (old) {                                      /* how it looked, how it will: the same picture? */
            slide.full = slide_full();
            slide_page(0), slide.full |= slide_full(), slide_page(1);
        }
        slide.ox = 0;
        cv_begin(240, H_GRAPH, C_BLACK), slide_clip(0, 240), graph_content();
        cv_ox = cv_x0 = cv_oy = 0, cv_x1 = 240;
        slide_pack((uint32_t)old, slide.full ? 0u : G_OY);
        if (old) {
            slide_ink(ink);
        } else {
            uint32_t n[16], df = 0, all = 1;
            slide_ink(n);
            for (i = 0; i < 16u; i++)
                df += ink[i] > n[i] ? ink[i] - n[i] : n[i] - ink[i], all += ink[i] + n[i];
            slide.look = df * 12u < all;
            if (!slide.full) {                          /* (the value's place) */
                scr_drawn(0, Y_GRAPH, 240, G_OY);
                cv_send(0, Y_GRAPH, G_OY, cv_px);
            }
        }
        slide_page(0);
        return;
    }
    if (slide.still)
        return;
    slide.x = slide_way(fm1_ms - slide.t1);
    for (y = slide.full ? 0u : G_OY, h = slide.full ? 42u : 50u; y < H_GRAPH; y += h) {
        cv_band(y, y + h > H_GRAPH ? H_GRAPH - y : h);
        for (old = 1; old >= 0; old--) {
            slide_page(old), slide_clip(0, 240);
            if (cv_x1 > cv_x0 && !slide_unpack((uint32_t)old, slide.full ? 0 : G_OY))
                graph_content();
        }
        cv_oy = 0;
        cv_blit(0, Y_GRAPH + y);
    }
    slide_page(0);
}
#endif

/* the UI's timers, once a frame whatever the screen (a message, the BPM highlight, an armed GO, the
 * white value of the knob just turned) */
UI_SMALL static void ui_timers(void)
{
    if (ui.msg_t)
        ui.msg_t--;
    if (ui.bpm_t)
        ui.bpm_t--;
#if TUGBOAT_SYNTH
    if (ui.brw_t && !--ui.brw_t)
        find_left();
#endif
    if (ui.arm_t && !--ui.arm_t)
        ui.arm = 0;
    if (ui.hot_t)
        ui.hot_t--;
    if (ui.alg_t)
        ui.alg_t--;
}

static void km_draw(uint32_t layer);            /* ui_keys.c */
static int km_layer(uint32_t layer);
static void km_key(uint32_t layer, uint32_t k, uint32_t down);
static void km_knobs(uint32_t layer);
static uint32_t km_mask(uint32_t layer, uint32_t *on);
static void km_begin(void);
static void km_undo(int redo, int loop);
static void loop_del(uint32_t l);
static void vis_draw(void);                     /* ui_vis.c */
static int vis_shown(void);
static uint8_t vis_on, vis_shown_last, vis_name_t;   /* the visualiser (ui_vis.c): on, drawn last frame, its name's time */
#if TUGBOAT_SYNTH
#include "vg.c"                                         /* the logo's vectors */
#include "ui_frame.c"                                   /* 26.1: the frame every screen shares */
#endif
#if TUGBOAT_SYNTH
UI_SMALL static void home_foot(const char *hint)        /* HOME's tabs and foot */
{
    uint8_t id[4];
    const char *nm = "";
    uint16_t ic[HG_MAX];
    uint32_t g, n = home_groups(255u, id, &nm);
    for (g = 0; g < n; g++) {                           /* (the engine's own groups: its icon, numbered) */
        home_groups(g, id, &nm);
        ic[g] = (uint16_t)(!g || str_eq(nm, "ENV") || str_eq(nm, "FX") ? tab_icon(nm)
                                                                       : engine_icon(ENGINES[home_eng()]->name) + (uint32_t)('0' + g) * 256u);
    }
    home_groups(home_group(), id, &nm);
    frame_foot(n, home_group(), ic, home_group() ? nm : "MAIN", hint);
}
#endif
UI_SMALL static void ui_draw_all(void)
{
#if TUGBOAT_SYNTH
    fx_wake();
#endif
    ui.frame++;
    if (!ui.home && page_hidden(ui.page)) {            /* (0.6: the sound left FMX on one of its pages) */
        ui.page = (uint8_t)page_first(PAGES[ui.page].fam);
        page_entered();
    }
    pads_tick();
    if (rec_go) {                                       /* the take started: say so (Tugboat: the top bar's red disc does) */
        rec_go = 0;
        if (!TUGBOAT_SYNTH)
            ui_message("RECORDING");
    }
    if (ft_bars) {                                      /* a free take closed: the loop it made */
        char m[24];
        uint32_t n = ft_bars;
        ft_bars = 0;
        if (n == 0xFFu) {
            ui_message("TAKE DROPPED");
        } else {
            str_cpy(m, "LOOP ", sizeof m);
            fmt_int(m + 5, (int32_t)n);
            str_cpy(m + str_len(m), n == 1u ? " BAR " : " BARS ", 7);
            fmt_int(m + str_len(m), song.g[G_BPM]);
            str_cpy(m + str_len(m), " BPM", sizeof m - str_len(m));
            ui_message(m);
        }
    }
    if (er_flash) {                                     /* EDIT + key took something out */
        er_flash = 0;
        if (!ui.msg_t)
            ui_message("ERASED");
    }
    if (!ui.menu && (ui.layer != LY_PLAY || ui.hold_kind)) {   /* a layer held / a hold to confirm */
        if (ui.hold_kind)
            hold_screen_draw();
#if TUGBOAT_SYNTH
        else if (km_layer(ui.layer))
            km_draw(ui.layer);
#endif
        else
            layer_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
#if TUGBOAT_SYNTH
    if ((rec_wait || ft_on || lp_first) && !ui.menu) {  /* REC: the loop, until the take is closed */
        loop_screen("REC", ui.brw_t ? "" /* (another sound: its name) */ : ft_on ? "~R LOOP IT  ~L DROP" : lp_first ? "~R LOOP IT" : "~L GO  ~R CANCEL");
        ui_timers();
        ui.force = 0;
        return;
    }
#endif
    if (layer_shown) {                                  /* back to the page */
        layer_shown = 0;
        scr_clear(0, 0, 240, 240);
        ui.force = 1;
    }
    if ((rec_wait || ft_on) && !ui.menu && !on_song_page()) {   /* armed / free take */
        rec_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (rec_shown) {                                    /* back to the page */
        rec_shown = 0;
        scr_clear(0, 0, 240, 240);
        ui.force = 1;
    }
#if FELUCCA_ARRANGER
    if (!ui.menu && on_song_page()) {
        song_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
#endif
    if (ui.menu) {
        draw_menu();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (vis_shown()) {                                  /* the visualiser over the TRACKS screen */
        vis_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (vis_shown_last) {                               /* back from it */
        vis_shown_last = 0;
        vis_on = 0;
        scr_clear(0, 0, 240, 240);
        ui.force = 1;
    }
    if (!ui.home && cur_page()->scope == SC_TRK) {
        studio_tracks_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    if (on_drum_page()) {
        drum_screen_draw();
        ui_timers();
        ui.force = 0;
        return;
    }
    cursor_fix();
#if TUGBOAT_SYNTH
    if (ui.brw_t && scr_fast) {                         /* the list was open before: a new sound changes what it changes, not the whole screen */
        static uint32_t open;
        if (ui.force && open + 1u == ui.frame && scr_pp >= SCR_END)
            ui.force = 0, ui.graph_sig = 0;
        open = ui.frame;
    }
#endif
    if (ui.force && scr_pp >= SCR_END)
        draw_frame();
    else if (scr_zone(Y_HEAD, H_HEAD))                  /* (the line under the title, from the left) */
        scr_fill(0, H_HEAD, (uint32_t)(240 - 240 * scr_left(SCR_HEAD, scr_p) / 256), 1, C_LINE);
    felucca_dbg.stage = 3;
    FT0;
#if TUGBOAT_SYNTH
    if (ui.brw_t) {
        frame_head("", !ui.brw_eng ? "SOUNDS" : find_by == FB_SYNTH ? "SYNTHS" : find_by == FB_KIND ? "KINDS" : "MINE");
    } else if (ui.home) {
        uint8_t id[4];
        const char *nm = "HOME";
        (void)id, (void)nm;
        frame_head("", "HOME");
    }
    else
        {
        const char *b = FAM_NAME[cur_page()->fam % FAM_COUNT];
        frame_head("", b[0] ? b : page_name(cur_page()));   /* the button; the page's name is in its tab */
    }
#else
    draw_head();
#endif
    felucca_dbg.stage = 4;
    FT1(6);
#if TUGBOAT_SYNTH
    slide_tick();
    if (scr_pp < SCR_END) {
        if (scr_zone(Y_LABEL, Y_SEP_END - Y_LABEL))
            cols_strip();
    } else if (!slide.on)                               /* (sliding: below, once the tabs are on their way) */
#endif
        draw_columns();
    felucca_dbg.stage = 5;
#if TUGBOAT_SYNTH
    if (!slide.on)
#endif
        draw_graph();
    int find = TUGBOAT_SYNTH && ui.brw_t != 0;                           /* (before the timers: head, list and tabs change in one frame) */
    ui_timers();
    felucca_dbg.stage = 6;
#if TUGBOAT_SYNTH
    {
    FT0;
    if (find) {                                       /* (the list: SELECT's tabs are how it is grouped) */
        static const char *const T[FB_N] = {"SYNTH", "KIND", "MINE"};
        const uint16_t ic[FB_N] = {ICON_KEYS, (uint16_t)kind_icon("BASS"), (uint16_t)kind_icon("FAV")};
        frame_foot(find_tabs(), find_by, ic, T[find_by], "");
    } else if (ui.home) {
        home_foot("");
    } else {
        uint8_t idx[24];
        uint32_t at = 0, n = fam_pages(cur_page()->fam, idx, NELEM(idx), &at);
        frame_foot(n, at, page_tabs(idx, n), tab_name(cur_page()), "");
    }
    FT1(7);
    }
    if (slide.on) {
        slide_draw();
        if (slide.still == 1u)
            draw_graph();
    }
#else
    draw_foot();
#endif
    ui.force = 0;
}
UI_SMALL static void ui_draw(void)
{
#if TUGBOAT_SYNTH
    uint32_t forced;
    scr_pp = scr_p;
    if (scr_p < SCR_END && (!ui.home || ui.menu || ui.brw_t || ui.layer != LY_PLAY || ui.hold_kind || home_group() || rec_wait || ft_on || lp_first))
        scr_p = scr_pp = SCR_END, ui.force = 1, scr_clear(0, 0, 240, 240);   /* (already busy with it: another screen, at once) */
    if (scr_p < SCR_END) {                              /* from the logo to the first screen (main.c, gfx.c); a slow frame does not make it jump */
        uint32_t t = fm1_ms - scr_ms;
        scr_ms = fm1_ms;
        scr_p += t > 20u ? 17u : t;
        scr_p = scr_p < SCR_END ? scr_p : SCR_END;
        ui.force = 1;
    }
    forced = ui.force;
    ui_draw_all();
    tabs_tick(forced);
#else
    ui_draw_all();
#endif
    scr_end();
}
