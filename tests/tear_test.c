/* SPDX-License-Identifier: GPL-3.0-only */
/* No tearing: the real lcd.c against a model of the panel (a line every 50 us, 334 of them) and of the bus (86 us a row at
 * 60 MHz). All rows a frame sends must be seen for the first time in the same refresh. Exit status: 1 if not */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define FM1_TICKS_PER_US 24u
#define LINES 334u
#define LINE_T 1200u
#define ROW0 8u                                         /* the panel's line that shows row 0 */
static uint64_t now, busy;
static uint32_t stale;                                  /* the first answer after pixels is wrong, as on the FM-1 */
static uint32_t win0, win1, cmd, lo, hi, rows, fm1_lcd_timeouts;
static uint32_t fm1_ticks(void) { return (uint32_t)(now += 7u); }
static void fm1_lcd_hw_init(void) {}
static void fm1_lcd_light(void) {}
static void fm1_lcd_baud(uint32_t b) { (void)b; }
static void fm1_lcd_wait(void) { if (now < busy) now = busy; }
static void fm1_lcd_deselect(void) {}
static void fm1_lcd_send_cmd(uint8_t c) { cmd = c, now += 24u, busy = now; }
/* the refresh in which a row written at t is first seen */
static uint32_t seen(uint64_t t, uint32_t y) { return (uint32_t)((t + (uint64_t)(LINES - ROW0 - y) * LINE_T) / ((uint64_t)LINES * LINE_T)); }
static void fm1_lcd_send_data(const void *p, uint32_t n)
{
    const uint8_t *b = p;
    uint32_t r;
    if (cmd == 0x2B)
        win0 = b[1], win1 = b[3];
    busy = now + n * 103u / 24u;                        /* (480 bytes: 86 us) */
    stale = cmd == 0x2C ? 1u : stale;
    if (cmd == 0x2C)
        for (r = 0; r * 480u < n && win0 + r <= win1; r++) {
            uint32_t s = seen(now + r * 2064u, win0 + r), e = seen(now + (r + 1u) * 2064u, win0 + r);
            busy = now + (r + 1u) * 2064u;
            lo = s < lo ? s : lo, hi = e > hi ? e : hi, rows++;
        }
}
static void fm1_lcd_read(uint8_t c, uint32_t skip, uint8_t *q, uint32_t n)
{
    uint32_t l = (uint32_t)(now / LINE_T % LINES);
    (void)skip, now += 740u;
    if (stale)
        l = 1u, stale = 0;
    memset(q, 0, n);
    if (c == 0x45)
        q[0] = (uint8_t)(l >> 8), q[1] = (uint8_t)l;
}
#ifdef OLD_LCD
#include OLD_LCD
static void lcd_frame(void) {}
#else
#include "../firmware/src/lcd.c"
#endif
static uint16_t px[240 * 62];
static uint32_t seed = 3;
static uint32_t rnd(uint32_t n) { seed = seed * 1664525u + 1013904223u; return (seed >> 8) % n; }
/* strips: y, rows; work: us of drawing before each, at random up to twice that */
typedef struct { const char *name; uint32_t work, n; uint8_t s[8][2]; } scene_t;
static const scene_t SC[] = {
    {"the logo", 700, 5, {{6, 42}, {48, 42}, {90, 40}, {134, 62}, {206, 16}}},
    {"pages that slide", 900, 5, {{32, 60}, {92, 42}, {134, 42}, {176, 42}, {218, 4}}},
    {"HOME, its scope", 1200, 4, {{0, 14}, {32, 58}, {104, 58}, {162, 56}}},
    {"the list", 1000, 4, {{0, 14}, {15, 17}, {92, 62}, {154, 62}}},
    {"only the lower half", 500, 2, {{120, 50}, {170, 44}}},
};
int main(void)
{
    uint32_t i, k, f, bad = 0, all = 0;
    lcd_baud = 0;
    lcd_beam_init();
    if (!beam.lines)
        return printf("tear: the panel's line was not found\n"), 1;
    for (i = 0; i < sizeof SC / sizeof SC[0]; i++) {
        uint32_t torn = 0, from = fm1_ticks();
        uint64_t t0 = now;
        for (f = 0; f < 600u; f++) {
            uint32_t due;
            lo = ~0u, hi = 0;
            lcd_frame();
            for (k = 0; k < SC[i].n; k++) {
                now += (SC[i].work / 2u + rnd(SC[i].work)) * 24u;
                memset(px, (int)(1u + rnd(255)), sizeof px);
                lcd_rows_lost(0, 240u);
                lcd_blit(0, SC[i].s[k][0], 240, SC[i].s[k][1], px);
            }
            torn += lo != hi;
            for (due = lcd_frame_due(from); (int32_t)(due - fm1_ticks()) > 0;)
                ;
            from = fm1_ticks();
        }
        printf("tear: %-20s %3u of 600 frames torn, %u.%u a second\n", SC[i].name, torn, (uint32_t)(600ull * 24000000u / (now - t0)),
               (uint32_t)(6000ull * 24000000u / (now - t0) % 10u));
        bad += torn, all += 600u;
    }
    printf("tear: %u of %u frames torn\n", bad, all);
    return bad != 0;
}
