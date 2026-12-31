/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The FM-1 as a test sees it (docs/hardware-tests.md, tools/bench.py). Only with FELUCCA_BENCH=1: never in a release.
 * Included by editor.c.
 *   BENCH 0                    -> 0, the numbers of ed_bench_state (5 x 7 bits each, low first)
 *   BENCH 1 buttons keys       -> 1        hold these (bit i: B_* / key i, u35 each); let go 3 s after the last request
 *   BENCH 2 knob steps+64      -> 2        turn a knob (EN_*)
 *   BENCH 3 how                -> nothing  restart: 0 as it is (a power cut), 1 after storing what is not stored yet
 *   BENCH 4 address count      -> 4, pack7 memory (u35, w <= 128), as the console's memr
 *   BENCH 6                    -> 6, per stage (core.h PROF): the ticks since the last time, the longest single one
 *   BENCH 7 half               -> 7, halves so far, where they stopped (a voice shed; half 127: go on), that half's us per stage
 *   BENCH 8 baud rows          -> 8, panel id, first bytes, wrong pixels, timeouts, ms of 4 screens, the logo's frames, UI frames
 *   BENCH 5 count              -> 5, found, called, wrong, cold, warm (u35 each): hal/fm1_plainexec.h */
#include "../hal/fm1_plainexec.h"
enum { ED_BENCH = 120 };
static uint16_t ft_us[64][10] __attribute__((section(".lowram")));   /* the frames since power-on, 10 us: all (bit 15: the logo's), ft_part */
static uint32_t ft_n;
static void ft_mark(uint32_t from, uint32_t logo)
{
    uint32_t i;
    if (ft_n < 64u) {
        ft_us[ft_n][0] = (uint16_t)((fm1_ticks() - from) / 240u | logo << 15);
        for (i = 0; i < 9u; i++)
            ft_us[ft_n][i + 1u] = (uint16_t)(ft_part[i] / 240u);
        ft_n++;
    }
    for (i = 0; i < 9u; i++)
        ft_part[i] = 0;
}
static uint32_t bench_ms, splash_n;                     /* splash_n: the logo's frames (splash.c) */
UI_SMALL static uint32_t bt_state(void);
UI_SMALL static uint32_t bt_pair_s(void);
static uint32_t stack_free_main(void), stack_free_sup(void);
UI_SMALL static void ed_bench_state(void)
{
    uint32_t i, v[] = {
        fm1_ms, felucca_dbg.boots, (uint32_t)song.cpu_q8, felucca_dbg.late, felucca_dbg.max_us,               /* 0 */
        fm1_crash.magic == FM1_CRASH_MAGIC ? fm1_crash.count : 0u, fm1_crash.pc, fm1_crash.vec,               /* 5 */
        bt_state(), bt_pair_s(), bt_cfg.have,                                                                /* 8 */
        song.playing, song.rec, lp_n, lp_top, lp_cnt, lp_len, (uint32_t)lp_level, (uint32_t)lp_quant,         /* 11 */
        st_crc32((const uint8_t *)lp_ev, 0), ls_seq, (uint32_t)(ls_good + 1), ls_sig, (uint32_t)song.g[G_BPM],   /* 19 */
        ui.menu, ui.menu_sel, ui.page, settings.palette, (uint32_t)cpu1_state, cpu1_timeouts, stack_free_main(), /* 24 */
        stack_free_sup(), (uint32_t)usb_serial, felucca_dbg.prev_rst, voice_kills, shed_count };              /* 31 */
    uint32_t c = 0;
    for (i = 0; i < lp_cnt; i++)                             /* the notes, whatever their order */
        c += (lp_ev[i].t * 31u + lp_ev[i].d) * 2654435761u + lp_ev[i].note * 40503u + lp_ev[i].vel * 97u + lp_ev[i].lay;
    v[19] = c;
    for (i = 0; i < sizeof v / sizeof v[0]; i++)
        ed_bk_u32(v[i]);
}
UI_SMALL static int ed_bench_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t op = n ? a[0] : 127u;
    if (cmd != ED_BENCH)
        return 0;
    bench_ms = fm1_ms;
    ed_b(op);
    if (op == 0u) {
        ed_bench_state();
    } else if (op == 1u && n == 11u) {
        uint32_t b = ed_bk_r32(a + 1), i, m = 0;
        for (i = 0; i < NB; i++)
            m |= (b >> i & 1u) << panel.btn[i];
        fm1_remote_btn = m;
        fm1_remote_key = ed_bk_r32(a + 6);
    } else if (op == 2u && n == 3u && a[1] < NE) {
        uint32_t f = irq_save();
        fm1_in.enc_steps[panel.enc[a[1]]] = (int16_t)(fm1_in.enc_steps[panel.enc[a[1]]] + ((int32_t)a[2] - 64) * panel.dir[a[1]]);
        irq_restore(f);
    } else if (op == 3u && n == 2u) {
        if (a[1])
            persist_flush_now(), settings_save();
        bootguard_clear(&bootguard);                         /* asked for: not a failed boot */
        FRESET_REBOOT();
    } else if (op == 4u && n == 8u) {
        uint32_t at = ed_bk_r32(a + 1), len = a[6] | (uint32_t)a[7] << 7;
        if (len <= 128u && fm1_mem_readable(at, len))
            ed_pack7((const uint8_t *)(uintptr_t)at, len);
    } else if (op == 5u && n == 2u) {
        fm1_px_t r;
        fm1_plainexec(FM_WAVES, FM_WAVES_END, a[1], &r);
        ed_bk_u32(r.found), ed_bk_u32(r.called), ed_bk_u32(r.wrong), ed_bk_u32(r.cold), ed_bk_u32(r.warm);
    }
#if FELUCCA_BENCH > 1
    else if (op == 6u) {
        uint32_t i;
        for (i = 0; i < PROF_N; i++)
            ed_bk_u32(prof_t[i]), prof_t[i] = 0;
        for (i = 0; i < PROF_N; i++)
            ed_bk_u32(prof_m[i]), prof_m[i] = 0;
    }
    else if (op == 7u && n == 2u) {
        uint32_t i;
        ed_bk_u32(prof_h), ed_bk_u32(prof_stop);
        for (i = 0; i < PROF_N; i++)
            ed_bk_u32(prof_r[a[1] & 63u][i]);
        if (a[1] == 127u)
            prof_stop = 0;
    }
#endif
    else if (op == 8u && n == 3u) {                         /* the panel written at lsb / (a[1] + 1), a[2] rows, and read back */
        uint32_t i, r, bad = 0, x = 1u + fm1_ms, t;
        uint8_t id[4], px[24];
        fm1_lcd_read(0x04, 1u, id, 3u);
        ed_bk_u32((uint32_t)id[0] << 16 | (uint32_t)id[1] << 8 | id[2]);
        fm1_lcd_baud(a[1]);
        for (r = 0; r < a[2]; r++) {
            uint32_t y = 100u + r % 100u;
            lcd_window(0, y, 239u, y);
            lcd_sync();
            for (i = 0; i < 240u; i++) {
                x ^= x << 13, x ^= x >> 17, x ^= x << 5;
                lcd_fillbuf[i] = (uint16_t)(r & 1u ? x : i & 1u ? 0xFFFFu : 0u);
            }
            lcd_data(lcd_fillbuf, 480u);
            lcd_sync();
            fm1_lcd_baud(lcd_baud);
            for (i = 0; i < 240u; i += 8u) {
                lcd_window(i, y, i + 7u, y);
                lcd_sync();
                fm1_lcd_read(0x2E, 8u, px, 24u);
                for (t = 0; t < 8u; t++) {
                    uint32_t c = lcd_fillbuf[i + t], g;
                    c = (c >> 8 | c << 8) & 0xFFFFu;
                    g = (uint32_t)(px[t * 3u] >> 3) << 11 | (uint32_t)(px[t * 3u + 1u] >> 2) << 5 | px[t * 3u + 2u] >> 3;
                    bad += c != g;
                }
                if (!r && !i)
                    ed_bk_u32((uint32_t)px[0] << 24 | (uint32_t)px[1] << 16 | (uint32_t)px[2] << 8 | px[3]);
            }
            fm1_lcd_baud(a[1]);
            fm1_wdt_feed();
        }
        t = fm1_ms;
        for (i = 0; i < 4u; i++)
            lcd_fill(0, 0, 240, 240, 0);
        lcd_sync();
        t = fm1_ms - t;                                     /* four whole screens */
        fm1_lcd_baud(lcd_baud);
        ed_bk_u32(bad), ed_bk_u32(fm1_lcd_timeouts), ed_bk_u32(t), ed_bk_u32(splash_n), ed_bk_u32(felucca_dbg.ui_frames);
        lcd_rows_lost(0, 240u), ui.force = 1;
    }
    else if (op == 9u) {                                    /* the lights' pulses (fm1_input.h fm1_led_t), in timer ticks; from now on again */
        uint32_t i;
        for (i = 0; i < 6u; i++)
            ed_bk_u32(fm1_led_t[i]), fm1_led_t[i] = 0;
    }
    else if (op == 10u) {                                   /* the line the panel refreshes: 40 times the ticks and what it says (GSCAN) */
        uint32_t i;
        uint8_t q[3];
        lcd_sync();
        for (i = 0; i < 40u; i++) {
            fm1_lcd_read(0x45, 1u, q, 3u);
            ed_bk_u32(fm1_ticks()), ed_bk_u32((uint32_t)q[0] << 16 | (uint32_t)q[1] << 8 | q[2]);
        }
    }
    else if (op == 11u) {                                   /* the display as it was found: bus, lines, ticks a line, timeouts */
        ed_bk_u32(lcd_baud), ed_bk_u32(beam.lines), ed_bk_u32(beam.line_t), ed_bk_u32(fm1_lcd_timeouts), ed_bk_u32(felucca_dbg.ui_frames), ed_bk_u32((uint32_t)knob), ed_bk_u32(song.master_q12), ed_bk_u32((uint32_t)batt_adc);
    }
    else if (op == 12u) {                                   /* the frames' drawing times: after power-on, then after each call the next 160 */
        uint32_t i;
        for (i = 0; i < 110u; i++)                          /* (a page of 11 frames; the last one: afresh) */
            ed_bk_u32(a[1] * 11u + i / 10u < ft_n ? ft_us[a[1] * 11u + i / 10u][i % 10u] : 0);
        if (a[1] == 5u)
            ft_n = 0;
    }
    return 1;
}
UI_SMALL static void ed_bench_tick(void)                      /* the test went away: nothing stays held */
{
    if ((fm1_remote_btn | fm1_remote_key) && fm1_ms - bench_ms > 3000u)
        fm1_remote_btn = fm1_remote_key = 0;
}
