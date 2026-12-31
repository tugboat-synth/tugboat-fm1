/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The built-in synths and effects taken off the FM-1 and put back (26.1; engines.c rack_set). Included by editor.c.
 *   RACK                    -> rc, 4 x u35: the engines built in (a bit per number), those off, the effects (a bit per TYPE), off
 *   RACK engines effects    -> the same (2 x u35: what is off from now on, at once). rc: 0 ok, 1 a bit that is not built in
 *   LAYER                   -> rc, engine, preset, user preset (0: none, 1..): the layer's sound (EDIT > LAYER > SOUND)
 *   LAYER engine preset     -> the same: this factory sound; LAYER 127 n: user preset n (1..). rc: 0 ok, 1 there is none
 *   PADS                    -> as LAYER, for the pads (core.h PADS; what is on, the channel: TRACK_PARAM of track 2)
 *   FAVS place              -> rc, place, what, number, name: the favourite there (SAVE + key; 0..15). what: an engine, 127 a user
 *                              preset (number: its place, 0..; no name), 126 nothing
 *   FAVS place engine 0 name.. -> the same: this factory sound, also of a synth that is not installed (it comes with it);
 *   FAVS place 127 number, FAVS place 126.   rc: 0 ok, 1 there is none */
#if TUGBOAT_SYNTH
enum { ED_RACK = 107, ED_LAYER = 108, ED_PADS = 109, ED_FAVS = 103 };
enum { FAVS_NONE = 126, FAVS_USER = 127 };
UI_SMALL static int ed_rack_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t rc = n != 0u, e, f;
    if (cmd == ED_LAYER || cmd == ED_PADS) {
        track_t *t = cmd == ED_PADS ? PADS : &trk[1];
        rc = 0;
        if (n >= 2u && t == PADS && PADS->p[P_PDMODE] == PD_LOOP) {
            rc = 1;                                         /* (their part is lent to the loop) */
        } else if (n >= 2u && a[0] == 127u) {
            if (!a[1] || a[1] > UP_SLOTS || !up_used(a[1] - 1u))
                rc = 1;
            else
                up_load_to(t, a[1] - 1u);
        } else if (n >= 2u) {
            if (a[0] >= NENGINES || mod_missing(a[0]) || a[1] >= ENGINES[a[0]]->npresets) {
                rc = 1;
            } else {
                if (a[0] != t->eng_req)
                    set_engine_of(t, a[0]);
                apply_preset_to(t, a[1]);
            }
            ui.force = 1;
        }
        ed_b(rc);
        ed_b(t->eng_req);
        ed_b(t->preset);
        ed_b(t->user);
        return 1;
    }
    if (cmd == ED_FAVS) {
        uint32_t w = n ? a[0] : FAV_N, i, k;
        rc = w >= FAV_N;
        if (!rc && n >= 2u) {
            e = FAV_NONE;
            rc = 1;
            if (a[1] == FAVS_NONE)
                rc = 0;
            else if (a[1] == FAVS_USER) {
                if (n == 3u && a[2] < UP_SLOTS && up_used(a[2]))
                    rc = 0, e = FAV_USER | a[2];
            } else {
                for (i = 0; rc && i < NBANK; i++) {
                    const char *q = BANK[i].name;
                    if (BANK[i].e != a[1])
                        continue;
                    for (k = 3; k < n && q[k - 3u] && (uint8_t)q[k - 3u] == a[k]; k++)
                        ;
                    if (n > 3u && k == n && !q[k - 3u])
                        rc = 0, e = i;
                }
            }
            if (!rc) {
                fav[w] = (uint16_t)e;
                fav_at = -1;
                settings_later = 1;
                ui.force = 1;
            }
        }
        f = w < FAV_N ? fav[w] : FAV_NONE;
        k = f < NBANK;                                      /* a factory sound */
        ed_b(rc);
        ed_b(w);
        ed_b(k ? BANK[f].e : f != FAV_NONE && f & FAV_USER ? FAVS_USER : FAVS_NONE);
        ed_b(!k && f != FAV_NONE ? f & 0x7Fu : 0u);
        ed_str(k ? BANK[f].name : "", 15);
        return 1;
    }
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
