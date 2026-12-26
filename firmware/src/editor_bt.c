/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* Bluetooth from the web editor (26.1; GLO > MIDI > BLUETOOTH, bt.c). Included by editor.c.
 *   BT 0 -> 0, rc, state (BT_*), seconds PAIR stays open, some device is known, name
 *   BT 1    PAIR for a minute; from OFF it is ON first, and the FM-1 restarts by itself for the radio
 *   BT 2    PAIR ends
 *   BT 3    OFF
 * all answered as 0 is. rc: 0 ok, 1 bad request, 2 only over the USB cable, 3 somebody is connected.
 * Only the cable may change something: whoever holds the FM-1 decides who comes in, not a device on the air. */
#if TUGBOAT_SYNTH
enum { ED_BT = 105 };
static uint8_t ed_air;                                 /* the request being answered came over Bluetooth (ed_service) */
UI_SMALL static int ed_bt_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t op = n ? a[0] : 127u, rc = 0, st = bt_state();
    char name[16];
    if (cmd != ED_BT)
        return 0;
    if (n != 1u || op > 3u)
        rc = 1;
    else if (op && ed_air)
        rc = 2;
    else if (op == 1u) {
        if (st == BT_READY)
            rc = 3;
        else if (st != BT_START) {
            if (st == BT_OFF || st == BT_WAIT)
                bt_set(1);
            bt_pair(1);                                /* (nothing while the radio does not run: after the restart) */
        }
    } else if (op == 2u)
        bt_pair(0);
    else if (op == 3u && st != BT_OFF)
        bt_set(0);
    if (op && !rc) {
        settings_later = 1;
        ui.force = 1;
    }
    bt_name(name);
    ed_b(op);
    ed_b(rc);
    ed_b(bt_state());
    ed_b(bt_pair_s());
    ed_b((uint32_t)bt_known());
    ed_str(name, 15);
    return 1;
}
#endif
