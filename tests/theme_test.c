/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The screen's colours from the web editor (firmware/src/editor_theme.c, gfx.c theme) on tests/editor_host.c: the list,
 * showing without keeping, CUSTOM kept over a power cycle, too dark refused, what an older firmware finds, a backup.
 *   theme_test [DIR]: the screens as DIR/theme-*.ppm */
static unsigned char tx[65536];
static unsigned tx_n;
#define ED_RX_BYTE(b) do { if (tx_n < sizeof tx) tx[tx_n++] = (b); } while (0)
#include "editor_host.c"

static int fails;
static void check(int ok, const char *what) { printf("theme: %-100s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static uint8_t ans[600];
static uint32_t ans_n;
static uint32_t ask(const uint8_t *a, uint32_t na)      /* THEME as the editor sends it; the answer's rc (255: none) */
{
    uint8_t f[64] = {ED_HDR0, ED_HDR1, ED_HDR2, ED_THEME};
    uint32_t i;
    memcpy(f + 4, a, na);
    rx_take(), tx_n = 0;
    usb_sysex(f, 4 + na);
    ed_service();
    rx_take();
    for (i = 0; i + 6u < tx_n && !(tx[i] == 0xF0 && tx[i + 4] == ED_THEME); i++) ;
    ans_n = 0;
    if (i + 6u >= tx_n) return 255;
    for (i += 5; i < tx_n && tx[i] != 0xF7; i++) ans[ans_n++] = tx[i];
    return ans_n > 1u && ans[0] == a[0] ? ans[1] : 254;
}
static uint32_t col(uint32_t op, uint32_t two, uint32_t a, uint32_t b)
{
    uint8_t m[14] = {(uint8_t)op, (uint8_t)two};
    int i;
    for (i = 0; i < 3; i++) {
        uint32_t x = a >> (16 - 8 * i) & 255u, y = b >> (16 - 8 * i) & 255u;
        m[2 + 2 * i] = (uint8_t)(x >> 7), m[3 + 2 * i] = x & 127u, m[8 + 2 * i] = (uint8_t)(y >> 7), m[9 + 2 * i] = y & 127u;
    }
    return ask(m, 14);
}
#define ASK(...) ask((const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}))
#define C565(h) RGB((h) >> 16 & 255, (h) >> 8 & 255, (h) & 255)
static void power_cycle(void)
{
    memset(&theme, 0, sizeof theme), theme_light = 0, memset(&settings, 0xA5, sizeof settings);
    settings.magic = 0;
    persist_boot(), settings_init();
}
static void quiet(void) { uint32_t i; for (i = 0; i < 400u; i++) ui_frame(); }      /* 6.4 s: the settings are written when quiet */
static const char *dir;
static void ppm(const char *n)
{
    char p[300]; FILE *f; uint32_t i;
    if (!dir) return;
    ui.force = 1; ui_draw();
    snprintf(p, sizeof p, "%s/theme-%s.ppm", dir, n);
    if (!(f = fopen(p, "wb"))) return;
    fprintf(f, "P6\n240 240\n255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint32_t c = swap16(screen[i]);
        fputc((int)((c >> 11) * 255 / 31), f), fputc((int)((c >> 5 & 63) * 255 / 63), f), fputc((int)((c & 31) * 255 / 31), f);
    }
    fclose(f);
}
static double wcag(uint32_t h)                          /* the contrast on black, as WCAG has it */
{
    double l = 0, w[3] = {.2126, .7152, .0722}; int i;
    for (i = 0; i < 3; i++) { double x = (h >> (16 - 8 * i) & 255u) / 255.0; l += w[i] * (x <= .04045 ? x / 12.92 : pow((x + .055) / 1.055, 2.4)); }
    return (l + .05) / .05;
}

static double lum(uint32_t c) { return (wcag((c >> 11) * 255 / 31 << 16 | (c >> 5 & 63) * 255 / 63 << 8 | (c & 31) * 255 / 31)) * .05 - .05; }
int main(int argc, char **argv)
{
    uint32_t i, k, bad, e;
    dir = argc > 1 ? argv[1] : 0;
    harness_init(); settings.magic = SETTINGS_MAGIC; go_home();
    for (i = 0; i < 20u; i++) ui_frame();

    check(ASK(0) == 0 && ans[2] == 4 && ans[3] == 5 && !strcmp((char *)ans + 4, "HARBOR"), "the list: five, TUGBOAT in use");
    { uint32_t at = 4, n; for (n = 0; n < 4; n++) at += (uint32_t)strlen((char *)ans + at) + 1u + 12u;
      check(!strcmp((char *)ans + at, "TUGBOAT") && ans_n == at + 20u + 2u + 12u + 1u && !ans[at + 20u] && !ans[ans_n - 1], "the list: whole, CUSTOM not set"); }
    ui.menu_sel = MI_COLOR;
    for (k = 0, i = 0; i < 5u; i++) mi_set(MI_COLOR, 1), k |= 1u << settings.palette;
    check(k == 31u && settings.palette == 4u, "menu COLOR: the five, no CUSTOM before there is one");
    check(ASK(1, 5) == 1 && settings.palette == 4u, "CUSTOM cannot be chosen before it is set");
    check(ASK(1, 2) == 0 && settings.palette == 2u && C_HI == PALETTES[2].c[4], "a theme chosen from the editor: SEA");
    quiet(); power_cycle();
    check(settings.palette == 2u, ".. kept");
    /* THEME: dark or light, whichever the colour */
    ui.menu_sel = MI_THEME; mi_set(MI_THEME, 1); settings_save(); quiet();
    { persist_t p; st_load(OBJ_SETTINGS, &p, sizeof p);
      check(C_BLACK == PAPER && !C_WHITE && settings.palette == 2u && p.palette == 2u, "THEME LIGHT: ink on paper, the colour stays SEA"); }
    power_cycle();
    check(theme_light && settings.palette == 2u && C_BLACK == PAPER && !theme.set && !theme.light, ".. kept over a power cycle, without a CUSTOM");
    for (bad = 0, i = 0; i < 100005u; i++) {            /* the five, then any colour CUSTOM may have */
        uint32_t h = (i * 2654435761u) >> 8; theme_t t = {1, 0, 0, {(uint8_t)(h >> 16), (uint8_t)(h >> 8), (uint8_t)h}}; palette_t p, q;
        double a = lum(PAPER) + .05;
        if (i < 5u) p = PALETTES[i]; else if (rgb_readable(t.a)) theme_make(&p, &t); else continue;
        palette_paper(&q, &p);
        #define ON(c) (a / (lum(c) + .05))
        bad |= (ON(ink_hi[INK_TYPE]) < 4.5 || ON(ink_at[INK_TYPE]) < 4.5 || ON(q.c[1]) < 4.4 || ON(q.c[2]) < 4.5) << 0;
        bad |= (ON(ink_hi[INK_THIN]) < 3 || ON(ink_at[INK_THIN]) < 2.4) << 1;
        bad |= ((lum(q.t[0]) + .05) / .05 < 4.1 || (lum(q.where) + .05) / .05 < 4.1) << 2;
        bad |= (ON(q.t[0]) < 1.25) << 3;
        bad |= (q.where == q.t[0]) << 4;
    }
    if (bad) printf("light: %x\n", bad);
    check(!bad, ".. every colour: texts readable on the paper, thin lines seen, black readable on it");
    palette_set(4);
    check(C_HI == PALETTES[4].c[4] && C_WHERE == PALETTES[4].where, ".. TUGBOAT's own yellow and orange");
    cv_begin(40, 40, C_BLACK); cv_rect(0, 0, 20, 40, C_HI); cv_rect(20, 0, 20, 40, C_WHITE);
    check(ink_text(C_BLACK, 2, 2) == 0u && ink_text(C_BLACK, 22, 2) == C_BLACK && ink_text(C_HI, 2, 2) == ink_hi[INK_TYPE], ".. on yellow black, on black the paper's colour");
    ASK(1, 4); ppm("light-home");
    check(ASK(5, 2) == 1 && theme_light && ASK(5, 0) == 0 && !C_BLACK && C_WHITE == 0xFFFFu && settings.palette == 4u, ".. from the editor: dark again"); quiet();

    /* showing */
    e = fl_erases;
    check(col(2, 0, 0xFF60C0, 0) == 0 && C_HI == C565(0xFF60C0) && TE_COL[3] == C_HI && settings.palette == 4u && !theme.set, "shown: at once, not kept");
    for (i = 0; i < 150u; i++) ui_frame();
    check(C_HI == C565(0xFF60C0), "shown: still there 2.4 s later");
    for (i = 0; i < 60u; i++) ui_frame();
    check(C_HI == PALETTES[4].c[4] && !theme_shown, "3 s without the editor: TUGBOAT again");
    col(2, 1, 0x60FFC0, 0xFF80FF);
    check(C_WHERE == C565(0xFF80FF), "shown: two colours");
    check(ASK(4) == 0 && C_HI == PALETTES[4].c[4], "the end of showing: TUGBOAT again");
    col(2, 0, 0x60FFC0, 0); mi_set(MI_COLOR, 1);
    check(settings.palette == 0u && C_HI == PALETTES[0].c[4] && !theme_shown, "COLOR turned while showing: the FM-1 wins");
    mi_set(MI_COLOR, -1); settings_save(); quiet();
    check(!theme.set, "nothing of it kept");

    /* kept */
    check(col(3, 1, 0xFF60C0, 0x60E0FF) == 0 && settings.palette == PAL_CUSTOM && theme.set, "kept: CUSTOM, in use");
    quiet();
    { persist_t p; st_load(OBJ_SETTINGS, &p, sizeof p);
      check(p.palette == 4u, "an older firmware finds TUGBOAT there, not a number it does not know"); }
    e = fl_erases;
    settings_save(); check(fl_erases == e, "not written again");
    power_cycle();
    check(settings.palette == PAL_CUSTOM && C_HI == C565(0xFF60C0) && C_WHERE == C565(0x60E0FF), "a power cycle: the same two colours");
    ASK(0);
    check(ans[2] == 5 && ans[ans_n - 15] == 1 && ans[ans_n - 14] == 1 && ans[ans_n - 13] == 1 && ans[ans_n - 12] == 127 && ans[ans_n - 2] == 127, "the list has it");
    for (k = 0, i = 0; i < 6u; i++) mi_set(MI_COLOR, 1), k |= 1u << settings.palette;
    check(k == 63u && settings.palette == PAL_CUSTOM && !strcmp(palette_name(5), "CUSTOM"), "menu COLOR: six now");
    mi_set(MI_COLOR, 1); settings_save(); power_cycle();
    check(settings.palette == 0u && theme.set, "another one chosen on the FM-1: kept, CUSTOM still in the list");
    ASK(1, 5); quiet();
    {   /* a backup's settings */
        persist_t p; persist_fill(&p); p.palette = 1;
        check(settings_restore(&p, sizeof p) == 0 && settings.palette == 1u && C_HI == PALETTES[1].c[4], "a backup restored: its theme");
        power_cycle(); check(settings.palette == 1u && theme.set, ".. after a power cycle too, CUSTOM still in the list");
    }
    ASK(1, 5); quiet();
    {   /* how the list of sounds is grouped (SELECT) */
        find_by = FB_KIND; usb_rate = 2; settings_save(); quiet(); power_cycle();
        check(find_by == FB_KIND && usb_rate == 2u, "the list grouped by KIND: kept, and the USB rate beside it"); find_by = FB_SYNTH; usb_rate = 0;
    }
    {   /* a damaged side record; one with a colour too dark */
        side2_t s; persist_t p; int c;
        st_side_load(OBJ_SETTINGS, &s, sizeof s);
        s.th.t.a[0] = s.th.t.a[1] = s.th.t.a[2] = 8; s.th.crc = st_crc32(&s.th, sizeof s.th - 4u);
        memset(&theme, 0, sizeof theme); settings.palette = 4; side_take(&s);
        check(!theme.set && settings.palette == 4u, "a stored colour too dark: not taken");
        s.th.crc ^= 1u; side_take(&s); check(!theme.set, "damaged: not taken");
        memset(&s.th, 0xFF, sizeof s.th); side_take(&s); check(!theme.set, "an older firmware's record: not there");
        (void)p, (void)c;
    }
    power_cycle();
    check(settings.palette == PAL_CUSTOM, "(back)");

    /* readable */
    check(col(3, 0, 0x202020, 0) == 2 && theme.a[0] == 0xFF, "too dark: refused, nothing changed");
    check(col(2, 0, 0x0000FF, 0) == 2, "pure blue: too dark");
    check(col(3, 1, 0xFFFFFF, 0x300000) == 2, "a second colour too dark: refused");
    check(col(3, 0, 0xFFFFFF, 0x300000) == 0 && C_WHERE != C565(0x300000), "one not chosen does not count");
    {
        uint32_t lo = 0, hi = 0;
        for (i = 0; i < 200000u; i++) {
            uint32_t h = (i * 2654435761u) >> 8;
            uint8_t c[3] = {(uint8_t)(h >> 16), (uint8_t)(h >> 8), (uint8_t)h};
            double w = wcag(h);
            lo += w >= 4.5 && !rgb_readable(c);         /* (the editor lets it through and the FM-1 not) */
            hi += w < 4.2 && rgb_readable(c);
        }
        check(!lo && !hi, "readable: whatever the editor's 4.5 lets through the FM-1 takes; nothing under 4.2");
    }
    for (bad = 0, i = 0; i < 100000u; i++) {            /* all that is worked out is readable */
        uint32_t h = (i * 2654435761u) >> 8, q; theme_t t = {1, 0, 0, {(uint8_t)(h >> 16), (uint8_t)(h >> 8), (uint8_t)h}}; palette_t p;
        if (!rgb_readable(t.a)) continue;
        theme_make(&p, &t);
        q = p.c[3]; q = (q >> 11) << 19 | (q >> 5 & 63u) << 10 | (q & 31u) << 3;
        bad += wcag(q) < 2.6 || p.where == p.t[0];
    }
    check(!bad, "the quieter colour worked out: 2.6 at least; the page you are on never in the knobs' colour");

    /* a large frame's buffer is free before its reply goes out: a host that asks again at once is heard (seen on an
     * FM-1: about one request in 2000 lost). The queue full, so that the reply waits and ota_idle() looks */
    {
        static const uint8_t Q[5] = {ED_HDR0, ED_HDR1, ED_HDR2, ED_PING, 0};
        idle_taken = 0; rx_take(); so_w += SXQ;
        memcpy(sx_frame, Q, sizeof Q); sx_frame_len = sizeof Q; sx_ready = 1;
        ed_service(); rx_take();
        check(!idle_taken && !sx_ready, "the frame buffer is free before the reply leaves");
    }

    /* bad requests */
    memset(&theme, 0, sizeof theme), settings.palette = 4, palette_set(4);
    for (bad = 0, i = 0; i < 20000u; i++) {
        uint8_t m[20]; uint32_t n = i % 20u;
        for (k = 0; k < n; k++) m[k] = (uint8_t)((i * 2654435761u >> (k + 3)) & 127u);
        if (n) m[0] = (uint8_t)(i / 20u % 7u);
        ask(m, n);
        bad |= settings.palette >= PAL_N || (theme.set && !rgb_readable(theme.a)) || theme.two > 1u;
    }
    check(!bad && col(2, 0, 0xFFFFFF, 0) == 0, "20000 odd requests: always a theme that is there and readable");
    ASK(4);

    ASK(1, 4); col(3, 1, 0xFF60C0, 0x60E0FF);
    for (i = 0; i < 20u; i++) ui_frame();
    ppm("custom-home");
    km_open_id(FAM_GLO, SC_SET, MI_COLOR); ppm("custom-menu"); go_home(), ui.force = 1;
    for (k = 0; k < 2u; k++) {
        edges_btn |= 1u << panel.btn[B_ENV], fm1_in.buttons = 1u << panel.btn[B_ENV]; ui_frame();
        fm1_in.buttons = 0; ui_frame();
    }
    ppm("custom-page"); ASK(1, 4); ppm("tugboat-page");
    {   /* in a backup (editor.c, object 16): after the settings, which keep no CUSTOM */
        theme_t a = theme, x; uint32_t n = 0, m; const uint8_t *p;
        settings.palette = PAL_CUSTOM; p = ed_bk_obj(16, &n); memcpy(&x, p, sizeof x);
        #define PUT16(len) (memcpy(ED_BK_RAW, &x, sizeof x), ed_bk_id = 16, ed_bk_len = ed_bk_pos = (len), ed_bk_crc = st_crc32(ED_BK_RAW, (len)), ed_bk_commit())
        memset(&theme, 0, sizeof theme), settings.palette = 2;
        check(n == sizeof x && !PUT16(n) && settings.palette == PAL_CUSTOM && !memcmp(theme.a, a.a, 3) && !memcmp(theme.b, a.b, 3), "a backup brings CUSTOM back, and in use");
        for (bad = 0, m = 1; m < n; m++) bad |= PUT16(m) != 2u;
        x.a[0] = x.a[1] = x.a[2] = 9; bad |= PUT16(n) != 2u;
        check(!bad && !memcmp(theme.a, a.a, 3), ".. a wrong or unreadable one is refused");
        check(!PUT16(0) && !theme.set && settings.palette == 4u, ".. one without: no CUSTOM");
    }
    {
        theme_t x; uint32_t n = 0; const uint8_t *p;
        theme_light = 1, settings.palette = 2; p = ed_bk_obj(16, &n); memcpy(&x, p, sizeof x), theme_light = 0;
        check(n == sizeof x && !PUT16(n) && theme_light && settings.palette == 2u && C_BLACK == PAPER && !theme.set, "a backup brings the light theme back, the colour its own");
        x.light = 2; check(PUT16(n) == 2u && !PUT16(0) && !theme_light, ".. a wrong one refused; one without: dark");
        theme_light = 1; settings_save(); quiet();
    }
    check(factory_reset() == 0, "FACTORY RESET");
    power_cycle();
    check(settings.palette == 4u && !theme.set && !theme_light, ".. TUGBOAT, dark, no CUSTOM");
    printf("theme: %d failed\n", fails);
    return fails != 0;
}
