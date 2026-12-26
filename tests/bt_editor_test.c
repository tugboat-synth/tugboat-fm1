/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* Bluetooth from the web editor (firmware/src/editor_bt.c) on tests/editor_host.c, with a radio of its own: what each
 * request does in each state, and that only the USB cable may change anything (the radio itself: tests/bt_test.c). */
#define BT_UI_TEST 1
static unsigned char tx[4096];
static unsigned tx_n;
#define ED_RX_BYTE(b) do { if (tx_n < sizeof tx) tx[tx_n++] = (b); } while (0)
#include <stdint.h>
static uint32_t fk_st, fk_s, fk_known, fk_calls, fk_runs;   /* runs: the radio, since power-on */
static int fk_set, fk_pair;
static void bt_set(int on) { fk_set = on, fk_calls++, fk_st = !on ? 0u : fk_runs ? 3u : 2u, fk_s = 0; }
static void bt_pair(int on) { fk_pair = on, fk_calls++; if (fk_st == 3u || fk_st == 4u) fk_st = on ? 4u : 3u, fk_s = on ? 60u : 0u; }
static uint32_t bt_pair_s(void) { return fk_s; }
static uint32_t bt_state(void) { return fk_st; }
static void bt_name(char d[16]) { const char *s = "TUGBOAT 1A2B"; int i; for (i = 0; (d[i] = s[i]) != 0; i++) ; }
static int bt_known(void) { return (int)fk_known; }
static void bt_forget(void) { fk_known = 0; }
#include "editor_host.c"

static int fails;
static void check(int ok, const char *what) { printf("bt editor: %-96s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static uint8_t an[64];
static uint32_t an_n;
static uint32_t ask(uint32_t st, uint32_t op, uint32_t n, int air)     /* from state st; the answer's rc (255: none) */
{
    uint8_t f[6] = {ED_HDR0, ED_HDR1, ED_HDR2, ED_BT, (uint8_t)op, 0};
    uint32_t i;
    fk_st = st, fk_s = st == BT_PAIR ? 9u : 0u, fk_calls = 0, fk_set = fk_pair = -1;
    settings_later = 0;
    rx_take(), tx_n = 0;
    mi_src = (uint8_t)air;                              /* (usb.c: which side the packets are from) */
    usb_sysex(f, 4u + n);
    mi_src = 0;
    rx_take();
    for (i = 0; i + 6u < tx_n && !(tx[i] == 0xF0 && tx[i + 4] == ED_BT); i++) ;
    an_n = 0;
    if (i + 6u >= tx_n) return 255;
    for (i += 5; i < tx_n && tx[i] != 0xF7 && an_n < sizeof an; i++) an[an_n++] = tx[i];
    return an[1];
}
int main(void)
{
    uint32_t st, op, bad = 0;
    harness_init();
    fk_known = 1;
    check(!ask(BT_PAIR, 0, 1, 0) && an_n == 18 && an[2] == BT_PAIR && an[3] == 9 && an[4] == 1 && !memcmp(an + 5, "TUGBOAT 1A2B", 13) &&
          !fk_calls && !settings_later, "the state, the seconds, a known device, the name; nothing changes");
    check(!ask(BT_OFF, 1, 1, 0) && fk_set == 1 && an[2] == BT_START && settings_later, "PAIR from OFF: ON, a restart on its way");
    fk_runs = 1;
    check(!ask(BT_OFF, 1, 1, 0) && fk_set == 1 && an[2] == BT_PAIR && an[3] == 60, "PAIR from OFF, the radio still running since power-on: no restart, PAIR at once");
    fk_runs = 0;
    check(!ask(BT_WAIT, 1, 1, 0) && fk_set == 1 && an[2] == BT_START, "PAIR with a radio that did not start: again");
    check(!ask(BT_START, 1, 1, 0) && !fk_calls, "PAIR while the restart is on its way: no second one");
    check(!ask(BT_VISIBLE, 1, 1, 0) && fk_pair == 1 && an[2] == BT_PAIR && an[3] == 60, "PAIR: a minute");
    check(!ask(BT_PAIR, 1, 1, 0) && fk_pair == 1 && an[3] == 60, "PAIR again: a new minute");
    check(ask(BT_READY, 1, 1, 0) == 3 && !fk_calls, "PAIR while somebody is connected: refused");
    check(!ask(BT_PAIR, 2, 1, 0) && !fk_pair && an[2] == BT_VISIBLE && !an[3], "PAIR ended");
    check(!ask(BT_VISIBLE, 3, 1, 0) && !fk_set && an[2] == BT_OFF && settings_later, "OFF");
    check(ask(BT_VISIBLE, 4, 1, 0) == 1 && !fk_calls && ask(BT_VISIBLE, 0, 0, 0) == 1 && ask(BT_VISIBLE, 1, 2, 0) == 1 && !fk_calls, "a bad request changes nothing");
    for (st = BT_OFF; st <= BT_READY; st++)
        for (op = 1; op <= 3u; op++) {                  /* (its answer goes to the radio, not to tx) */
            ask(st, op, 1, 1);
            bad += ed_out[5] != op || ed_out[6] != 2u || ed_out[7] != st || fk_calls || settings_later;
        }
    ask(BT_READY, 0, 1, 1);
    check(!bad && !ed_out[5] && !ed_out[6] && ed_out[7] == BT_READY, "over Bluetooth: the state only, nothing can be changed");
    printf("bt editor: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
