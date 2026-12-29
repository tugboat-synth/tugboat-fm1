/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* SLOOP menu (HOME held), in sections as the pages are (2.4): SCREEN (COLOR, ZOOM), LIGHTS (LIGHTS, KEYS, NOTES),
 * AUDIO (SPEAKER EQ, USB AUDIO, USB SERIAL), SYSTEM (HARDWARE CALIBRATION, ABOUT, FACTORY RESET). SELECT goes to the section
 * before / after (stopping at the ends), KNOB 1..3 set the section's settings in order (the knob's colour marks
 * its row), PRESETS moves the cursor; OCT+ steps the cursor's setting round or opens it (CALIBRATION, ABOUT),
 * OCT- closes (from ABOUT: back to the section). */
/* ------------------------------------------------------------ menu --- */
/* 0.7 (after SLOOP 2.7): SCREEN + KNOB ACCEL, AUDIO + USB RATE (four rows: the fourth takes the help's place), MIDI
 * (CLOCK OUT, MPE), SYS (2ND CORE, CALIBRATION, ABOUT) */
#ifndef UI_SMALL
#define UI_SMALL                                   /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
#if TUGBOAT_SYNTH                                  /* (26.1: params.c MI_*, the lines of GLO's last pages: graph_set below) */
static const char *const MI_NAME[MI_COUNT] = {"THEME", "COLOR", "FAST KNOBS", "BUTTON LIGHTS", "KEY LIGHTS", "SHOW NOTES",
                                              "USB AUDIO", "USB SERIAL", "USB RATE", "CLOCK OUT",
                                              "MPE", "BLUETOOTH", "BT DEVICES", "2ND CORE", "CALIBRATION",
                                              "ABOUT", "FACTORY RESET"};
#else
enum { MI_COLOR, MI_ZOOM, MI_ACCEL, MI_LIGHTS, MI_KEYS, MI_NOTES, MI_LOWCUT, MI_USB, MI_SERIAL, MI_RATE, MI_ADV, MI_CLKOUT,
       MI_CPU1, MI_PANEL, MI_ABOUT, MI_RESET, MI_COUNT };
static const char *const MI_NAME[MI_COUNT] = {"COLOR", "ZOOM", "KNOB ACCEL", "LIGHTS", "KEYS", "NOTES", "SPEAKER EQ",
                                              "USB AUDIO", "USB SERIAL", "USB RATE", "STEP ADVANCE", "CLOCK OUT",
                                              "2ND CORE", "HARDWARE CALIBRATION", "ABOUT", "FACTORY RESET"};
#endif
#if FELUCCA_BT                                     /* MIDI > BLUETOOTH (bt.c) */
UI_SMALL static uint32_t bt_state(void);
static void bt_set(int on);
static void bt_pair(int on);
UI_SMALL static uint32_t bt_pair_s(void);
UI_SMALL static void bt_name(char d[16]);
UI_SMALL static int bt_known(void);
UI_SMALL static void bt_forget(void);
#elif defined(BT_UI_TEST)                          /* (tests/tugboat_ui_test.c: a radio for the page) */
#elif TUGBOAT_SYNTH                                /* no radio: the switch alone (the website's FM-1, the host tests) */
static void bt_set(int on) { bt_cfg.on = (uint8_t)(on != 0); }
static void bt_pair(int on) { (void)on; }
UI_SMALL static uint32_t bt_pair_s(void) { return 0; }
UI_SMALL static uint32_t bt_state(void) { return bt_cfg.on ? BT_WAIT : BT_OFF; }
UI_SMALL static void bt_name(char d[16]) { d[0] = 0; }
UI_SMALL static int bt_known(void) { return 0; }
UI_SMALL static void bt_forget(void) {}
#endif
/* SYS > FACTORY RESET (#66): OCT+ on the row asks (ui.menu 3), OCT+ again (after FR_MIN_MS, not a bounce) erases
 * (project.c factory_reset) and restarts; OCT- or HOME held cancels */
#define FR_MIN_MS 500u
static uint32_t fr_t0;
static int factory_reset(void);
#if !TUGBOAT_SYNTH
/* (1.0, after SLOOP 2.7.1) SEQ: STEP ADVANCE */
enum { MS_SCREEN, MS_LIGHTS, MS_AUDIO, MS_SEQ, MS_MIDI, MS_SYSTEM, MS_COUNT };
static const char *const MS_NAME[MS_COUNT] = {"SCREEN", "LIGHTS", "AUDIO", "SEQ", "MIDI", "SYS"};   /* (AUDIO: and USB) */
static const uint8_t MS_FIRST[MS_COUNT + 1] = {MI_COLOR, MI_LIGHTS, MI_LOWCUT, MI_ADV, MI_CLKOUT, MI_CPU1, MI_COUNT};   /* rows of each */
#endif
UI_SMALL static int mi_cpu1_have(void)                      /* the second core is running (cpu1.c; the host tests have none) */
{
#if FELUCCA_CPU1
    return cpu1_state == CPU1_OK;
#else
    return 0;
#endif
}
static const char *const USB_RATE_NAME[3] = {"AUTO", "44.1 KHZ", "48 KHZ"};
static const char *const LIGHTS_NAME[LIGHTS_N] = {"OFF", "LOW", "MID", "HIGH"};   /* every button lit, the labels readable */
#if TUGBOAT_SYNTH
#define KEYS_LOOKS 6u                              /* keys lit too, at the LIGHTS level; +C: the Cs much brighter (lights_c) */
static const char *const KEYS_NAME[KEYS_LOOKS] = {"OFF", "C ONLY", "WHITE", "WHITE+C", "ALL", "ALL+C"};
static uint32_t keys_look(void) { return (lights_keys ? lights_keys - 1u : 0u) * 2u + (lights_c != 0); }
static void keys_look_set(uint32_t k) { lights_keys = (uint8_t)(k < 2u ? KEYS_OFF : k / 2u + 1u), lights_c = k & 1u; }
#else
static const char *const KEYS_NAME[KEYS_N] = {"OFF", "C KEYS", "WHITE", "ALL"};      /* keys lit too, at the LIGHTS level */
#endif
#if !TUGBOAT_SYNTH
#define MI_Y0 26                                   /* the first row, under the section tabs */
#define MI_DY 50                                   /* a row: the label, the value in large type */

UI_SMALL static uint32_t mi_sec(uint32_t i)                 /* the section of item i */
{
    uint32_t k = 0;
    while (k + 1u < MS_COUNT && i >= MS_FIRST[k + 1u])
        k++;
    return k;
}
UI_SMALL static uint32_t mi_row(uint32_t i) { return i - MS_FIRST[mi_sec(i)]; }   /* its row: KNOB 1 + row sets it */
#endif

/* item i's value as shown, and its colour */
UI_SMALL static const char *mi_value(uint32_t i, uint16_t *c)
{
    *c = C_HI;
    switch (i) {
    case MI_COLOR: return palette_name(settings.palette);
#if !TUGBOAT_SYNTH                                 /* (26.1: the readout is always there) */
    case MI_ZOOM: return settings.zoom ? "ON" : "OFF";
    case MI_LOWCUT: return settings.lowcut ? "ON" : "OFF";
#endif
#if TUGBOAT_SYNTH
    case MI_THEME: return theme_light ? "LIGHT" : "DARK";
#endif
    case MI_LIGHTS: return LIGHTS_NAME[lights_lvl % LIGHTS_N];
    case MI_KEYS:
        *c = lights_lvl ? C_HI : C_DIM;               /* (needs LIGHTS) */
#if TUGBOAT_SYNTH
        return KEYS_NAME[keys_look() % KEYS_LOOKS];
#else
        return KEYS_NAME[lights_keys % KEYS_N];
#endif
    case MI_NOTES: return lights_notes ? "ON" : "OFF";
    case MI_USB: return usb_full ? "FULL" : "MASTER";
    case MI_SERIAL: return usb_serial ? "ON" : "OFF";
    case MI_ACCEL: return knob_accel_off ? "OFF" : "ON";   /* (0.7) the knobs speed up with a fast turn */
    case MI_RATE: return USB_RATE_NAME[usb_rate % 3u];     /* (0.7) for hosts that record one rate badly */
    case MI_CPU1: return cpu1_off ? "OFF" : "ON";          /* (0.7) the second core renders half the voices */
    case MI_CLKOUT: return clk_out ? "ON" : "OFF";         /* (0.7) the MIDI clock out on USB while SYNC is INT */
#if !TUGBOAT_SYNTH
    case MI_ADV: return step_adv_off ? "OFF" : "ON";       /* (1.0) the NOTES page's cursor moves on when the keys are let go */
#endif
#if TUGBOAT_SYNTH
    case MI_MPE: return MPE_NAME[mpe_mode % MPE_MODES];
    case MI_BT: return bt_state() == BT_PAIR ? "PAIR" : bt_cfg.on ? "ON" : "OFF";
    case MI_FORGET:
        if (!bt_known()) {
            *c = C_DIM;
            return "NONE";
        }
        return "FORGET";
    case MI_PANEL: return "START";
    case MI_ABOUT: return "OPEN";
    case MI_RESET: return "ERASE";
#endif
    default:
        *c = C_DIM;
        return "";                                    /* (an action: OCT+ opens it) */
    }
}

/* an update's steps (felucca.c ota_show): the step's name, a bar of five. The loader takes over at the last */
UI_SMALL static void update_screen(uint32_t step)
{
    static const char *const STEP[6] = {"", "PACKAGE", "CHECK HEAD", "LOADER", "CONFIRM", "RESTART"};
    uint32_t i;
    if (step > 5u)
        step = 0;
    if (step < 2u)
        lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 84, 240, &FONT_S, "UPDATE", C_WHITE, 1);
    draw_text_box(0, 108, 240, &FONT_S, STEP[step], C_HI, 1);
    for (i = 0; i < 5u; i++)
        lcd_fill(41 + i * 32u, 138, 30, 6, i < step ? RGB(255, 198, 24) : C_LINE);
}

#if TUGBOAT_SYNTH
/* (26.1) GLO's last pages, the FM-1's settings: a line a knob with its number, its value at the right and how far along it is; the
 * line turned last: what it does, in words. The first two lines stand where other pages have their four columns */
#define MI_ACT(i) ((i) == MI_FORGET || (i) == MI_PANEL || (i) == MI_ABOUT || (i) == MI_RESET)   /* a turn to the right does it */
static uint32_t set_seen;
/* how many choices, *at the one now */
UI_SMALL static uint32_t mi_choices(uint32_t i, uint32_t *at)
{
    uint16_t c;
    switch (i) {
    case MI_COLOR: *at = settings.palette; return PAL_N;
    case MI_LIGHTS: *at = lights_lvl; return LIGHTS_N;
    case MI_KEYS: *at = keys_look(); return KEYS_LOOKS;
    case MI_RATE: *at = usb_rate % 3u; return 3u;
    case MI_MPE: *at = mpe_mode % MPE_MODES; return MPE_MODES;
    case MI_BT: *at = bt_state() == BT_PAIR ? 2u : bt_cfg.on != 0; return 3u;
    default: {
        const char *v = mi_value(i, &c);
        *at = str_eq(v, "ON") || str_eq(v, "FULL") || str_eq(v, "LIGHT");
        return MI_ACT(i) ? 0u : 2u;
    }
    }
}
UI_SMALL static uint32_t set_hot(void) { return cur_page()->id[ui.hot_col & 3u] != 0xFFu ? ui.hot_col & 3u : 0u; }   /* the line turned last */
UI_SMALL static uint32_t set_sig(void)
{
    uint32_t k, h = 2166136261u + (ui.hot_t != 0) * 7u + ui.hot_col * 131u + ui.page * 1009u + settings.palette * 7919u;
    uint16_t c;
    for (k = 0; k < 4u; k++)
        if (cur_page()->id[k] != 0xFFu)
            h = str_hash(h, mi_value(cur_page()->id[k], &c)) ^ c;
    return h ^ (bt_state() + bt_pair_s() * 8u + (song.playing != 0) * 1024u + (uint32_t)bt_known() * 2048u) * 15487469u ^
           (uint32_t)(ui.arm >= 0xF0u ? ui.arm : 0u) * 2654435761u;
}
UI_SMALL static void set_row(uint32_t k, int32_t y)
{
    uint32_t it = cur_page()->id[k], q, n, at = 0, act = MI_ACT(it), hot = k == set_hot() && ui.hot_t;
    int32_t xr = 234;
    uint16_t vc, c = hot ? C_WHITE : C_HI;
    const char *v;
    if (it == 0xFFu)
        return;
    v = mi_value(it, &vc);
    if (k == set_hot())
        cv_rr(0, y, 240, 28, C_LINE);
    knob_badge(3, y + 6, ICON_KNOB_1 + k, hot ? C_WHITE : C_HI);
    cv_text(24, y + 5, &FONT_S, MI_NAME[it], hot ? C_WHITE : C_HI);
    if (act && vc != C_DIM) {                           /* a turn to the right */
        for (q = 0; q < 5u; q++)
            cv_rect(xr - 5 + (int32_t)q, y + 9 + (int32_t)q, 1, 9 - 2 * (int32_t)q, c);
        xr -= 10;
    }
    n = mi_choices(it, &at);
    if (it == MI_COLOR)                                 /* its colours */
        for (q = 0; q < 4u; q++)
            cv_rr(xr - text_w(&FONT_S, v) - 58 + (int32_t)q * 13, y + 5, 11, 11, q == 0 ? TE_DIM[0] : q == 1u ? TE_MID[0] : q == 2u ? TE_COL[0] : C_WHERE);
    text_r(xr, y + (n ? 2 : 5), v, vc == C_DIM ? C_DIM : c);
    for (q = 0; q < n; q++)                             /* the choices, the one now lit */
        cv_rect(xr - (int32_t)(n - q) * (n > 8u ? 6 : 9) + 1, y + 21, n > 8u ? 5 : 8, 3, q == at && vc != C_DIM ? c : C_DIM);
}
UI_SMALL static void set_columns(void)
{
    if (!slide.cols) {
        uint32_t sig = set_sig();
        if (!ui.force && sig == set_seen && ui.col[0][0] == 1)
            return;
        for (sig = 0; sig < 4u; sig++)                  /* (the four columns are not there: draw_columns) */
            ui.col[sig][0] = 1, ui.col[sig][1] = 0;
        sig = set_sig();
        set_seen = sig;
        cv_begin(240, Y_SEP_END - Y_LABEL, C_BLACK);
    } else {
        slide_clip(0, 240);
        if (cv_x1 <= cv_x0)
            return;
    }
    set_row(0, 1), set_row(1, 31);
    if (!slide.cols)
        cv_blit(0, Y_LABEL);
}
UI_SMALL static void graph_set(void)
{
    static const char *const HELP[MI_COUNT][2] = {
        {"A DARK OR A LIGHT SCREEN", "IN THE SAME COLOR"}, {"THE COLORS OF THE SCREEN", ""}, {"TURN FASTER, GO FURTHER", ""},
        {"LIGHT UNDER THE BUTTONS", ""}, {"THE KEYS LIGHT UP TOO", "+C: EVERY C STANDS OUT"},
        {"THE KEYS YOU PLAY LIGHT UP", ""},
        {"MASTER: AS LOUD AS THE KNOB", "FULL: ALWAYS FULL LEVEL"},
        {"FOR DEVELOPERS", ""}, {"AUTO SUITS NEARLY EVERY", "COMPUTER"},
        {"SENDS THE TEMPO OVER USB", ""}, {"FOR MPE KEYBOARDS: HOW FAR", "A NOTE CAN BEND"},
        {"MIDI WITHOUT A CABLE", ""}, {"FORGETS EVERY PAIRED DEVICE", ""},
        {"SHARES THE SOUND'S WORK", "LEAVE IT ON"}, {"KNOBS AND BUTTONS, ONE BY ONE", ""}, {"VERSION AND LICENCE", ""},
        {"ERASES SETTINGS AND SOUNDS", "ASKS FIRST"}};
    uint32_t it = cur_page()->id[set_hot()];
    const char *h0, *h1;
    char nm[16], cnt[20];
    set_row(2, 0), set_row(3, 30);
    if (it == 0xFFu)
        return;
    h0 = HELP[it][0], h1 = HELP[it][1];
    if (it == MI_BT && bt_cfg.on) {                     /* connected, the name to look for, or not started yet */
        uint32_t st = bt_state();
        bt_name(nm);
        h0 = st == BT_READY ? "CONNECTED" : st == BT_PAIR ? "NOW CONNECT TO" : st == BT_VISIBLE ? "TURN RIGHT TO PAIR" : st == BT_START ? "STARTING" : "NOT RUNNING";
        h1 = st == BT_VISIBLE || st == BT_PAIR ? nm : st == BT_WAIT ? "TURN RIGHT: TRY AGAIN" : st == BT_START ? (song.playing ? "WHEN YOU STOP" : "RESTARTS THE FM-1") : "";
        if (st == BT_PAIR) {                            /* .. and for how long */
            str_cpy(cnt, h0, sizeof cnt);
            str_cpy(cnt + str_len(cnt), " ", 2);
            fmt_int(cnt + str_len(cnt), (int32_t)bt_pair_s());
            h0 = cnt;
        }
    }
    if ((it == MI_SERIAL && usb_serial != usb_cdc_now()) || (it == MI_RATE && usb_rate != usb_rate_now()))
        h1 = "WORKS AFTER A RESTART";
    if (it == MI_CPU1 && !cpu1_off && !mi_cpu1_have())
        h1 = "NOT RUNNING";
    if (ui.arm == 0xF0u + it)
        h1 = "TURN AGAIN TO DO IT";
    cv_text(5, 74, &FONT_S, h0, C_HI);
    cv_text(5, 92, &FONT_S, h1, ui.arm == 0xF0u + it ? C_WHITE : C_GRAY);
}
/* what a line opens: 2 ABOUT, 3 the question before a FACTORY RESET. Any button closes it */
UI_SMALL static void draw_menu(void)
{
    static const char *const T[4] = {&FELUCCA_VERSION[8], "GPL-3.0", "GITHUB.COM/TUGBOAT-SYNTH", "/TUGBOAT-FM1"};
    static const uint8_t TY[4] = {140, 156, 180, 196};  /* "TUGBOAT 26.1" -> "26.1" */
    uint32_t i, pass;
    if (!ui.force) {
        gauge_tick();
        frame_gauge();
        return;
    }
    scr_clear(0, H_HEAD, 240, 1);
    frame_head("GLO", ui.menu == 2 ? "ABOUT" : "RESET");
    for (pass = 0; pass < 2u; pass++) {                 /* the canvas holds 124 rows: two bands */
        cv_begin(240, pass ? 95u : 124u, C_BLACK);
        cv_oy = pass ? -124 : 0;
        if (ui.menu == 3) {
            cv_text(4, 4, &FONT_L, "ERASE SETTINGS,", C_WHITE);
            cv_text(4, 36, &FONT_L, "LOOP AND", C_WHITE);
            cv_text(4, 68, &FONT_L, "YOUR SOUNDS?", C_WHITE);
            cv_text(4, 108, &FONT_S, "CALIBRATION STAYS", C_GRAY);
            knob_badge(4, 149, ICON_KNOB_1, C_WHITE);
            cv_text(24, 148, &FONT_S, "TURN RIGHT TO ERASE", TE_RED);
            cv_text(24, 174, &FONT_S, "ANY BUTTON: NO, GO BACK", C_HI);
        } else {
            vg_place(VG_MARK, VG_MARK_BOX, 62, -8, 116, 0, 32768);  /* (26.1) vectors (vg.c) */
            vg_place(VG_WORD, VG_WORD_BOX, 46, 94, 148, 0, 32768);
            for (i = 0; i < 4u; i++)
                cv_text(120 - text_w(&FONT_S, T[i]) / 2, TY[i], &FONT_S, T[i], i ? C_GRAY : C_WHITE);
        }
        cv_oy = 0;
        cv_blit(0, H_HEAD + 1 + pass * 124u);
    }
}
#else
UI_SMALL static void draw_menu(void)
{
    uint32_t i, pass, sec = mi_sec(ui.menu_sel % MI_COUNT);
    uint32_t sig = ui.menu * 7u + ui.menu_sel * 131u + settings.palette * 1009u + settings.lowcut * 7919u +
                   settings.zoom * 104729u + lights_lvl * 1299709u + lights_keys * 15485863u +
                   lights_notes * 32452843u + usb_full * 49979687u + usb_serial * 86028121u +
                   knob_accel_off * 179424673u + usb_rate * 373587883u + cpu1_off * 674506111u + clk_out * 982451653u +
                   step_adv_off * 236887691u
        ;
    if (!ui.force && sig == ui.menu_sig) {
        return;
    }
    ui.menu_sig = sig;
    if (ui.force)                                   /* head + rule + two bands cover rows 0..229 */
        scr_clear(0, H_HEAD, 240, 1), scr_clear(0, H_HEAD + 1 + 124 + 95, 240, 240 - (H_HEAD + 1 + 124 + 95));
    cv_begin(240, H_HEAD, C_BLACK);
    cv_text(4, 1, &FONT_S, ui.menu == 2 ? "ABOUT" : ui.menu == 3 ? "FACTORY RESET" : "MENU", C_HI);
    if (ui.menu == 1) {                             /* the section and its number, as a page's "ENV DEST 2/2" */
        char t[16];
        str_cpy(t, MS_NAME[sec], sizeof t);
        str_cpy(t + str_len(t), " ", 2);
        fmt_int(t + str_len(t), (int32_t)sec + 1);
        str_cpy(t + str_len(t), "/", 2);
        fmt_int(t + str_len(t), MS_COUNT);
        cv_text(236 - text_w(&FONT_S, t), 1, &FONT_S, t, C_GRAY);
    }
    cv_blit(0, Y_HEAD);
    scr_fill(0, H_HEAD, 240, 1, C_LINE);
    for (pass = 0; pass < 2u; pass++) {             /* the canvas holds 124 rows: draw in two bands */
        cv_begin(240, pass ? 95u : 124u, C_BLACK);
        cv_oy = pass ? -124 : 0;
        if (ui.menu == 3) {                         /* the question */
            cv_text(4, 4, &FONT_L, "ERASE SETTINGS,", C_WHITE);
            cv_text(4, 36, &FONT_L, "LOOP AND", C_WHITE);
            cv_text(4, 68, &FONT_L, "USER PRESETS?", C_WHITE);
            cv_text(4, 112, &FONT_S, "SAMPLES AND CALIBRATION STAY", C_GRAY);
            cv_text(4, 140, &FONT_L, "OCT+ ERASES", TE_RED);
            cv_text(4, 180, &FONT_S, "OCT- CANCELS", C_HI);
        } else if (ui.menu == 2) {
            /* the logo, the version, the licence, where the source is; credits: the web page and LICENSING.md */
            static const char *const T[4] = {&FELUCCA_VERSION[8], "GPL-3.0", "GITHUB.COM/TUGBOAT-SYNTH", "/TUGBOAT-FM1"};
            static const uint8_t TY[4] = {140, 156, 184, 200};      /* "TUGBOAT 26.1" -> "26.1" */
            vg_place(VG_MARK, VG_MARK_BOX, 62, -8, 116, 0, 32768);  /* (26.1) vectors (vg.c) */
            vg_place(VG_WORD, VG_WORD_BOX, 46, 94, 148, 0, 32768);
            for (i = 0; i < 4u; i++)
                cv_text(120 - text_w(&FONT_S, T[i]) / 2, TY[i], &FONT_S, T[i], i ? C_GRAY : C_WHITE);
        } else {
            int32_t x = 2;
            for (i = 0; i < MS_COUNT; i++) {        /* the sections as tabs: this one lit (1.0: six, 4 apart: the
                                                     * last ends at 240) */
                int32_t w = text_w(&FONT_S, MS_NAME[i]);
                if (i == sec)
                    cv_rr(x - 2, 3, w + 4, 18, C_LINE);
                cv_text(x, 4, &FONT_S, MS_NAME[i], i == sec ? C_WHITE : C_DIM);
                x += w + 4;
            }
            for (i = MS_FIRST[sec]; i < MS_FIRST[sec + 1u]; i++) {
                uint32_t r = i - MS_FIRST[sec];
                int32_t y = MI_Y0 + (int32_t)r * MI_DY, xv;
                int cur = i == ui.menu_sel;
                uint16_t vc;
                const char *v = mi_value(i, &vc);
                char k[4] = {'K', (char)('1' + r), 0, 0};
                cv_rr(4, y + 2, 4, MI_DY - 8, cur ? C_WHITE : TE_COL[r & 3u]);   /* the knob's colour */
                xv = cv_text(14, y, &FONT_S, k, TE_COL[r & 3u]);
                cv_text(xv + 6, y, &FONT_S, MI_NAME[i], cur ? C_WHITE : C_GRAY);
                if (v[0] && text_w(&FONT_L, v) <= 222) {
                    xv = cv_text(14, y + 16, &FONT_L, v, cur && vc == C_HI ? C_WHITE : vc);
                } else if (v[0]) {                      /* (too wide for the large type: WHITE KEYS) */
                    xv = cv_text(14, y + 24, &FONT_S, v, cur && vc == C_HI ? C_WHITE : vc);
                } else {
                    const char *t = "OCT+ OPENS";
                    xv = cv_text(14, y + 24, &FONT_S, t, cur ? C_WHITE : C_DIM);
                }
                if (i == MI_COLOR) {                    /* the palette's colours */
                    uint32_t q;
                    for (q = 0; q < 5u; q++)
                        cv_rect(xv + 10 + (int32_t)q * 14, y + 28, 10, 10, pal[q]);
                }
                if (i == MI_SERIAL && usb_serial != usb_cdc_now())
                    cv_text(xv + 8, y + 30, &FONT_S, "RESTART", C_AMB);   /* (usb.c: at the next start) */
                if (i == MI_RATE && usb_rate != usb_rate_now())
                    cv_text(xv + 8, y + 30, &FONT_S, "RESTART", C_AMB);
                if (i == MI_CPU1 && !cpu1_off && !mi_cpu1_have())
                    cv_text(xv + 8, y + 30, &FONT_S, "NOT RUNNING", C_AMB);   /* (cpu1.c) */
            }
            if (MS_FIRST[sec + 1u] - MS_FIRST[sec] <= 3u) {   /* (a section of four rows: its fourth takes the help's place) */
                cv_text(4, MI_Y0 + 3 * MI_DY + 6, &FONT_S, "SELECT SECTION  KNOB SETS", C_DIM);
                cv_text(4, MI_Y0 + 3 * MI_DY + 22, &FONT_S, "OCT+ OK   OCT- CLOSE", C_DIM);   /* (rows .. 218) */
            }
        }
        cv_oy = 0;
        if (!pass && ui.menu == 1 && TUGBOAT_SYNTH)
            cv_blit_from(0, H_HEAD + 1, 16);         /* (the tabs' rows: below) */
        else
            cv_blit(0, H_HEAD + 1 + pass * 124u);
    }
}
#endif

UI_SMALL static void enc_drop(void)                             /* knob turns nobody takes */
{
    uint32_t k;
    for (k = 0; k < NE; k++)
        panel_enc(k);
}

UI_SMALL static void menu_close(void)
{
    if (song.playing || transport_req)
        settings_later = 1;                            /* (a flash write stops the audio: once stopped) */
    else
        settings_save();                               /* palette / panel table, if changed */
    ui.menu = 0;
    ui.force = 1;
    go_home();
}

/* item i: a knob turned s (> 0 right, < 0 left), or 0: OCT+ (steps round, toggles, or opens) */
UI_SMALL static void mi_set(uint32_t i, int32_t s)
{
    switch (i) {
    case MI_COLOR:                                     /* both ways round; OCT+ the next */
        settings.palette = (settings.palette + (s < 0 ? PAL_N - 1u : 1u)) % PAL_N;
        palette_set(settings.palette);
        ui.force = 1;
        break;
#if TUGBOAT_SYNTH
    case MI_THEME:                                     /* right LIGHT, left DARK */
        theme_light = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !theme_light);
        palette_set(settings.palette);
        ui.force = 1;
        break;
#else
    case MI_ZOOM:
    case MI_LOWCUT: {                                  /* right ON, left OFF; OCT+ toggles */
        uint32_t *v = i == MI_LOWCUT ? &settings.lowcut : &settings.zoom;
        *v = s > 0 ? 1u : s < 0 ? 0u : !*v;
        fx_lowcut = (uint8_t)(settings.lowcut != 0);
        break;
    }
#endif
    case MI_USB:                                       /* right FULL, left MASTER */
        usb_full = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !usb_full);
        break;
    case MI_SERIAL:
        usb_serial = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !usb_serial);
        break;
    case MI_ACCEL:                                     /* (0.7) right ON, left OFF; OCT+ toggles */
        knob_accel_off = (uint8_t)(s > 0 ? 0u : s < 0 ? 1u : !knob_accel_off);
        break;
    case MI_RATE:                                      /* (0.7) AUTO, 44.1, 48 (stops at the ends); OCT+ steps round */
        if (s > 0 && usb_rate < 2u)
            usb_rate++;
        else if (s < 0 && usb_rate > 0u)
            usb_rate--;
        else if (!s)
            usb_rate = (uint8_t)((usb_rate + 1u) % 3u);
        break;
#if !TUGBOAT_SYNTH
    case MI_ADV:                                       /* (1.0) right ON, left OFF; OCT+ toggles */
        step_adv_off = (uint8_t)(s > 0 ? 0u : s < 0 ? 1u : !step_adv_off);
        break;
#endif
    case MI_CLKOUT:                                    /* (0.7) right ON, left OFF; OCT+ toggles */
        clk_out = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !clk_out);
        break;
    case MI_CPU1:                                      /* (0.7) right ON, left OFF; OCT+ toggles: live (the next block) */
        cpu1_off = (uint8_t)(s > 0 ? 0u : s < 0 ? 1u : !cpu1_off);
        cpu1_units = cpu1_off ? 0 : -1;
        if (!cpu1_off && !cpu1_on())                   /* (core 1 starts at power-on only) */
            ui_message("AT THE NEXT POWER-ON");
        break;
#if TUGBOAT_SYNTH
    case MI_MPE:                                       /* OFF, then the bend range; OCT+ steps round */
        if (s > 0 && mpe_mode + 1u < MPE_MODES)
            mpe_mode++;
        else if (s < 0 && mpe_mode > 0u)
            mpe_mode--;
        else if (!s)
            mpe_mode = (uint8_t)((mpe_mode + 1u) % MPE_MODES);
        part_let_go(1), part_let_go(2);
        mpe_reset();
        break;
    case MI_BT: {                                      /* OFF, ON, PAIR (a minute for a new device; the radio must run:
                                                        * ON restarts the FM-1 for it, bt.c); OCT+ steps round */
        uint32_t st = bt_state();
        if (st == BT_OFF)
            bt_set(s >= 0);
        else if (st == BT_WAIT && s > 0)
            bt_set(1);                                 /* (the radio did not start: again) */
        else if (st == BT_PAIR && s < 0)
            bt_pair(0);
        else if (st == BT_VISIBLE && s >= 0)
            bt_pair(1);
        else if (st == BT_READY && s > 0)
            ui_message("ONE DEVICE AT A TIME");
        else if (s <= 0)
            bt_set(0);
        break;
    }
    case MI_FORGET:                                    /* OCT+ only */
        if (!s && bt_known()) {
            bt_forget();
            ui_message("ALL FORGOTTEN");
        }
        break;
#endif
    case MI_NOTES:
        lights_notes = (uint8_t)(s > 0 ? 1u : s < 0 ? 0u : !lights_notes);
        break;
#if TUGBOAT_SYNTH
    case MI_KEYS:
        keys_look_set((uint32_t)clamp((int32_t)keys_look() + (s < 0 ? -1 : 1), 0, (int32_t)KEYS_LOOKS - 1));
        if (keys_look() && !lights_lvl)
            lights_lvl = LIGHTS_LOW;                   /* keys lit need a level: the lowest */
        break;
#endif
    case MI_LIGHTS:
#if !TUGBOAT_SYNTH
    case MI_KEYS:
#endif
    {                                                  /* brighter / dimmer (stops at the ends); OCT+ steps round */
        uint8_t *v = i == MI_LIGHTS ? &lights_lvl : &lights_keys;
        uint32_t n = i == MI_LIGHTS ? LIGHTS_N : KEYS_N;
        if (s > 0 && *v + 1u < n)
            (*v)++;
        else if (s < 0 && *v > 0u)
            (*v)--;
        else if (!s)
            *v = (uint8_t)((*v + 1u) % n);
        if (i == MI_KEYS && lights_keys && !lights_lvl)
            lights_lvl = LIGHTS_LOW;                   /* keys lit need a level: the lowest */
        break;
    }
    case MI_PANEL:                                     /* actions: OCT+ only */
        if (!s) {
            panel_setup();
            ui.force = 1;
        }
        break;
    case MI_ABOUT:
    case MI_RESET:
        if (!s) {
            ui.menu = i == MI_ABOUT ? 2 : 3;
            ui.force = 1;
            fr_t0 = fm1_ms;
        }
        break;
    default:
        break;
    }
}

#if TUGBOAT_SYNTH
static uint32_t tap_eat;                                /* ui_input.c */
static uint8_t home_eat;
UI_SMALL static void menu_input(uint32_t pressed)       /* ABOUT, the question: a button closes it (and does what it always does) */
{
    int32_t s = panel_enc(EN_K1);
    if (ui.menu == 3 && s > 0 && fm1_ms - fr_t0 >= FR_MIN_MS) {
        if (factory_reset())                            /* (restarts; back here only when the flash refused) */
            ui_message("RESET FAILED");
        pressed = 1;
    }
    enc_drop();
    if (pressed) {
        ui.menu = 0, ui.force = 1;
        tap_eat = pressed;
        home_eat = (uint8_t)((pressed >> panel.btn[B_HOME]) & 1u);
    }
}
/* KNOB 1..4 on a settings page */
UI_SMALL static void set_turn(uint32_t k, int32_t s)
{
    uint32_t it = cur_page()->id[k];
    if (it == 0xFFu)
        return;
    if (MI_ACT(it)) {
        if (s < 0 || (it == MI_FORGET && !bt_known()))
            return;
        if (it != MI_ABOUT && it != MI_RESET && ui.arm != 0xF0u + it) {   /* one detent arms, a second one acts */
            ui.arm = (uint8_t)(0xF0u + it), ui.arm_t = 90;
            return;
        }
        ui.arm = 0;
        s = 0;
    }
    mi_set(it, s);
    settings_later = 1;
}
#else
/* menu: SELECT the section, KNOB 1..3 its settings, PRESETS the cursor, OCT+ ok, OCT- close (ABOUT -> the section) */
UI_SMALL static void menu_input(uint32_t pressed)
{
    int32_t s;
    uint32_t k, ok = (pressed >> panel.btn[B_OCTUP]) & 1u, back = (pressed >> panel.btn[B_OCTDN]) & 1u;
    uint32_t sel = ui.menu_sel % MI_COUNT, sec = mi_sec(sel), n = MS_FIRST[sec + 1u] - MS_FIRST[sec];
    if (back) {
        if (ui.menu >= 2)
            ui.menu = 1, ui.force = 1;
        else
            menu_close();
        return;
    }
    if (ui.menu != 1) {
        if (ui.menu == 3 && ok && fm1_ms - fr_t0 >= FR_MIN_MS) {
            if (factory_reset())                       /* (restarts; back here only when the flash refused) */
                ui_message("RESET FAILED");
            ui.menu = 1;
            ui.force = 1;
        }
        enc_drop();
        return;
    }
    if ((s = panel_enc(EN_SELECT)) != 0) {             /* the section before / after (stops at the ends) */
        int32_t to = clamp((int32_t)sec + (s > 0 ? 1 : -1), 0, MS_COUNT - 1);
        if ((uint32_t)to != sec) {
            ui.menu_sel = MS_FIRST[to];
            ui.force = 1;
        }
        enc_drop();
        return;
    }
    if ((s = panel_enc(EN_PRESET)) != 0)               /* the cursor, round the section's rows */
        ui.menu_sel = (uint8_t)(MS_FIRST[sec] + (sel - MS_FIRST[sec] + (s > 0 ? 1u : n - 1u)) % n);
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0 && k < n) {
            ui.menu_sel = (uint8_t)(MS_FIRST[sec] + k);   /* (the cursor follows the knob turned) */
            mi_set(MS_FIRST[sec] + k, s);
        }
    if (ok)
        mi_set(ui.menu_sel % MI_COUNT, 0);
    enc_drop();                                        /* swallow the rest while the menu is up */
}
#endif
