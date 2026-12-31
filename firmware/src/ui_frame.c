/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: the frame every screen of the instrument shares:
 *   rows   0..19  the button and its page (or what the keys do while a button is held); playing, tempo, battery
 *         21..35  this button's pages as icons, the one shown lit (SELECT)
 *         37..95  KNOB 1..4: name, what it does as a picture (ui_knob.c), value (ui_draw.c draw_column)
 *         98..121 the readout: the knob turned last, name and value, always in this place
 *        122..221 one picture
 *        222..239 the sound (HOME: synth, kind, number), what the keys do, or a message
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

/* the top bar's gauges, 62 x 11 at 149, 3: the loudspeaker and the level, a gap, the voices and the chip. Left and right, before the volume knob: the sound itself, the same at every volume (6 dB in 3 pixels, 32 dB; up at once, down
 * 20 dB in 0.25 s); a loudspeaker, the volume: its three waves (turned, the foot says it as a number); a dot for every voice this
 * sound may use, lit while it sounds, half lit once its key is up; a chip, filled as far as the sound takes of its time (the
 * worst 6 ms of the last ones): orange from 85 %, red from 95 %, where it would crackle */
#define METER_W 16
#define GAUGE_W 62
#define GAUGE_X 149   /* (.. 210; the tempo before it, up to 142; the battery from 217) */
#define GAUGE_Y 3     /* (everything in the bar is centred on row 8) */
static struct { int32_t px[2]; uint32_t vol, cpu, voc, held, ring, sig, was; } gauge;   /* what they show; was: as on the screen */
UI_SMALL static void gauge_tick(void)
{
    static int16_t lv[2];                               /* shown, 1/16 pixel */
    static uint16_t cpu;                                /* shown, 1/16 % */
    static uint8_t said = 0xFFu, dir;
    uint32_t c, i, k, w = scope_w, vol;
    int32_t px[2];
    for (vol = 0; vol < 64u && (vol + 1u) * (vol + 1u) <= song.master_q12; vol++)   /* (master_q12: the knob squared, up to 4092) */
        ;
    vol = vol * 100u / 63u, vol = vol > 100u ? 100u : vol;
    if (said == 0xFFu) {
        said = (uint8_t)vol;
    } else if (vol > said + 2u || vol + 2u < said || (vol != said && ui.vol_t && (vol > said) == dir)) {   /* (a small step back: the knob's own noise) */
        char t[8];
        fmt_int(t, (int32_t)vol);
        if (!ui.menu)
            ui_say("VOLUME ", t);
        dir = vol > said, said = (uint8_t)vol, ui.vol_t = 40;
    }
    if (ui.vol_t)
        ui.vol_t--;
    for (c = 0; c < 2u; c++) {
        const int16_t *b = c ? scope_bufr : scope_buf;
        int32_t pk = 0, to;
        for (i = 1; i <= SCOPE_N; i += 2u) {            /* (the last 23 ms) */
            int32_t a = b[(w - i) & (SCOPE_N - 1u)];
            a = a < 0 ? -a : a;
            pk = a > pk ? a : pk;
        }
        for (k = 0; pk && pk < 16384; k++)              /* octaves under full, then within one */
            pk <<= 1;
        to = pk ? (METER_W - 3) * 16 - (int32_t)k * 48 + ((pk - 16384) * 3 >> 10) : 0;
        lv[c] = (int16_t)(to >= lv[c] ? to : lv[c] - 11 > to ? lv[c] - 11 : to);
        lv[c] = lv[c] < 0 ? 0 : lv[c];
        px[c] = (lv[c] + 8) >> 4;
    }
    vol = (vol * 12u + 50u) / 100u;
    i = diag_peak_ui, diag_peak_ui = 0;
    i = (i > 100u ? 100u : i) * 16u;
    cpu = (uint16_t)(i >= cpu ? i : cpu - (cpu - i + 31u) / 32u);   /* (up at once, down in about a second) */
    k = (cpu + 8u) >> 4;
    gauge.px[0] = px[0], gauge.px[1] = px[1], gauge.vol = vol, gauge.cpu = k;
    gauge.voc = gauge.held = gauge.ring = 0;
    if (!is_drum(TSEL)) {
        const track_t *t = TSEL;
        i = voice_mode(t);
        gauge.voc = i == V_MONO || i == V_LEGATO ? 1u : trk_nvoice(t);
        for (i = 0; i < NVOICE; i++)
            if (t->v[i].active && t->v[i].stage != 4u) {
                if (t->v[i].gate)
                    gauge.held++;
                else
                    gauge.ring++;
            }
#if NPOLY > 8                                           /* (eight dots at most) */
        gauge.held = (gauge.held * 8u + NPOLY - 1u) / NPOLY, gauge.ring = (gauge.ring * 8u + NPOLY - 1u) / NPOLY, gauge.voc = (gauge.voc * 8u + NPOLY - 1u) / NPOLY;
#endif
    }
    gauge.sig = 1u + (uint32_t)px[0] + (uint32_t)px[1] * 64u + vol * 4096u + ((k * 7u + 50u) / 100u) * 65536u + (k >= 85u) * 1048576u + (k >= 95u) * 2097152u;
    gauge.sig = gauge.sig * 16777619u ^ (gauge.voc | gauge.held << 8 | gauge.ring << 16);
}
UI_SMALL static void gauge_draw(int32_t x, int32_t y)
{
    uint32_t c, i, k = gauge.cpu;
    gauge.was = gauge.sig;
    for (c = 0; c < 2u; c++) {
        cv_rr(x + 14, y + 1 + (int32_t)c * 5, METER_W, 4, C_LINE);
        if (gauge.px[c]) {                              /* green, yellow from -12 dB, red from -3 */
            int32_t n = gauge.px[c], yy = y + 1 + (int32_t)c * 5;
            cv_rr(x + 14, yy, n, 4, n > 14 ? VU_RED : n > 10 ? VU_YEL : VU_GRN);
            if (n > 14)
                cv_rect(x + 24, yy, 4, 4, VU_YEL);
            if (n > 10)
                cv_rect(x + 15, yy, 9, 4, VU_GRN), cv_rect(x + 14, yy + 1, 1, 2, VU_GRN);
        }
    }
    cv_rect(x, y + 4, 2, 3, C_GRAY);               /* the loudspeaker, its waves the volume (0: a cross) */
    cv_rect(x + 2, y + 3, 1, 5, C_GRAY);
    cv_rect(x + 3, y + 2, 1, 7, C_GRAY);
    for (i = 0; i < 3u && gauge.vol; i++) {
        int32_t n = (int32_t)gauge.vol - (int32_t)i * 4, a = (int32_t)i;
        uint16_t w = n >= 3 ? C_HI : n > 0 ? C_AMB : C_LINE;
        cv_rect(x + 5 + a * 2, y + 4 - a, 1, 3 + a * 2, w);
        if (a)
            cv_rect(x + 4 + a * 2, y + 3 - a, 1, 1, w), cv_rect(x + 4 + a * 2, y + 7 + a, 1, 1, w);
    }
    for (i = 0; i < 5u && !gauge.vol; i++)
        cv_rect(x + 5 + (int32_t)i, y + 3 + (int32_t)i, 1, 1, C_WHERE), cv_rect(x + 5 + (int32_t)i, y + 7 - (int32_t)i, 1, 1, C_WHERE);
    for (i = 0; i < gauge.voc && i < 8u; i++)           /* the voices: four and four */
        cv_rect(x + 38 + (int32_t)(i & 3u) * 3, y + 1 + (int32_t)(i >> 2) * 5, 2, 4,
                i < gauge.held ? C_HI : i < gauge.held + gauge.ring ? C_AMB : TE_DIM[0]);
    for (i = 0; i < 3u; i++) {                          /* the chip: its pins, its case, how full */
        cv_rect(x + 54 + (int32_t)i * 2, y, 1, 11, C_GRAY);
        cv_rect(x + 51, y + 3 + (int32_t)i * 2, 11, 1, C_GRAY);
    }
    cv_rect(x + 52, y + 1, 9, 9, C_GRAY);
    cv_rect(x + 53, y + 2, 7, 7, C_BLACK);
    i = (k * 7u + 50u) / 100u;
    cv_rect(x + 53, y + 9 - (int32_t)i, 7, (int32_t)i, k >= 95u ? TE_RED : k >= 85u ? C_WHERE : C_HI);
}

UI_SMALL static void frame_head1(const char *a, const char *b);
/* the gauges alone, the title bar as it is */
UI_SMALL static void frame_gauge(void)
{
    if (gauge.sig != gauge.was) {
        cv_begin(GAUGE_W, 11, C_BLACK);
        gauge_draw(0, 0);
        cv_blit(GAUGE_X, Y_HEAD + GAUGE_Y);
    }
}
UI_SMALL static void frame_head(const char *a, const char *b)
{
    gauge_tick();
    frame_head1(a, b);                                  /* (drawn again: with the gauges in it) */
    frame_gauge();
}
/* while a list rolls: the bar on top in one frame, the foot in the next (0, 1), so that neither makes the list late */
static int frame_later(uint32_t k) { return ui.brw_t && scr_fast && !ui.force && (ui.frame & 1u) != k; }
/* a, then b lit: "FX" "DELAY" (a page named as its button: once) */
UI_SMALL static void frame_head1(const char *a, const char *b)
{
    char t[8];
    uint32_t i, rec = song.rec != 0u || rec_wait;
    uint32_t sig = str_hash(str_hash(7u + (uint32_t)song.playing * 3u + rec * 5u + (ui.bpm_t != 0) * 31u, a), b) +
                   (uint32_t)song.g[G_BPM] * 101u + (uint32_t)batt_shown() * 7777u + (ly_lock != LY_PLAY) * 99991u;
    int32_t x = 4, k, lvl = batt_shown(), kb = ext_kb != 0u;
    if (kb)
        ext_kb--;
    sig += (uint32_t)kb * 13u;
    if (!(ui.force && scr_zone(Y_HEAD, H_HEAD)) && sig == ui.head_sig)
        return;
    if (frame_later(0))
        return;
    ui.head_sig = sig;
    cv_begin(240, H_HEAD, C_BLACK);
    gauge_draw(GAUGE_X, GAUGE_Y);
    for (i = 0; a[i] && a[i] == b[i]; i++)
        ;
    if (((ui.home || ui.brw_t) && !ui.menu && ui.layer == LY_PLAY) || ui.layer == LY_HOME) {    /* HOME, the list of sounds: the tug */
        int32_t m[6];
        vg_xform(m, (25 << 16) / 240, 0, 32768, 120 * 4, 176 * 4, 14 * 16, 17 * 16);
        vg_draw_n(VG_MARK, m, VG_MARK_BOAT);
        x = 30;
    } else {                                            /* a button's pages: their picture (assets/brand/pages.svg) for its name */
        const char *nm = str_eq(b, "LOOP") ? b : a[0] ? a : b;
        uint32_t p;
        for (p = 0; p < NELEM(VG_PAGE) && !str_eq(VG_PAGE[p].name, str_eq(nm, "SEQ") ? "LOOP" : nm); p++)
            ;
        if (p < NELEM(VG_PAGE)) {
            int32_t m[6];
            vg_xform(m, 32768, 0, 32768, ((int32_t)p * VG_PAGE_STEP + 24) * 4, 15 * 4, 14 * 16, 9 * 16);
            vg_draw_n(VG_PAGE[p].d, m, 255u);
            x = 30, i = str_len(a);
        }
    }
    if (a[i])                                           /* ("ENV" "ENV 2": once) */
        x = cv_text(x, 1, &FONT_S, a, C_GRAY) + 8;
    x = cv_text(x, 1, &FONT_S, ly_lock != LY_PLAY ? "LOCKED" : b, ly_lock != LY_PLAY ? C_WHERE : C_HI);   /* (up to 104: the marks) */
    fmt_int(t, song.g[G_BPM]);
    text_r(142, 1, t, ui.bpm_t ? C_WHITE : C_GRAY);
    k = 142 - text_w(&FONT_S, t) - 12;                  /* right before the tempo: the triangle, playing; a red disc, recording; a red ring, armed */
    if (kb && x < k - 20) {                             /* a keyboard is connected: four white keys, three black */
        cv_rr(k - 18, 3, 14, 10, C_GRAY);
        for (i = 0; i < 3u; i++)
            cv_rect(k - 15 + (int32_t)i * 3, 3, 2, 6, C_BLACK), cv_rect(k - 15 + (int32_t)i * 3, 9, 1, 4, C_BLACK);
    }
    if (rec) {
        te_disc(k + 4, 8, 4, TE_RED);
        if (!song.playing)
            te_disc(k + 4, 8, 2, C_BLACK);
    } else if (song.playing)
        for (i = 0; i < 7u; i++)
            cv_rect(k + 1 + (int32_t)i, 4 + (int32_t)(i * 2u / 3u), 1, 9 - 2 * (int32_t)(i * 2u / 3u), C_HI);
    cv_rr(217, 4, 17, 9, C_GRAY);
    cv_rr(218, 5, 15, 7, C_BLACK);
    cv_rect(234, 6, 2, 5, C_GRAY);
    for (k = 0; k < lvl; k++)
        cv_rect(219 + k * 5, 6, 3, 5, lvl == 1 && batt_level() <= 1 ? C_WHERE : C_HI);
    cv_blit(0, Y_HEAD);
}

/* a button's pages under the title, an icon a page, the one shown lit and with its name: how far SELECT is and what comes next. They
 * share the whole width; the S on the left: SELECT turns them. Over TABS_MAX (FMX): the first or the last ones, an arrow where there are more. ic: tab_icon; 0: a number each */
#define TABS_MAX 12u
static struct { uint16_t ic[24]; char nm[16]; uint32_t n, at; int32_t pos, w; uint8_t num, go, drawn, sel; } tabs;   /* as shown; pos: where the lit one is, Q8; w: its width, Q8 */
UI_SMALL static int32_t glide(int32_t d, int32_t end) { return d > end || d < -end ? d / 2 : 0; }   /* what is left of a way after a frame */
UI_SMALL static void tabs_draw(uint32_t n, uint32_t at, const uint16_t *ic, const char *nm);
UI_SMALL static void frame_tabs(uint32_t n, uint32_t at, const uint16_t *ic, const char *nm)
{
    uint32_t i, sel = n > 1u && ui.layer == LY_PLAY && !(rec_wait || ft_on || lp_first), same = tabs.n == n && tabs.num == (ic == 0) && n > 1u && n <= TABS_MAX && tabs.sel == sel;
    for (i = 0; ic && i < n && i < NELEM(tabs.ic); i++)
        same &= tabs.ic[i] == ic[i], tabs.ic[i] = ic[i];
    if (!same)
        tabs.pos = (int32_t)at * 256, tabs.w = 0;       /* another button's: there at once */
    tabs.n = n, tabs.at = at, tabs.num = ic == 0, tabs.drawn = 1, tabs.sel = (uint8_t)sel;
    str_cpy(tabs.nm, nm, sizeof tabs.nm);
    tabs_draw(n, at, ic, nm);
}
/* every frame: the lit tab on its way */
UI_SMALL static void tabs_tick(uint32_t forced)
{
    if (forced && !tabs.drawn)
        tabs.n = 0, tabs.go = 0;                        /* (a screen without tabs) */
    if (tabs.go && !tabs.drawn && !vis_shown_last)
        tabs_draw(tabs.n, tabs.at, tabs.num ? 0 : tabs.ic, tabs.nm);
    tabs.drawn = 0;
}
UI_SMALL static void tabs_draw(uint32_t n, uint32_t at, const uint16_t *ic, const char *nm)
{
    uint32_t i, all = ic || n > 1u ? n : 0u, from = 0, right = tabs.sel ? 17u : 0u, x0 = 0, room, w0, lit, rest;
    n = all > TABS_MAX ? TABS_MAX - 1u : all;
    if (all > n)
        from = at < n ? 0u : all - n, x0 += from ? 8u : 0u;
    room = (all > n ? 232u : 240u) - right;
    w0 = n ? room / n : room;
    lit = nm[0] ? (uint32_t)text_w(&FONT_S, nm) + 24u : 0u;
    lit = lit > w0 ? lit : w0;
    rest = n > 1u ? (room - lit) * 16u / (n - 1u) : 0u;                              /* the others: as wide as each other, Q4 */
    tabs.pos = (int32_t)at * 256 + (all > n ? 0 : glide(tabs.pos - (int32_t)at * 256, 12));
    tabs.w = (int32_t)lit * 256 + (tabs.w ? glide(tabs.w - (int32_t)lit * 256, 256) : 0);
    tabs.go = tabs.pos != (int32_t)at * 256 || tabs.w != (int32_t)lit * 256;
    cv_begin(240, H_TABS, C_BLACK);
    if (right)                                          /* (SELECT is at the right) */
        knob_badge(225, 0, ICON_KNOB_S, C_HI);
    for (i = 0; i <= n; i++) {                          /* the others where they are now, then the lit one over them */
        uint32_t p = i < n ? from + i : at, on = i == n, icon = ic ? ic[p] & 255u : 255u;
        int32_t f = tabs.pos - (int32_t)from * 256, l = (int32_t)(rest >> 4), q = clamp((int32_t)i * 256 - f, 0, 256), a, w, x, in;
        char t[2] = {(char)(ic ? ic[p] >> 8 : '1' + p), 0};
        uint16_t c = on ? C_BLACK : C_GRAY, bg = on ? C_HI : C_BLACK;
        if (!n || (p == at && !on))
            continue;
        a = (int32_t)x0 + (on ? (int32_t)(rest * (uint32_t)f / 256u / 16u) : (int32_t)(i * rest / 16u) + (((int32_t)lit - l) * q >> 8));
        w = (on ? tabs.w >> 8 : l) - 1;
        if ((icon != 255u && w < 23) || (on && nm[0]))                               /* (the name has the number) */
            t[0] = 0;
        in = (icon != 255u ? 12 : 0) + (t[0] ? 8 : 0) + (on && nm[0] ? text_w(&FONT_S, nm) + (icon != 255u ? 3 : 0) : 0);
        x = a + (w - in) / 2;
        if (on)
            cv_rr(a, 0, w, H_TABS, C_HI);
        if (icon != 255u)
            cv_icon_on(x, 1, icon, c, bg), x += 12;
        if (t[0])
            cv_text(x, 0, &FONT_S, t, c), x += 8;
        if (on && nm[0])
            cv_text(x + (icon != 255u ? 3 : 0), 0, &FONT_S, nm, c);
    }
    for (i = 0; all > n && i < 4u; i++)                 /* more this way */
        cv_rect(from ? 5 - (int32_t)i : 234 - (int32_t)right + (int32_t)i, 4 + (int32_t)i, 1, 7 - 2 * (int32_t)i, C_HI);
    cv_blit(0, H_HEAD + 1);
}
/* a page's name in its tab: "DEST", not "ENV DEST": the title says which button's it is */
UI_SMALL static const char *tab_name(const page_t *pg)
{
    const char *f = FAM_NAME[pg->fam % FAM_COUNT], *b = page_name(pg);
    uint32_t i;
    for (i = 0; f[i] && f[i] == b[i]; i++)
        ;
    return !f[i] && b[i] == ' ' && b[i + 1u] > '9' ? b + i + 1u : b;
}
/* the icons of the pages idx (fam_pages) */
UI_SMALL static const uint16_t *page_tabs(const uint8_t *idx, uint32_t n)
{
    static uint16_t ic[24];
    uint32_t i;
    for (i = 0; i < n && i < NELEM(ic); i++) {
        const page_t *pg = &PAGES[idx[i]];
        ic[i] = (uint16_t)(pg->scope == SC_ENGINE ? (pg->id[0] == P_E0 ? engine_icon(ENGINES[TSEL->eng_req % NENGINES]->name) : TAB(255u, '2'))
                                                  : tab_icon(pg->title));
    }
    return ic;
}
static const char *fx_long_name(int32_t ty);             /* ui_panel.c; 0: none */
/* what ALGORITHM turns on this page: the effect, the layout, the filter, the operator ..; else the synth, or the list's group. Its
 * name (short: when the whole one is too wide), its picture (ICON_NONE: none) */
UI_SMALL static uint32_t alg_what(char *b, uint32_t size, uint32_t whole)
{
    const page_t *pg = cur_page();
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    int16_t *vp = 0;
    uint32_t id = 0;
    const param_desc_t *d = ui.home || ui.brw_t ? 0 : page_alg(pg, &vp, &id);
    b[0] = 0;
    if ((loop_page() || ui.layer == LY_STEP) && loop_state() >= 3u) {   /* the looper's track */
        str_cpy(b, loop_sel() ? "TRACK " : "KEYS", size);
        if (loop_sel())
            fmt_int(b + 6, (int32_t)loop_sel());
        return ICON_NONE;
    }
    if (d && vp && d->max > d->min) {
        char v[12];
        const char *u, *nm;
        if (pg->scope == SC_GLOBAL && id >= G_FX1T && id <= G_FX4T) {   /* an effect */
            nm = *vp == FT_OFF ? "EMPTY" : whole && fx_long_name(*vp) ? fx_long_name(*vp) : N_FXT[clamp(*vp, 0, FT_N - 1)];
            str_cpy(b, nm, size);
            return *vp == FT_OFF ? (uint32_t)ICON_NONE : icon_for_label(N_FXT[clamp(*vp, 0, FT_N - 1)]);
        }
        param_format(d, *vp, v, &u);
        if (d->fmt != F_ENUM || !d->names)              /* (a number: of what) */
            str_cpy(b, d->label, size), str_cpy(b + str_len(b), " ", 2);
        str_cpy(b + str_len(b), d->fmt == F_ENUM && d->names ? desc_name(d, *vp) : v, size - str_len(b));
        return d->fmt == F_ENUM && d->names && id != G_FXLAY ? param_icon(d, *vp) : (uint32_t)ICON_NONE;
    }
    if (find_by != FB_SYNTH) {
        uint32_t total, cur = preset_pos(&total);
        str_cpy(b, find_name(find_group()), size);
        return kind_icon(find_by == FB_KIND ? preset_kind(cur) : "FAV");
    }
    str_cpy(b, e->name, size);
    return engine_icon(e->name);
}
/* the foot: at the left end what PRESETS turns: the sound, at the right end what ALGORITHM turns (HOME has its name large: which one of how many) */
UI_SMALL static void frame_foot(uint32_t n, uint32_t at, const uint16_t *ic, const char *tab, const char *hint)
{
    char nm[24], al[20], oc[4];
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    uint32_t sig, i, icon, home = (ui.home || ui.brw_t) && ui.layer == LY_PLAY && !hint[0] && !rec_wait, mark = hist_cmp_on ? 2u : hist_edited != 0;
    uint32_t fl = home ? (uint32_t)(TSEL->p[P_AMODE] != 0) | (uint32_t)(TSEL->p[P_AHOLD] != 0) << 1 | (uint32_t)(TSEL->p[P_CHORD] != 0) << 2 : 0u;
    int32_t x, r;
    nm[0] = oc[0] = 0;
    if (home) {
        uint32_t k, pos, own = find_sounds(~0u, &k, &pos);   /* (26.1: among its group's, as PRESETS turns them) */
        if (pos >= own && !ui.brw_t)
            find_left(), own = find_sounds(~0u, &k, &pos);
        if (pos < own) {
            fmt_int(nm, (int32_t)pos + 1);
            str_cpy(nm + str_len(nm), "/", 2);
        }
        fmt_int(nm + str_len(nm), (int32_t)own);
        if (pos >= own)                                 /* (a new sound is none of them: only how many there are) */
            str_cpy(nm + str_len(nm), own == 1u ? " SOUND" : " SOUNDS", 8);
        if (song.octave)
            oc[0] = song.octave > 0 ? '+' : '-', oc[1] = (char)('0' + (song.octave < 0 ? -song.octave : song.octave)), oc[2] = 0;
    } else if ((loop_page() || ui.layer == LY_STEP) && loop_sel()) {             /* the looper: the chosen track's sound */
        const track_t *t = loop_trk();
        if (user_of(t) < UP_SLOTS)
            up_name(user_of(t), nm);
        else if (ENGINES[t->eng_req % NENGINES]->npresets)
            str_cpy(nm, preset_name(t->eng_req, t->preset), sizeof nm);
    } else if (user_of(TSEL) < UP_SLOTS)
        up_name(user_of(TSEL), nm);
    else if (e->npresets)
        str_cpy(nm, preset_name(TSEL->eng_req, TSEL->preset), sizeof nm);
    /* as the knobs are: PRESETS at the left with the sound and what else there is to say, ALGORITHM at the right */
    if (home && mark == 2u)
        str_cpy(nm, "ORIGINAL", sizeof nm);
    r = 23 + text_w(&FONT_S, nm) + (oc[0] ? text_w(&FONT_S, oc) + 6 : 0);
    for (i = 0; i < 3u; i++)
        r += fl >> i & 1u ? 14 : 0;
    icon = alg_what(al, sizeof al, 1u);
    if (!ui.alg_t && text_w(&FONT_S, al) > 200 - r)     /* (turned: the whole foot is its) */
        icon = alg_what(al, sizeof al, 0u);
    sig = str_hash(str_hash(str_hash(str_hash(str_hash(n * 31u + at + icon * 1009u + mark * 65537u + fl * 3001u + (ui.alg_t != 0) * 8191u + (ui.vol_t != 0) * 77u, tab), hint), nm), al), oc) +
          (ic && n ? ic[0] + ic[n - 1u] * 257u : 0u) + (ui.msg_t ? str_hash(7u, ui.msg) : 0u);
    int chg = sig != ui.foot_sig;
    if (chg && frame_later(1))
        return;
    ui.foot_sig = sig;
    if (chg || (ui.force && scr_zone(Y_TABS, H_TABS)))
        frame_tabs(n, at, ic, tab);
    if (!chg && !(ui.force && scr_zone(Y_FOOT, H_FOOT)))
        return;
    cv_begin(240, H_FOOT, C_BLACK);
    if (ui.msg_t) {
        x = 4;
        if (ui.vol_t && ui.msg[0] == 'V' && ui.msg[1] == 'O' && ui.msg[2] == 'L')
            knob_badge(0, 1, ICON_KNOB_M, C_WHITE), x = 20;
        cv_text(x, 1, &FONT_S, ui.msg, C_WHITE);
    } else if (hint[0]) {
        hint_text(hint[0] == '~' ? 0 : 4, 1, hint, C_GRAY, 1);
        if (ui.layer == LY_STEP && loop_state() >= 3u) {    /* (the looper, SEQ held: ALGORITHM still picks the track) */
            knob_badge(225, 1, ICON_KNOB_A, C_HI);
            text_r(221, 1, al, C_HI);
        }
    } else {
        uint16_t c = ui.alg_t ? C_WHITE : C_HI;
        knob_badge(225, 1, ICON_KNOB_A, c);
        r = 221 - text_w(&FONT_S, al);
        cv_text(r, 1, &FONT_S, al, c);
        if (icon != ICON_NONE)
            r -= 15, cv_icon(r, 3, icon, c);
        while (nm[0] && !home && 23 + text_w(&FONT_S, nm) > r - 6 && !ui.alg_t)
            nm[str_len(nm) - 1u] = 0;
        if (nm[0] && 23 + text_w(&FONT_S, nm) < r - 3) {
            char *q = nm;
            knob_badge(0, 1, ICON_KNOB_P, C_HI);
            if (mark)                                   /* changed since it was loaded (COMPARE: the sound as loaded) */
                cv_disc(19, 9, 2, C_WHERE);
            while (home && *q && *q != '/')
                q++;
            if (home && *q == '/') {                    /* 46/441 */
                *q = 0;
                x = cv_text(23, 1, &FONT_S, nm, C_HI);
                *q = '/';
                x = cv_text(x, 1, &FONT_S, q, C_DIM);
            } else {
                x = cv_text(23, 1, &FONT_S, nm, home && mark == 2u ? C_WHERE : home ? C_DIM : C_HI);
            }
            for (i = 0; i < 3u; i++)                    /* the arp, HOLD, the chords, the octave */
                if ((fl >> i & 1u) && x + 14 < r)
                    cv_icon(x + 3, 3, i == 0u ? ICON_ARP : i == 1u ? ICON_HOLD : ICON_SCALE, C_HI), x += 14;
            if (oc[0] && x + 6 + text_w(&FONT_S, oc) < r)
                cv_text(x + 6, 1, &FONT_S, oc, C_HI);
        } else {
            x = 0;
        }
        i = (uint32_t)(r - HOLD_W - 3 < 137 ? r - HOLD_W - 3 : 137);   /* (in one place, whatever the sound's name) */
        if (TUGBOAT_SYNTH && !home && !rec_wait && (int32_t)i >= x + 2)
            hold_badge((int32_t)i, 1);
    }
    cv_blit(0, Y_FOOT);
}

/* the readout: the column turned last (large); drawn into the top G_OY rows of the graph strip */
UI_SMALL static void readout(void)
{
    uint32_t c = ui.hot_col & 3u;
    int32_t x = 236;
    const char *n = ui.big_l[c];
    if (!ui.big_l[c][0])
        for (c = 0; c < 3u && !ui.big_l[c][0]; c++)
            ;
    if (!ui.big_l[c][0])
        return;
    n = ui.big_l[c];
    if (cur_page()->scope == SC_SET && !ui.home)             /* (a setting by its whole name) */
        n = mi_name(cur_page()->id[c]);
    if (ui.big_u[c][0]) {
        text_r(x, 6, ui.big_u[c], C_GRAY);
        x -= text_w(&FONT_S, ui.big_u[c]) + 4;
    }
    cv_text(x - text_w(&FONT_L, ui.big_v[c]), -4, &FONT_L, ui.big_v[c], ui.hot_t ? C_WHITE : C_HI);
    cv_text(4, 6, &FONT_S, n, C_GRAY);
}

/* ---- the engines whose values are faders on the real thing; the rest have knobs (a page without a picture: ui_panel.c) */
static const char *const FACE_FADER[] = {"JUNO", "STRINGS", "DIGITAL", "FM6", "FMX", "PHASE", "MONO1", "PIPES"};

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

/* v 0..1024 over 270 degrees, up in the middle: where at r it points */
UI_SMALL static void face_at(int32_t v, int32_t r, int32_t *x, int32_t *y)
{
    uint32_t a = (uint32_t)((v - 512) * 3) << 20;           /* (0.75 of a turn) */
    *x = (osc_sine(a) * r + 16384) >> 15;
    *y = -((osc_sine(a + 0x40000000u) * r + 16384) >> 15);
}

/* a hand from r0 to r1 (pixels) around the middle of cx, cy; w: its thickness in 1/256. It moves by less than a pixel */
UI_SMALL static void face_hand(int32_t cx, int32_t cy, int32_t v, int32_t r0, int32_t r1, int32_t w, uint16_t c)
{
    int32_t x0, y0, x1, y1;
    face_at(v, r0 * 256, &x0, &y0), face_at(v, r1 * 256, &x1, &y1);
    cv_seg(cx * 256 + 128 + x0, cy * 256 + 128 + y0, cx * 256 + 128 + x1, cy * 256 + 128 + y1, w, c);
}

/* a knob: its scale lit up to the value (from zero, where there are values below) */
UI_SMALL static void face_knob(int32_t cx, int32_t cy, int32_t v, int32_t z, uint16_t col)
{
    int32_t i;
    for (i = 0; i <= 20; i++) {
        int32_t a = i * 1024 / 20, lit = v < z ? a >= v && a <= z : a >= z && a <= v;
        face_hand(cx, cy, a, 24, 28, lit ? 448 : 256, lit ? col : C_DIM);
    }
    cv_disc(cx, cy, 21, C_LINE);
    cv_disc(cx, cy, 19, TE_G1);
    face_hand(cx, cy, v, 8, 17, 576, col);
}

#include "ui_panel.c"

/* the standard picture: under each knob its choices (the one set lit), a knob or a fader; an engine's page
 * and an effect: a picture of them all (ui_panel.c), a list at its edge beside it; a page whose type ALGORITHM turns has it as
 * the first line. cv_oy G_OY: 100 rows */
/* a list, scrolled to the one set, in column c */
static int std_show(const page_t *pg);                 /* ui_show.c */
UI_SMALL static void std_list(uint32_t c, const param_desc_t *d, int32_t v, int32_t y0)
{
    int32_t x = 2 + (int32_t)c * 60, i, rows = (100 - y0) / 16, cnt = d->max - d->min + 1, cur = v - d->min;
    int32_t first = clamp(cur - rows / 2, 0, cnt > rows ? cnt - rows : 0);
    uint16_t col = c == ui.hot_col && ui.hot_t ? C_WHITE : TE_COL[c];
    for (i = 0; i < rows && first + i < cnt; i++) {
        int32_t y = y0 + i * 16, s = first + i == cur;
        char b[12];
        fit(b, d->names[first + i], &FONT_S, 58);
        if (s)
            cv_rr(x, y, 57, 16, col);
        cv_text(x + 2, y, &FONT_S, b, s ? C_BLACK : C_DIM);
    }
}
/* the engine's page pg as a picture, the lists at its edges (not where the picture shows them itself) */
UI_SMALL static int std_synth(const page_t *pg, int32_t y0)
{
    static const uint8_t WHOLE[] = {1, 22, 20, 7};         /* DIGITAL VECTOR WSEQ WHEEL */
    uint32_t e = TSEL->eng_req % NENGINES, page = pg->id[0] != P_E0, c, l[2];
    int32_t x = 0, w = 240;
    if (e >= NELEM(N_ENGNAME) || is_drum(TSEL))
        return 0;
    for (c = 0; c < 2u; c++) {
        int16_t *vp;
        const param_desc_t *d = page_desc(pg, c * 3u, &vp);
        l[c] = d && vp && d->fmt == F_ENUM && d->names && d->max > d->min;
    }
    for (c = 0; c < NELEM(WHOLE); c++)
        if (WHOLE[c] == e)
            l[0] &= e == 20u, l[1] = 0;
    if (e == 28u || e == 30u || e == 33u || e == 34u)
        l[1] = 0;                                         /* (TAPES' END, OBIE's FAT, SUPER's WAVE, MONO1's SUB: drawn) */
    if (l[0])
        x = 62, w -= 62;
    if (l[1])
        w -= 62;
    if (!panel_synth(page, x + 1, w - 2, y0))
        return 0;
    for (c = 0; c < 2u; c++)
        if (l[c]) {
            int16_t *vp;
            const param_desc_t *d = page_desc(pg, c * 3u, &vp);
            std_list(c * 3u, d, *vp, y0);
        }
    return 1;
}
/* CUT and RES of any engine, the master's EQ: their curves; 0: another page */
UI_SMALL static int std_curve(const page_t *pg, int32_t y0)
{
    int16_t *vp;
    const param_desc_t *d;
    uint32_t c;
    if (!str_eq(pg->title, "FILTER") && !str_eq(pg->title, "EQ+COMP"))
        return 0;
    for (c = 0; c < 4u; c++) {
        d = page_desc(pg, c, &vp);
        pv[c] = d && vp ? pn_norm(d, *vp) : 0;
    }
    ph_hot = ui.hot_t ? 1u << (ui.hot_col & 3u) : 0u;
    pn_x = 1, pn_y = y0, pn_h = 98 - y0;
    if (pg->title[0] == 'F') {
        d = page_desc(pg, 0, &vp);
        if (!d || !d->label || d->label[0] == '-')
            return 0;
        pn_w = 238;
        pn_filter(1, 238, 0, pv[0], pv[1], 0, 0, 3);
        return 1;
    }
    pn_w = 176;
    {   cv_curve_t cu = {.fat = 1};
        int32_t i, y, m = y0 + pn_h / 2;           /* LOW MID HIGH; COMP: its needle */
        pn_dots(1, m, 177, C_GRAY);
        for (i = 0; i < 176; i++) {
            int32_t q = i * 1024 / 176;
            y = (pv[0] - 512) * (q < 200 ? 200 : q < 440 ? 440 - q : 0) / 200;
            y += (pv[1] - 512) * (q > 280 && q < 744 ? (q < 512 ? q - 280 : 744 - q) : 0) / 232;
            y += (pv[2] - 512) * (q > 824 ? 200 : q > 584 ? q - 584 : 0) / 200;
            cu_to(&cu, 1 + i, m * 256 - y * (pn_h / 2 - 6) / 2, PN_C(7));
            y = m - y * (pn_h / 2 - 6) / 512;
            cv_rect(1 + i, y < m ? y + 1 : m, 1, y < m ? m - y - 1 : y - m, TE_DIM[0]);
        }
        cu_end(&cu);
        for (i = 0; i <= 8; i++) {
            face_hand(210, y0 + 62, 360 + i * 38, 32, i & 3 ? 35 : 38, 256, i > 5 ? TE_COL[0] : C_GRAY);
        }
        face_hand(210, y0 + 62, 360 + pv[3] * 304 / 1024, 0, 33, 512, PN_C(8)), cv_disc(210, y0 + 64, 5, TE_MID[0]);
    }
    return 1;
}
/* GLO > MASTER: the DJ filter's curve, and a wave through LO-FI */
UI_SMALL static int std_master(const page_t *pg)
{
    int32_t f = song.g[G_FILT], u = song.g[G_DUST] * 1024 / 127, i;
    cv_curve_t cu = {.fat = 1};
    if (pg->fam != FAM_GLO || pg->id[0] != G_FILT || pg->scope != SC_GLOBAL)
        return 0;
    ph_hot = ui.hot_t ? 1u << (ui.hot_col & 3u) : 0u;
    pn_x = 1, pn_y = 2, pn_h = 96, pn_w = 238;
    pn_filter(1, 134, f > 0 ? 2 : 0, f > 0 ? f * 16 : f < 0 ? 1024 + f * 16 : 1024, 100, 0, 0, 1);
    for (i = 0; i < 96; i++) {                          /* (its steps coarser, its dust thicker) */
        int32_t st = 1 + u * 9 / 1024, q = i / st * st, y = 50 * 256 - osc_sine((uint32_t)q * 89478485u) * 34 / 128;
        cu_to(&cu, 143 + i, y + ((int32_t)face_hash((uint32_t)q) - 512) * u / 1024 * 6, PN_C(2));
    }
    cu_end(&cu);
    return 1;
}
UI_SMALL static void graph_std(const page_t *pg)
{
    int16_t *vp;
    uint32_t c, i;
    const param_desc_t *d;
    int32_t y0 = 2, slot = pg->scope == SC_GLOBAL && pg->alg && pg->alg - 1u >= G_FX1T && pg->alg - 1u <= G_FX4T ? (int32_t)((pg->alg - 1u - G_FX1T) / 5u) : -1;
    uint32_t knob = pg->fam == FAM_FX || (pg->scope == SC_ENGINE && !face_fader(ENGINES[TSEL->eng_req % NENGINES]->name));
    if (slot >= 0 && song.g[G_FXT((uint32_t)slot)] == FT_OFF) {   /* an empty slot: how to fill it */
        cv_rr(92, 16, 56, 40, C_LINE), cv_rr(93, 17, 54, 38, C_BLACK);
        cv_rect(110, 35, 20, 3, C_HI), cv_rect(119, 26, 3, 20, C_HI);
        knob_badge(54, 67, ICON_KNOB_A, C_HI);
        cv_text(74, 66, &FONT_S, "PICK AN EFFECT", C_GRAY);
        return;
    }
    if (std_show(pg))
        return;
    if (std_master(pg))
        return;
    if (slot >= 0 ? panel_fx((uint32_t)slot, y0) : pg->scope == SC_ENGINE ? std_synth(pg, y0) : std_curve(pg, y0))
        return;
    for (c = 0; c < 4u; c++) {
        int32_t x = 2 + (int32_t)c * 60, hot = c == ui.hot_col && ui.hot_t != 0;
        uint16_t col = hot ? C_WHITE : TE_COL[c];
        d = page_desc(pg, c, &vp);
        if (!d || !vp || !d->label || d->label[0] == '-' || d->max <= d->min)
            continue;
        if (DESC_GO(d)) {                         /* an action: a turn to the right does it */
            cv_text(x + 2, y0 + 20, &FONT_S, "TURN", col);
            for (i = 0; i < 7u; i++)
                cv_rect(x + 40 + (int32_t)i, y0 + 21 + (int32_t)i, 1, 14 - 2 * (int32_t)i, col);
        } else if (d->fmt == F_ENUM && d->names) {      /* a list, scrolled to the one set */
            std_list(c, d, *vp, y0);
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

/* HOME: the sound's name, large. cv_oy 0 */
UI_SMALL static void home_title(void)
{
    char name[24];
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    const felucca_font_t *f = &FONT_L;
    name[0] = 0;
    if (user_of(TSEL) < UP_SLOTS)
        up_name(user_of(TSEL), name);
    else if (e->npresets)
        str_cpy(name, preset_name(TSEL->eng_req, TSEL->preset), sizeof name);
    if (text_w(f, name) > 236)
        f = &FONT_S;
    if (slide.on && slide.home) {                       /* (from group to group: it stays) */
        int32_t ox = cv_ox, x0 = cv_x0, x1 = cv_x1;
        cv_ox = cv_x0 = 0, cv_x1 = 240;
        cv_text(4, f == &FONT_L ? -2 : 8, f, name, C_WHITE);
        cv_ox = ox, cv_x0 = x0, cv_x1 = x1;
        return;
    }
    cv_ox -= (text_w(f, name) + 8) * scr_left(SCR_NAME, scr_p) >> 8;   /* (after the logo: from the left) */
    cv_text(4, f == &FONT_L ? -2 : 8, f, name, C_WHITE);
    cv_ox = 0;
}
/* HOME's other groups (SELECT): the engine's page, the envelope or the effects, as on their own pages; 0: HOME's own */
UI_SMALL static int home_panel(void)
{
    uint8_t id[4] = {0};
    const char *nm;
    uint32_t g = home_group(), k;
    if (!g || is_drum(TSEL))
        return 0;
    home_groups(g, id, &nm);
    cv_oy = G_OY;
    if (id[0] == P_ATK + 1) {
        graph_adsr(TSEL, TE_COL[0]);
        return 1;
    }
    if (id[0] == 128 + G_FX1M) {
        graph_route();
        return 1;
    }
    for (k = 0; k < 4u; k++)
        if (id[k] > P_E0 && id[k] <= P_E7 + 1u && panel_synth((id[k] - 1u - P_E0) / 4u, 1, 238, 8))
            return 1;
    for (k = 0; k < 4u; k++) {                          /* (no picture: knobs) */
        int16_t *vp;
        const param_desc_t *d = home_param(k, &vp);
        if (d->label[0] && d->max > d->min)
            face_knob(30 + (int32_t)k * 60, 50, (*vp - d->min) * 1024 / (d->max - d->min), d->min < 0 && d->max > 0 ? -d->min * 1024 / (d->max - d->min) : 0,
                      ui.hot_t && ui.hot_col == k ? C_WHITE : TE_COL[0]);
    }
    return 1;
}
/* HOME's picture: the scope as the sea. cv_oy 0. A calm line: of the rising zero crossings the one that looks most like the
 * picture before, its height following the sound's slowly down, half the way to the new picture each frame, and its edges
 * anti-aliased. After the logo it is the logo's sea first (splash.c): that opens up, its upper edge the line, its body the water,
 * and goes down to its place and over into the sound */
UI_SMALL static void sea_opens(const int16_t *ys)
{
    static const int16_t MK[3] = VG_SPLASH_MARK;
    int32_t u = scr_p < SCR_SEA ? (int32_t)(scr_p * 1024u / SCR_SEA) : 1024, e = (u * u >> 10) * (3 * 1024 - 2 * u) >> 10;   /* 0 .. 1024, slow at both ends */
    int32_t y0 = (MK[1] * 240 + 190 * MK[2]) * 256 / 240 + (6 - Y_GRAPH) * 256, amp = 10 * MK[2] * 256 / 240, th = 11 * MK[2] * 128 / 240;
    int32_t x, y, was, next = 0, half = th + ((200 - th) * e >> 10), near = 256 - (e >> 3);
    uint32_t ph = sea_ph + SEA_SPEED(scr_p);
    uint16_t line = mix565(RGB(40, 124, 255), C_SEA, e >> 2);
#define SEA_AT(q, i) (q = y0 - ((SINE[(ph + (uint32_t)((i) + 1) * SEA_WAVE / 100u) & 1023u] >> 3) * amp >> 12), q + ((78 * 256 - ys[(i) < 0 ? 0 : (i) > 239 ? 239 : (i)] * 36 - q) * e >> 10))
    was = SEA_AT(next, -1), y = SEA_AT(next, 0);
    for (x = 0; x < 240; x++) {
        int32_t q, l, r, lo, hi, a = x < 120 ? x : 239 - x;
        next = SEA_AT(q, x + 1);
        l = y + ((was - y) * near >> 8), r = y + ((next - y) * near >> 8);
        lo = l < r ? l : r, hi = l < r ? r : l;
        lo = (y < lo ? y : lo) - half, hi = (y > hi ? y : hi) + half;
        a = a < 48 ? a * 256 / 48 : 256, a += (256 - a) * (e < 256 ? e * 4 : 1024) >> 10;   /* (the logo's fades out at the sides) */
        cv_col(x, hi - 128, hi + ((124 * 256 - hi) * e >> 10), mix565(C_BLACK, C_DEEP, a));
        cv_col(x, lo, hi, mix565(C_BLACK, line, a));
        was = y, y = next;
    }
#undef SEA_AT
}
UI_SMALL static void graph_sea(void)
{
    static int16_t snap[SCOPE_N];
    static int16_t ys[240] __attribute__((section(".lowram")));   /* as shown, 1/256 of its height */
    static int32_t top;
    uint32_t i, at, best = 0xFFFFFFFFu;
    int32_t x, peak = 1500;
    if (cv_by)                                          /* (drawn in bands: the same wave in all of them) */
        goto draw;
    scope_snap(snap, 0);
    for (i = 0; i < SCOPE_N; i++) {
        int32_t a = snap[i] < 0 ? -snap[i] : snap[i];
        peak = a > peak ? a : peak;
    }
    top = peak >= top ? peak : top - (top - peak + 15) / 16;
    at = scope_trig(snap);
    for (i = SCOPE_MID; i + (240u - SCOPE_MID) <= SCOPE_N; i++)
        if (snap[i - 1u] < 0 && snap[i] >= 0) {
            uint32_t e = 0, k;
            for (k = 2; k < 240u; k += 6u) {
                int32_t d = snap[i - SCOPE_MID + k] * 256 / top - ys[k];
                e += (uint32_t)(d < 0 ? -d : d);
            }
            if (e < best)
                best = e, at = i - SCOPE_MID;
        }
    for (x = 0; x < 240; x++) {
        int32_t to = snap[at + (uint32_t)x] * 256 / top;
        ys[x] = (int16_t)(ys[x] + (to - ys[x]) / 2);
    }
draw:
    if (scr_p < SCR_END) {
        sea_opens(ys);
        return;
    }
#define SEA_Y(q) (78 * 256 - ys[q] * 36)
    for (x = 0; x < 240; x++) {
        int32_t y = SEA_Y(x), l = x ? (y + SEA_Y(x - 1)) / 2 : y, r = x < 239 ? (y + SEA_Y(x + 1)) / 2 : y;
        int32_t lo = l < r ? l : r, hi = l < r ? r : l;
        lo = (y < lo ? y : lo) - 200, hi = (y > hi ? y : hi) + 200;
        cv_col(x, hi - 128, 124 * 256, C_DEEP);         /* the water, then its surface */
        cv_col(x, lo, hi, C_SEA);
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
#define LOOP_WIN (8u * LP_BAR)                          /* a longer loop: the lanes show 8 bars of it, the strip above them all of it */
static uint32_t loop_win(uint32_t *from)                /* the ticks the lanes show, and from where */
{
    uint32_t w = lp_len > LOOP_WIN ? LOOP_WIN : lp_len;
    *from = w ? lp_pos() / w * w : 0u;
    return w;
}
UI_SMALL static void loop_time(char *b, uint32_t s)     /* 4:05 */
{
    uint32_t n;
    fmt_int(b, (int32_t)(s / 60u));
    n = str_len(b);
    b[n] = ':', b[n + 1u] = (char)('0' + s % 60u / 10u), b[n + 2u] = (char)('0' + s % 10u), b[n + 3u] = 0;
}
static uint32_t loop_secs(uint32_t ticks) { return ticks / 32u * 10u / (uint32_t)song.g[G_BPM]; }   /* (60 s a minute, LP_TPB a beat) */
UI_SMALL static uint32_t loop_sig(void)
{
    uint32_t from, win = loop_win(&from);
    uint32_t st = loop_state(), x = st == 2u ? ft_on ? ft_t * CTL / (FS / 4u) : lp_clock() / (LP_TPB / 4u) : st >= 3u && lp_len ? (lp_pos() - from) * 236u / win + from / LOOP_WIN * 240u : 0u;
    return st + x * 8u + lp_mute * 2097169u + lp_solo * 131101u + (loop_sel() ? (uint32_t)(lp_pit[loop_sel() - 1u] + 64) * 6007u : 0u) + lp_n * 65537u + lp_top * 7919u + lp_cnt * 104729u + loop_sel() * 50021u + (loop_sel() ? (uint32_t)lp_lvl[loop_sel() - 1u] * 263u + loop_trk()->preset * 40009u + loop_trk()->eng_req * 9973u : 0u) + (st == 1u ? ui_wave() * 31u : 0u) +
           (uint32_t)song.g[G_BPM] * 3571u + (ui.hot_t ? 1000003u * (1u + ui.hot_col) + (uint32_t)lp_level * 257u + (uint32_t)lp_quant * 17u + (uint32_t)lp_follow * 5u : 0u);
}
UI_SMALL static void graph_loop(void)
{
    static const char *const ST[6] = {"EMPTY", "READY", "RECORDING", "ON TOP", "PLAYS", "STOPPED"};
    static const char *const HOW[2][3] = {{"PRESS ~R AND PLAY.", "PRESS ~R AGAIN WHERE", "IT SHOULD START OVER."},
                                          {"YOUR FIRST NOTE STARTS IT.", "PRESS ~R AGAIN WHERE", "IT SHOULD START OVER."}};
    uint32_t st = loop_state(), n = lp_n, i, l, sel = loop_sel();
    int32_t h, px, top = 34;
    uint32_t from, win = loop_win(&from);
    int32_t lo[LP_LAYERS], hi[LP_LAYERS];
    char b[16];
    if (ui.hot_t)
        readout();
    else if (sel) {                                     /* a track chosen: its name */
        str_cpy(b, "TRACK ", sizeof b);
        fmt_int(b + 6, (int32_t)sel);
        cv_text(4, -4, &FONT_L, b, C_WHITE);
    } else
        cv_text(4, -4, &FONT_L, ST[st], st == 1u ? ui_breath(C_GRAY, TE_RED) : st == 2u || st == 3u ? TE_RED : C_WHITE);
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
        if (st > 2u && lp_len > LOOP_WIN) {             /* where in it, how long */
            loop_time(b, loop_secs(lp_pos()));
            str_cpy(b + str_len(b), " / ", 4);
            loop_time(b + str_len(b), loop_secs(lp_len));
            text_r(236, 12, b, C_GRAY);
        } else if (st > 2u) {
            fmt_int(b, (int32_t)n);
            str_cpy(b + str_len(b), n == 1u ? " TRACK" : " TRACKS", 8);
            text_r(236, 12, b, C_GRAY);
        }
    }
    if (st < 2u && !(st == 1u && n)) {
        for (i = 0; i < 3u; i++)
            hint_text(4, 44 + (int32_t)i * 18, HOW[st][i], i ? C_GRAY : C_HI, 1);
        return;
    }
    if (st == 2u) {                                     /* the first take: a light a beat, no end known yet */
        uint32_t secs = ft_on ? ft_t * CTL / FS : 0u;
        cv_rr(0, 34, 240, 60, C_DEEP);
        for (i = 0; i < lp_cnt; i++) {                  /* the notes so far, over the time so far */
            uint32_t T = ft_on ? ft_t >> ft_sh : lp_clock() - lp_a0;
            cv_rect(3 + (int32_t)((uint32_t)lp_ev[i].t * 230u / (T ? T : 1u)) % 232, 90 - ((lp_ev[i].note & 127) % 26) * 2, 3, 3, TE_RED);
        }
        if (ft_on) {
            loop_time(b, secs);
            text_r(236, 12, b, C_GRAY);
        }
        hint_text(4, 104, "~R WHERE IT STARTS OVER", C_HI, 1);
        return;
    }
    for (l = 0; l < n; l++)
        lo[l] = 127, hi[l] = 0;
    for (i = 0; i < lp_cnt; i++)
        if (lp_ev[i].lay < n) {
            int32_t nn = lp_ev[i].note & 127;
            l = lp_ev[i].lay;
            lo[l] = nn < lo[l] ? nn : lo[l];
            hi[l] = nn > hi[l] ? nn : hi[l];
        }
    if (win && lp_len > win) {                          /* the whole of it: a row a track, the part the lanes show marked */
        int32_t x = 2 + (int32_t)(from * 236u / lp_len), w = (int32_t)(win * 236u / lp_len), rows = n > 4u ? (int32_t)n : 4;
        top = 48;
        cv_rr(0, 30, 240, 15, C_DEEP);
        cv_rect(x, 30, w < 3 ? 3 : w, 15, C_LINE);
        for (i = 0; i < lp_cnt; i++)
            if ((l = lp_ev[i].lay) < n) {
                int32_t w1 = (int32_t)(lp_dur(&lp_ev[i]) * 236u / lp_len), x1 = 2 + (int32_t)(lp_ev[i].t * 236u / lp_len);
                w1 = lp_ev[i].d == LP_OPEN || w1 < 1 ? 1 : w1 > 238 - x1 ? 238 - x1 : w1;
                cv_rect(x1, 31 + (int32_t)l * 13 / rows, w1, rows > 6 ? 1 : 2, !lp_lev(l) ? C_DIM : sel ? l + 1u == sel ? TE_COL[0] : C_DIM : st == 3u && lp_dub && l + 1u == n ? TE_RED : TE_MID[0]);
            }
        cv_rect(2 + (int32_t)(lp_pos() * 236u / lp_len), 29, 2, 17, C_WHITE);
    }
    h = (122 - top) / (n > 4u ? (int32_t)n : 4);
    px = win ? 2 + (int32_t)((lp_pos() - from) * 236u / win) : 2;
    for (l = 0; l < n; l++) {
        int32_t y = top + (int32_t)l * h, room = h > 9 ? h - 8 : 0;
        uint16_t c0 = st == 3u && lp_dub && l + 1u == n ? TE_RED : sel ? l + 1u == sel ? TE_COL[0] : C_DIM : l + 1u == n ? TE_COL[0] : TE_MID[0], c;
        cv_rr(0, y, 240, h - (h > 6 ? 2 : 1), l + 1u == sel ? C_LINE : C_DEEP);
        if (!lp_lev(l) && c0 != TE_RED)                 /* (its level at 0) */
            c0 = C_DIM;
        for (i = 0; i < lp_cnt; i++)
            if (lp_ev[i].lay == l) {
                uint32_t t = lp_ev[i].t, d = lp_ev[i].d == LP_OPEN ? 0u : lp_dur(&lp_ev[i]), k;
                int32_t yy = y + 2 + (hi[l] > lo[l] ? (hi[l] - (lp_ev[i].note & 127)) * room / (hi[l] - lo[l]) : room / 2);
                c = !sel && lp_part(&lp_ev[i]) && loop_lent(lp_part(&lp_ev[i])) && c0 != TE_RED && lp_lev(l) ? C_GRAY : c0;   /* (the sound it was recorded with, not the keys' one) */
                for (k = 0; k < 2u; k++) {              /* (over the end: on from the top) */
                    uint32_t a = k ? 0u : t, z = k ? t + d > lp_len ? t + d - lp_len : 0u : t + d;
                    int32_t x, w;
                    if (a >= from + win || (k ? z <= from : z < from || (z == from && d)))
                        continue;
                    a = a < from ? from : a, z = z > from + win ? from + win : z;
                    x = 2 + (int32_t)((a - from) * 236u / win), w = lp_ev[i].d == LP_OPEN ? 3 : (int32_t)((z - a) * 236u / win);
                    w = w < 2 ? 2 : w > 238 - x ? 238 - x : w;
                    cv_rect(x, yy, w, h > 6 ? 3 : 2, c);
                }
            }
    }
    if (st != 5u || lp_from)
        cv_rect(px, top - 2, 2, 124 - top, C_WHITE);
}
