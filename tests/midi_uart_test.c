/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Host test of the MIDI input parsers: the running-status parser in
 * firmware/src/midi_uart.c (um_byte) and the USB-MIDI SysEx path of firmware/src/usb.c
 * (sysex_byte frame assembly, ota_wire_send packetising). */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#define FELUCCA_OTA 1
#define FELUCCA_CDC 0
static volatile uint16_t ext_kb;                         /* (core.h) */
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"   /* SIE register macros (never touched here) */
#include "../firmware/src/usb.c"
#include "../firmware/src/midi_uart.c"

static uint32_t now_ms;
static uint32_t ota_now_ms(void) { return now_ms; }
static void ota_idle(void) { now_ms++; }

static int check(const char *what, int ok)
{
    printf("%-52s %s\n", what, ok ? "ok" : "FAIL");
    return ok ? 0 : 1;
}

static void feed(const uint8_t *p, uint32_t n)
{
    while (n--)
        sysex_byte(*p++);
}

/* the queued SysEx packets back to bytes, as the host's USB-MIDI driver does */
static uint32_t drain(uint8_t *out, int *cin_ok)
{
    uint32_t n = 0;
    *cin_ok = 1;
    while (so_r != so_w) {
        uint32_t pkt = sx_out_q[so_r++ % SXQ], cin = pkt & 15u, k;
        uint32_t nb = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : cin == 5u ? 1u : 0u;
        if (!nb || (cin == 4u) != (so_r != so_w))      /* 4 except the last, which ends (5/6/7) */
            *cin_ok = 0;
        for (k = 0; k < nb; k++)
            out[n++] = (uint8_t)(pkt >> (8u * (k + 1u)));
    }
    return n;
}

static int test_usb_sysex(void)
{
    static uint8_t msg[700], got[700];
    uint32_t n, i;
    int bad = 0, enc_ok = 1, rt_ok = 1, cin_ok;
    usb.config = 1;
    for (n = 2; n <= 40u; n++) {                       /* every length mod 3, through the ring */
        msg[0] = 0xF0;
        for (i = 1; i + 1u < n; i++)
            msg[i] = (uint8_t)((i * 37u + n) & 0x7Fu);
        msg[n - 1] = 0xF7;
        if (ota_wire_send(msg, n) || drain(got, &cin_ok) != n || memcmp(got, msg, n) || !cin_ok || sx_busy)
            enc_ok = 0;
        feed(got, n);
        if (n > 2u && (!sx_ready || sx_frame_len != n - 2u || memcmp(sx_frame, msg + 1, n - 2u)))
            rt_ok = 0;
        ota_frame_done();
    }
    bad += check("usb: ota_wire_send packets (CIN 4.. then 5/6/7)", enc_ok);
    bad += check("usb: received frame == the bytes between F0 and F7", rt_ok);

    feed((const uint8_t *)"\xF0\x01\x02\xF7", 4);
    feed((const uint8_t *)"\xF0\x03\x04\x05\xF7", 5);
    bad += check("usb: a frame while one is pending is dropped",
                 sx_ready && sx_frame_len == 2u && sx_frame[0] == 1 && sx_frame[1] == 2);
    ota_frame_done();
    feed((const uint8_t *)"\xF0\x11\x12", 3);           /* cut off by the next F0 */
    feed((const uint8_t *)"\xF0\x21\xF7", 3);
    bad += check("usb: a truncated frame is replaced by the next one",
                 sx_ready && sx_frame_len == 1u && sx_frame[0] == 0x21);
    ota_frame_done();
    msg[0] = 0xF0;
    memset(msg + 1, 0x55, sizeof msg - 2u);
    msg[sizeof msg - 1u] = 0xF7;
    feed(msg, sizeof msg);
    bad += check("usb: an oversized frame (698 B) is not taken", !sx_ready);
    feed((const uint8_t *)"\xF0\x22\x24\x35\x7D\xF7", 6);
    bad += check("usb: soft key -> uboot_req, not a frame", usb.uboot_req && !sx_ready);
    feed((const uint8_t *)"\xF0\x22\x24\x35\x7F\xF7", 6);
    bad += check("usb: upgrade key -> ota_req, not a frame", usb.ota_req && !sx_ready);
    feed((const uint8_t *)"\x22\x24\xF7", 3);           /* no F0: ignored */
    bad += check("usb: bytes outside F0..F7 are ignored", !sx_ready);

    so_w = so_r + SXQ;                                  /* ring full ... */
    usb.config = 0;                                     /* ... and the host gone */
    bad += check("usb: send with a full ring and no host fails at once",
                 ota_wire_send(msg, 9) == -1 && !sx_busy && now_ms == 0);
    usb.config = 1;
    bad += check("usb: send with a full ring times out (200 ms)",
                 ota_wire_send(msg, 9) == -1 && !sx_busy && now_ms > 200u && now_ms < 210u);
    so_r = so_w;
    return bad;
}

/* the RX DMA: bytes land in the ring in order, from where it last stopped */
static uint32_t dma_w;
static void dma_put(const uint8_t *p, uint32_t n)
{
    while (n--) {
        um_ring[dma_w] = *p++;
        dma_w = (dma_w + 1u) & (UM_RING - 1u);
    }
}

static int ring_clean(void)
{
    uint32_t i;
    for (i = 0; i < UM_RING; i++)
        if (um_ring[i] != UM_EMPTY)
            return 0;
    return 1;
}

/* the ring read by content (the Salt fix): no byte left behind, across the wrap, line noise skipped */
static int test_uart_ring(void)
{
    /* an MPC Sample pad: note-on, running-status poly aftertouch, note-off, then silence */
    static const uint8_t pad[] = {0x90, 0x3A, 0x11, 0xA0, 0x3A, 0x75, 0x3A, 0x7F, 0x3A, 0x06, 0x80, 0x3A, 0x00};
    uint32_t i, k, w0, ok;
    int bad = 0;
    memset(&um, 0, sizeof um);
    for (i = 0; i < UM_RING; i++)
        um_ring[i] = UM_EMPTY;
    mi_r = mi_w;
    dma_w = 0;
    um_drain();
    bad += check("uart ring: nothing landed, nothing read", mi_w == mi_r && um.rd == 0 && um.bytes == 0);

    dma_put(pad, sizeof pad);
    um_drain();
    bad += check("uart ring: a burst's last message (note-off) at once",
                 mi_w - mi_r == 5u && midi_in_q[(mi_w - 1u) % MQ] == 0x003A8008u && ring_clean());
    mi_r = mi_w;

    ok = 1;                                           /* byte by byte, many times round the ring */
    for (k = 0; k < 40u; k++) {
        w0 = mi_w;
        for (i = 0; i < sizeof pad; i++) {
            dma_put(pad + i, 1);
            um_drain();
            if (i == 2u)
                ok &= mi_w == w0 + 1u;                /* the note-on with its third byte */
        }
        ok &= mi_w == w0 + 5u && midi_in_q[(mi_w - 1u) % MQ] == 0x003A8008u && um.rd == dma_w;
        mi_r = mi_w;
    }
    bad += check("uart ring: byte-by-byte arrival across the wrap", ok && ring_clean());

    dma_put((const uint8_t[]){0x90, 0x3C, 0x40, UM_EMPTY}, 4);   /* line noise as the last byte */
    um_drain();
    ok = mi_w - mi_r == 1u && um.rd != dma_w;        /* the stray byte waits for its successor */
    dma_put((const uint8_t[]){0x80, 0x3C, 0x00}, 3);
    um_drain();
    ok &= mi_w - mi_r == 2u && midi_in_q[(mi_w - 1u) % MQ] == 0x003C8008u && um.rd == dma_w;
    bad += check("uart ring: a received FD is skipped, not taken for empty", ok && ring_clean());
    mi_r = mi_w;
    return bad;
}

/* EP1 OUT (USB-MIDI from the computer): back-pressure instead of drops, malformed events ignored */
static int test_usb_ep1(void)
{
    uint8_t pk[64];
    uint32_t i, w0, n = 0;
    int bad = 0;
    for (i = 0; i < 16u; i++) {                       /* 16 note-ons, channel 1 */
        pk[4 * i] = 0x09; pk[4 * i + 1] = 0x90; pk[4 * i + 2] = (uint8_t)(48 + i); pk[4 * i + 3] = 100;
    }
    mi_r = mi_w;
    mi_w += MQ - 20u;                                 /* the ring nearly full: 20 slots free (< 16 + 8) */
    w0 = mi_w;
    bad += check("usb ep1: ring too full -> packet held, nothing dropped", ep1_take(pk, 64) == 0 && mi_w == w0);
    mi_r = mi_w;                                      /* the sequencer drained it */
    bad += check("usb ep1: room again -> all 16 events taken", ep1_take(pk, 64) == 1 && mi_w == w0 + 16u &&
                 midi_in_q[(mi_w - 1u) % MQ] == 0x643F9009u);
    mi_r = mi_w;
    w0 = mi_w;
    {
        static const uint8_t m[] = {
            0x09, 0x80, 60, 100,                      /* status does not match CIN 9: ignored */
            0x09, 0x90, 0xC0, 100,                    /* data byte with bit 7: ignored */
            0x08, 0x80, 60, 0,                        /* a good note-off */
            0x0F, 0xF8, 0, 0,                         /* clock */
            0x0F, 0xFA, 0, 0,                         /* start */
            0x0F, 0xFE, 0, 0,                         /* active sensing: not queued */
            0x0C, 0xC0, 5, 0,                         /* program change (2 bytes) */
        };
        n = ep1_take(m, sizeof m);
        bad += check("usb ep1: malformed ignored, clock / start / note-off / PC queued",
                     n == 1u && mi_w == w0 + 4u && midi_in_q[w0 % MQ] == 0x003C8008u &&
                     midi_in_q[(w0 + 1u) % MQ] == 0xF80Fu && midi_in_q[(w0 + 2u) % MQ] == 0xFA0Fu &&
                     midi_in_q[(w0 + 3u) % MQ] == 0x0005C00Cu);
    }
    mi_r = mi_w;
    return bad;
}

/* a live rig on the TRS jack: a sequencer's notes, CCs, bends and program changes on several channels, with and without
 * running status, a dense clock, transport, active sensing and SysEx (MMC among them), realtime bytes dropped anywhere,
 * even between a status and its data, through the ring in DMA-sized bursts. Every message comes out whole, in order */
static uint32_t lcg = 12345u;
static uint32_t rnd(uint32_t n) { lcg = lcg * 1664525u + 1013904223u; return (lcg >> 8) % n; }
static int test_uart_stress(void)
{
    static uint8_t bytes[200000];
    static uint32_t want[60000], got[60000];
    uint32_t nb = 0, nw = 0, ng = 0, run = 0, i, rt = 0, bad = 0, lost0;
    memset(&um, 0, sizeof um);
    for (i = 0; i < UM_RING; i++)
        um_ring[i] = UM_EMPTY;
    dma_w = 0;
    mi_r = mi_w = 0;
    while (nb < sizeof bytes - 64u && nw < 59000u) {
        uint32_t kind = rnd(12), ch = rnd(16), st, len, k, b[3];
        if (kind == 0) {                                   /* SysEx: sometimes MMC */
            static const uint8_t MMC[] = {0xF0, 0x7F, 0x7F, 0x06, 0x02, 0xF7};
            const uint8_t *m = MMC;
            uint8_t other[8] = {0xF0, 0x43, 0x10, 0x01, 0x02, 0x03, 0x04, 0xF7};
            uint32_t n = rnd(2) ? 6u : 8u;
            if (n == 8u)
                m = other;
            for (k = 0; k < n; k++) {
                if (k && rnd(4) == 0)                      /* (a clock inside the SysEx) */
                    bytes[nb++] = 0xF8, want[nw++] = 0xF81Fu;
                bytes[nb++] = m[k];
            }
            if (n == 6u)
                want[nw++] = 0xFA3Fu;                      /* (MMC play: START, as a button: cable + 2) */
            run = 0;
            continue;
        }
        if (kind == 1) {                                   /* transport / active sensing between messages */
            static const uint8_t T[] = {0xFA, 0xFB, 0xFC, 0xFE};
            uint32_t t = T[rnd(4)];
            bytes[nb++] = (uint8_t)t;
            if (t != 0xFEu)
                want[nw++] = 0x0Fu | 0x10u | t << 8;
            continue;
        }
        st = kind < 6 ? 0x90u : kind < 8 ? 0x80u : kind < 9 ? 0xB0u : kind < 10 ? 0xE0u : kind < 11 ? 0xC0u : 0xD0u;
        st |= ch;
        len = (st & 0xE0u) == 0xC0u ? 1u : 2u;
        b[0] = st, b[1] = rnd(128), b[2] = rnd(128);
        if (st != run || rnd(3) == 0)
            bytes[nb++] = (uint8_t)st;                     /* running status: the status only when it changes, or at times */
        run = st;
        for (k = 1; k <= len; k++) {
            if (rnd(3) == 0) {                             /* a clock (or active sensing) before this data byte */
                if (rnd(5)) {
                    bytes[nb++] = 0xF8;
                    want[nw++] = 0xF81Fu;
                } else {
                    bytes[nb++] = 0xFE;
                }
            }
            bytes[nb++] = (uint8_t)b[k];
        }
        want[nw++] = (st >> 4) | st << 8 | b[1] << 16 | (len == 2u ? b[2] << 24 : 0u);
    }
    for (i = 0; i < nb;) {                                /* bursts of 1..12 bytes a poll; the sequencer reads all */
        uint32_t n = 1u + rnd(12);
        if (n > nb - i)
            n = nb - i;
        dma_put(bytes + i, n);
        i += n;
        um_drain();
        while (mi_r != mi_w && ng < 60000u)
            got[ng++] = midi_in_q[mi_r++ % MQ];
    }
    for (i = 0; i < nw && i < ng; i++)
        if (got[i] != want[i]) {
            printf("stress: message %u: %08x, want %08x\n", i, got[i], want[i]);
            bad = 1;
            break;
        }
    for (i = 0; i < nw; i++)
        rt += (want[i] & 0xFFu) == 0x1Fu;
    {
        char w[120];
        snprintf(w, sizeof w, "uart stress: %u bytes, %u messages (%u realtime) whole and in order", nb, nw, rt);
        bad += (uint32_t)check(w, !bad && ng == nw && um.drops == 0 && ring_clean());
    }
    /* the ring full (the sequencer late): clock pulses stop at 4 slots free; the note-offs still get in */
    mi_r = mi_w;
    lost0 = midi_in_lost = 0;
    {
        uint32_t f8 = 0, n80 = 0, w0 = mi_w;
        for (i = 0; i < 200u; i++) {
            um_byte(0xF8);
            if (i % 4u == 0u) {
                um_byte(0x80); um_byte(60); um_byte(0);
            }
        }
        for (i = w0; i != mi_w; i++) {
            f8 += midi_in_q[i % MQ] == 0xF81Fu;
            n80 += (midi_in_q[i % MQ] & 0xFFFFu) == 0x8008u;
        }
        bad += (uint32_t)check("uart overflow: the clock leaves 4 slots to the notes",
                               mi_w - mi_r == MQ && f8 == MQ - 4u - (n80 - 4u) && n80 >= 4u);
        lost0 = midi_in_lost;
        bad += (uint32_t)check("uart overflow: a note-off past the full ring: midi_in_lost (seq.c ends held notes)", lost0 == 1);
        mi_r = mi_w;
        midi_in_lost = 0;
    }
    return (int)bad;
}

int main(void)
{
    static const uint8_t in[] = {
        0x90, 60, 100, 62, 101,          /* note on + running status */
        0xF8, 64, 0xFE, 102,             /* realtime inside a message (the clock is queued, cable 1) */
        0xC1, 5, 6,                      /* program change + running */
        0xF0, 0x22, 0x24, 0x35, 0x7D, 0xF7, 70, 71,   /* SysEx dropped; cancels running status */
        0xB0, 7, 0x7F, 0xF2, 1, 2, 9, 9, /* CC, song position (dropped), data without status */
        0x80, 60, 0,
    };
    static const uint32_t want[] = {
        0x643C9009u, 0x653E9009u, 0x0000F81Fu, 0x66409009u, 0x0005C10Cu, 0x0006C10Cu, 0x7F07B00Bu, 0x003C8008u,
    };
    uint32_t i, bad = 0, n = sizeof want / sizeof want[0];
    for (i = 0; i < sizeof in; i++)
        um_byte(in[i]);
    if (mi_w != n) {
        printf("got %u packets, want %u\n", mi_w, n);
        bad = 1;
    }
    for (i = 0; i < n && i < mi_w; i++)
        if (midi_in_q[i] != want[i]) {
            printf("pkt %u: %08x want %08x\n", i, midi_in_q[i], want[i]);
            bad = 1;
        }
    bad += (uint32_t)check("uart: running status, realtime, SysEx, system common", !bad);
    {   /* 4-track routing reads the channel from the packet as for USB-MIDI: cable 0, CIN = status >> 4 */
        static const uint8_t chs[] = {0x90, 60, 1, 0x91, 61, 2, 0x92, 62, 3, 0x99, 36, 4, 0x9F, 63, 5, 0x89, 36, 0};
        uint32_t w0 = mi_w, ok = 1;
        for (i = 0; i < sizeof chs; i++)
            um_byte(chs[i]);
        for (i = 0; i < 6u; i++) {
            uint32_t pkt = midi_in_q[(w0 + i) % MQ], st = chs[3u * i];
            ok &= mi_w == w0 + 6u && (pkt & 0xFFu) == (st >> 4) && ((pkt >> 8) & 0xFFu) == st &&
                  ((pkt >> 16) & 0x7Fu) == chs[3u * i + 1u] && (pkt >> 24) == chs[3u * i + 2u];
        }
        bad += (uint32_t)check("uart: channels 1, 2, 3, 10, 16 -> USB-MIDI packets", ok);
    }
    bad += (uint32_t)test_uart_ring();
    bad += (uint32_t)test_uart_stress();
    {   /* MMC from USB (an MPK mini's transport): stop, play, deferred play; another command and a long frame: nothing */
        uint32_t w0;
        mi_r = mi_w;
        w0 = mi_w;
        feed((const uint8_t *)"\xF0\x7F\x7F\x06\x01\xF7", 6);
        feed((const uint8_t *)"\xF0\x7F\x00\x06\x02\xF7", 6);
        feed((const uint8_t *)"\xF0\x7F\x7F\x06\x03\xF7", 6);
        feed((const uint8_t *)"\xF0\x7F\x7F\x06\x05\xF7", 6);
        feed((const uint8_t *)"\xF0\x7F\x7F\x06\x02\x00\xF7", 7);
        bad += (uint32_t)check("usb: MMC stop / play / deferred play -> STOP / START",
                               mi_w == w0 + 3u && midi_in_q[w0 % MQ] == 0xFC2Fu &&
                               midi_in_q[(w0 + 1u) % MQ] == 0xFA2Fu && midi_in_q[(w0 + 2u) % MQ] == 0xFA2Fu);
        ota_frame_done();
        mi_r = mi_w;
    }
    bad += (uint32_t)test_usb_ep1();
    bad += (uint32_t)test_usb_sysex();
    printf("%s\n", bad ? "MIDI PARSER TEST FAILED" : "midi parser test passed");
    return (int)bad;
}
