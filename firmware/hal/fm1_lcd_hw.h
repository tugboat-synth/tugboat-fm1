/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* FM-1 LCD wiring: SPI1 on PC9 CLK, PC10 DO, PC7 CS,
 * PC8 D/C; backlight PA2, active low. The panel protocol is src/lcd.c.
 *
 *   fm1_lcd_hw_init()          pins, SPI1 master at BAUD 4; the light stays as it was found (off)
 *   fm1_lcd_light()            backlight on: once the panel shows a picture, or its reset and waking are seen as jumps
 *   fm1_lcd_baud(b)            SPI1 clock = lsb / (b + 1)
 *   fm1_lcd_send_cmd(c)        D/C low, CS low, one byte (then fm1_lcd_wait)
 *   fm1_lcd_send_data(p, n)    D/C high, CS low, DMA n bytes from RAM p
 *   fm1_lcd_wait()             SPI done (or timeout, counted), pending cleared
 *   fm1_lcd_deselect()         CS high
 *   fm1_lcd_read(c, skip, p, n)  n bytes back from the panel
 */
#pragma once
#include <stdint.h>
#include "fm1_cc.h"

#define FM1_LCD_PC_OUT (*(volatile uint32_t *)0x50080u)
#define FM1_LCD_PC_DIR (*(volatile uint32_t *)0x50088u)
#define FM1_LCD_IOMAP_CON1 (*(volatile uint32_t *)0x51020u)
#define FM1_LCD_SPI_CON (*(volatile uint32_t *)0x11D00u)
#define FM1_LCD_SPI_BAUD (*(volatile uint32_t *)0x11D04u)
#define FM1_LCD_SPI_BUF (*(volatile uint32_t *)0x11D08u)
#define FM1_LCD_SPI_ADR (*(volatile uint32_t *)0x11D0Cu)
#define FM1_LCD_SPI_CNT (*(volatile uint32_t *)0x11D10u)
#define FM1_LCD_PA_OUT (*(volatile uint32_t *)0x50000u)
#define FM1_LCD_PA_DIR (*(volatile uint32_t *)0x50008u)
#define FM1_LCD_BL (1u << 2)
#define FM1_LCD_CS (1u << 7)
#define FM1_LCD_DC (1u << 8)
#define FM1_LCD_CLK (1u << 9)
#define FM1_LCD_DO (1u << 10)

static uint32_t fm1_lcd_timeouts;

FM1_INLINE void fm1_lcd_hw_init(void)
{
    FM1_LCD_IOMAP_CON1 |= 0x10u;
    FM1_LCD_PC_OUT |= FM1_LCD_CS;
    FM1_LCD_PC_OUT &= ~(FM1_LCD_DC | FM1_LCD_CLK | FM1_LCD_DO);
    FM1_LCD_PC_DIR &= ~(FM1_LCD_CS | FM1_LCD_DC | FM1_LCD_CLK | FM1_LCD_DO);
    FM1_LCD_SPI_CON = 0x4021u;
    FM1_LCD_SPI_BAUD = 4u;
}

FM1_INLINE void fm1_lcd_light(void)            /* (PA2 also feeds the keys: none reads closed before this) */
{
    FM1_LCD_PA_OUT &= ~FM1_LCD_BL;
    FM1_LCD_PA_DIR &= ~FM1_LCD_BL;
}

FM1_INLINE void fm1_lcd_baud(uint32_t b) { FM1_LCD_SPI_BAUD = b; }

static void fm1_lcd_wait(void)
{
    uint32_t n;
    for (n = 0; n < 4000000u && !(FM1_LCD_SPI_CON & 0x8000u); n++)
        ;
    if (n == 4000000u)
        fm1_lcd_timeouts++;
    FM1_LCD_SPI_CON |= 0x4000u;
}

FM1_INLINE void fm1_lcd_deselect(void) { FM1_LCD_PC_OUT |= FM1_LCD_CS; }

FM1_INLINE void fm1_lcd_send_cmd(uint8_t c)
{
    FM1_LCD_PC_OUT &= ~FM1_LCD_DC;
    FM1_LCD_PC_OUT &= ~FM1_LCD_CS;
    FM1_LCD_SPI_CON |= 0x4000u;
    FM1_LCD_SPI_BUF = c;
}

FM1_INLINE void fm1_lcd_send_data(const void *p, uint32_t n)
{
    FM1_LCD_PC_OUT |= FM1_LCD_DC;
    FM1_LCD_PC_OUT &= ~FM1_LCD_CS;
    FM1_LCD_SPI_CON |= 0x4000u;
    FM1_LCD_SPI_ADR = (uint32_t)(uintptr_t)p;
    FM1_LCD_SPI_CNT = n;
}

/* what the panel says, over the same wire (its data pin goes both ways), clocked by hand: n bytes after command c and skip
 * clocks: its memory, the line it refreshes (lcd.c). Only when no transfer runs; the SPI is given back as it was */
static void fm1_lcd_read(uint8_t c, uint32_t skip, uint8_t *out, uint32_t n)
{
    volatile uint32_t *in = (volatile uint32_t *)0x50084u, *die = (volatile uint32_t *)0x5008Cu;
    uint32_t i, k, con = FM1_LCD_SPI_CON & ~0xC000u, map = FM1_LCD_IOMAP_CON1, d = *die;
    volatile uint32_t w;
#define LCD_RD_HALF() for (w = 0; w < 12u; w++)
    fm1_lcd_send_cmd(c);
    fm1_lcd_wait();
    FM1_LCD_PC_OUT &= ~FM1_LCD_CLK;
    FM1_LCD_PC_DIR |= FM1_LCD_DO;
    *die = d | FM1_LCD_DO;
    FM1_LCD_IOMAP_CON1 = map & ~0x10u;
    FM1_LCD_SPI_CON = con & ~1u;
    FM1_LCD_PC_OUT |= FM1_LCD_DC;
    for (i = 0; i < skip + n * 8u; i++) {
        LCD_RD_HALF();
        k = *in & FM1_LCD_DO ? 1u : 0u;
        FM1_LCD_PC_OUT |= FM1_LCD_CLK;
        LCD_RD_HALF();
        if (i >= skip)
            out[(i - skip) >> 3] = (uint8_t)(out[(i - skip) >> 3] << 1 | k);
        FM1_LCD_PC_OUT &= ~FM1_LCD_CLK;
    }
    fm1_lcd_deselect();
    *die = d;
    FM1_LCD_IOMAP_CON1 = map;
    FM1_LCD_PC_DIR &= ~FM1_LCD_DO;
    FM1_LCD_SPI_CON = con | 0x4000u;
}
