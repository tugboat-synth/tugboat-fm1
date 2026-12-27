/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The built-in synths and effects taken off the FM-1 and put back (26.1; engines.c rack_set). Included by editor.c.
 *   RACK                    -> rc, 4 x u35: the engines built in (a bit per number), those off, the effects (a bit per TYPE), off
 *   RACK engines effects    -> the same (2 x u35: what is off from now on, at once). rc: 0 ok, 1 a bit that is not built in */
#if TUGBOAT_SYNTH
enum { ED_RACK = 107 };
UI_SMALL static int ed_rack_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t rc = n != 0u, e, f;
    if (cmd != ED_RACK)
        return 0;
    if (n == 10u) {
        e = ed_bk_r32(a), f = ed_bk_r32(a + 5);
        rc = (e | RACK_ENG) != RACK_ENG || f >> FT_MOD1;   /* (bit 0, OFF, is passed over) */
        if (!rc) {
            rack_set(e, f);
            bank_ready = 0;                                 /* (ui.c: where each factory sound is) */
            settings_later = 1;
            ui.force = 1;
        }
    }
    ed_b(rc);
    ed_bk_u32(RACK_ENG);
    ed_bk_u32(rack_cfg.eng);
    ed_bk_u32(RACK_FX);
    ed_bk_u32(rack_cfg.fx);
    return 1;
}
#endif
