/* SPDX-License-Identifier: GPL-3.0-only */
/* Nothing smears: on a display that takes its pixels late (tests/panel_emu.c), the start animation at every frame, and 1500
 * times a few quick moves and a stop, the screen is exactly what drawing it from nothing gives. Exit status: 1 if not */
#define REAL_LCD 1
#define TUGBOAT_UI_MAIN tugboat_main
#include "tugboat_ui_test.c"
static uint16_t was[240 * 240];
static uint32_t seed = 7;
static uint32_t rnd(uint32_t n) { seed = seed * 1664525u + 1013904223u; return (seed >> 8) % n; }
static void run_on(uint32_t n) { while (n--) { ui_input(); ui_leds(); ui_draw(); fm1_ms += 17; } }
static uint32_t differ(uint32_t y0, uint32_t y1, const char *what, uint32_t k)
{
    uint32_t i, d = 0;
    lcd_sync();
    for (i = y0 * 240u; i < y1 * 240u; i++)
        d += was[i] != screen[i];
    if (d)
        printf("smear: %s %u: %u pixels differ\n", what, k, d);
    return d != 0;
}
int main(int argc, char **argv)
{
    static const uint8_t B[] = {B_FX, B_EDIT, B_ENV, B_LFO, B_GLO, B_SCL, B_ARP, B_SAVE, B_SEQ, B_HOME};
    static const uint8_t K[] = {EN_SELECT, EN_PRESET, EN_ALGO, EN_K1, EN_K2, EN_K3, EN_K4};
    char *av[] = {argv[0], argc > 1 ? argv[1] : "."};
    uint32_t t, k, m, n, bad = 0;
    { FILE *q = freopen("/dev/null", "w", stdout); (void)q; tugboat_main(2, av); q = freopen("/dev/stderr", "w", stdout); }
    sloop_splash();
    for (t = 0; t <= SPL_MS; t += 17u) {
        sloop_splash_at(t);
        lcd_sync();
        memcpy(was, screen, sizeof was);
        lcd_fill(0, 0, 240, 240, 0);
        sloop_word_draw(0);
        sloop_splash_at(t);
        bad += differ(0, 240, "the start, ms", t);
    }
    scr_fast = 1;
    lcd_fill(0, 0, 240, 240, 0);
    song.playing = 0, panic_req = 1, ui.menu = 0, vis_on = 0;
    go_home(), ui.force = 1, frames(200);
    memset(scope_buf, 0, sizeof scope_buf), memset(scope_bufr, 0, sizeof scope_bufr);
    for (k = 0; k < 40u; k++) {                         /* from the logo to HOME: the sea opens, the parts slide in; left alone, or a button in between */
        lcd_fill(0, 0, 240, 240, 0);
        sloop_splash_at(SPL_MS);
        scr_p = scr_pp = 0, scr_ms = 0, ui.msg_t = 0;
        run_on(k), fm1_in.buttons |= k & 1u ? BT(B[k / 2u % 10u]) : 0u;
        run_on(2), fm1_in.buttons = 0, ui.msg_t = 0, run_on(k & 1u ? 150 : 60);
        lcd_sync();
        memcpy(was, screen, sizeof was);
        lcd_fill(0, 0, 240, 240, 0x1234);
        layer_shown = 0, vis_shown_last = 0, ui.force = 1, run_on(3);
        bad += differ(0, 240, "from the logo, frame", k);
        go_home(), ui.force = 1, run_on(20);
    }
    for (k = 0; k < 1500u; k++) {
        for (m = rnd(12) + 1u; m; m--)
            if (!rnd(4)) {
                uint8_t b = B[rnd(10)];
                fm1_in.buttons |= BT(b), run_on(1u + rnd(3)), fm1_in.buttons &= ~BT(b);
            } else {
                uint8_t e = K[rnd(7)];
                int s = rnd(2) ? 1 : -1;
                for (n = 1u + rnd(6); n; n--)
                    encs[panel.enc[e]] = s * (1 + (int)rnd(3)), run_on(1);
            }
        ui.msg_t = 0, run_on(150);
        lcd_sync();
        memcpy(was, screen, sizeof was);
        lcd_fill(0, 0, 240, 240, 0x1234);
        layer_shown = 0, vis_shown_last = 0, ui.force = 1, run_on(3);   /* (HOME's sea moves by itself) */
        bad += differ(Y_LABEL, ui.home && !ui.brw_t ? Y_GRAPH : 240, "page", ui.page);
    }
    printf("smear: the start and 1500 quick stops, %u with something left\n", bad);
    return bad != 0;
}
