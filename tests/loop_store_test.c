/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The loop kept over a power-off (firmware/src/loop_store.c) on tests/editor_host.c's flash: played, kept, back after a
 * power cycle and played again; cleared stays cleared; the power cut in every erase and program; an area full of an older
 * firmware's data; wear; damaged records; M-VAVE's unit data and everything outside the loop's sectors untouched; never
 * while something sounds. */
#include "editor_host.c"

static int fails;
static void check(int ok, const char *what) { printf("loop: %-100s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static uint32_t rs = 1;
static uint32_t rn(uint32_t n) { rs = rs * 1664525u + 1013904223u; return (rs >> 8) % n; }

typedef struct { uint32_t cnt, len, n; int16_t level, quant, bpm; uint8_t mute[LP_LAYERS]; int8_t pit[LP_LAYERS]; lp_ev_t ev[LP_MAX]; } loop_t;
static void grab(loop_t *l)
{
    uint32_t i;
    memset(l, 0, sizeof *l);
    l->n = lp_n;
    if (!lp_n) return;
    l->len = lp_len, l->level = lp_level, l->quant = lp_quant, l->bpm = song.g[G_BPM];
    for (i = 0; i < lp_n; i++)
        l->mute[i] = lp_mute >> i & 1u, l->pit[i] = lp_pit[i];
    for (i = 0; i < lp_cnt; i++)
        if (lp_ev[i].lay < lp_n) { l->ev[l->cnt] = lp_ev[i]; l->ev[l->cnt].next = 0; l->ev[l->cnt++].fresh = 0; }
}
static int same(const loop_t *a) { static loop_t b; grab(&b); return !memcmp(a, &b, sizeof b); }
static void random_loop(uint32_t cnt, uint32_t layers)
{
    uint32_t i;
    lp_drop();
    lp_len = (1u + rn(LP_MAXBARS)) * LP_BAR;
    for (i = 0; i < cnt; i++) {
        lp_ev[i] = (lp_ev_t){.t = rn(lp_len), .note = rn(256), .vel = 1u + rn(127), .lay = rn(layers), .fresh = rn(2), .pad = rn(2)};   /* (128 up: the layer's, LP_PART) */
        lp_dur_set(&lp_ev[i], 1u + rn(rn(2) ? lp_len : 2000u % lp_len));
        lp_ev[i].own = !lp_part(&lp_ev[i]) && rn(2);
        if (!i) lp_ev[i].t = lp_len - 1u, lp_dur_set(&lp_ev[i], lp_len), lp_ev[i].vel = lp_ev[i].note = 127, lp_ev[i].lay = layers - 1u, lp_ev[i].pad = 0;
    }
    lp_cnt = cnt, lp_link(), lp_top = (uint8_t)layers, lp_n = (uint8_t)layers;
    for (i = 0; i < LP_LAYERS; i++) lp_pit[i] = 0;
    lp_mute = 0;
    if (rn(2)) for (lp_mute = (uint16_t)rn(65536), i = 0; i < LP_LAYERS; i++) lp_pit[i] = (int8_t)((int32_t)rn(49) - 24);   /* (SEQ > TRACK) */
    lp_level = (int16_t)rn(128), lp_quant = (int16_t)rn(6), song.g[G_BPM] = (int16_t)(40 + rn(201));
}
static void off_on(void)                                /* the power off and on: RAM gone, main.c's order */
{
    fl_dead = 0, fl_cut_at = -1;
    memset(lp_ev, 0xA5, sizeof lp_ev);
    lp_drop();
    lp_cleared = 0, lp_level = 127, lp_quant = 0, lp_mute = 0xFFFFu, memset(lp_pit, 7, sizeof lp_pit);
    song.playing = 0, clk_beat = 0, clk_pos = 0;
    persist_boot();
    song.g[G_BPM] = 90;
    loop_resume();
}
static void frames(uint32_t n) { while (n--) { ui_frame(); loop_tick(); } }
static void press(uint32_t b) { edges_btn |= 1u << panel.btn[b]; fm1_in.buttons |= 1u << panel.btn[b]; frames(1); fm1_in.buttons = 0; frames(1); }
static void key(uint32_t note, uint32_t down, uint32_t up) { fm1_in.notes = 1u << (note - 53u); frames(down); fm1_in.notes = 0; frames(up); }
static uint32_t in_sector(uint32_t off) { uint32_t s; for (s = 0; s < FM_LOOP_N; s++) if (off - FM_LOOP_SEC(s) < 4096u) return 1; return 0; }

static uint8_t was[sizeof nor];
static void area(int fill)                              /* the loop's sectors: 0 blank, 1 random, 2 an old firmware's */
{
    uint32_t s, i;
    for (s = 0; s < FM_LOOP_N; s++)
        for (i = 0; i < 4096u; i++)
            nor[FM_LOOP_SEC(s) + i] = fill ? (uint8_t)rn(256) : 0xFFu;
    if (fill == 2) {                                    /* storage.c records and wavetable headers, as beta3 left them */
        st_hdr_t h = {ST_MAGIC, OBJ_FM6BANK, 0, 77, 100, 0, {0, 0}, 0};
        h.hcrc = st_crc32(&h, sizeof h - 4u);
        for (s = 0; s < FM_LOOP_N; s++) memcpy(nor + FM_LOOP_SEC(s), &h, sizeof h);
    }
}

int main(void)
{
    static loop_t a, b, none;
    uint32_t i, k, s, bad, e0;
    harness_init();
    for (i = FMV_UNIT; i < FMV_UNIT_END; i++) nor[i] = (uint8_t)(i * 31u);
    go_home(); frames(20);

    /* ---- played, kept, back */
    song.g[G_BPM] = 120;
    loop_resume();
    check(lp_empty() && !loop_save() && ls_at < 0, "a new unit: no loop, and nothing is written for none");
    press(B_REC); key(60, 10, 21); key(64, 10, 21); key(67, 10, 50); press(B_REC); frames(20);
    check(lp_n == 1u && lp_cnt == 3u && song.playing, "a take: it loops");
    press(B_REC); key(72, 10, 2); press(B_REC);
    check(lp_n == 2u, "a second layer");
    e0 = fl_erases + fl_progs;
    memcpy(was, nor, sizeof was);
    frames(1500);
    for (bad = 0, s = 0; s < FM_LOOP_N; s++) bad |= memcmp(nor + FM_LOOP_SEC(s), was + FM_LOOP_SEC(s), 4096) != 0;
    check(!bad && song.playing, "24 s of it playing: nothing is written");
    press(B_PLAY);
    for (i = 0; ls_at < 0 && i < 4000u; i++) {
        uint32_t loud = 0;
        for (k = 0; k < SCOPE_N; k++) loud |= abs(scope_buf[k]) > 200 || abs(scope_bufr[k]) > 200;
        frames(1);
        if (ls_at >= 0) check(!loud && audio_quiet(), "it is written when nothing sounds");
    }
    printf("loop: written %u frames (%.1f s) after STOP\n", i, i * 0.016);
    check(ls_at >= 0 && i < 1500u, ".. a few seconds after STOP");
    grab(&a);
    e0 = fl_erases + fl_progs;
    for (i = 0; i < 20u; i++) loop_save();
    check(fl_erases + fl_progs == e0, "the same loop is not written again");
    off_on();
    check(same(&a) && !song.playing && !lp_pos() && lp_n == 2u && song.g[G_BPM] == a.bpm, "power off and on: the same notes, layers and tempo, stopped");
    press(B_PLAY); frames(3);
    check(song.playing && lp_has(60), "PLAY: it plays from its top");
    press(B_PLAY); frames(3);
    check(lp_undo() && lp_n == 1u && lp_redo() && lp_n == 2u, "the layers are still layers: undo, redo");

    /* ---- a long reverb after STOP */
    for (i = 0; i < 2u; i++) {
        trk[0].p[P_REV] = i ? 127 : 0, song.g[G_RSIZE] = 127;
        random_loop(0, 1); lp_mute = 0, lp_pit[0] = 0, lp_level = 127; lp_ev[0] = (lp_ev_t){.t = 0, .d = 200, .note = 60, .vel = 127, .lay = 0}, lp_cnt = 1, lp_link();
        press(B_PLAY); frames(60); press(B_PLAY);
        e0 = ls_sig;
        for (k = 0; ls_sig == e0 && k < 3000u; k++) {
            s = 0;
            for (bad = 0; bad < SCOPE_N; bad++) { if ((uint32_t)abs(scope_buf[bad]) > s) s = (uint32_t)abs(scope_buf[bad]); }
            frames(1);
        }
        printf("loop: REV %u: written %.1f s after STOP, the output at %u of 32767\n", i ? 127u : 0u, k * 0.016, s);
        if (i) check(k > 170u && k < 3000u && s <= 8u, "a long reverb: it waits for the end of the tail");
    }
    trk[0].p[P_REV] = 0;

    /* ---- the loop's own sound (LP_PART, LY_LOOP) */
    random_loop(0, 1); lp_ev[0] = (lp_ev_t){.t = 0, .d = 200, .note = 60 | LP_PART, .vel = 127, .lay = 0}, lp_cnt = 1, lp_link(); lp_follow = 1;
    trk[1].p[P_LYMODE] = LY_LOOP; loop_save(); lp_follow = 0; loop_resume();
    check(lp_cnt == 1u && lp_ev[0].note == (60 | LP_PART) && lp_follow == 1, "a note of the loop's own sound, SOUND: kept");
    trk[1].p[P_LYMODE] = LY_OFF; loop_resume();
    check(lp_cnt == 1u && lp_ev[0].note == 60, ".. switched off before that sound was stored: heard with the instrument's, not silent");
    {   /* tracks: levels, both synths, from the FM-1's own keys; the pads' part lent */
        uint32_t kit;
        trk[1].p[P_LYMODE] = LY_OFF; lp_follow = 0; frames(3);
        kit = trk[2].preset;
        random_loop(0, 1); memset(lp_ev, 0, sizeof lp_ev); lp_cnt = 3, lp_link(); lp_n = lp_top = 3; lp_ev[2] = (lp_ev_t){.t = 20, .d = 200, .note = 64, .vel = 127, .lay = 2, .own = 1};
        lp_ev[0] = (lp_ev_t){.t = 0, .d = 200, .note = 60, .vel = 127, .lay = 0, .own = 1}, lp_ev[1] = (lp_ev_t){.t = 10, .d = 200, .note = 62, .vel = 127, .lay = 1, .own = 1};
        lp_lvl[0] = 33, lp_lvl[1] = 99, lp_lvl[2] = 7;
        lp_sel = 1; check(loop_own() == &trk[1], "track 1 has a part");
        lp_sel = 2; check(loop_own() == &trk[3], "track 2 the loop's own"); set_engine_of(&trk[3], ENGI_JUNO); apply_preset_to(&trk[3], 2);
        set_engine_of(&trk[0], ENGI_STRINGS); frames(20);
        check(lp_part(&lp_ev[0]) == 1u && lp_part(&lp_ev[1]) == 3u && lp_part(&lp_ev[2]) == 2u, "track 3 the pads', the last there is");
        loop_save(); proj_capture(&autosave_buf); check(proj_st_save(OBJ_AUTOSAVE, &autosave_buf) == 0, "the sounds are stored");
        trk[1].eng_req = trk[2].eng_req = trk[3].eng_req = 0, trk[1].p[P_LYMODE] = 0, trk[2].p[P_PDMODE] = 0;
        off_on(); autosave_resume(); loop_resume(); frames(5);
        check(lp_cnt == 3u && lp_part(&lp_ev[0]) == 1u && lp_part(&lp_ev[1]) == 3u && lp_part(&lp_ev[2]) == 2u && lp_lvl[0] == 33 && lp_lvl[1] == 99 && lp_lvl[2] == 7, "power off and on: the levels, each track its part");
        check(trk[2].p[P_PDMODE] == PD_LOOP && trk[1].p[P_LYMODE] == LY_LOOP && trk[0].eng_req == ENGI_STRINGS && trk[2].eng_req != ENGI_DRUMS && trk[3].eng_req == ENGI_JUNO && trk[3].preset == 2u, ".. and their synths");
        trk[2].p[P_PDMODE] = PD_ON; loop_resume();
        check(lp_part(&lp_ev[2]) == 0u && lp_part(&lp_ev[1]) == 3u, ".. the pads have their part (its sound was not stored): not heard as drums");
        lp_drop(); trk[2].p[P_PDMODE] = PD_LOOP; frames(5);
        check(trk[2].p[P_PDMODE] == PD_ON && trk[2].eng_req == ENGI_DRUMS && trk[2].preset == kit, "no loop: the drums are back");
        lp_sel = 0;
    }
    lp_follow = 0; trk[1].p[P_LYMODE] = LY_LOOP;                 /* (the random loops below have notes of it) */

    /* ---- cleared */
    lp_clear(); loop_save(); off_on();
    check(lp_empty() && !lp_cnt, "cleared: it stays cleared");
    lp_redo(); check(lp_empty(), ".. for good");
    random_loop(40, 3); lp_undo(); loop_save(); grab(&a); off_on();
    check(same(&a) && lp_n == 2u && lp_top == 2u, "a layer undone is not kept");

    /* ---- sizes */
    for (bad = 0, i = 0; i <= LP_MAX; i += i < 90u ? 1u : 37u) {
        random_loop(i, 1u + rn(16)); grab(&a); bad |= loop_save() != 0; off_on(); bad |= !same(&a);
    }
    random_loop(LP_MAX, 16); grab(&a); bad |= loop_save() != 0; off_on();
    check(!bad && same(&a), "every size up to 1920 notes in 16 layers comes back bit for bit");

    {   /* what 26.1-beta4 .. beta20 stored (LOP1): 6 bytes a note, levels, the own part's bits */
        for (bad = 0, i = 0; i < 300u; i++) {
            ls_hdr_t h = {0}; uint8_t *q = nor + FM_LOOP_SEC(3) + 32u, *q0 = q; uint32_t n = rn(513), j, lay = 1u + rn(16), w, v, part;
            area(0); off_on(); random_loop(n, lay); lp_len = (1u + rn(16)) * LP_BAR;
            for (j = 0; j < n; j++) {
                lp_ev[j].t = lp_ev[j].t % lp_len; if (lp_dur(&lp_ev[j]) > lp_len) lp_dur_set(&lp_ev[j], lp_len);
                part = lp_part(&lp_ev[j]);
                w = lp_ev[j].t | lp_dur(&lp_ev[j]) << 14 | (uint32_t)lp_ev[j].lay << 28;
                v = (lp_ev[j].note & 127u) | (uint32_t)lp_ev[j].vel << 7 | (part == 3u ? 0u : part == 2u ? 3u : part | (uint32_t)lp_ev[j].own << 1) << 14;
                memcpy(q, &w, 4); q[4] = (uint8_t)v; q[5] = (uint8_t)(v >> 8); q += 6;
                lp_dur_set(&lp_ev[j], lp_dur(&lp_ev[j]));
            }
            lp_mute = 0, memset(lp_pit, 0, sizeof lp_pit);   /* (not known then) */
            for (j = 0; j < 16u; j++) *q++ = (uint8_t)(lp_lvl[j] = (int16_t)rn(128));
            for (j = 0; j < (n + 7u) / 8u; j++) q[j] = 0;
            for (j = 0; j < n; j++) if (lp_part(&lp_ev[j]) == 3u) q[j >> 3] |= (uint8_t)(1u << (j & 7u));
            h.magic = LS_MAGIC1, h.seq = 9, h.n = (uint16_t)n, h.len = (uint16_t)lp_len, h.layers = (uint8_t)lay, h.level = (uint8_t)lp_level, h.quant = (uint8_t)lp_quant, h.bpm = (uint16_t)song.g[G_BPM], h.more = LS_LVL | LS_OWN;
            h.crc = st_crc32(q0, ls_body_n(&h)), h.hcrc = st_crc32(&h, sizeof h - 4u);
            memcpy(q0 - 32, &h, sizeof h);
            grab(&a); off_on(); bad |= !same(&a);
            bad |= loop_save() != 0; off_on(); bad |= !same(&a);
        }
        check(!bad, "a loop an older beta stored: the same, and stored anew");
    }

    /* ---- the power cut: at each step of a save, a third, half and all but the end of it done; blank, random, old data */
    for (bad = 0, k = 0, i = 0; i < 3000u; i++) {
        uint32_t big = rn(3) ? rn(120) : rn(rn(4) ? 513u : LP_MAX + 1u), part = (uint32_t[]){0, 1, 90, 128, 255, 256}[rn(6)];
        int cut;
        if (i % 200u == 0u) {
            area((int)(i / 200u % 3u)); off_on();
            random_loop(rn(200), 4); loop_save();
        }
        grab(&a);
        if (rn(8)) random_loop(big, 1u + rn(16)); else lp_drop();
        grab(&b);
        cut = 1 + (int)rn(rn(2) ? 15u : 60u);
        fl_cut_at = cut, fl_cut_bytes = part;
        loop_save();
        k += fl_dead;
        if (!fl_dead) a = b;                            /* (no cut: it is stored) */
        off_on();
        if (!same(&a) && !same(&b)) bad++;                /* (b: all of it was written when the power went) */
    }
    printf("loop: %u of 3000 saves cut\n", k);
    check(!bad && k > 500u, "the power cut in any erase or program: the loop before, or the new one whole");
    for (bad = 0, i = 0; i < FM_LOOP_N * 3u; i++) {     /* .. the erase itself, each sector */
        do { random_loop(500, 2); grab(&a); loop_save(); } while (0);
        random_loop(500, 2);
        fl_cut_at = 1, fl_cut_bytes = rn(257);
        loop_save(); bad |= !fl_dead; off_on(); bad |= !same(&a);
    }
    check(!bad, ".. in the erase of each sector: the loop before");

    /* ---- a program that fails without a cut: the next save goes elsewhere */
    random_loop(100, 2); loop_save(); s = (uint32_t)ls_good;
    random_loop(100, 2); grab(&a); fl_fail_at = 2;
    check(loop_save() != 0 && ls_good == (int8_t)s, "a write that fails is reported, the good one kept");
    check(!loop_save() && ls_good != (int8_t)s, ".. and the next goes to another sector");
    off_on(); check(same(&a), ".. and comes back");

    /* ---- an area full of something else */
    for (bad = 0, k = 1; k <= 2u; k++) {
        area((int)k); off_on(); bad |= !lp_empty();
        for (i = 0; i < 60u; i++) { random_loop(rn(300), 3); grab(&a); bad |= loop_save() != 0; off_on(); bad |= !same(&a); }
    }
    check(!bad, "random data and an older firmware's records there: no loop from them, then used as blank");

    /* ---- wear */
    {
        uint32_t er[FM_LOOP_N] = {0}, lo = ~0u, hi = 0, tot = 0;
        area(0); off_on();
        for (i = 0; i < 7000u; i++) {
            uint32_t e = fl_erases;
            random_loop(60, 2); loop_save();
            if (fl_erases != e) er[(uint32_t)ls_at]++;
        }
        for (s = 0; s < FM_LOOP_N; s++) { tot += er[s]; if (er[s] < lo) lo = er[s]; if (er[s] > hi) hi = er[s]; }
        printf("loop: 7000 saves of 60 notes: %u erases, %u to %u a sector\n", tot, lo, hi);
        check(hi - lo <= 1u && tot <= 7000u / 8u + 1u, "wear: 60 notes, 8 saves an erase, every sector the same");
    }

    /* ---- damaged */
    for (bad = 0, i = 0; i < 400u; i++) {
        uint32_t at = 0, best = 0, p; ls_hdr_t h;
        random_loop(5u + rn(i % 4u ? 150 : 1900), 3); loop_save(); grab(&a);
        random_loop(5u + rn(i % 3u ? 150 : 1900), 3); loop_save();
        for (s = 0; s < FM_LOOP_N; s++) for (p = 0; p < 16u; p++)
            if (!ls_head(FM_LOOP_SEC(s) + p * 256u, &h) && h.seq > best) best = h.seq, at = s * 16u + p;
        memcpy(&h, nor + ls_addr(at), sizeof h);
        p = rn(sizeof h + ls_body_n(&h)); nor[ls_addr(at + p / 256u) + p % 256u] ^= (uint8_t)(1u << rn(8));
        off_on(); bad |= !same(&a);
        random_loop(20, 2); grab(&a); loop_save(); off_on(); bad |= !same(&a);
    }
    check(!bad, "one bit wrong anywhere in the newest: the one before; the next save is the newest again");
    {   /* a record whose checksums are right and whose values are not */
        ls_hdr_t h; uint32_t t, base = FM_LOOP_SEC(0);
        for (bad = 0, t = 0; t < 20000u; t++) {
            uint32_t n = rn(6), j;
            area(0); memset(&h, 0, sizeof h);
            h.magic = t & 1u ? LS_MAGIC : LS_MAGIC1, h.seq = t + 1u, h.n = (uint16_t)(rn(9) ? n : rn(65536)), h.len = (uint16_t)(!rn(5) ? rn(65536) : t & 1u ? rn(170) : rn(18) * LP_BAR);
            h.layers = (uint8_t)rn(rn(3) ? 18 : 256), h.level = (uint8_t)rn(256), h.quant = (uint8_t)rn(8), h.bpm = (uint16_t)rn(300), h.more = (uint16_t)rn(8);
            for (j = 0; j < 100u; j++) nor[base + 32u + j] = (uint8_t)rn(j < 16u && rn(9) ? 128 : 256);
            h.crc = h.n == n ? st_crc32(nor + base + 32u, ls_body_n(&h)) : 0u, h.hcrc = st_crc32(&h, sizeof h - 4u);
            memcpy(nor + base, &h, sizeof h);
            off_on();
            bad |= lp_n > LP_LAYERS || lp_cnt > LP_MAX || (lp_n && (!lp_len || lp_len % LP_BAR || lp_len > LP_MAXBARS * LP_BAR)) ||
                   lp_level < 0 || lp_level > 127 || lp_quant < 0 || lp_quant > 5 || song.g[G_BPM] < 40 || song.g[G_BPM] > 240;
            for (j = 0; j < lp_cnt; j++) bad |= lp_ev[j].t >= lp_len || !lp_ev[j].d || lp_dur(&lp_ev[j]) > lp_len || lp_ev[j].lay >= lp_n || lp_ev[j].vel > 127 || !lp_ev[j].vel;
        }
        check(!bad, "impossible values under right checksums: refused");
    }

    /* ---- nothing else is touched */
    check(!fl_bad, "no erase or program outside the store");
    memcpy(was, nor, sizeof was);
    for (i = 0; i < 300u; i++) { random_loop(rn(i % 2u ? 513u : LP_MAX + 1u), 5); loop_save(); }
    for (bad = 0, i = 0; i < sizeof nor; i++) bad |= nor[i] != was[i] && !in_sector(i);
    for (i = FMV_UNIT; i < FMV_UNIT_END; i++) bad |= nor[i] != (uint8_t)(i * 31u);
    check(!bad, "only the loop's sectors change: M-VAVE's unit data, projects, wavetables stay");
    random_loop(30, 2); grab(&a); loop_save();
    { static project_t p; uint32_t q, r = 0; proj_capture(&p); for (q = 0; q < 4u; q++) r |= project_restore(q, &p, sizeof p) | (proj_st_save(OBJ_PROJECT0 + q, &p) == 0); check(!r, "an old backup's projects: taken, not written"); }
    off_on(); check(same(&a), ".. and the loop is untouched");

    /* ---- in a backup (editor.c, object 15) */
    {
        static uint8_t img[LS_MAX]; uint32_t n, k, m; ls_hdr_t h;
        for (bad = 0, i = 0; i < 200u; i++) {
            random_loop(rn(LP_MAX + 1u), 1u + rn(16)); grab(&a);
            n = loop_backup(&h); ls_fill(&h, 0, img, n);
            random_loop(rn(513), 1u + rn(16));
            bad |= loop_restore(img, n) != 0 || !same(&a);
        }
        check(!bad, "backup and restore: the loop is the same, 200 of them");
        loop_save(); off_on(); check(same(&a), ".. and it is kept");
        for (bad = 0, i = 0; i < 2000u; i++) {
            k = rn(n * 8u); img[k >> 3] ^= (uint8_t)(1u << (k & 7u));
            bad |= loop_restore(img, n) != 2u; img[k >> 3] ^= (uint8_t)(1u << (k & 7u));
        }
        for (m = 1; m < n; m += 7u + n / 400u) bad |= loop_restore(img, m) != 2u;
        check(!bad && same(&a), "a damaged one is refused, the loop stays");
        /* one too long for the staging RAM: by way of the flash, in the editor's parts; cut off, damaged; the loop there stays */
        for (bad = 0, i = 0; i < 60u; i++) {
            static loop_t old; uint32_t c;
            random_loop(1100u + rn(821), 4); grab(&b); n = loop_backup(&h); ls_fill(&h, 0, img, n); c = st_crc32(img, n);
            random_loop(rn(LP_MAX + 1u), 3); grab(&old); bad |= loop_save() != 0;
            bad |= loop_put_begin(n) != 0;
            for (m = 0; m < (i % 3u == 1u ? n / 2u : n); m += k) { k = n - m < 256u ? n - m : i & 1u ? 1u + rn(256) : 256u; k = k < n - m ? k : n - m; bad |= loop_put(m, img + m, k) != 0; }
            if (i % 3u == 1u) { off_on(); bad |= !same(&old); continue; }
            if (i % 3u == 2u) { bad |= loop_put_end(n, c ^ 1u) != 2u || !same(&old); nor[ls_addr(ls_put_at + 9u) + 5u] ^= 4u; bad |= loop_put_end(n, c) != 2u || !same(&old); off_on(); bad |= !same(&old); continue; }
            bad |= loop_put_end(n, c) != 0 || !same(&b) || loop_save() != 0; off_on(); bad |= !same(&b);
        }
        check(!bad, "a long loop's backup, in parts: whole or not at all, and kept");
        random_loop(300, 3); grab(&a); n = loop_backup(&h); ls_fill(&h, 0, img, n);
        song.playing = 1; check(loop_restore(img, n) == 3u && same(&a), "not while it plays"); song.playing = 0;
        check(!loop_restore(img, 0) && lp_empty(), "a backup without a loop: no loop");
    }
    random_loop(30, 2); grab(&a); persist_flush_now(); off_on();
    check(same(&a), "an update or UPDATE MODE keeps the loop first");
    factory_reset(); off_on();
    check(lp_empty() && same(&none), "FACTORY RESET: no loop");
    /* ---- a song's hold on the effects (LS_KEEP): over a power-off and a backup, gone with the song */
    {
        static uint8_t raw[LS_MAX];
        ls_hdr_t h;
        random_loop(0, 1); lp_mute = 0, lp_pit[0] = 0; lp_ev[0] = (lp_ev_t){.t = 0, .d = 200, .note = 60, .vel = 127, .lay = 0}, lp_cnt = 1, lp_link();
        song.g[G_FXKEEP] = 1; loop_save(); song.g[G_FXKEEP] = 0; loop_resume();
        check(lp_n && song.g[G_FXKEEP] == 1, "a song: it holds the effects, after power-on too");
        k = loop_backup(&h); ls_fill(&h, 0, raw, k);
        lp_clear();
        check(!lp_n && lp_redo() && lp_n && fx_kept(), "cleared and undone: it still does");
        lp_clear(); apply_preset_to(&trk[0], 0);
        check(!song.g[G_FXKEEP], "cleared: the next sound brings its own effects");
        check(!loop_restore(raw, k) && song.g[G_FXKEEP] == 1, "restored from a backup: held again");
        h.more = 0, h.hcrc = st_crc32(&h, sizeof h - 4u), memcpy(raw, &h, sizeof h);
        check(!loop_restore(raw, k) && !song.g[G_FXKEEP], "a loop of one's own in its place: not held");
        song.g[G_FXKEEP] = 1; lp_clear(); lp_layer();
        check(lp_n == 1u && !song.g[G_FXKEEP], "a new take after a song: not held");
    }

    printf("loop store: %d failed\n", fails);
    return fails != 0;
}
