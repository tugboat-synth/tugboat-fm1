/* SPDX-License-Identifier: GPL-3.0-only */
/* Tugboat: pages slide into each other and lists roll, on a display that takes every frame (scr_fast). When they are still,
 * the screen is exactly what drawing it from nothing gives. Exit status: the number of screens that are not. */
#define TUGBOAT_UI_MAIN tugboat_main
#include "tugboat_ui_test.c"
static uint16_t was[240 * 240];
static int n_all, n_bad;
static void run_on(int n) { while (n--) { ui_input(); ui_leds(); ui_draw(); fm1_ms += 17; } }
/* what moves by itself is left out: HOME's sea; the bar on top (its gauges) */
static void still(const char *what, int k)
{
    int i, d = 0, y0 = Y_LABEL * 240, y1 = (ui.home && !ui.brw_t && !home_panel() && !home_bars() ? Y_GRAPH + 40 : 240) * 240;
    cv_oy = 0;                                          /* (home_panel draws) */
    memcpy(was, screen, sizeof was);
    lcd_fill(0, 0, 240, 240, 0x1234);
    ui.force = 1, ui.frame += 9u;
    run_on(1);
    for (i = y0; i < y1; i++)
        d += was[i] != screen[i];
    n_all++;
    if (d)
        n_bad++, printf("slide: %s %d: %d pixels differ\n", what, k, d);
}
int main(int argc, char **argv)
{
    static const uint8_t F[] = {FAM_FX, FAM_EDIT, FAM_ENV, FAM_LFO, FAM_GLO, FAM_SCL, FAM_ARP};
    char *av[] = {argv[0], argc > 1 ? argv[1] : "."};
    int e, f, s, slid = 0;
    tugboat_main(2, av);
    scr_fast = 1;
    for (e = 0; e < 4; e++) {
        TSEL->eng_req = (uint8_t)(e * 5 % NENGINES);
        for (f = -1; f < (int)sizeof F; f++) {
            if (f < 0)
                go_home();
            else
                open_family(F[f]);
            run_on(20);
            for (s = 0; s < 10; s++) {
                if (f < 0)
                    home_walk(s < 6 ? 1 : -1);
                else
                    page_walk(s < 6 ? 1 : -1);
                run_on(3), slid += slide.on;
                if (s % 3 == 2)                         /* (turned again on the way) */
                    f < 0 ? home_walk(1) : page_walk(1);
                run_on(22);
                still(f < 0 ? "HOME" : FAM_NAME[F[f]], s);
            }
        }
    }
    go_home();
    for (s = 0; s < 24; s++) {
        encs[panel.enc[s & 4 ? 1 : 2]] += s % 7 == 6 ? -3 : 1;
        run_on(3 + s % 3 * 8);
        run_on(12);
        if (!ui.brw_t)
            n_bad++, printf("slide: the list is shut\n");
        still("list", s);
        s % 5 ? (void)0 : run_on(200);
    }
    printf("slide: %d screens after %d slides and 24 steps of the lists, %d not as drawn from nothing\n", n_all, slid, n_bad);
    return n_bad + (slid < 60);
}
