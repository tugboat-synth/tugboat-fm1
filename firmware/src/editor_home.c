/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* HOME's four knobs from the web editor (26.1; ui.c home_cfg). Included by editor.c.
 *   HOME 0             -> 0, rc, engine, 4 x (what the knob turns, the engine's own)
 *   HOME 1 knob value  -> as HOME 0, with op 1: KNOB 1..4 (0..3) of the engine that plays turns this value; kept
 * A value, in two bytes: 0 and the parameter's number (PARAM_DESC scope 0), 1 and a global's; 127 127: the engine's own
 * again (request only). rc: 0 ok, 1 not a value a knob can turn. */
#if TUGBOAT_SYNTH
enum { ED_HOME = 106 };
UI_SMALL static int ed_home_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t op = n ? a[0] : 127u, rc = 1, k;
    if (cmd != ED_HOME)
        return 0;
    if (op == 0u && n == 1u)
        rc = 0;
    else if (op == 1u && n == 4u && a[1] < 4u) {
        uint32_t v = a[2] == 127u && a[3] == 127u ? 0u : a[2] == 0u && a[3] < 127u ? a[3] + 1u : a[2] == 1u && a[3] < 127u ? 128u + a[3] : 255u;
        rc = v < 255u && home_put(a[1], v) ? 0u : 1u;
    }
    ed_b(op);
    ed_b(rc);
    ed_b(ed_eng(TSEL));
    for (k = 0; k < 8u; k++) {                          /* (on, own; on, own ..) */
        uint32_t v = k & 1u ? home_own(k >> 1) : home_at(k >> 1);
        ed_b(v >> 7);
        ed_b(v >> 7 ? v & 127u : v - 1u);
    }
    return 1;
}
#endif
