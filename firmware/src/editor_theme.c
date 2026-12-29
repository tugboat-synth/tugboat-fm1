/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The screen's colours from the web editor (26.1; menu COLOR, gfx.c PALETTES and theme). Included by editor.c.
 *   THEME 0                    -> 0, rc, the one in use, n, n x (name, accent, second), CUSTOM set, its two, accent, second, light
 *   THEME 1 i                  -> 1, rc    use theme i (n: CUSTOM, when it is set); kept
 *   THEME 2 two accent second  -> 2, rc    show these now, not kept: back to the theme in use after THEME 4, a turn of
 *                                          COLOR, or 3 s without a request
 *   THEME 3 two accent second  -> 3, rc    these are CUSTOM now, and it is the one in use; kept
 *   THEME 4                    -> 4, rc    the end of showing
 *   THEME 5 light              -> 5, rc    0 dark, 1 light: whichever colours; kept
 * A colour: red, green, blue, each as two bytes (bit 7, bits 0..6). two 0: no second colour, the FM-1 picks one (the
 * bytes are there all the same). rc: 0 ok, 1 bad request, 2 too dark to read on black (nothing changed) */
#if TUGBOAT_SYNTH
enum { ED_THEME = 104 };
UI_SMALL static void ed_rgb(const uint8_t c[3])
{
    uint32_t i;
    for (i = 0; i < 3u; i++)
        ed_b(c[i] >> 7), ed_b(c[i]);
}
UI_SMALL static void ed_565(uint32_t c)
{
    uint32_t r = c >> 11, g = c >> 5 & 63u, b = c & 31u;
    uint8_t x[3] = {(uint8_t)(r << 3 | r >> 2), (uint8_t)(g << 2 | g >> 4), (uint8_t)(b << 3 | b >> 2)};
    ed_rgb(x);
}
UI_SMALL static uint32_t theme_args(theme_t *t, const uint8_t *a, uint32_t n)
{
    uint32_t i;
    memset(t, 0, sizeof *t);
    if (n != 14u || a[1] > 1u)
        return 1;
    for (i = 0; i < 12u; i += 2u)
        if (a[2u + i] > 1u)
            return 1;
    t->set = 1;
    t->two = a[1];
    for (i = 0; i < 3u; i++) {
        t->a[i] = (uint8_t)(a[2u + 2u * i] << 7 | (a[3u + 2u * i] & 127u));
        t->b[i] = t->two ? (uint8_t)(a[8u + 2u * i] << 7 | (a[9u + 2u * i] & 127u)) : 0u;
    }
    return rgb_readable(t->a) && (!t->two || rgb_readable(t->b)) ? 0u : 2u;
}
UI_SMALL static int ed_theme_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t i, rc = 1, op = n ? a[0] : 127u;
    theme_t t;
    if (cmd != ED_THEME)
        return 0;
    if (op == 0u && n == 1u)
        rc = 0;
    else if (op == 1u && n == 2u && a[1] < PAL_N) {
        settings.palette = a[1];
        palette_set(settings.palette);
        settings_later = 1;
        rc = 0;
    } else if (op == 2u || op == 3u) {
        rc = theme_args(&t, a, n);
        if (!rc && op == 2u) {
            theme_use(&t);
            theme_shown = 1;
        } else if (!rc) {
            theme = t;
            settings.palette = PAL_CUSTOM;
            palette_set(PAL_CUSTOM);
            settings_later = 1;
        }
    } else if (op == 4u && n == 1u) {
        if (theme_shown)
            palette_set(settings.palette);
        rc = 0;
    } else if (op == 5u && n == 2u && a[1] < 2u) {
        theme_light = a[1];
        palette_set(settings.palette);
        settings_later = 1;
        rc = 0;
    }
    if (op && !rc)
        ui.force = 1;
    ed_b(op);
    ed_b(rc);
    if (op || rc)
        return 1;
    ed_b(settings.palette);
    ed_b(NPALETTES);
    for (i = 0; i < NPALETTES; i++) {
        ed_str(PALETTES[i].name, 12);
        ed_565(PALETTES[i].t[0]);
        ed_565(PALETTES[i].where);
    }
    ed_b(theme.set);
    ed_b(theme.two);
    ed_rgb(theme.a);
    ed_rgb(theme.b);
    ed_b(theme_light);
    return 1;
}
UI_SMALL static void theme_tick(void)                         /* the editor went away: the theme in use again */
{
    if (theme_shown && fm1_ms - ed_w.last_ms > 3000u) {
        palette_set(settings.palette);
        ui.force = 1;
    }
}
#endif
