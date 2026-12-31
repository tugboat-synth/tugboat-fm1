/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* ST7789-class 240x240 panel on SPI1: PC9 CLK, PC10 DO, PC7 CS, PC8 D/C,
 * backlight PA2 active low. Polled DMA transfers; every source buffer must be
 * in RAM. A pixel transfer is left running (lcd_busy): the next LCD access, or
 * a write to its source buffer (lcd_sync), waits for it, so the main loop works
 * while the last strip of a frame goes out. */
/* pins and SPI1: hal/fm1_lcd_hw.h */
/* the bus: 60 MHz / (n + 1). lcd_init writes patterns and reads them back: 60 MHz if every pixel is right, else 30, else (or on
 * a panel that cannot be read) 12, as SLOOP. A whole screen: 21, 36, 82 ms: a
 * frame has 16.7, so what moves is 180 rows at most, sent from the top down */
static uint8_t lcd_baud = 4u;
#if FELUCCA_BENCH                  /* where a frame's time goes, ticks: 0 waiting for the bus, 1 for the beam, 2 shapes (vg.c), 3 row sums, 4 pictures, 5 columns, 6 title, 7 foot and tabs, 8 emptying */
static uint32_t ft_part[9];
#define FT0 uint32_t ft_0 = fm1_ticks()
#define FT1(i) (ft_part[i] += fm1_ticks() - ft_0)
#else
#define FT0
#define FT1(i)
#endif

static uint8_t lcd_small[64];
static uint8_t lcd_busy;           /* a lcd_data DMA may still run; CS is low */

static void lcd_spin(uint32_t n)
{
    for (volatile uint32_t i = 0; i < n; i++)
        ;
}

static void lcd_sync(void)          /* finish the running transfer (before touching its buffer) */
{
    if (!lcd_busy)
        return;
    FT0;
    fm1_lcd_wait();
    fm1_lcd_deselect();
    lcd_busy = 0;
    FT1(0);
}

static void lcd_cmd(uint8_t c)
{
    lcd_sync();
    fm1_lcd_send_cmd(c);
    fm1_lcd_wait();
    fm1_lcd_deselect();
}

static void lcd_data(const void *p, uint32_t n)
{
    if (!n)
        return;                    /* SPI_CNT = 0 never completes */
    lcd_sync();
    fm1_lcd_send_data(p, n);
    lcd_busy = 1;                  /* completed by lcd_sync */
}

static void lcd_window(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1)
{
    lcd_sync();
    lcd_small[0] = (uint8_t)(x0 >> 8);
    lcd_small[1] = (uint8_t)x0;
    lcd_small[2] = (uint8_t)(x1 >> 8);
    lcd_small[3] = (uint8_t)x1;
    lcd_cmd(0x2A);
    lcd_data(lcd_small, 4);
    lcd_small[4] = (uint8_t)(y0 >> 8);       /* own bytes: the x transfer may still read [0..3] */
    lcd_small[5] = (uint8_t)y0;
    lcd_small[6] = (uint8_t)(y1 >> 8);
    lcd_small[7] = (uint8_t)y1;
    lcd_cmd(0x2B);
    lcd_data(lcd_small + 4, 4);
    lcd_cmd(0x2C);
}

static uint16_t lcd_fillbuf[240];
static void lcd_rows_lost(uint32_t y, uint32_t h);

/* The panel refreshes itself 60 times a second, line by line. A picture sent across the line it is at shows its new half and its
 * old half for one refresh: a tear, seen as flicker. The panel says its line (GSCAN), so a frame goes out just behind it, and
 * the frames keep the panel's time (lcd_frame_due) */
#define LCD_GUARD 14u              /* lines: where the first row lies in GSCAN's count, and some */
static struct { uint32_t lines, line_t, t, l; } beam;   /* lines: 0 it does not say; line_t: ticks a line; t, l: when it was where */
static uint32_t lcd_beam(void)     /* the line now (the bus idle) */
{
    uint8_t q[3];
    uint32_t i, t;
    for (i = 0; i < 5u; i++) {                          /* (its first answer after pixels is wrong; an interrupt in between makes it old) */
        t = fm1_ticks();
        fm1_lcd_read(0x45, 1u, q, 3u);
        beam.t = fm1_ticks();
        if (i && beam.t - t < 45u * FM1_TICKS_PER_US)
            break;
    }
    return beam.l = ((uint32_t)q[0] << 8 | q[1]) & 0x3FFu;
}
static void lcd_beam_init(void)    /* its lines and their pace, over two refreshes */
{
    uint32_t t0 = fm1_ticks(), was = lcd_beam(), top = was, n = 0, w = 0, l;
    beam.lines = 0;
    while (n < 2u && fm1_ticks() - t0 < 60000u * FM1_TICKS_PER_US) {
        l = lcd_beam();
        top = l > top ? l : top;
        if (l + 100u < was) {      /* from the top again */
            if (n++)
                w = beam.t - w;
            else
                w = beam.t;
        }
        was = l;
    }
    if (n == 2u && top > 250u && top < 600u && w > 8000u * FM1_TICKS_PER_US && w < 30000u * FM1_TICKS_PER_US)
        beam.lines = top + 1u, beam.line_t = w / (top + 1u);
}
/* A frame is several strips. Each untorn by itself could still be seen a refresh before the next one: a tear between them. So all
 * of a frame go out behind the same pass of the panel's line, from the top on: sending is slower than the line, which so never
 * gets there again before a row is written */
static uint32_t beam_top;                               /* when the line is at row 0 in this frame's pass, ticks */
static uint8_t beam_on;
static void lcd_frame(void)                             /* a frame begins (main.c) */
{
    uint32_t in;
    if (!beam.lines)
        return;
    lcd_sync();
    in = (lcd_beam() + beam.lines - LCD_GUARD) % beam.lines;       /* rows since it was at the top */
    beam_top = beam.t - in * beam.line_t + (in < 140u ? 0u : beam.lines * beam.line_t);   /* (just gone by: still this one) */
    beam_on = 1;
}
static void lcd_behind(uint32_t y, uint32_t h)          /* wait until rows y .. y + h - 1 can go out untorn */
{
    uint32_t row_t = (22u + 64u * (lcd_baud + 1u)) * FM1_TICKS_PER_US, all = beam.lines * beam.line_t, need, at;   /* (measured: 86 us at 60 MHz) */
    int32_t t;
    if (!beam_on || h < 3u)
        return;
    lcd_sync();
    FT0;
    need = row_t > beam.line_t ? h * (row_t - beam.line_t) : 0u;
    at = beam_top + y * beam.line_t;                    /* the line is at row y */
    if (y >= 200u && (int32_t)(at - need - fm1_ticks()) > 0)
        {FT1(1); return;}                               /* (the foot, often first: done before it comes) */
    while ((t = (int32_t)(at + all - need - fm1_ticks())) < 0)
        beam_top += all, at += all;                     /* (a long frame: it would come by again meanwhile) */
    while ((int32_t)(at - fm1_ticks()) > 0)
        ;
    FT1(1);
}
/* when a frame begun at from is over: the panel at the end of its picture, 12 ms or more later (ticks) */
static uint32_t lcd_frame_due(uint32_t from)
{
    uint32_t t = from + 12000u * FM1_TICKS_PER_US, l;
    int32_t d;
    if (!beam.lines)
        return from + 15000u * FM1_TICKS_PER_US;
    d = (int32_t)(t - beam.t) / (int32_t)beam.line_t;   /* (less than 0: it was asked after t, in a long frame) */
    l = (uint32_t)((int32_t)(beam.l + beam.lines) + d % (int32_t)beam.lines) % beam.lines;
    return t + (250u + beam.lines - l) % beam.lines * beam.line_t;
}
/* does the panel take pixels at this speed? four rows, written and read back */
static uint32_t lcd_try(uint32_t baud)
{
    uint32_t r, i, k, bad = 0, x = 0x2545F491u;
    uint8_t px[48];
    for (r = 0; r < 4u && !bad; r++) {
        for (i = 0; i < 240u; i++) {
            x ^= x << 13, x ^= x >> 17, x ^= x << 5;
            lcd_fillbuf[i] = (uint16_t)(r & 1u ? x : i & 1u ? 0xFFFFu : 0u);
        }
        lcd_window(0, r, 239u, r);
        lcd_sync();
        fm1_lcd_baud(baud);
        lcd_data(lcd_fillbuf, 480u);
        lcd_sync();
        fm1_lcd_baud(4u);
        for (i = 0; i < 240u && !bad; i += 16u) {
            lcd_window(i, r, i + 15u, r);
            lcd_sync();
            fm1_lcd_read(0x2E, 8u, px, 48u);
            for (k = 0; k < 16u; k++) {
                uint32_t c = lcd_fillbuf[i + k], g = (uint32_t)(px[k * 3u] >> 3) << 11 | (uint32_t)(px[k * 3u + 1u] >> 2) << 5 | px[k * 3u + 2u] >> 3;
                bad += ((c >> 8 | c << 8) & 0xFFFFu) != g;
            }
        }
    }
    return !bad;
}

static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, n, k, sw = (uint16_t)((c >> 8) | (c << 8));
    if (!w || !h || x >= 240u || y >= 240u)
        return;
    if (x + w > 240u)
        w = 240u - x;
    if (y + h > 240u)
        h = 240u - y;
    lcd_rows_lost(y, h);
    lcd_sync();
    k = 240u / w * w;                       /* whole rows per transfer (narrow fills: one DMA) */
    for (i = 0; i < k; i++)
        lcd_fillbuf[i] = (uint16_t)sw;
    lcd_window(x, y, x + w - 1u, y + h - 1u);
    for (n = w * h; n; n -= k) {
        if (k > n)
            k = n;
        lcd_data(lcd_fillbuf, k * 2u);
    }
}

/* 26.1: a sum of every row as the panel shows it (0: not known). A strip of the whole width sends only its rows that
 * changed: a row takes 0.06 ms, its sum far less */
static uint32_t lcd_row[240];
static void lcd_rows_lost(uint32_t y, uint32_t h)
{
    for (; h && y < 240u; h--)
        lcd_row[y++] = 0;
}
static uint32_t lcd_row_sum(const uint16_t *p)
{
    uint32_t h = 0x9E3779B9u, i;
    for (i = 0; i < 240u; i += 2u) {
        h ^= p[i] | (uint32_t)p[i + 1u] << 16;
        h = (h << 13 | h >> 19) * 0x85EBCA6Bu;
    }
    h ^= h >> 15;
    return h ? h : 1u;
}

static int lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)   /* 0: nothing had to be sent (px is free) */
{
    uint32_t r, from;
    if (!w || !h)
        return 0;
    if (x || w != 240u || y + h > 240u) {
        lcd_rows_lost(y, h);
        lcd_behind(y, h);
        lcd_window(x, y, x + w - 1u, y + h - 1u);
        lcd_data(px, w * h * 2u);
        return 1;
    }
    FT0;
    for (r = 0; r < h && lcd_row_sum(px + r * 240u) == lcd_row[y + r]; r++)
        ;
    FT1(3);
    if (r == h)
        return 0;                                       /* (as it is) */
    lcd_behind(y + r, h - r);
    for (r = from = 0; r <= h; r++) {
        uint32_t s = r < h ? lcd_row_sum(px + r * 240u) : 0u, same = r == h || s == lcd_row[y + r];
        if (r < h)
            lcd_row[y + r] = s;
        if (!same)
            continue;
        if (from < r) {                                 /* (the rows from .. r - 1 changed) */
            lcd_window(0, y + from, 239u, y + r - 1u);
            lcd_data(px + from * 240u, (r - from) * 480u);
        }
        from = r + 1u;
    }
    return 1;
}

/* ST7789V init: reset, then 16-bit colour, scan direction and IPS inversion;
 * voltage and gamma stay at the defaults. Format: cmd, n, n data bytes;
 * cmd 0x00 = wait (data byte: ~ms). */
static const uint8_t LCD_SEQ[] = {
    0x01, 0,                     /* SWRESET */
    0x00, 1, 150,
    0x21, 0,                     /* INVON: IPS panel */
    0x3A, 1, 0x55,               /* COLMOD: RGB565 */
    0x36, 1, 0x00,               /* MADCTL: top-left origin, RGB order */
    0x13, 0,                     /* NORON */
};

static void lcd_init(void)
{
    uint32_t r, x;
    fm1_lcd_hw_init();
    lcd_spin(2000000u);
    for (r = 0; r < sizeof LCD_SEQ; r += 2u + LCD_SEQ[r + 1u]) {
        if (LCD_SEQ[r] == 0x00u) {                       /* pseudo command: wait */
            lcd_spin(LCD_SEQ[r + 2u] * 25000u);          /* ~1 ms per unit (lcd_spin(3000000) ~ 120 ms) */
            continue;
        }
        lcd_cmd(LCD_SEQ[r]);
        for (x = 0; x < LCD_SEQ[r + 1u]; x++)
            lcd_small[x] = LCD_SEQ[r + 2u + x];
        if (LCD_SEQ[r + 1u])
            lcd_data(lcd_small, LCD_SEQ[r + 1u]);
    }
    lcd_baud = lcd_try(0u) ? 0u : lcd_try(1u) ? 1u : 4u;
    fm1_lcd_baud(lcd_baud);
    lcd_fill(0, 0, 240, 240, 0);
    lcd_cmd(0x29);
    lcd_cmd(0x11);                                      /* SLPOUT last (its memory works asleep): it wakes with a black picture, */
    lcd_sync();                                         /* not with 0.3 s of a blank one, which flashed */
    lcd_spin(3000000u);                                 /* 120 ms */
    if (lcd_baud < 4u) {
        lcd_spin(500000u);                              /* (it counts its lines only once it is on) */
        lcd_beam_init();
    }
    fm1_lcd_light();                                    /* awake and black by now: one step from dark to the picture */
}
