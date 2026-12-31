/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* Tugboat's synth interface (TUGBOAT_SYNTH 1), on the harness of tests/ui_pages_test.c (the real UI on a
 * framebuffer, the audio running between frames):
 *   power-on: the instrument plays TUGBOAT; HOME is the synth screen (no tracks; 0.3: no visualiser)
 *   ALGORITHM picks the synth, PRESETS one of its sounds, on every page; on the FX pages ALGORITHM picks the effect
 *   one instrument: an old project / the editor selecting another track comes back to track 1; tracks 2..4 and the
 *   drums are silent even with patterns and notes; MIDI plays the instrument on every channel (omni, 10 too)
 *   FX and SAVE held, the keys still play; tapped (or held long), their pages; SAVE opens the SAVE pages (no song);
 *   every button held: its menu on the keys; SEQ: the loop (tests/looper_test.c)
 *   the pages: no SLICER, no DRUMS, no SONG page; MASTER without DUCK and ROLL; VOICE 2 without MUTE
 *   the REC screen: the loop
 *   screens to DIR/tugboat-*.ppm for review. */
#define UI_PAGES_HARNESS_ONLY
#define BT_UI_TEST                                      /* menu BLUETOOTH's page with a radio (bt.c's own test: bt_test.c) */
#include <stdint.h>
static struct { uint8_t radio, ready, start, known; uint32_t pair_s; } fake_bt;
static void bt_set(int on);
static void bt_pair(int on) { fake_bt.pair_s = on ? 60u : 0u; }
static uint32_t bt_pair_s(void) { return fake_bt.pair_s; }
static uint32_t bt_state(void);
static void bt_name(char d[16]) { __builtin_strcpy(d, "TUGBOAT 1A2B"); }
static int bt_known(void) { return fake_bt.known; }
static void bt_forget(void) { fake_bt.known = 0; fake_bt.ready = 0; }
#include "ui_pages_test.c"
static void bt_set(int on) { bt_cfg.on = (uint8_t)(on != 0); fake_bt.pair_s = 0; }
static uint32_t bt_state(void)
{
    return !bt_cfg.on ? BT_OFF : !fake_bt.radio ? (fake_bt.start ? BT_START : BT_WAIT) : fake_bt.ready ? BT_READY : fake_bt.pair_s ? BT_PAIR : BT_VISIBLE;
}

static uint32_t voices_part(uint32_t p)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[p].v[i].active && trk[p].v[i].stage != 4u;
    return n;
}
static const char *sound_name(void)
{
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    return e->presets[TSEL->preset % e->npresets].name;
}
static int page_named(const char *t)
{
    uint32_t i;
    for (i = 0; i < NPAGES; i++)
        if (!strcmp(PAGES[i].title, t) && PAGES[i].fam != FAM_TRK)
            return 1;
    return 0;
}
static void to_page(uint32_t fam, const char *t)              /* (from HOME) the family's button until that page */
{
    uint32_t n = 0;
    go_home(); frame();
    do { open_family(fam); frame(); } while (strcmp(cur_page()->title, t) && ++n < 40u);
}
static void midi_in(uint32_t st, uint32_t d1, uint32_t d2)    /* a USB-MIDI packet, as usb.c queues it */
{
    midi_in_q[mi_w % MQ] = (st >> 4) | st << 8 | d1 << 16 | d2 << 24;
    mi_w++;
}

/* the settings' page with line mi, and which knob it is */
static void set_page(uint32_t mi) { km_open_id(FAM_GLO, SC_SET, mi); ui.force = 1; frames(3); }
static uint32_t set_knob(uint32_t mi) { uint32_t k; for (k = 0; k < 4u; k++) if (cur_page()->id[k] == mi) return EN_K1 + k; return EN_K1; }
#ifndef TUGBOAT_UI_MAIN                               /* (tests/flicker_test.c runs it first) */
#define TUGBOAT_UI_MAIN main
#endif
int TUGBOAT_UI_MAIN(int argc, char **argv)
{
    uint32_t i;
    int ok = 1;
    outdir = argc > 1 ? argv[1] : "build/host";
    check(TUGBOAT_SYNTH == 1, "built as the synth (TUGBOAT_SYNTH 1)");
    bank_resolve();
    panel = PANEL_DEFAULT;
    layers_init();
    settings.palette = 4;
    palette_set(4);
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    song.g[G_BPM] = 120;
    sloop_splash(); ppm("tugboat-splash");
    go_home(); ui.force = 1; frames(3);
    check(ui.home && song.sel == 0 && trk[0].eng_req == ENGI_HYBRID && !strcmp(sound_name(), "VINTAGE POLY"),
          "power-on: HOME, the instrument plays VINTAGE POLY");
    key(7); frames(2);                                    /* (a note, for the scope) */
    fm1_in.notes |= 1u << 7; frames(6); ui.force = 1; frame(); ppm("tugboat-home"); fm1_in.notes &= ~(1u << 7); frames(30);
    {   /* the scope: a rising zero in the middle of the 240 samples drawn, whatever the pitch and phase */
        static int16_t w[SCOPE_N];
        uint32_t per, ph, k, bad = 0, t;
        for (per = 4; per <= 270u; per += 7)
            for (ph = 0; ph < per; ph += 3) {
                for (k = 0; k < SCOPE_N; k++)
                    w[k] = (int16_t)((k + ph) % per * 2u < per ? 900 : -900);
                t = scope_trig(w);
                bad += t + 240u > SCOPE_N || !(w[t + 119u] < 0 && w[t + 120u] >= 0);
            }
        memset(w, 0, sizeof w);
        check(!bad && scope_trig(w) + 240u <= SCOPE_N, "the scope: the wave crosses zero, rising, in the middle of the screen");
    }
    ui.menu = 2; ui.force = 1; frame(); ppm("tugboat-about"); ui.menu = 0; ui.force = 1; frame();
    set_page(MI_BT);
    check(!bt_cfg.on, "menu BLUETOOTH: OFF by default");
    encs[panel.enc[set_knob(MI_BT)]] = 1; frame(); ui.force = 1; frame(); ppm("tugboat-bluetooth");
    check(bt_cfg.on == 1 && set_knob(MI_BT) == EN_K1, "menu BLUETOOTH: GLO > BT+MPE, KNOB 1: ON");
    fake_bt.start = 1; ui.force = 1; frame(); ppm("tugboat-bluetooth-start"); fake_bt.start = 0; ui.force = 1; frame();
    encs[panel.enc[set_knob(MI_BT)]] = 1; frame();
    check(bt_cfg.on == 1, "menu BLUETOOTH: not running, right: tried again, still ON");
    encs[panel.enc[set_knob(MI_BT)]] = -1; frame();
    check(!bt_cfg.on, "menu BLUETOOTH: OFF again");
    {   /* .. with a radio: ON, PAIR (a minute), CONNECTED */
        uint32_t k3 = panel.enc[set_knob(MI_BT)], k;
        fake_bt.radio = 1; ui.force = 1; frame();
        check(bt_state() == BT_OFF, "menu BLUETOOTH, the radio on: starts OFF");
        encs[k3] = 1; frame(); ui.force = 1; frame(); ppm("tugboat-bluetooth-on");
        check(bt_state() == BT_VISIBLE && !strcmp(mi_value(MI_BT, &(uint16_t){0}), "ON"), "menu BLUETOOTH: right: ON, for the devices it knows");
        encs[k3] = 1; frame(); fake_bt.pair_s = 42; frame(); ui.force = 1; frame(); ppm("tugboat-bluetooth-pair");
        check(bt_state() == BT_PAIR && !strcmp(mi_value(MI_BT, &(uint16_t){0}), "PAIR"), "menu BLUETOOTH: right again: PAIR");
        encs[k3] = 1; frame();
        check(fake_bt.pair_s == 42, "menu BLUETOOTH: further right: nothing (the minute is not renewed)");
        encs[k3] = -1; frame();
        check(bt_state() == BT_VISIBLE, "menu BLUETOOTH: left: PAIR ends, still ON");
        fake_bt.ready = 1; ui.force = 1; frame(); ppm("tugboat-bluetooth-connected");
        encs[k3] = 1; frame();
        check(bt_state() == BT_READY && !fake_bt.pair_s, "menu BLUETOOTH: somebody connected: no PAIR");
        fake_bt.ready = 0; frame();
        fake_bt.known = 1; ui.arm = 0; encs[panel.enc[set_knob(MI_FORGET)]] = 1; frame(); ui.force = 1; frame(); ppm("tugboat-bluetooth-forget");
        check(fake_bt.known, "menu BT DEVICES: one turn asks");
        frames(40); encs[panel.enc[set_knob(MI_FORGET)]] = 1; frame();
        check(!fake_bt.known, "menu BT DEVICES: another forgets them");
        encs[k3] = -1; frame(); k = bt_state() == BT_OFF;
        check(k, "menu BLUETOOTH: left: OFF");
        fake_bt.radio = 0;
    }
    ui.menu = 0; go_home(); ui.force = 1; frame();

    /* PRESETS and ALGORITHM */
    {
        uint32_t total, p0, p1, at, pos, n, e0 = TSEL->eng_req, e1, pr;
        n = own_sounds(~0u, &at, &pos);
        encs[panel.enc[EN_PRESET]] = 1; frames(2);
        own_sounds(~0u, &at, &p1);
        check(n > 1u && p1 == (pos + 1u) % n && TSEL->eng_req == e0 && ui.brw_t && !ui.brw_eng, "PRESETS on HOME: this synth's next sound");
        for (i = 0; i < n - 1u; i++) { encs[panel.enc[EN_PRESET]] = 1; frames(1); }
        own_sounds(~0u, &at, &p1);
        check(p1 == pos && TSEL->eng_req == e0, "PRESETS goes round this synth's sounds");
        encs[panel.enc[EN_PRESET]] = 1; frames(2); pr = TSEL->preset;
        ppm("tugboat-list-sounds");
        encs[panel.enc[EN_ALGO]] = 1; frames(2); e1 = TSEL->eng_req;
        ui.force = 1; frame(); ppm("tugboat-list-synths");
        check(e1 != e0 && ui.brw_t && ui.brw_eng, "ALGORITHM +1: the next synth, its list on the screen");
        encs[panel.enc[EN_ALGO]] = -1; frames(2);
        check(TSEL->eng_req == e0 && TSEL->preset == pr, "ALGORITHM -1: back, with the sound that synth had");
        {   uint8_t l[NENGINES]; uint32_t c = find_groups(FB_SYNTH, l, &at);
            for (i = 0; i < c; i++) { encs[panel.enc[EN_ALGO]] = 1; frames(1); }
            check(c > 2u && TSEL->eng_req == e0 && TSEL->preset == pr, "ALGORITHM goes round the synths, back to the first one and its sound");
        }
        {   /* three knobs, three levels: SELECT how the sounds are grouped, ALGORITHM the group, PRESETS the sound; HOME closes the list */
            uint8_t l[NENGINES]; uint32_t c, g, j, ng, eng = 0, sn[16]; char nm[40]; uint16_t f0[2];
            memcpy(f0, fav, sizeof f0); fav[0] = fav[1] = FAV_NONE; fav_at = -1;
            p0 = preset_pos(&total);
            encs[panel.enc[EN_ALGO]] = 1; frames(1); encs[panel.enc[EN_ALGO]] = -1; frames(1);
            encs[panel.enc[EN_SELECT]] = 1; frames(2);
            check(find_by == FB_KIND && ui.brw_t && ui.home && preset_pos(&total) == p0, "SELECT: by KIND, and the sound stays");
            encs[panel.enc[EN_SELECT]] = 1; frames(2);
            check(find_by == FB_MINE && find_group() == FK_USER && preset_pos(&total) == p0, "MINE, with no favourites: one's own sounds");   /* (two, of a stub) */
            encs[panel.enc[EN_SELECT]] = -1; frames(2);
            ng = find_groups(FB_KIND, l, &at); g = at; ok = ng > 7u;
            for (i = 0; i < ng; i++) {
                c = find_sounds(~0u, &at, &pos); p1 = pos;
                ok &= find_group() == l[(g + i) % ng] && c && pos < c;
                snprintf(nm, sizeof nm, "tugboat-find-%s", BANK_KIND[l[(g + i) % ng]]); 
                for (j = 0; j < c; j++) { encs[panel.enc[EN_PRESET]] = 1; frames(1); ok &= kind_at(preset_pos(&total)) == l[(g + i) % ng]; eng += TSEL->eng_req != e0; }
                find_sounds(~0u, &at, &pos); ok &= pos == p1;
                encs[panel.enc[EN_PRESET]] = 2; frames(1); sn[i] = preset_pos(&total);
                ui.force = 1; frame(); ppm(nm);
                if (l[(g + i) % ng] == BK_BASS) { uint32_t t = ui.brw_t; find_close(); ui.msg_t = 0; frame(); ppm("tugboat-home-kind"); ui.brw_t = (uint8_t)t; ui.force = 1; frame(); }
                encs[panel.enc[EN_ALGO]] = 1; frames(2);
                if (l[(g + i) % ng] == BK_BASS) { ui.force = 1; frame(); ppm("tugboat-find-kinds"); }
            }
            check(ok && eng > 20u, "by KIND: ALGORITHM goes round the kinds, PRESETS round a kind's sounds, of any synth");
            for (i = 0, ok = 1; i < ng; i++) { ok &= preset_pos(&total) == sn[i]; encs[panel.enc[EN_ALGO]] = 1; frames(1); }
            check(ok, "a kind comes back with the sound it had last");
            fav[0] = 5, fav[1] = 40; p0 = preset_pos(&total);
            encs[panel.enc[EN_SELECT]] = 1; frames(2);
            check(find_by == FB_MINE && find_tabs() == 3u && preset_pos(&total) == p0 && find_group() == FK_FAV, "MINE: the favourites; the sound stays");
            encs[panel.enc[EN_ALGO]] = 1; frames(2); ok = fav_at == 0;
            encs[panel.enc[EN_PRESET]] = 1; frames(2); ok &= fav_at == 1; ui.force = 1; frame(); ppm("tugboat-find-MINE");
            encs[panel.enc[EN_PRESET]] = 1; frames(2);
            check(ok && fav_at == 0, "ALGORITHM goes into them, PRESETS round them");
            fav[0] = fav[1] = FAV_NONE; frames(2);
            check(find_by == FB_MINE && find_group() == FK_USER, "the last favourite removed: one's own sounds");
            encs[panel.enc[EN_SELECT]] = -1; frames(1);
            p1 = preset_pos(&total);
            press(B_HOME); frames(2); ok = !ui.brw_t && find_by == FB_KIND; release(B_HOME); frames(3);
            check(ok && ui.home && !vis_on && preset_pos(&total) == p1 && find_by == FB_KIND, "HOME closes the list: the sound and the grouping stay");
            encs[panel.enc[EN_PRESET]] = 1; frames(1); encs[panel.enc[EN_K1]] = 1; frames(1);
            check(!ui.brw_t, "a knob turned closes it too");
            open_family(FAM_ENV); frames(2);
            encs[panel.enc[EN_ALGO]] = 1; frames(1); encs[panel.enc[EN_SELECT]] = -1; frames(1);
            ok = ui.brw_t && find_by == FB_SYNTH && cur_page()->fam == FAM_ENV;
            press(B_HOME); frames(2); release(B_HOME); frames(3);
            check(ok && !ui.home && cur_page()->fam == FAM_ENV, "on ENV: SELECT turns the grouping, HOME closes the list and ENV is there again");
            find_by = FB_KIND;
            for (i = 0; i < NPAGES && !(PAGES[i].graph == GR_ENGS); i++) ;
            ui.home = 0; ui.page = (uint8_t)i; ui.force = 1; frames(2); e1 = TSEL->eng_req; encs[panel.enc[EN_ALGO]] = 1; frames(2);
            check(TSEL->eng_req != e1 && !ui.brw_t && find_by == FB_KIND, "EDIT > SYNTH: ALGORITHM is the synth, however the list is grouped");
            find_by = FB_SYNTH; memcpy(fav, f0, sizeof f0);
            go_home(); frames(2);
            for (i = 0; i < NENGINES && TSEL->eng_req != e0; i++) { encs[panel.enc[EN_ALGO]] = 1; frames(1); }
            apply_preset(pr); frames(200);
        }
        {   /* the FM-1's keys feel no pressure: LFO on held keys is its menu, and tapped its page, as with no keys down */
            fm1_in.notes = 1u << 5; events_block(CTL); frames(2); press(B_LFO); events_block(CTL); fm1_ms += 100; frames(2);
            ok = layer_now() == LY_LFO; release(B_LFO); events_block(CTL); frames(3);
            check(ok && !part_ctl[0].at && cur_page()->fam == FAM_LFO && !ui.home, "LFO on held keys: its menu and its page, no pressure");
            fm1_in.notes = 0; go_home();
            press(B_FX); release(B_FX); frames(3);          /* (down and up before the screen was done) */
            ok = cur_page()->fam == FAM_FX && !ui.home;
            press(B_HOME); release(B_HOME); frames(3);
            check(ok && ui.home, "a tap shorter than a frame counts: FX, then HOME");
            go_home(); frames(2);
        }
        open_family(FAM_ENV); frames(60);
        encs[panel.enc[EN_ALGO]] = 1; frames(2);
        check(TSEL->eng_req != e0 && !ui.home, "on the ENV page too");
        encs[panel.enc[EN_ALGO]] = -1; frames(60);
        p0 = preset_pos(&total);
        {   /* 26.1: but FX has its own: which effect, which filter; PRESETS the next sound from any page, OCT- its undo */
            int16_t v = TSEL->p[P_FMODEL], d = FT_DELAY;
            uint32_t pg;
            to_page(FAM_FX, "FILTER");
            encs[panel.enc[EN_ALGO]] = 1; frames(2);
            ok = TSEL->p[P_FMODEL] == v + 1 && preset_pos(&total) == p0;
            fx_set_type(2, FT_DELAY);
            to_page(FAM_FX, "FX 3");
            encs[panel.enc[EN_ALGO]] = 1; frames(2);
            ok &= song.g[G_FX3T] == d + 1;
            fxs_put(0); TSEL->p[P_FMODEL] = v;
            check(ok, "ALGORITHM: FX > FILTER its model, FX 3 its effect; the sound stays");
            frames(60);
            to_page(FAM_ENV, "ENV"); pg = ui.page;
            n = own_sounds(~0u, &at, &pos);
            encs[panel.enc[EN_PRESET]] = 1; frames(3);
            own_sounds(~0u, &at, &p1);
            ok = p1 == (pos + 1u) % n && TSEL->eng_req == e0 && ui.page == pg && !ui.home;
            ui.force = 1; frame(); ppm("tugboat-list-env");
            press(B_ENV); press(B_OCTDN); release(B_OCTDN); release(B_ENV); frames(3);
            ok &= preset_pos(&total) == p0 && ui.page == pg;
            check(ok, "PRESETS on the ENV page: its next sound, the page stays; ENV + OCT-: the sound before back");
        }
        go_home(); frames(2);
    }
    {   /* the preset list: every name found; every preset of Tugboat's own engines (WAVE .. MACRO) there once */
        uint32_t e, k, n, hits, ok = 1;
        for (n = 0; n < NBANK; n++)
            if (bank_pi[n] == 0xFF) {
                printf("tugboat: BANK %s: no such preset in engine %u\n", BANK[n].name, BANK[n].e);
                ok = 0;
            }
        for (e = 0; e < NENGINES; e++)
            for (k = 0; k < ENGINES[e]->npresets; k++) {
                for (hits = 0, n = 0; n < NBANK; n++)
                    hits += BANK[n].e == e && bank_pi[n] == k;
                if (hits != 1) {
                    printf("tugboat: preset %s (engine %u) is %u times in BANK\n", ENGINES[e]->presets[k].name, e, hits);
                    ok = 0;
                }
            }
        check(ok, "the preset list: every name found, every factory preset of every engine once");
    }
    /* back to TUGBOAT for the rest */
    set_engine_of(TSEL, ENGI_HYBRID); apply_preset_to(TSEL, 0); frames(3);

    /* one instrument */
    track_select(2); frames(1);
    check(song.sel == 0, "track_select (an editor, a stray call): still track 1");
    song.sel = 3; frames(1);
    check(song.sel == 0, "an old project's selected track 4: back to track 1 at the next frame");
    {
        uint32_t j;
        uint8_t n[1] = {60};
        for (j = 0; j < 16u; j += 4u) {                  /* patterns on tracks 2 and 4 (an old SLOOP project) */
            put_step(&trk[1], j, 1, n, ST_NOTE, 0);
            trk[3].dstep[j].on[0] = 1;
        }
        trk[1].p[P_SLEN] = trk[3].p[P_SLEN] = 16;
        transport_req = 1; frames(40);
        check(voices_part(1) == 0 && voices_part(2) == 0, "playing: tracks 2 and 3 sound nothing (their patterns stopped)");
        {
            uint32_t d, busy = 0;
            for (d = 0; d < NDRUM; d++)
                busy += drums.v[d].active;
            check(busy == 0, "playing: the drum machine sounds nothing");
        }
        transport_req = 2; frames(30);
    }
    {   /* MIDI: every channel plays the instrument; 10 too */
        uint32_t ch;
        for (ch = 0; ch < 16u; ch++) {
            midi_in(0x90u | ch, 60u + ch, 100); frames(1);
        }
        check(voices_part(0) >= 8u || voices_part(0) == NVOICE, "MIDI notes on channels 1..16: the instrument plays them");
        check(voices_part(1) == 0 && voices_part(2) == 0, "...and nothing else does");
        for (ch = 0; ch < 16u; ch++)
            midi_in(0x80u | ch, 60u + ch, 0);
        frames(200);
        for (i = 0, ch = 0; i < NVOICE; i++)
            ch += trk[0].v[i].gate;
        check(ch == 0, "the note-offs on every channel let them all go");
    }

    /* 1.0 (asked by users): every factory sound loads dry: no delay, no reverb (the FX page and SPACE add them) */
    {
        uint32_t e, p, wet = 0, n = 0;
        for (e = 0; e < NENGINES; e++)
            for (p = 0; p < ENGINES[e]->npresets; p++, n++) {
                set_engine_of(TSEL, e); apply_preset_to(TSEL, p);
                wet += fx_find(2u) >= 0 || fx_find(3u) >= 0;
            }
        set_engine_of(TSEL, ENGI_HYBRID); apply_preset_to(TSEL, 0); frames(3);
        check(n > 200u && !wet, "every factory sound loads with DLY 0 and REV 0 (dry by default)");
    }
    /* 1.0 (a comment): the PRESETS page's KNOB 2 filters the list by engine; KNOB 1 and PRESETS stay inside it */
    {
        uint32_t total, k, e, ok = 1, pos, c, n, seen = 0, prev = 0xFFFFu;
        go_home(); frames(2);
        open_family(FAM_SAVE); frames(2);
        check(cur_page()->graph == GR_BROWSE && br_eng == BR_ALL, "SAVE: the PRESETS page, the filter on ALL");
        encs[panel.enc[EN_K2]] = 1; frames(2);
        e = br_eng;
        ok = e < NENGINES && TSEL->eng_req == e && user_of(TSEL) >= UP_SLOTS;
        c = br_count(&pos);
        for (n = 0; n < c + 2u; n++) {                /* KNOB 1 round the engine's sounds (and once more) */
            uint32_t p = preset_pos(&total);
            ok &= TSEL->eng_req == e;
            seen += p != prev;
            prev = p;
            encs[panel.enc[EN_K1]] = 1; frames(1);
        }
        encs[panel.enc[EN_PRESET]] = -1; frames(1);
        ok &= TSEL->eng_req == e;
        ui.force = 1; frame(); ppm("tugboat-presets-filter");
        check(ok && c >= 2u && seen >= c, "PRESETS page: KNOB 2 filters by engine (the first one with sounds); KNOB 1 and PRESETS go through its sounds only");
        for (k = 0; k < NENGINES + 2u && br_eng != BR_ALL; k++) {
            encs[panel.enc[EN_K2]] = 1; frames(1);
        }
        check(br_eng == BR_ALL, "KNOB 2 round the engines (and USER when there are user presets) back to ALL");
        encs[panel.enc[EN_K2]] = -1; frames(1);
        ok = br_eng == NENGINES || (br_eng < NENGINES && TSEL->eng_req == br_eng);   /* (the harness's user presets: names only) */
        check(ok, "KNOB 2 left from ALL: the last filter (USER, or the last engine and its first sound)");
        while (br_eng != BR_ALL) { encs[panel.enc[EN_K2]] = 1; frames(1); }
        go_home(); frames(2);
        set_engine_of(TSEL, ENGI_HYBRID); apply_preset_to(TSEL, 0); frames(3);
    }
    /* 1.0 (a comment from a KeyStep Pro user): GLO > MIDI, IN CH (OMNI or one channel) and OUT CH */
    {
        uint32_t pg, ch, i2, n1, n3, ok;
        for (pg = 0; pg < NPAGES && strcmp(PAGES[pg].title, "MIDI"); pg++)
            ;
        check(pg < NPAGES && PAGES[pg].fam == FAM_GLO && midi_in_ch == 0u, "GLO > MIDI: a page; IN CH OMNI by default");
        go_home(); frames(2);
        while (strcmp(cur_page()->title, "MIDI")) { open_family(FAM_GLO); frame(); }
        encs[panel.enc[EN_K1]] = 1; frame(); encs[panel.enc[EN_K1]] = 1; frame(); encs[panel.enc[EN_K1]] = 1; frame();
        ui.force = 1; frame(); ppm("tugboat-midi");
        ok = midi_in_ch == 3u;
        midi_in(0x90u, 60, 100); frames(2);
        n1 = voices_part(0);
        midi_in(0x80u, 60, 0); midi_in(0xB0u, 7, 0); frames(2);       /* (a CC on channel 1: not ours either) */
        ok &= trk[0].p[P_LEVEL] != 0;
        midi_in(0x92u, 62, 100); frames(2);
        n3 = voices_part(0);
        midi_in(0x82u, 62, 0); frames(60);
        check(ok && n1 == 0u && n3 >= 1u, "GLO > MIDI > IN CH 3: channel 3 plays the instrument, channel 1 (notes, CCs) does not");
        for (i2 = 0, ch = 0; i2 < NVOICE; i2++) ch += trk[0].v[i2].gate;
        check(ch == 0u, "IN CH 3: its note-offs let the notes go");
        usb.config = 1;                               /* (MIDI out goes to a configured USB host) */
        mo_r = mo_w;
        encs[panel.enc[EN_K2]] = 1; frame(); encs[panel.enc[EN_K2]] = 1; frame();
        ok = midi_out_ch == 2u;
        key(9); frames(2);
        for (ch = 16; mo_r != mo_w; mo_r++)
            if (((midi_out_q[mo_r % MQ] >> 8) & 0xF0u) == 0x90u)
                ch = (midi_out_q[mo_r % MQ] >> 8) & 15u;
        usb.config = 0;
        check(ok && ch == 2u, "GLO > MIDI > OUT CH 3: the keys go out on channel 3");
        encs[panel.enc[EN_K1]] = -5; frame(); encs[panel.enc[EN_K2]] = -5; frame();
        frames(4);
        midi_in(0x95u, 64, 100); frames(2);
        check(midi_in_ch == 0u && midi_out_ch == 0u && voices_part(0) >= 1u, "IN CH back to OMNI, OUT CH 1: every channel again");
        midi_in(0x85u, 64, 0); frames(60);
        go_home(); frames(2);
    }
    /* 1.0 ("ultra compatible MIDI"): program change and bank, expression, the channel mode messages, RPN 0, local
     * control, the LFO's CCs, CC OUT, the identity request */
    {
        uint32_t total, b2[FAV_N], nf = fav_list(b2), ok, i2, on, l_full, l_cut, cc_n, cc_v;
        go_home(); frames(2);
        to_page(FAM_GLO, "MIDI");
        ui.force = 1; frame(); ppm("tugboat-midi-1");
        check(cur_page()->id[2] == 52u && cur_page()->id[3] == 53u && midi_bend == 0u && !midi_local_off,
              "GLO > MIDI: BEND (AUTO) and LOCAL (ON) next to the channels");
        midi_in(0xC0u, 5, 0); frames(2);
        ok = base_pos(&total) == 5u;
        midi_in(0xB0u, 0, 1); midi_in(0xC0u, 2, 0); frames(2);
        ok &= total <= 130u || base_pos(&total) == 130u;
        check(ok && total > 130u, "a program change loads that sound of the list; CC 0 picks the bank of 128");
        midi_in(0xB0u, 0, 0); midi_in(0xC0u, 0, 0); frames(2);
        check(base_pos(&total) == 0u && preset_pos(&total) == nf, "program 0 of bank 0: the first factory sound");
        to_page(FAM_GLO, "MIDI");
        open_family(FAM_GLO); frame();
        check(!ui.home && !strcmp(cur_page()->title, "MIDI 2"), "GLO: then the MIDI 2 page");
        ui.force = 1; frame(); ppm("tugboat-midi-2");
        frames(20);
        encs[panel.enc[EN_K1]] = -1; frame();
        midi_in(0xC0u, 7, 0); frames(2);
        check(midi_pc_off && base_pos(&total) == 0u, "MIDI 2 > PROG OFF: program changes ignored");
        encs[panel.enc[EN_K1]] = 1; frame();
        check(!midi_pc_off, "PROG back ON");
        /* expression: the part's volume */
        midi_in(0x90u, 60, 100); frames(6);
        l_full = (uint32_t)trk[0].lvl;
        midi_in(0xB0u, 11, 0); frames(20);
        l_cut = (uint32_t)trk[0].lvl;
        midi_in(0xB0u, 11, 127); frames(20);
        check(l_full > 1000u && l_cut * 1000u < l_full && (uint32_t)trk[0].lvl == l_full,
              "CC 11 expression: 0 silences the sound, 127 brings it back to its level");
        midi_in(0xB0u, 123, 0); frames(4);
        for (i2 = 0, on = 0; i2 < NVOICE; i2++) on += trk[0].v[i2].gate;
        check(on == 0u, "CC 123 all notes off: the note held lets go");
        midi_in(0x90u, 62, 100); frames(2); midi_in(0xB0u, 120, 0); frames(4);
        check(voices_part(0) == 0u, "CC 120 all sound off: nothing left");
        midi_in(0xE0u, 0, 127); midi_in(0xB0u, 1, 90); midi_in(0xB0u, 11, 20); midi_in(0xB0u, 64, 127); frames(2);
        ok = part_ctl[0].bend != 0 && part_ctl[0].sus && part_ctl[0].exoff;
        midi_in(0xB0u, 121, 0); frames(2);
        check(ok && !part_ctl[0].bend && !part_ctl[0].mw && !part_ctl[0].exoff && !part_ctl[0].sus,
              "CC 121 reset all controllers: bend centred, mod wheel 0, expression full, pedal up");
        /* RPN 0: the bend range */
        midi_in(0xB0u, 101, 0); midi_in(0xB0u, 100, 0); midi_in(0xB0u, 6, 12); frames(2);
        ok = midi_bend == 12u;
        midi_in(0xB0u, 99, 1); midi_in(0xB0u, 98, 2); midi_in(0xB0u, 6, 3); frames(2);
        check(ok && midi_bend == 12u, "RPN 0 (CC 101 100 = 0 0, CC 6): the bend range 12; an NRPN's data entry: no change");
        to_page(FAM_GLO, "MIDI");
        frames(20);
        encs[panel.enc[EN_K3]] = -1; frame();
        check(midi_bend == 11u, "GLO > MIDI > BEND: the knob sets the range (11)");
        for (i2 = 0; i2 < 12u; i2++) { encs[panel.enc[EN_K3]] = -1; frame(); }
        check(midi_bend == 0u, "BEND back to AUTO");
        /* local control */
        usb.config = 1;
        mo_r = mo_w;
        midi_in(0xB0u, 122, 0); frames(3);
        fm1_in.notes |= 1u << 9; frames(3);
        i2 = voices_part(0);
        fm1_in.notes &= ~(1u << 9); frames(2);
        for (on = 0; mo_r != mo_w; mo_r++)
            on += ((midi_out_q[mo_r % MQ] >> 8) & 0xF0u) == 0x90u;
        check(midi_local_off && i2 == 0u && on == 1u, "CC 122 local off: a key goes out on MIDI, the sound does not play it");
        midi_in(0x90u, 64, 100); frames(2);
        check(voices_part(0) >= 1u, "local off: the notes coming in (a DAW's echo) play");
        midi_in(0x80u, 64, 0); frames(40);
        encs[panel.enc[EN_K4]] = 1; frame();
        fm1_in.notes |= 1u << 9; frames(3);
        on = voices_part(0);
        fm1_in.notes &= ~(1u << 9); frames(2);
        check(!midi_local_off && on >= 1u, "GLO > MIDI > LOCAL ON: the keys play the sound again");
        frames(60);
        /* the LFO's CCs */
        midi_in(0xB0u, 76, 127); midi_in(0xB0u, 78, 0); frames(2);
        check(trk[0].p[P_LRATE] == 127 && trk[0].p[P_LFADE] == 0, "CC 76 the LFO's rate, 78 its fade (delay)");
        midi_in(0xB0u, 76, 60); frames(2);
        /* CC OUT: a knob on the sound sends its CC */
        to_page(FAM_GLO, "MIDI 2");
        frames(20);
        encs[panel.enc[EN_K2]] = 1; frame();
        ok = midi_cc_out == 1u;
        go_home(); frames(2);
        to_page(FAM_ENV, "ENV");
        frames(20);
        mo_r = mo_w;
        encs[panel.enc[EN_K4]] = 1; frame();
        for (cc_n = 0, cc_v = 0; mo_r != mo_w; mo_r++)
            if (((midi_out_q[mo_r % MQ] >> 8) & 0xF0u) == 0xB0u && ((midi_out_q[mo_r % MQ] >> 16) & 127u) == 72u)
                cc_n++, cc_v = midi_out_q[mo_r % MQ] >> 24;
        check(ok && cc_n == 1u && cc_v == (uint32_t)((trk[0].p[P_REL] * 127 + 63) / 127),
              "MIDI 2 > SEND CC: ENV's RELEASE knob sends CC 72 with its value");
        mo_r = mo_w;
        midi_in(0xB0u, 72, 30); frames(2);
        check(mo_r == mo_w && trk[0].p[P_REL] == 30, "a CC received sets the sound, nothing is sent back");
        to_page(FAM_GLO, "MIDI 2");
        frames(20);
        encs[panel.enc[EN_K2]] = -1; frame();
        mo_r = mo_w;
        go_home(); frames(2);
        to_page(FAM_ENV, "ENV");
        frames(20);
        encs[panel.enc[EN_K4]] = 1; frame();
        check(!midi_cc_out && mo_r == mo_w, "SEND OFF (the default): the knobs send nothing");
        usb.config = 0;
        /* BREATH (an EWI player's comment): CC 2 the volume, and the aftertouch */
        midi_in(0xB0u, 2, 0); frames(2);
        ok = part_ctl[0].exoff == 0u;
        to_page(FAM_GLO, "MIDI 2");
        frames(20);
        encs[panel.enc[EN_K3]] = 1; frame();
        ok &= midi_breath == 1u;
        midi_in(0x90u, 60, 100); frames(6);
        l_full = (uint32_t)trk[0].lvl;
        midi_in(0xB0u, 2, 0); frames(20);
        l_cut = (uint32_t)trk[0].lvl;
        midi_in(0xB0u, 2, 127); frames(20);
        check(ok && l_full > 1000u && l_cut * 1000u < l_full && (uint32_t)trk[0].lvl == l_full && part_ctl[0].at == 0u,
              "MIDI 2 > EWI VOL: CC 2 (breath) is the volume (OFF, the default: CC 2 does nothing)");
        encs[panel.enc[EN_K3]] = 1; frame();
        midi_in(0xB0u, 2, 90); frames(2);
        check(midi_breath == 2u && part_ctl[0].at == 90u && part_ctl[0].exoff == 37u, "EWI V+AT: and the aftertouch");
        ui.force = 1; frame(); ppm("tugboat-midi-breath");
        encs[panel.enc[EN_K3]] = -1; frame(); encs[panel.enc[EN_K3]] = -1; frame();
        midi_in(0xB0u, 121, 0); midi_in(0x80u, 60, 0); frames(40);
        check(!midi_breath && !part_ctl[0].exoff && !part_ctl[0].at, "EWI back OFF");
        /* the identity request (usb.c): F0 7E 7F 06 01 F7 */
        midi_in_event(0x04u | 0xF0u << 8 | 0x7Eu << 16 | 0x7Fu << 24);
        midi_in_event(0x07u | 0x06u << 8 | 0x01u << 16 | 0xF7u << 24);
        check(usb.id_req == 1u, "a MIDI identity request is seen (the main loop answers it)");
        usb.id_req = 0;
        go_home(); frames(2);
    }
    /* 1.0 (comments: a crackle with the reverb on): the room reverb driven at full scale (SIZE 127, DAMP 0: a bright
     * long room, sends and LEVEL up on a loud chord) keeps its loop filters within 16 bits: their 32-bit products
     * overflowed there, and the tail turned into a full-scale noise that went on after the notes */
    {
        static int32_t ci[CTL], di[CTL], ri[CTL], wl[CTL], wr[CTL];
        int16_t keep[3] = {song.g[G_RSIZE], song.g[G_RDAMP], song.g[G_RTYPE]};
        int32_t worst = 0, tail = 0;
        uint32_t b, k;
        song.g[G_RSIZE] = 127, song.g[G_RDAMP] = 0, song.g[G_RTYPE] = RT_ROOM;
        for (b = 0; b < 3000u; b++) {
            for (k = 0; k < CTL; k++) {
                ci[k] = di[k] = 0;
                {
                    static uint32_t seed = 1u;
                    seed = seed * 1664525u + 1013904223u;
                    ri[k] = b < 1500u ? (int32_t)(seed >> 13) - 262144 : 0;   /* a loud bright noise, then silence */
                }
            }
            fx_buses(ci, di, ri, wl, wr, CTL);
            for (k = 0; k < 4u; k++)
                worst = abs(fx.line_lp[k]) > worst ? abs(fx.line_lp[k]) : worst;
            if (b >= 2900u)
                for (k = 0; k < CTL; k++)
                    tail = abs(wl[k]) > tail ? abs(wl[k]) : tail;
        }
        check(worst <= 65536 && tail < 40000, "the room reverb driven at full scale (SIZE 127, DAMP 0): within 16 bits, and its tail fades (it went on as full-scale noise)");
        song.g[G_RSIZE] = keep[0], song.g[G_RDAMP] = keep[1], song.g[G_RTYPE] = keep[2];
        for (k = 0; k < NELEM(rev_line); k++)
            rev_line[k] = 0;
        fx.line_lp[0] = fx.line_lp[1] = fx.line_lp[2] = fx.line_lp[3] = 0;
    }
    /* 1.0 (a comment: ROOM is fine, PLATE / HALL / SHIMMER crackle): the plate's left output read its AA diffuser
     * 1417 samples back on a 1334-sample line (out of it: a click every turn, left only). A sine through each type:
     * the left as smooth as the right, no click (the largest second difference within 12 x its rms) */
    {
        static int32_t ci[CTL], di[CTL], ri[CTL], wl[CTL], wr[CTL];
        int16_t keep = song.g[G_RTYPE];
        uint32_t rt, b, k, ok = 1;
        char what[160];
        for (rt = RT_ROOM; rt <= RT_SHIMMER; rt++) {
            double sl = 0, sr = 0;
            int32_t ml = 0, mr = 0, pl0 = 0, pl1 = 0, pr0 = 0, pr1 = 0;
            uint32_t cnt = 0;
            song.g[G_RTYPE] = (int16_t)rt;
            for (b = 0; b < 2400u; b++) {
                for (k = 0; k < CTL; k++) {
                    ci[k] = di[k] = 0;
                    ri[k] = (int32_t)(20000.0 * sin(2.0 * M_PI * 440.0 * (b * CTL + k) / 44100.0));
                }
                fx_buses(ci, di, ri, wl, wr, CTL);
                for (k = 0; k < CTL; k++) {
                    int32_t a = wl[k] - 2 * pl1 + pl0, c = wr[k] - 2 * pr1 + pr0;
                    pl0 = pl1, pl1 = wl[k], pr0 = pr1, pr1 = wr[k];
                    if (b < 1400u)                    /* (the fade from the last type, the tank filling) */
                        continue;
                    sl += (double)a * a, sr += (double)c * c, cnt++;
                    ml = abs(a) > ml ? abs(a) : ml, mr = abs(c) > mr ? abs(c) : mr;
                }
            }
            sl = sqrt(sl / cnt), sr = sqrt(sr / cnt);
            double far = rt == RT_ROOM ? 3.5 : 2.5;   /* (the room's lines move: 1.9 .. 2.6 x for one sine, by the moment) */
            ok &= ml < 12.0 * sl && mr < 12.0 * sr && sl < far * sr && sr < far * sl;
            if (!(ml < 12.0 * sl && mr < 12.0 * sr && sl < far * sr && sr < far * sl))
                printf("  reverb type %u: left %.1f x (rms %.0f), right %.1f x (rms %.0f)\n", rt, ml / sl, sl, mr / sr, sr);
        }
        snprintf(what, sizeof what, "a sine through ROOM, PLATE, HALL, SHIMMER: no click, the left as smooth as the right");
        check(ok, what);
        song.g[G_RTYPE] = keep;
        for (b = 0; b < 400u; b++) {
            for (k = 0; k < CTL; k++) ci[k] = di[k] = ri[k] = 0;
            fx_buses(ci, di, ri, wl, wr, CTL);
        }
    }
    /* 26.1: every button held makes the white keys its menu: nothing plays, a key's page stays when let go */
    {
        static const struct { uint32_t b, fam, key; const char *n, *page; } B[] = {
            {B_FX, FAM_FX, 3, "FX", "FX 3"}, {B_ENV, FAM_ENV, 2, "ENV", "ENV 2"}, {B_LFO, FAM_LFO, 5, "LFO", "MATRIX"},
            {B_EDIT, FAM_EDIT, 2, "EDIT", "SYNTH"}, {B_GLO, FAM_GLO, 2, "GLO", "MASTER"}};
        char what[96];
        transport_req = 2; frames(30);
        for (i = 0; i < NELEM(B); i++) {
            go_home(); frames(2);
            press(B[i].b); frames(24);
            ok = ui.layer != LY_PLAY;
            ui.force = 1; frame(); snprintf(what, sizeof what, "tugboat-keys-%s", B[i].n); ppm(what);
            fm1_in.notes |= 1u << key_of_white(B[i].key); frames(3);
            ok &= voices_part(0) == 0u;
            fm1_in.notes = 0; frames(2);
            release(B[i].b); frames(2);
            snprintf(what, sizeof what, "%s held + key %u: its page %s, no note", B[i].n, B[i].key + 1u, B[i].page);
            check(ok && ui.layer == LY_PLAY && !ui.home && !strcmp(cur_page()->title, B[i].page), what);
            go_home(); frames(2);
            press(B[i].b); frames(37); release(B[i].b); frames(2);
            snprintf(what, sizeof what, "%s held 0.6 s, nothing else: its first page", B[i].n);
            check(!ui.home && ui.page == page_first(B[i].fam), what);
            tap(B[i].b); frames(2);
            ok = ui.page != page_first(B[i].fam);
            go_home(); frames(2); tap(B[i].b); frames(2);
            snprintf(what, sizeof what, "%s tapped again: the next page; from HOME always the first", B[i].n);
            check(ok && ui.page == page_first(B[i].fam), what);
            frames(60);
        }
        /* the knobs are the button's first page's; HOME is back when let go */
        go_home(); frames(20);
        {
            int16_t v = song.g[G_FX4M];
            press(B_FX); frames(24);
            encs[panel.enc[EN_K4]] = v > 60 ? -3 : 3; frames(2);
            release(B_FX); frames(2);
            check(song.g[G_FX4M] != v && ui.home, "FX held + KNOB 4: the fourth effect; let go: HOME again");
            fxs_put(0);
        }
        {   /* the start: the lights' two waves */
            uint32_t t, c, r, n = 0, jump = 0, dark0 = 1, dark1 = 1, full = 0, all = 0, was_lv, late = 0;
            uint8_t top[FM1_NCOL][8] = {{0}}, old[FM1_NCOL][8];
            memset(led_lv, 0, sizeof led_lv);
            for (t = 0; t <= SPL_MS; t += t + 17u > SPL_MS && t < SPL_MS ? SPL_MS - t : 17u) {
                memcpy(old, led_lv, sizeof old);
                led_sea(t, SPL_MS);
                for (c = 0; c < FM1_NCOL; c++)
                    for (r = 1; r < 5u; r++) {
                        was_lv = old[c][r], n = led_lv[c][r];
                        jump = (n > was_lv ? n - was_lv : was_lv - n) > jump ? (n > was_lv ? n - was_lv : was_lv - n) : jump;
                        top[c][r] = n > top[c][r] ? (uint8_t)n : top[c][r];
                        if (t == 0) dark0 &= !n;
                        if (t == SPL_MS) dark1 &= !n && !fm1_led_dim[c], late += n;
                    }
            }
            for (i = 0; i < 41u; i++)
                if (led_pos[i] != 0xFFu) all++, full += top[led_pos[i] >> 3][led_pos[i] & 7u] >= 7u;
            printf("the start's lights: %u of %u fully lit, at most %u of 8 a frame, dark at the start %u and the end %u\n", full, all, jump, dark0, dark1);
            check(all == 41u && full == all && jump <= 3u && dark0 && dark1, "the start: a wave over every button and key, no jumps, dark before and after");
        }
        /* GLO: the settings are pages like the others; OCT- and OCT+ are the octave there too */
        to_page(FAM_ENV, "ENV"); frames(20);
        press(B_GLO); frames(24); key(key_of_white(7)); release(B_GLO); frames(30);
        ok = !ui.menu && cur_page()->scope == SC_SET && set_knob(MI_COLOR) == EN_K1 + 1u;
        check(ok && !strcmp(cur_page()->title, "LOOK"), "GLO + key 8: GLO > LOOK, a page like any other");
        set_page(MI_ACCEL);
        encs[panel.enc[set_knob(MI_ACCEL)]] = -1; frames(2);
        check(knob_accel_off, "SYSTEM, KNOB 1 left: FAST KNOBS off");
        encs[panel.enc[EN_K1]] = 1; frames(2);
        check(!knob_accel_off, "right: on again");
        to_page(FAM_GLO, "MASTER"); frames(3);
        encs[panel.enc[EN_K3]] = 1; frames(3);
        check(settings.lowcut == 1u && fx_lowcut == 1u, "MASTER, KNOB 3: the speaker's EQ, on");
        encs[panel.enc[EN_K3]] = -1; frames(3);
        check(!settings.lowcut && !fx_lowcut, "and off");
        set_page(MI_COLOR);
        { int32_t o = song.octave;
          tap(B_OCTUP); frames(3);
          check(song.octave == o + 1 && cur_page()->scope == SC_SET, "OCT+ on a settings page: an octave up, the page stays");
          song.octave = (int8_t)o; }
        for (i = 0; i < NPAGES; i++)
            if (PAGES[i].fam == FAM_GLO && !page_hidden(i)) {
                char n[32];
                ui.page = i; page_entered(); ui.force = 1; frames(12);
                snprintf(n, sizeof n, "tugboat-glo-%u", i); ppm(n);
            }
        set_page(MI_ABOUT);
        encs[panel.enc[set_knob(MI_ABOUT)]] = 1; frames(2);
        ok = ui.menu == 2;
        tap(B_FX); frames(3);
        check(ok && !ui.menu && cur_page()->scope == SC_SET, "ABOUT: a turn opens it, any button closes it and does nothing else");
        encs[panel.enc[set_knob(MI_ABOUT)]] = 1; frames(2);
        tap(B_HOME); frames(3);
        check(!ui.menu && cur_page()->scope == SC_SET && !ui.home, "HOME closes it too, on the page it was opened from");
        set_page(MI_LIGHTS);
        encs[panel.enc[set_knob(MI_LIGHTS)]] = 3; frames(2);
        for (i = 0; i < 3u; i++) { encs[panel.enc[set_knob(MI_KEYS)]] = 1; frames(2); }
        check(lights_keys == KEYS_WHITE && !strcmp(mi_value(MI_KEYS, &(uint16_t){0}), "WHITE+C"), "LIGHTS: KEY LIGHTS: OFF, C ONLY, WHITE, WHITE+C");
        check(lights_c && (lights_word() >> 4 & 7u) == KEYS_WORD, "WHITE+C, kept with the settings");
        ui.force = 1; frames(3); ppm("tugboat-lights");
        { uint8_t k0 = lights_keys, c0 = lights_c; lights_from_word(lights_word());
          check(lights_keys == k0 && lights_c == c0, "MARK C and KEYS read back"); }
        lights_lvl = 0, lights_keys = 0, lights_c = 0;
        /* HOME held: its groups on the keys, as with every other button */
        go_home(); frames(2);
        press(B_HOME); frames(60);
        ok = ui.layer == LY_HOME && !ui.menu;
        ui.force = 1; frame(); ppm("tugboat-keys-HOME");
        key(key_of_white(1)); frames(3);
        release(B_HOME); frames(3);
        check(ok && ui.layer == LY_PLAY && ui.home && home_group() == 1u, "HOME held + key 2: HOME's second group; let go: there");
        to_page(FAM_ENV, "ENV"); frames(20);
        press(B_HOME); frames(60); release(B_HOME); frames(3);
        check(!ui.home && !strcmp(cur_page()->title, "ENV"), "HOME held and let go: back where it was");
        tap(B_HOME); frames(3);
        check(ui.home, "HOME tapped: HOME");
        frames(60);
        go_home(); frames(2);
        tap(B_SAVE); frames(2);
        check(!ui.home && cur_page()->fam == FAM_SAVE && cur_page()->scope != SC_SONG, "SAVE tapped on HOME: the SAVE pages (no song screen)");
        ui.force = 1; frame(); ppm("tugboat-save");
        {   /* SAVE + a key: a favourite; an empty one takes the sound now */
            uint32_t total, p0 = preset_pos(&total), f, k0 = fav_key();
            for (f = 0; f < FAV_N; f++) fav[f] = FAV_NONE;
            press(B_SAVE); frames(24); key(key_of_white(0)); frames(2);
            ok = fav[0] == k0;
            release(B_SAVE); frames(3);
            encs[panel.enc[EN_PRESET]] = 5; frames(3);
            ok &= fav_key() != k0;
            press(B_SAVE); frames(24);
            ui.force = 1; frame(); ppm("tugboat-keys-SAVE");
            key(key_of_white(0)); frames(3); release(B_SAVE); frames(3);
            check(ok && fav_key() == k0 && voices_part(0) == 0u, "SAVE + key 1, empty: keeps the sound; later the same key loads it");
            fav[0] = FAV_NONE; fav_at = -1; (void)p0;
        }
    }
    /* SEQ and SEL keep their layers */
    {
        go_home(); frames(2);
        press(B_SEQ); frames(24);                    /* (SLOOP 2.8.3: the layer after 0.35 s) */
        check(ui.layer == LY_STEP, "SEQ held: the loop (tests/looper_test.c)");
        ui.force = 1; frame(); ppm("tugboat-layer-loop");
        key(0); frames(2);
        check(!voices_part(0) && lp_empty(), "SEQ held + a key: nothing plays, nothing changes");
        release(B_SEQ); frames(2);
        press(B_SCL); frames(24);                    /* (SLOOP 2.8.3: the layer after 0.35 s) */
        check(ui.layer == LY_SCALE, "SEL held: the key layer");
        release(B_SCL); frames(2);
    }
    /* 1.0, the sequencer of SLOOP 2.7.2: EDIT, ARP and GLO are layers again */
    {
        track_t *t = TSEL;
        int ok;
        transport_req = 2; frames(4);
        go_home(); frames(2);
        tap(B_EDIT); frames(2);
        check(!ui.home && cur_page()->fam == FAM_EDIT, "EDIT tapped: its pages");
        {   /* (after 1.2, tugboat-fm1 #24) a firm press, let go untouched within a second, opens the pages too: GLO
             * pressed for 0.6 s from HOME or from the NOTES page (now LOOP) used to open nothing (TAP 0.45 s) */
            static const uint32_t LB[5] = {B_GLO, B_EDIT, B_ARP, B_SEQ, B_SCL};
            static const uint8_t LF[5] = {FAM_GLO, FAM_EDIT, FAM_ARP, FAM_SEQ, FAM_SCL};
            uint32_t q;
            ok = 1;
            for (q = 0; q < 5u; q++) {
                go_home(); frames(2);
                press(LB[q]); frames(37); release(LB[q]); frames(3);   /* (0.6 s) */
                ok &= !ui.home && cur_page()->fam == LF[q];
            }
            go_home(); frames(2); tap(B_SEQ); frames(2);
            press(B_GLO); frames(37); release(B_GLO); frames(3);
            ok &= !ui.home && cur_page()->fam == FAM_GLO;
            go_home(); frames(2);
            press(B_GLO); frames(80); release(B_GLO); frames(3);  /* (1.3 s: a look at the layer, no page) */
            ok &= ui.home;
            check(ok, "GLO, EDIT, ARP, SEQ, SEL pressed 0.6 s untouched (HOME, LOOP): their pages; held 1.3 s: none");
        }
        go_home(); frames(2);
        press(B_GLO); frames(24);                    /* (SLOOP 2.8.3: the layer after 0.35 s) */
        ok = ui.layer == LY_MIX;
        ui.force = 1; frame(); ppm("tugboat-layer-glo");
        { int32_t bpm = song.g[G_BPM]; uint32_t q; for (q = 0; q < 5u; q++) { key(key_of_white(11)); frames(23); }   /* 25 frames: 0.4 s, 150 BPM */
          ok &= song.g[G_BPM] != bpm && song.g[G_BPM] >= 145 && song.g[G_BPM] <= 155; song.g[G_BPM] = (int16_t)bpm; }
        release(B_GLO); frames(4);
        check(ok && ui.home, "GLO held: key 12 taps the tempo; let go: HOME");
        press(B_ARP); frames(24);
        ok = ui.layer == LY_ROLL;
        ui.force = 1; frame(); ppm("tugboat-keys-ARP");
        key(key_of_white(1)); frames(2);
        ok &= t->p[P_AMODE] == 1 && voices_part(0) == 0u;
        key(key_of_white(0)); frames(2);
        ok &= t->p[P_AMODE] == 0;
        release(B_ARP); frames(30);
        check(ok && ui.home, "ARP held: a white key a mode (key 2 UP, key 1 OFF), nothing plays; let go: HOME");
        go_home(); frames(2);
    }
    /* 26.1: EDIT held, the black keys do what the panel prints on them: OP1..OP6, PIT, GLO, MONO, POLY; the last nothing */
    {
        track_t *t = TSEL;
        uint32_t e0 = t->eng_req, pr0 = t->preset, v0;
        int ok;
        t->p[P_VOICE] = V_POLY; go_home(); frames(2); v0 = ui.page;
        press(B_EDIT); frames(24);
        ui.force = 1; frame(); ppm("tugboat-edit-black");
        ok = (keys_lit() >> KM_BLACK[9] & 1u) && !(keys_lit() >> KM_BLACK[8] & 1u);
        key(KM_BLACK[8]); frames(2); ok &= t->p[P_VOICE] == V_MONO && ui.layer == LY_ERASE && (keys_lit() >> KM_BLACK[8] & 1u);
        key(KM_BLACK[9]); frames(2); ok &= t->p[P_VOICE] == V_POLY;
        key(KM_BLACK[0]); key(KM_BLACK[10]); frames(2);
        release(B_EDIT); frames(3);
        check(ok && ui.home && !voices_part(0), "EDIT + MONO, POLY (printed): the voice mode at once; OP1 (not FMX) and the last black key: nothing");
        press(B_EDIT); frames(24); key(KM_BLACK[6]); release(B_EDIT); frames(3);
        ok = !ui.home && !strcmp(cur_page()->title, "VOICE");
        press(B_EDIT); frames(24); key(KM_BLACK[7]); release(B_EDIT); frames(3);
        ok &= !strcmp(cur_page()->title, "SYNTH");
        set_engine_of(t, ENGI_FMX); apply_preset_to(t, 0); go_home(); frames(4);
        press(B_EDIT); frames(24); key(KM_BLACK[3]); release(B_EDIT); frames(3);
        ok &= !strcmp(cur_page()->title, "OP") && xv[X_FOP] == 4;
        press(B_EDIT); frames(24); ui.force = 1; frame(); ppm("tugboat-edit-black-fmx"); key(KM_BLACK[6]); release(B_EDIT); frames(3);
        ok &= !strcmp(cur_page()->title, "FMX");
        check(ok, "EDIT + PIT: glide, or FMX's pitch envelope; GLO: level and pan; OP4: FMX's operator 4");
        set_engine_of(t, e0); apply_preset_to(t, pr0); go_home(); frames(4); (void)v0;
    }
    /* the pages a synth keeps */
    check(!page_named("SLICER") && !page_named("DRUMS") && !page_named("SONG") && page_named("MASTER") && page_named("VOICE 2"),
          "pages: no SLICER, DRUMS or SONG; MASTER and VOICE 2 stay");
    {
        uint32_t k, duck = 0, mute = 0;
        for (i = 0; i < NPAGES; i++)
            for (k = 0; k < 4u; k++) {
                if (PAGES[i].scope == SC_GLOBAL && PAGES[i].id[k] < G_COUNT &&
                    (!strcmp(GP[PAGES[i].id[k]].label, "DUCK") || !strcmp(GP[PAGES[i].id[k]].label, "ROLL")))
                    duck++;                          /* (their slots are the reverb's TYPE and PRE: G_RTYPE, G_RPRE) */
                if (PAGES[i].scope == SC_TRACK && PAGES[i].id[k] == P_MUTE)
                    mute++;
            }
        check(!duck && !mute, "no DUCK, ROLL or MUTE on any page");
        check(page_named("FX 1") && page_named("FX 4") && page_named("FX MODE") && !page_named("REVERB"), "FX, FX 1 .. FX 4, FX MODE: the effects' pages");
        check(!strcmp(TP[P_FMODEL].label, "MODEL") && page_named("FILTER"), "FILTER page: the filter MODEL (ANALOG's ladder)");
    }
    {   /* every page of every button, walked: no SONG / DRUMS / TRACKS screen on the way */
        static const uint32_t FAMS[] = {FAM_ENV, FAM_LFO, FAM_FX, FAM_SCL, FAM_EDIT, FAM_GLO, FAM_SAVE, FAM_ARP, FAM_SEQ};
        uint32_t f, n, bad = 0;
        char nm[32];
        for (f = 0; f < NELEM(FAMS); f++)
            for (n = 0; n < 8u; n++) {
                open_family(FAMS[f]); ui.force = 1; frame();
                bad += cur_page()->scope == SC_SONG || cur_page()->scope == SC_DRUM || cur_page()->scope == SC_TRK;
                if (n < 4u) {
                    snprintf(nm, sizeof nm, "tugboat-page-%u-%u", f, n);
                    ppm(nm);
                }
            }
        check(!bad, "the pages of every button: never a SONG, DRUMS or TRACKS screen");
    }
    /* HOME again: Tugboat 0.3 has no full-screen visualiser: still the synth screen */
    go_home(); frames(2);
    tap(B_HOME); frames(3);
    check(!vis_shown() && ui.home, "HOME on HOME: still the synth screen (no visualiser)");
    tap(B_HOME); frames(3);
    check(!vis_shown() && ui.home, "HOME again: the synth screen");
    /* REC: armed, the screen shows the loop */
    press(B_REC); release(B_REC); frames(4);
    ui.force = 1; frame(); ppm("tugboat-rec");
    check(rec_wait, "REC: armed");
    press(B_REC); release(B_REC); frames(4);
    press(B_REC); release(B_REC); frames(4);
    tap(B_HOME); frames(4);
    check(!rec_wait && ui.home, "REC waits: HOME leaves it");
    {   /* a look at another grouping, nothing picked: PRESETS goes on from the sound that plays */
        uint32_t was = TSEL->preset, by = find_by;
        find_by = FB_SYNTH; find_open(1); find_by = FB_MINE; fav_at = -1; frames(FIND_T + 4);
        check(find_by == FB_SYNTH && TSEL->preset == was, "MINE looked at, nothing picked: the synth's sounds again");
        find_open(1); find_by = FB_KIND; frames(FIND_T + 4);
        check(find_by == FB_KIND, "KIND holds the sound: it stays");
        {   /* a sound from elsewhere (the editor, MIDI) while PRESETS turned the favourites: its synth's, with a place; a new sound: only how many */
            uint16_t f0[FAV_N]; uint32_t at, pos, n, k, was_p = TSEL->preset; int fa = fav_at;
            memcpy(f0, fav, sizeof f0);
            for (k = 0; k < FAV_N; k++) fav[k] = FAV_NONE;
            for (k = 0; k < NBANK && BANK[k].e == TSEL->eng_req; k++) ;
            fav[0] = (uint16_t)k; find_by = FB_MINE; fav_at = -1; frames(3);
            n = find_sounds(~0u, &at, &pos);
            check(find_by == FB_SYNTH && pos < n, "MINE, and a sound that is not in it: its synth's sounds, never -/N");
            ui.msg_t = 0; ui.force = 1; frame();
            TSEL->preset = PRESET_NONE; ui.force = 1; frames(2); ppm("tugboat-home-new");
            TSEL->preset = (uint8_t)was_p; memcpy(fav, f0, sizeof f0); fav_at = (int8_t)fa;
        }
        find_by = (uint8_t)by; ui.force = 1; frames(2);
    }
    /* the header: ARP when the arpeggiator runs */
    TSEL->p[P_AMODE] = 1; ui.force = 1; frames(2); ppm("tugboat-home-arp"); TSEL->p[P_AMODE] = 0; frames(2);
    {   /* (1.0) the arp a preset brings is the sound's: the next sound turns it off; the player's own runs on */
        track_t *t = TSEL;
        uint32_t ea = ENGI_ACID, pa = 0, k, eb = 0;
        for (k = 0; k < ENGINES[ea]->npresets; k++)
            if (!strcmp(ENGINES[ea]->presets[k].name, "ACID ARP"))
                pa = k;
        t->p[P_AMODE] = 0;
        set_engine_of(t, ea); apply_preset_to(t, pa); frames(2);
        check(t->p[P_AMODE] != 0, "ACID ARP: its arp on");
        set_engine_of(t, eb); apply_preset_to(t, 0); frames(2);
        check(t->p[P_AMODE] == 0, "the next sound: the preset's arp off again (1.0: it ran on through every sound)");
        set_engine_of(t, eb); apply_preset_to(t, 1); frames(2);
        check(t->p[P_AMODE] == 0, "and the one after: still off");
        t->p[P_AMODE] = 3; frames(2);                   /* (the player turns it on) */
        apply_preset_to(t, 2); frames(2);
        check(t->p[P_AMODE] == 3, "the player's arp: runs on through a sound change (0.7)");
        set_engine_of(t, ea); apply_preset_to(t, pa); frames(2);
        check(t->p[P_AMODE] == 3, "the player's arp: ACID ARP leaves it as it is");
        t->p[P_AMODE] = 0; frames(2);
        set_engine_of(t, ea); apply_preset_to(t, pa); frames(2);
        t->p[P_AMODE] = 5; frames(2);                   /* (the preset's arp, changed by the player: now the player's) */
        set_engine_of(t, eb); apply_preset_to(t, 0); frames(2);
        check(t->p[P_AMODE] == 5, "a preset's arp the player changed: the player's, runs on");
        t->p[P_AMODE] = 0; frames(2);
        set_engine_of(t, eb); apply_preset_to(t, 0); frames(2);
    }
    printf("tugboat_ui: %s\n", fails ? "FAILED" : "all passed");
    return fails != 0;
}
