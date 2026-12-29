/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* HOME's four knobs from the web editor (26.1; ui.c home_cfg). Included by editor.c.
 *   HOME 0             -> 0, rc, engine, 4 x (what the knob turns, the engine's own)
 *   HOME 1 knob value  -> as HOME 0, with op 1: KNOB 1..4 (0..3) of the engine that plays turns this value; kept
 *   HOME 2             -> 2, rc, engine, 4 x (own 0 / 1, length, the characters): the macros' names as the screen has them
 *   HOME 3 macro text  -> as HOME 2, with op 3: macro 0..3 of this sound is called this (1..7 of ASCII 32..126; none: what it moves)
 * A value, in two bytes: 0 and the parameter's number (PARAM_DESC scope 0), 1 and a global's; 127 127: the engine's own
 * again (request only). rc: 0 ok, 1 not a value a knob can turn. */
#if TUGBOAT_SYNTH
enum { ED_HOME = 106 };
UI_SMALL static int ed_home_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t op = n ? a[0] : 127u, rc = 1, k;
    if (cmd != ED_HOME)
        return 0;
    if (op == 2u || op == 3u) {
        char s[MN_LEN + 1u] = {0};
        rc = op == 2u ? n != 1u : n < 2u || n > 2u + MN_LEN || a[1] > 3u;
        for (k = 2; op == 3u && !rc && k < n; k++)
            s[k - 2u] = (char)a[k], rc = a[k] < 32u || a[k] > 126u;
        if (op == 3u && !rc) {
            mac_name_put(TSEL->eng_req, TSEL->preset, TSEL->user, a[1], s);
            settings_later = 1;
            ui.force = 1;
        }
        ed_b(op);
        ed_b(rc);
        ed_b(ed_eng(TSEL));
        for (k = 0; k < 4u; k++) {
            const char *l = mac_desc(TSEL, (TSEL->eng_req == ENGI_HYBRID ? P_E4 : P_MAC1) + k)->label;
            ed_b(mac_find(TSEL->eng_req, TSEL->preset, TSEL->user, k) >= 0);
            for (ed_b(str_len(l)); *l; l++)
                ed_b((uint8_t)*l);
        }
        return 1;
    }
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
