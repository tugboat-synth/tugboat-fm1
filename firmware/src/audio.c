/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* I2S output (ALNK0 -> external codec) and the audio ISR: each half buffer is
 * rendered in blocks of CTL samples by mix_block (fx.c: events -> each synth part
 * -> dist -> level / pan -> sends -> drums -> buses -> master), then scaled to 24-bit stereo. */
/* registers: hal/fm1_audio.h */
#define HALF_WORDS (HALF_FRAMES * 2u)
#define OUT_SHIFT 7               /* Q15 -> 24-bit, -6 dBFS ceiling */

static int32_t abuf[2u * HALF_WORDS] __attribute__((aligned(4)));

/* diagnostics, kept across resets and UBOOT entry: read with `fm1t memr` */
#define DBG_MAGIC 0x44424731u                       /* "DBG1" */
struct felucca_dbg {
    uint32_t magic, halves, max_us, nested;
    volatile uint32_t in_audio;           /* TIMER5 reads it to decide what may nest in the render */
    uint32_t late, timer_irqs, ui_frames;
    uint32_t last_us, cpu_q8, boots;
    uint32_t stage, page, home;           /* where the main loop is (breadcrumbs) */
    uint32_t prev_stage, prev_page, prev_home, prev_rst, prev_frames;   /* as found at boot */
} felucca_dbg __attribute__((section(".noinit")));
static volatile uint32_t audio_halves, audio_max_us;
static volatile uint32_t t5_nested_ticks;              /* TIMER4 ticks TIMER5 spent nested in this ISR (main.c) */
#define SCOPE_N 512u
static int16_t scope_buf[SCOPE_N], scope_bufr[SCOPE_N];   /* left, right (the visualiser): the mix at full level */
static volatile uint32_t scope_w;                  /* (ui_draw.c scope_snap reads it again after its copy) */

#define BOOT_FADE 16384u                               /* (26.1) samples of the power-on fade-in (0.37 s) */
static uint32_t boot_fade;
static volatile uint8_t boot_hold;                     /* silence goes out: the codec is still muted (main.c) */

static void audio_block(int32_t *out, uint32_t n)       /* mix (fx.c), then Q15 -> 24 bit */
{
    uint32_t i;
    mix_block(out, n);
#if FELUCCA_UAC
    uac_tap(usb_full_now ? usb_out : out, n);           /* the USB audio input: the master output, or at full level */
#endif
    if (boot_hold)
        memset(out, 0, 2u * n * sizeof *out);
    for (i = 0; i < n && boot_fade < BOOT_FADE && !boot_hold; i++, boot_fade++) {   /* (26.1) the output rises from silence after
                                                         * power-on: no jump to the knob's level (Clipper #40) */
        out[2u * i] = (out[2u * i] * (int32_t)boot_fade) >> 14;
        out[2u * i + 1u] = (out[2u * i + 1u] * (int32_t)boot_fade) >> 14;
    }
    for (i = 0; i < n; i++) {
        if (i & 1u)
        {
            scope_bufr[scope_w & (SCOPE_N - 1u)] = vis_tap[2u * i + 1u];   /* (fx.c: MASTER all the way up) */
            scope_buf[scope_w++ & (SCOPE_N - 1u)] = vis_tap[2u * i];
        }
        out[2u * i] <<= OUT_SHIFT;
        out[2u * i + 1u] <<= OUT_SHIFT;
    }
}

/* overload: shed_voice (voice.c) */
static volatile uint8_t shed_req;
/* a voice goes when 11.6 ms in a row took over 95 % of their time (the next would be late), then one every 5.8 ms; or
 * when it stays over 92 % for 93 ms (nothing late, but no time left for the screen and the keys). The attack of a big
 * chord takes longer for some 20 ms and is through before anything is late: it costs no note (26.1: it was 85 % for
 * 11.6 ms) */
static uint8_t shed_over;                      /* bit k: the half k halves ago was over 95 % */
static uint32_t shed_long;                     /* halves in a row over 92 % */
#define SHED_HALVES (512u / HALF_FRAMES)
#define SHED_LONG (4096u / HALF_FRAMES)

/* MASTER, 345 times a second whatever the screen does (26.1; it was read once a picture and followed a tenth of a second
 * behind the hand): a turn at once, a still knob's own noise averaged away. The battery now and then: one ADC */
static int32_t knob, batt_adc = -1;                    /* the knob, 1/16 of its 1024 steps */
static __attribute__((noinline)) void knob_tick(void)
{
    static uint8_t n, ch;                               /* ch: the channel being read, 0 none */
    static int32_t used = -999;
    int32_t v = ch ? fm1_adc_done() : -1, d;
    if (ch && v < 0 && ++n & 7u)
        return;                                         /* (not there yet) */
    if (v >= 0 && ch == FM1_ADC_BATT)
        batt_adc = v;
    if (v >= 0 && ch == FM1_ADC_MASTER) {
        int32_t a;
        d = v * 16 - knob, a = d < 0 ? -d : d;
        knob += d * (a > 64 ? 64 : a < 4 ? 4 : a) / 64;   /* (the further off, the quicker) */
        if (knob - used > 11 || used - knob > 11) {     /* (0.7 of a step) */
            uint32_t k10 = (uint32_t)(used = knob) / 16u;
            song.master_q12 = (k10 * k10) >> 8;         /* 0 .. ~4096 */
        }
    }
    ch = (++n & 63u) == 0u ? FM1_ADC_BATT : FM1_ADC_MASTER;
    fm1_adc_start(ch);
}

void fm1_alnk0_irq(void)                       /* via isr_alnk0 (hal/fm1_isr.S) */
{
    uint8_t p;
    uint32_t t0;
    felucca_dbg.in_audio = 1;                   /* first: TIMER5 nests from here on (main.c) */
    p = fm1_audio_pending();
    t0 = fm1_ticks();
    t5_nested_ticks = 0;
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        uint32_t half = fm1_audio_free_half(), b, us;
        int32_t *o = &abuf[half * HALF_WORDS];
        knob_tick();
        if (shed_req) {
            shed_req = 0;
#if FELUCCA_BENCH
            prof_stop = prof_stop ? prof_stop : prof_h + 4u;
#endif
            shed_voice();
        }
#if FELUCCA_UAC
        uac_render_start();
        usb_full_now = (uint8_t)(usb_full && uac.feed);  /* menu USB AUDIO = FULL, while the computer records */
#endif
        for (b = 0; b < HALF_FRAMES; b += CTL)
            audio_block(o + 2u * b, CTL);
        fm1_audio_ack_half();
        audio_halves++;
        {   /* the deadline sees the render and TIMER5 nested in it (the USB audio stream); the load
             * figures the render alone (after Felucca 1.0) */
            uint32_t all = fm1_ticks() - t0;
            us = (all - t5_nested_ticks) / FM1_TICKS_PER_US;
            shed_over = (uint8_t)(shed_over << 1 | (all / FM1_TICKS_PER_US * 100u > (HALF_FRAMES * 1000000u / FS) * 95u));
            shed_long = all / FM1_TICKS_PER_US * 100u > (HALF_FRAMES * 1000000u / FS) * 92u ? shed_long + 1u : 0u;
            {
                uint32_t pct = all / FM1_TICKS_PER_US * 100u / (HALF_FRAMES * 1000000u / FS);
                if (pct > diag_peak)
                    diag_peak = pct;
                if (pct > diag_peak_ed)
                    diag_peak_ed = pct;
                if (pct > diag_peak_ui)
                    diag_peak_ui = pct;                 /* (26.1: the top bar's gauge, ui_frame.c) */
            }
        }
#if FELUCCA_BENCH
        if (!prof_stop || prof_h != prof_stop) {
            prof_r[prof_h & 63u][0] = (uint16_t)us;
            prof_h++;
            memset(prof_r[prof_h & 63u], 0, sizeof prof_r[0]), prof_hc[prof_h & 63u] = 0;
        }
#endif
        if (us > audio_max_us)
            audio_max_us = us;
        if ((shed_over & ((1u << SHED_HALVES) - 1u)) == (1u << SHED_HALVES) - 1u) {
            shed_req = 1;
            shed_over &= (1u << SHED_HALVES / 2u) - 1u;
        }
        if (shed_long >= SHED_LONG)
            shed_req = 1, shed_long = 0;
        song.cpu_q8 = (song.cpu_q8 * 15u + (us * 256u) / (HALF_FRAMES * 1000000u / FS)) / 16u;
#if FELUCCA_BENCH
        if (fm1_audio_free_half() != half && !diag_stall && !prof_stop)
            prof_stop = prof_h + 4u;
#endif
        if (fm1_audio_free_half() != half && !diag_stall)
            felucca_dbg.late++, diag_late++;            /* the DMA moved on while we rendered */
        diag_stall = 0;
        felucca_dbg.halves++;
        felucca_dbg.last_us = us;
        if (us > felucca_dbg.max_us)
            felucca_dbg.max_us = us;
        felucca_dbg.cpu_q8 = song.cpu_q8;
    }
    felucca_dbg.in_audio = 0;
}
extern void isr_alnk0(void);

static void audio_init(void)                   /* hal/fm1_audio.h */
{
    uint32_t i;
    for (i = 0; i < 2u * HALF_WORDS; i++)
        abuf[i] = 0;
    fm1_audio_init(abuf, HALF_WORDS, isr_alnk0, 3);
}
