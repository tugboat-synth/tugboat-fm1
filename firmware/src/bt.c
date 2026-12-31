/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors
 * The glue after ChoralRoot's firmware/src/cr_ble.c (Copyright (C) 2026 ChoralRoot FM-1 contributors) and Melodee's
 * midi_ble.c (Copyright (C) 2026 Kerem Kilic, Ellic Studio), GPL-3.0-only; the stack and the radio driver: src/ble/,
 * hal/fm1_ble*.h, hal/fm1_rf_cal.h (docs/bluetooth.md). */
/* Bluetooth LE MIDI: a computer, phone or tablet connects to "Tugboat XXXX".
 *
 *   in    the BLE interrupts -> bt.rx -> TIMER5 (bt_drain) -> usb.c midi_in_event, as a USB packet: notes, knobs,
 *         clock and the web editor's SysEx. Never a firmware update nor UBOOT (usb.c sysex_byte).
 *   out   usb.c midi_out_event (the audio interrupt) -> bt.tx, the clock and transport in bt.rt ahead of the notes;
 *         the editor's replies from usb.c's own SysEx queue while they belong to Bluetooth (sx_to).
 *   start only at power-on, as the last step before the interrupts come on (it holds them for ~0.1 s), and never after
 *         a start that failed (bootguard): started later it froze units. So ON in the menu restarts the FM-1 by itself
 *         (bt_restart_due, main.c), once nothing plays, and it comes back at the menu, for a first device with PAIR
 *         open. Once started, OFF and ON only end and resume the link.
 *   pair  the MIDI port needs an encrypted link, so a device pairs once. It can only within the minute after PAIR in the
 *         menu; later it comes back with the key it got, at any time. Every key is made from this FM-1's one secret
 *         (ble_host.c ble_host_new_key): no list of devices, so none can be forgotten alone (FACTORY RESET: all).
 *   store the switch, this unit's Bluetooth address and the pairing: bt_cfg (panel.c), a tail of the settings object
 *         (project.c), never in a backup. */
#if FELUCCA_BT
#define BLE_API static
#define BLE_DEVICE_NAME "Tugboat"
#define BLE_CENTRAL 0
#define FELUCCA_BLE_BOND 1                              /* pairing (Just Works) and an encrypted link */
#define BLE_MIDI_NEED_ENC 1                             /* no notes, no editor without pairing .. */
#define BLE_PAIR_GATE 1                                 /* .. and that only while the menu's minute runs (bt_pair) */
#define BLE_DIAG 0
#define FM1_RF_CAL_FULL_SW 0
#define BLE_LL_MAX_OCTETS 27u                           /* the packet size proven on the FM-1 */
#define BLE_BARRIER() RING_PUBLISH()
#ifndef BLE_DMA_MEMORY                                  /* (a host test: plain memory) */
#define BLE_DMA_MEMORY __attribute__((section(".pool"), aligned(4)))
#define FM1_RF_CAL_MEMORY __attribute__((section(".pool")))
#endif
#ifndef FM1_POWER_MOCK_ALL
#include "fm1_power.h"
#endif
#include "ble/ble_stack.c"
#include "ble/ble_vm.c"

#define BT_PAIR_MS 60000u                               /* the menu's PAIR: how long a new device may pair */
#define BT_STRANGER_MS 10000u                           /* a link without a key is ended after this (it is the only link) */
#define BT_REST_MS 1500u                                /* ON left alone this long, and quiet: the restart */
#define BT_BACK 0x4B434142u                             /* "BACK": this start is that restart */
#define BTQ 64u                                         /* packets, powers of two */
#define BTQ_RX 128u
#define BTQ_RT 16u
static struct {
    uint32_t rx[BTQ_RX], tx[BTQ], tx_ms[BTQ], rt[BTQ_RT], rt_ms[BTQ_RT];
    volatile uint32_t rw, rr, tw, tr, rtw, rtr;
    volatile uint8_t ready, connected, lost, bonded;
    uint8_t started, go, from;                          /* go: bt_boot found it on; from: the ring bt_app_midi_peek read */
    uint8_t bond[sizeof bt_cfg.bond];                   /* a new pairing, until bt_poll takes it */
    volatile uint8_t pair;                              /* new devices may pair, since pair_ms */
    volatile uint32_t pair_ms;
    uint32_t known_ms;                                  /* the last time the link was none, encrypted or allowed to pair */
    struct ble_rf_trims trims;
    uint8_t again, back;                                /* ON asked for a restart, at again_ms; this start is one */
    uint32_t again_ms;
} bt;
#ifndef BT_NOINIT
#define BT_NOINIT __attribute__((section(".noinit.btback")))   /* (after the others in there: none of them moves) */
#endif
uint32_t bt_back_mark BT_NOINIT;

/* ---------------------------------------------------- the stack's calls (the BLE interrupts) --- */
BLE_API int ble_app_midi_peek(uint32_t *pkt, uint32_t *ms)
{
    if (bt.rtr != bt.rtw) {
        RING_PUBLISH();
        *pkt = bt.rt[bt.rtr % BTQ_RT];
        *ms = bt.rt_ms[bt.rtr % BTQ_RT];
        bt.from = 0;
        return 1;
    }
    if (sx_to && so_r != so_w) {                        /* SysEx, never split by notes */
        RING_PUBLISH();
        *pkt = sx_out_q[so_r % SXQ];
        *ms = fm1_ms;
        bt.from = 1;
        return 1;
    }
    if (bt.tr == bt.tw || (sx_to && sx_busy))
        return 0;
    RING_PUBLISH();
    *pkt = bt.tx[bt.tr % BTQ];
    *ms = bt.tx_ms[bt.tr % BTQ];
    bt.from = 2;
    return 1;
}
BLE_API void ble_app_midi_pop(void)
{
    RING_PUBLISH();
    if (bt.from == 0u)
        bt.rtr++;
    else if (bt.from == 1u)
        so_r++;
    else
        bt.tr++;
}
BLE_API void ble_app_midi_in(uint32_t pkt, uint16_t ts, uint16_t last)
{
    (void)ts, (void)last;
    if (!bt_cfg.on)
        return;
    if (bt.rw - bt.rr >= BTQ_RX) {
        bt.lost = 1;                                    /* (a note-off may be gone: the held notes end) */
        return;
    }
    bt.rx[bt.rw % BTQ_RX] = pkt;
    RING_PUBLISH();
    bt.rw++;
}
BLE_API void ble_app_state(void)
{
    uint8_t ready = (uint8_t)(ble_midi_ready() != 0), con = (uint8_t)(ble_connected() != 0);
    if ((bt.ready && !ready) || (bt.connected && !con))
        bt.lost = 1;
    bt.connected = con;
    bt.ready = ready;
    if (!ready) {                                       /* nothing kept for a peer that is gone */
        bt.tr = bt.tw;
        bt.rtr = bt.rtw;
        if (sx_to)
            so_r = so_w;
    }
}
BLE_API void ble_app_bond(const uint8_t rand[8], uint16_t ediv, const uint8_t ltk[16])
{
    ble_cpy(bt.bond, rand, 8);
    ble_wr16(bt.bond + 8, ediv);
    ble_cpy(bt.bond + 10, ltk, 16);
    bt.bonded = 1;
}
BLE_API int ble_app_pair_ok(void) { return bt.pair && bt_cfg.on && fm1_ms - bt.pair_ms < BT_PAIR_MS; }
BLE_API void ble_app_peer_id(const uint8_t irk[16], const uint8_t addr[6], uint8_t rnd)
{
    (void)irk, (void)addr, (void)rnd;
}

/* ---------------------------------------------------- the firmware's side --- */
static int bt_ready(void) { return bt.ready && bt_cfg.on; }

static void bt_emit(uint32_t pkt)                       /* the audio interrupt: never waits, a full ring drops */
{
    if (!bt_ready())
        return;
    if (((pkt >> 8) & 0xFFu) >= 0xF8u) {
        if (bt.rtw - bt.rtr < BTQ_RT) {
            bt.rt[bt.rtw % BTQ_RT] = pkt;
            bt.rt_ms[bt.rtw % BTQ_RT] = fm1_ms;
            RING_PUBLISH();
            bt.rtw++;
        }
    } else if (bt.tw - bt.tr < BTQ) {
        bt.tx[bt.tw % BTQ] = pkt;
        bt.tx_ms[bt.tw % BTQ] = fm1_ms;
        RING_PUBLISH();
        bt.tw++;
    }
}

static void bt_drain(void)                              /* TIMER5, where usb_poll runs: the MIDI ring's producer */
{
    if (!bt.started)
        return;
    if (bt.lost) {                                      /* the link went: seq.c ends the MIDI notes held */
        bt.lost = 0;
        bt.rr = bt.rw;
        if (sx_own)
            usb.sx_on = sx_collect = 0;
        midi_in_lost = 1;
    }
    mi_src = 1;
    while (bt.rr != bt.rw && MQ - (mi_w - mi_r) >= 8u) {   /* (8 left for USB and TRS) */
        RING_PUBLISH();
        midi_in_event(bt.rx[bt.rr % BTQ_RX] & ~0xF0u);
        bt.rr++;
    }
    mi_src = 0;
}

/* M-VAVE's calibration of this unit's radio, from where Tugboat keeps it (project.c unit_keep) */
static int bt_unit_read(void *ctx, uint32_t off, uint8_t *dst, uint32_t n)
{
    (void)ctx;
    if (!wt_list.unit || off < FMV_UNIT || off + n > FMV_UNIT_END)
        return -1;
    return st_read(FM_UNIT + (off - FMV_UNIT), dst, n);
}

#define BT_RAILS 1
static uint8_t bt_rails;                                /* fm1_power_stock ran at power-on (main.c) */
static void bt_boot(uint32_t failed)                    /* power-on, after persist_boot: does the radio start? */
{
    static const struct ble_rf_trims SDK = {{0x0B, 0x0B}, {1, 7, 4, 7, 11, 1, 7}, {0}, {0}};
    struct ble_vm_info info;
    bt.back = bt_back_mark == BT_BACK;
    bt_back_mark = 0;                                   /* (once: a start that hangs is not one again) */
    if (!bt_cfg.on || failed || !flash_ok)              /* (failed: the start before this one hung or crashed) */
        return;
    if (!ble_vm_scan(bt_unit_read, 0, &info, &bt.trims, 0, 0))
        bt.trims = SDK;                                 /* (none: the SDK's; the radio measures the rest itself) */
    fm1_rf_cal_on = 1;
    bt.go = (uint8_t)(bt_rails || fm1_power_stock() != 0);          /* M-VAVE's own supplies: the radio needs them */
    if (bt.go)
        ble_hw_wl82_attach();                           /* its interrupts, masked: here, as main.c write-protects the
                                                         * table (fm1_guard_lock_top) before bt_start */
}

static void bt_start(void)                              /* the last step before the interrupts come on */
{
    uint32_t i;
    if (!bt.go)
        return;
    if (!bt_cfg.have) {                                 /* a random static address, kept */
        for (i = 0; i < 6u; i++)
            bt_cfg.addr[i] = (uint8_t)(fm1_ble_rng32() >> 7);
        bt_cfg.addr[5] |= 0xC0u;
        bt_cfg.have = 1;
        settings_later = 1;
    }
    fm1_ble_crumb_boot();
    ble_hw_wl82_start(&bt.trims);
    ble_init(bt_cfg.addr, 1);
    ble_ll_advertise(1);
    if (bt_cfg.have & 2u)
        ble_host_set_key(bt_cfg.bond, ble_rd16(bt_cfg.bond + 8), bt_cfg.bond + 10);
    bt.started = 1;
    ble_enable(1);
    fm1_ble_irqs_hold(0);                               /* held since bt_boot; they come with fm1_irq_enable_all */
}

static void bt_hold(uint32_t on)                        /* the BLE interrupts, around a call into the stack */
{
    uint32_t f = irq_save();
    fm1_ble_irqs_hold(on);
    irq_restore(f);
}
static void bt_set(int on)                              /* the menu */
{
    bt_cfg.on = (uint8_t)(on != 0);
    bt.pair = 0;
    bt.again = (uint8_t)(on && !bt.started);
    bt.again_ms = fm1_ms;
    if (!bt.started)
        return;
    bt_hold(1);
    ble_enable(on);
    if (!on)
        bt.lost = 1;
    bt_hold(0);
}
static void bt_stranger_out(void)                       /* a link without a key ends: the next one can come */
{
    bt_hold(1);
    if (ble_connected() && !ble_ll_encrypted())
        ble_ll_disconnect(BLE_ERR_AUTH_FAILURE);
    bt_hold(0);
}
static void bt_pair(int on)                             /* the menu's PAIR: a minute for new devices */
{
    bt.pair = 0;
    if (!on || !bt.started || !bt_cfg.on || bt.ready)
        return;
    bt_stranger_out();
    bt.pair_ms = fm1_ms;
    RING_PUBLISH();
    bt.pair = 1;
}
UI_SMALL static int bt_known(void) { return (bt_cfg.have & 2u) != 0u; }   /* some device paired once */
UI_SMALL static void bt_forget(void)                    /* the menu: no device is known any more, the connected one goes */
{
    bt_hold(1);
    if (bt.started) {
        ble_host_forget();
        if (ble_connected())
            ble_ll_disconnect(BLE_ERR_AUTH_FAILURE);
    }
    bt.bonded = 0;
    bt_hold(0);
    bt.pair = 0;
    memset(bt_cfg.bond, 0, sizeof bt_cfg.bond);
    bt_cfg.have &= (uint8_t)~2u;
    settings_later = 1;
}
UI_SMALL static uint32_t bt_pair_s(void)                /* the seconds left */
{
    uint32_t t = fm1_ms - bt.pair_ms;
    return bt.pair && t < BT_PAIR_MS ? (BT_PAIR_MS - t + 999u) / 1000u : 0u;
}

/* the main loop: is it time to restart for the radio? quiet: nothing plays, loops or records. Only ever after ON was
 * turned, so a radio that does not start cannot make the FM-1 restart again and again */
UI_SMALL static int bt_restart_due(int quiet)
{
    if (!bt.again || !quiet || fm1_ms - bt.again_ms < BT_REST_MS)
        return 0;
    bt.again = 0;
    return bt_cfg.on && !bt.started;
}
UI_SMALL static int bt_came_back(void)                  /* once, after that restart: 1: show the menu (a first device: PAIR) */
{
    if (!bt.back)
        return 0;
    bt.back = 0;
    if (!(bt_cfg.have & 2u))
        bt_pair(1);
    return 1;
}

static void bt_poll(void)                               /* the main loop: the minute's end, strangers, a new pairing kept */
{
    uint32_t f, now = fm1_ms;
    if (bt.pair && (bt.ready || now - bt.pair_ms >= BT_PAIR_MS))   /* (somebody is connected, or time is up) */
        bt.pair = 0;
    if (!bt.connected || bt.pair || ble_ll_encrypted())
        bt.known_ms = now;
    else if (now - bt.known_ms >= BT_STRANGER_MS)
        bt_stranger_out(), bt.known_ms = now;
    if (!bt.bonded)
        return;
    f = irq_save();
    memcpy(bt_cfg.bond, bt.bond, sizeof bt_cfg.bond);
    bt.bonded = 0;
    irq_restore(f);
    bt_cfg.have |= 2u;
    settings_later = 1;
}

UI_SMALL static uint32_t bt_state(void)                 /* BT_* (panel.c) */
{
    return !bt_cfg.on ? BT_OFF : !bt.started ? (bt.again ? BT_START : BT_WAIT) : bt.ready ? BT_READY : bt_pair_s() ? BT_PAIR : BT_VISIBLE;
}
UI_SMALL static void bt_name(char d[16])                /* as it is advertised: "Tugboat 1A2B" */
{
    const uint8_t *p;
    uint32_t i, n = ble_gap_name(&p);
    for (i = 0; i < n && i < 15u; i++)
        d[i] = (char)(p[i] >= 'a' && p[i] <= 'z' ? p[i] - 32 : p[i]);
    d[i] = 0;
}
#endif
