/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1's panel (ST7789) for tests/flicker_test.c, tests/smear_test.c: what lcd.c sends, drawn into screen[], with what each pixel showed on the way */
#ifndef FM1_TICKS_PER_US
#define FM1_TICKS_PER_US 24u
#endif
static uint32_t fm1_ticks(void);
static uint32_t emu_bytes, emu_x0, emu_x1 = 239, emu_y0, emu_y1 = 239, emu_x, emu_y;
static uint8_t emu_cmd, emu_bad[240 * 240];          /* a pixel that showed something neither the old nor the new screen has */
static uint16_t emu_seen[240 * 240][4];              /* the values it went through in this frame */
static uint8_t emu_n[240 * 240];
static void fm1_lcd_hw_init(void) {}
static void fm1_lcd_light(void) {}
static void fm1_lcd_baud(uint32_t b) { (void)b; }
static void fm1_lcd_wait(void);
static void fm1_lcd_deselect(void) {}
static void fm1_lcd_send_cmd(uint8_t c)
{
    emu_cmd = c, emu_bytes++;
    if (c == 0x2C)
        emu_x = emu_x0, emu_y = emu_y0;
}
static void emu_take(const void *p, uint32_t n)
{
    const uint8_t *b = p;
    uint32_t i;
    emu_bytes += n;
    if (emu_cmd == 0x2A)
        emu_x0 = b[0] * 256u + b[1], emu_x1 = b[2] * 256u + b[3];
    if (emu_cmd == 0x2B)
        emu_y0 = b[0] * 256u + b[1], emu_y1 = b[2] * 256u + b[3];
    assert(emu_x1 < 240u && emu_y1 < 240u && emu_x0 <= emu_x1 && emu_y0 <= emu_y1);
    for (i = 0; emu_cmd == 0x2C && i < n / 2u; i++) {
        uint32_t at = emu_y * 240u + emu_x;
        uint16_t v = ((const uint16_t *)p)[i];
        if (v != screen[at] && emu_n[at] < 4u)
            emu_seen[at][emu_n[at]++] = v;
        screen[at] = v;
        if (++emu_x > emu_x1) {
            emu_x = emu_x0;
            if (++emu_y > emu_y1)
                emu_y = emu_y0;
        }
    }
}
/* the pixels are read when the transfer is waited for: what is drawn over them before that shows */
static const void *dma_p;
static uint32_t dma_n;
static void fm1_lcd_wait(void) { if (dma_n) { uint32_t n = dma_n; dma_n = 0; emu_take(dma_p, n); } }
static void fm1_lcd_send_data(const void *p, uint32_t n) { assert(!dma_n); dma_p = p, dma_n = n; }
/* pixels that showed something in between since the last call; was: the screen then */
static uint32_t emu_flicker(const uint16_t *was)
{
    uint32_t i, k, n = 0;
    fm1_lcd_wait();
    for (i = 0; i < 240u * 240u; i++) {
        for (emu_bad[i] = 0, k = 0; k < emu_n[i]; k++)
            emu_bad[i] |= emu_seen[i][k] != screen[i] && emu_seen[i][k] != was[i];
        if (was[i] == screen[i] && emu_n[i])
            emu_bad[i] = 1;                          /* (it did not have to change at all) */
        n += emu_bad[i];
        emu_n[i] = 0;
    }
    return n;
}
static void fm1_lcd_read(uint8_t c, uint32_t skip, uint8_t *out, uint32_t n) { (void)c; (void)skip; memset(out, 0, n); }   /* (says nothing: no waiting) */
