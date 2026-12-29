/* SPDX-License-Identifier: GPL-3.0-only */
/* The vector renderer (firmware/src/vg.c) on the logo (tools/gen_logo.py -> vg_logo.h): the boot splash drawn in
 * two bands as the device draws it, then checked at points whose colour is known from assets/brand/mark.svg and
 * wordmark.svg; a turned mark (the visualiser) stays inside the screen. With a directory argument, writes
 * splash.ppm and turned.ppm there to look at. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CV_MAX (240u * 124u)
static uint16_t cv_px[CV_MAX];
static uint32_t cv_w, cv_h;
static int32_t cv_by, cv_oy, cv_ox, cv_x0, cv_x1 = 240;
#define VG_HOST
#define FT0
#define FT1(i)
static inline uint16_t swap16(uint32_t c) { return (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8)); }
#include "../firmware/src/vg.c"

static uint16_t screen[240 * 240];
static int fails;
static void ok(int c, const char *m) { printf("%-64s %s\n", m, c ? "ok" : "FAIL"); fails += !c; }

static void band(int32_t y0, uint32_t rows, void (*draw)(void))
{
    uint32_t i;
    cv_w = 240, cv_h = rows, cv_oy = -y0;
    for (i = 0; i < 240u * rows; i++)
        cv_px[i] = 0;
    draw();
    for (i = 0; i < 240u * rows; i++)
        screen[(uint32_t)y0 * 240u + i] = swap16(cv_px[i]);
}
static void draw_splash(void)
{
    static const int16_t MK[3] = VG_SPLASH_MARK, WD[3] = VG_SPLASH_WORD;
    vg_place(VG_MARK, VG_MARK_BOX, MK[0], MK[1], MK[2], 0, 32768);
    vg_place(VG_WORD, VG_WORD_BOX, WD[0], WD[1], WD[2], 0, 32768);
}
static void draw_turned(void)
{
    int32_t m[6];
    vg_xform(m, (150 << 16) / 240, 1143, 32748, 120 * 4, 176 * 4, 120 * 16, 182 * 16);   /* 2 degrees */
    vg_draw(VG_MARK, m);
}

/* the splash's pixel of the mark's point (x, y) (SVG units) */
static uint16_t at_mark(double x, double y)
{
    static const int16_t MK[3] = VG_SPLASH_MARK;
    int px = (int)(MK[0] + x * MK[2] / 240.0), py = (int)(MK[1] + y * MK[2] / 240.0);
    return screen[py * 240 + px];
}

static void ppm(const char *dir, const char *name, uint32_t h)
{
    char p[512];
    FILE *f;
    uint32_t i;
    snprintf(p, sizeof p, "%s/%s", dir, name);
    if (!(f = fopen(p, "wb")))
        return;
    fprintf(f, "P6 240 %u 255\n", h);
    for (i = 0; i < 240u * h; i++) {
        uint16_t c = screen[i];
        fputc((c >> 11) << 3, f), fputc(((c >> 5) & 63) << 2, f), fputc((c & 31) << 3, f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    uint32_t i, lit = 0, maxx = 0;
    char m[96];
    band(0, 120, draw_splash);
    band(120, 68, draw_splash);
    if (argc > 1)
        ppm(argv[1], "splash.ppm", 188);
    ok(at_mark(38, 125) == 0xFE23, "splash: the hull is yellow");                     /* #FFC618 */
    ok(at_mark(140, 106) == 0xF7BE, "splash: the deckhouse is white");                 /* #F4F4F6 */
    ok(at_mark(139, 77) == 0x0000, "splash: a window is black");
    ok(at_mark(52, 90) == 0xFB03, "splash: the funnel is orange");                     /* #FF621A */
    ok(at_mark(34, 181) == 0x2BFF, "splash: the sea is blue");                          /* #287CFF */
    ok(at_mark(14, 60) == 0, "splash: the sky is black");
    for (i = 0; i < 240u * 188u; i++)
        if (screen[i] == 0xF7BE && i / 240u >= 128u)
            lit++;
    snprintf(m, sizeof m, "splash: the wordmark is drawn (%u white pixels under the mark)", lit);
    ok(lit > 800u && lit < 6000u, m);
    memset(screen, 0, sizeof screen);
    band(0, 120, draw_turned);
    band(120, 120, draw_turned);
    if (argc > 1)
        ppm(argv[1], "turned.ppm", 240);
    for (i = 0; i < 240u * 240u; i++)
        if (screen[i] && i % 240u > maxx)
            maxx = i % 240u;
    snprintf(m, sizeof m, "visualiser: the turned mark is drawn, inside the screen (right edge %u)", maxx);
    ok(maxx > 150u && maxx < 239u, m);
    printf("%s\n", fails ? "vg: FAIL" : "vg: all ok");
    return fails != 0;
}
