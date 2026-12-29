/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1's screen does not flicker: from page to page, a button's keys, the map, the settings, the list of sounds
 * and back, no pixel shows anything but the old and the new screen, and nothing of the old one stays. V=1: every step's numbers */
#define REAL_LCD 1
#define TUGBOAT_UI_MAIN tugboat_main
#include "tugboat_ui_test.c"
static uint16_t was[240 * 240], got[240 * 240];
static uint32_t worst, steps, flicks, most, sum_bytes;
static char worst_at[64];
static void step(const char *what, uint32_t stale)
{
    uint32_t i, bad, st = 0, bytes, k, late = 0;
    fm1_lcd_wait();
    memcpy(was, screen, sizeof was);
    emu_flicker(was);
    emu_bytes = 0;
    ui_draw(); fm1_ms += 16;
    bad = emu_flicker(was), bytes = emu_bytes;
    memcpy(got, screen, sizeof got);
    if (!getenv("WHERE")) for (k = 0; k < 14u; k++) { ui_draw(); fm1_ms += 16; }
    fm1_lcd_wait();
    for (i = 0; i < 240u * 240u; i++) late += got[i] != screen[i];
    if (stale) {                                    /* the same screen, drawn on garbage: anything different was left over */
        memcpy(got, screen, sizeof got);
        lcd_fill(0, 0, 240, 240, 0x1234);
        layer_shown = 0, vis_shown_last = 0, ui.force = 1;
        ui_draw();
        fm1_lcd_wait();
        for (i = 0; i < 240u * 240u; i++) if (got[i] != screen[i]) { st++; if (getenv("WHERE")) printf("    left %u,%u %04x %04x\n", i % 240u, i / 240u, got[i], screen[i]); }
    }
    if (bad && getenv("WHERE")) for (k = 0; k < 240u; k++) { uint32_t x, a = 240, b = 0, c = 0; for (x = 0; x < 240u; x++) if (emu_bad[k * 240u + x]) c++, a = x < a ? x : a, b = x; if (c) printf("    row %u: %u px, %u..%u\n", k, c, a, b); }
    steps++, sum_bytes += bytes;
    if (bytes > most) most = bytes;
    if (bad > worst) worst = bad, snprintf(worst_at, sizeof worst_at, "%s", what);
    if (bad || st > 0) flicks++;
    if (getenv("V") || bad || st) printf("  %-28s flicker %5u  left over %5u  settles later %5u  sent %6u B = %u ms\n", what, bad, st, late, bytes, bytes * 8u / 30000u);
}
static void go(const char *what, uint32_t st) { ui_input(); ui_leds(); step(what, st); }
int main(int argc, char **argv)
{
    static const uint8_t B[] = {B_FX, B_EDIT, B_ENV, B_LFO, B_GLO, B_SCL, B_ARP, B_SAVE};
    char nm[64];
    uint32_t i, k;
    (void)argc;
    { FILE *q = freopen("/dev/null", "w", stdout); (void)q; tugboat_main(2, argv); q = freopen("/dev/stderr", "w", stdout); }
    lcd_fill(0, 0, 240, 240, 0);
    song.playing = 0; panic_req = 1; ui.menu = 0; vis_on = 0; go_home(); ui.force = 1; frames(300);
    memset(scope_buf, 0, sizeof scope_buf); memset(scope_bufr, 0, sizeof scope_bufr);
    ui.msg_t = 0; frames(3);
    for (i = 0; i < sizeof B; i++) {
        uint32_t f0;
        fm1_in.buttons |= BT(B[i]); ui_input(); fm1_in.buttons &= ~BT(B[i]);
        snprintf(nm, sizeof nm, "HOME to %s", E_NAME[0] ? B_NAME[B[i]] : ""); go(nm, 1);
        for (f0 = ui.page, k = 0; k < 20u; k++) {
            encs[panel.enc[EN_SELECT]] = 1;
            snprintf(nm, sizeof nm, "%s page %u", B_NAME[B[i]], k + 2u); go(nm, 1);
            if (ui.page == f0) break;
            f0 = ui.page;
        }
        press(B[i]); frames(30); fm1_in.buttons &= ~BT(B[i]);
        go("its keys, let go", 1);
        fm1_in.buttons |= BT(B[i]); ui_input(); fm1_ms += 400;
        snprintf(nm, sizeof nm, "%s held", B_NAME[B[i]]); go(nm, 1);
        fm1_in.buttons &= ~BT(B[i]); frames(2);
        encs[panel.enc[EN_K1]] = 1; go("KNOB 1", 0); frames(60);
        encs[panel.enc[EN_PRESET]] = 1; go("PRESETS: the list", 1);
        encs[panel.enc[EN_PRESET]] = 1; go("PRESETS again", 0);
        encs[panel.enc[EN_SELECT]] = 1; go("SELECT: a kind", 0);
        encs[panel.enc[EN_ALGO]] = 1; go("ALGORITHM", 0);
        ui.brw_t = 1; ui.msg_t = 0; ui_draw(); go("the list closes", 1);
        find_by = FB_SYNTH;
        go_home(); go("back to HOME", 0); frames(3);
    }
    fm1_in.buttons |= BT(B_SEQ); ui_input(); fm1_ms += 400; go("SEQ held", 0); fm1_in.buttons &= ~BT(B_SEQ); go("SEQ let go", 0); go_home(); frames(2);
    fm1_in.buttons |= BT(B_SEQ); ui_input(); fm1_ms += 400; go("SEQ held", 0); fm1_in.buttons ^= BT(B_SEQ) | BT(B_SCL); go("from SEQ to SEL", 0); fm1_ms += 400;
    go("SEL held", 0); fm1_in.buttons |= BT(B_SEQ); go("and SEQ", 0); fm1_in.buttons &= ~(BT(B_SEQ) | BT(B_SCL)); go("both let go", 0); go_home(); frames(2);
    fm1_in.buttons |= BT(B_HOME); ui_input(); fm1_ms += 400; go("HOME held", 0); fm1_in.buttons &= ~BT(B_HOME); go("HOME let go", 0); go_home(); frames(2);
    km_open_id(FAM_GLO, SC_SET, MI_BT); go("the settings", 0);
    for (k = 0; k < 12u; k++) { encs[panel.enc[EN_SELECT]] = 1; go("the settings' next page", 0); }
    km_open_id(FAM_GLO, SC_SET, MI_LIGHTS); frames(30);
    for (k = 0; k < 6u; k++) { encs[panel.enc[EN_K1]] = k < 3u ? 1 : -1; go("BUTTON LIGHTS", 0); }
    km_open_id(FAM_GLO, SC_SET, MI_ABOUT); frames(30);
    encs[panel.enc[EN_K1 + 2u]] = 1; step("ABOUT", 0); ui.menu = 0; ui.force = 1; go_home(); frames(2);
    printf("flicker: %u screen changes, %u with something in between or left over (worst %u px: %s); sent at most %u ms, %u ms on average\n", steps, flicks, worst,
           worst_at, most * 8u / 30000u, sum_bytes / steps * 8u / 30000u);
    return flicks != 0;
}
