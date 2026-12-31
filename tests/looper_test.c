/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* The looper (firmware/src/looper.c) on the harness of tests/ui_pages_test.c, played with the real buttons and keys:
 *   the free take and its tempo, the loop as played, layers, undo / redo, clear, LEVEL, QUANT, STOP inside a take, a take
 *   on the clock, the arp, long notes, more notes and layers than there is room for, no note left sounding */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"

#define FR 15964u                                    /* a frame in us: 22 blocks of 32 samples */
static uint32_t hits[8], hit_at[8][64];              /* per watched note: how often the loop started it, at which frame */
static uint8_t was[8];
static uint32_t now_f;
static const uint8_t W[8] = {60, 62, 64, 65, 67, 69, 71, 72};
static void run_f(uint32_t n)
{
    uint32_t i;
    while (n--) {
        frame();
        now_f++;
        for (i = 0; i < 8u; i++) {
            uint8_t h = (uint8_t)lp_has(W[i]);
            if (h && !was[i] && hits[i] < 64u)
                hit_at[i][hits[i]++] = now_f;
            was[i] = h;
        }
    }
}
static void hits_clear(void) { memset(hits, 0, sizeof hits); }
static uint32_t k_of(uint32_t note) { return note - 53u; }
static void note(uint32_t n, uint32_t down, uint32_t up)     /* a key: frames down, then up */
{
    fm1_in.notes |= 1u << k_of(n);
    run_f(down);
    fm1_in.notes &= ~(1u << k_of(n));
    run_f(up);
}
static void down(uint32_t b) { edges_btn |= BT(b); fm1_in.buttons |= BT(b); run_f(1); }
static void up(uint32_t b) { fm1_in.buttons &= ~BT(b); run_f(1); }
static void btn(uint32_t b) { down(b); up(b); }
static void combo(uint32_t a, uint32_t b) { down(a); down(b); up(b); up(a); }
static uint32_t gated(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[0].v[i].active && trk[0].v[i].gate;
    return n;
}
static uint32_t held_on(uint32_t ti, uint32_t note)
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (trk[ti].v[i].active && trk[ti].v[i].gate && trk[ti].v[i].note == note)
            return 1;
    return 0;
}
static void clear_all(void)
{
    if (song.playing)
        btn(B_PLAY);
    lp_drop();
    song.rec = 0, rec_wait = 0;
    lp_quant = 0, lp_level = 127;
    song.g[G_BPM] = 120;
    run_f(20);
    hits_clear();
}
/* a two second loop at 120: four notes, half a second apart */
static void take_quick(uint32_t ui_first)            /* (no wait after the REC that closes it) */
{
    static const uint8_t N[4] = {60, 64, 67, 72};
    uint32_t i;
    btn(B_REC);
    for (i = 0; i < 4u; i++)
        note(N[i], 10, i < 3u ? 21 : 20);
    if (ui_first) {                                  /* the UI sees the press a block before the audio closes the take */
        edges_btn |= BT(B_REC), fm1_in.buttons |= BT(B_REC);
        ui_input();
        run_f(1), up(B_REC);
    } else {
        btn(B_REC);
    }
}
static void take(void)
{
    static const uint8_t N[4] = {60, 64, 67, 72};
    uint32_t i;
    btn(B_REC);
    for (i = 0; i < 4u; i++)
        note(N[i], 10, i < 3u ? 21 : 20);
    btn(B_REC);
    run_f(20);                                       /* (the press that closed it is not taken twice: 0.3 s) */
}
static void cc_val(uint32_t n, uint32_t v) { um_byte(0xB0), um_byte(n), um_byte((uint8_t)v); run_f(1); }
static void cc(uint32_t n)                           /* a controller's transport button, over the TRS jack (channel 1) */
{
    um_byte(0xB0), um_byte(n), um_byte(127); run_f(1);
    um_byte(0xB0), um_byte(n), um_byte(0); run_f(1);
}
static void shot(const char *n) { ui.force = 1; frame(); now_f++; ppm(n); }


int main(int argc, char **argv)
{
    uint32_t i, a, b;
    outdir = argc > 1 ? argv[1] : ".";
    bank_resolve(); panel = PANEL_DEFAULT; layers_init();
    settings.palette = 4; palette_set(4);
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    song.g[G_BPM] = 120;
    go_home(); frames(5);

    open_family(FAM_SEQ); shot("loop-empty");
    check(!strcmp(cur_page()->title, "LOOP") && fam_pages(FAM_SEQ, (uint8_t[24]){0}, 24, &a) == 3u && a == 0u, "SEQ: LOOP first, TRACK, TIME");
    go_home(); frame();

    /* ---- the free take ---- */
    btn(B_REC);
    check(rec_wait && !song.playing, "REC: armed, nothing runs yet");
    shot("loop-ready");
    btn(B_REC);
    check(!rec_wait && lp_empty(), "REC again: not armed");
    take();
    check(!ft_on && song.playing && !song.rec && lp_n == 1u && lp_cnt == 4u && lp_len == LP_BAR && ui.home,
          "a take of 2 s, REC: it plays, one layer, four notes, one bar; the page did not change");
    check(song.g[G_BPM] >= 115 && song.g[G_BPM] <= 125, "its length set the tempo (about 120)");
    for (i = 0; i < 2u; i++) {
        clear_all(); take_quick(i); btn(B_REC); run_f(2);
        check(song.rec && song.playing && lp_n == 1u, i ? ".. also when the UI sees the press first" : "REC twice at once: the loop closes, the next layer records");
        btn(B_REC); run_f(2);
        check(!song.rec && song.playing, ".. and REC ends it");
    }
    /* ---- 26.1: the same from a controller (an MPK mini Plus: CC 115..119 << >> STOP PLAY REC) ---- */
    clear_all(); lp_clear();
    cc(119);
    check(rec_wait && !song.playing, "controller REC: armed");
    for (i = 0; i < 4u; i++) note(60u + 4u * i / 2u * 2u, 10, 20);
    cc(119); run_f(20);
    check(!ft_on && song.playing && lp_n == 1u && !song.rec, "controller REC again: the loop closes and plays");
    cc(118); run_f(2);
    check(song.playing, "controller PLAY while it plays: it plays on");
    cc(119); note(72, 10, 10); cc(119); run_f(2);
    check(lp_n == 2u && !song.rec, "controller REC while it plays: a layer");
    {   /* assets/controls.json: a keyboard's stick (CC 12, 13), second pedal (4) and faders, as this synth has them */
        track_t *t = &trk[0];
        uint32_t was = t->eng_req, i, j, bad = 0;
        int16_t keep[P_COUNT], x0;
        memcpy(keep, t->p, sizeof keep);
        for (i = 0; i < NELEM(CTLS); i++) {           /* every line names a synth and a value there is */
            uint32_t e, ok = CTLS[i].mode == CTL_BAR || CTLS[i].mode == CTL_MOD || CTLS[i].trk;
            for (e = 0; e < NENGINES && !str_eq(ENGINES[e]->name, CTLS[i].eng); e++)
                ;
            for (j = 0; e < NENGINES && j < 8u; j++)
                ok |= str_eq(ENGINES[e]->edit[j].label, CTLS[i].label);
            if (e >= NENGINES || !ok)
                printf("  no %s %s\n", CTLS[i].eng, CTLS[i].label), bad++;
        }
        check(!bad, "controls.json: every synth and value in it exists");
        set_engine_of(t, 7u); apply_preset_to(t, 0); frames(2);                /* the organ */
        check(str_eq(ENGINES[t->eng_req]->name, "WHEEL"), "(the organ is synth 7)");
        cc_val(12, 0); a = t->p[P_E7] == 2; cc_val(12, 64); a &= t->p[P_E7] == 2; cc_val(12, 127); a &= t->p[P_E7] == 1; cc_val(12, 64);
        check(a, "organ, the stick: left the rotor fast, right slow, the middle leaves it");
        cc_val(13, 0); a = t->p[P_E7] == 0; cc_val(13, 127); a &= t->p[P_E7] == 0; cc_val(4, 127); a &= t->p[P_E7] == 2; cc_val(4, 0);
        check(a && t->p[P_E7] == 1, "down stops it; the second pedal: fast, let go: slow");
        cc_val(73, 0); cc_val(75, 127); cc_val(85, 0); cc_val(79, 64);
        check(drw_level(t->p, 0) == 8 && drw_level(t->p, 1) == 0 && drw_level(t->p, 8) == 8 && drw_level(t->p, 2) == 4, "the faders are its nine drawbars, out towards you");
        set_engine_of(t, 21u); apply_preset_to(t, 0); frames(2); x0 = t->p[P_E5];
        cc_val(12, 0); a = t->p[P_E5] < x0; cc_val(12, 64); a &= t->p[P_E5] == x0; cc_val(12, 127); a &= t->p[P_E5] > x0; cc_val(12, 64);
        cc_val(13, 127); a &= part_ctl[0].mw == 127; cc_val(13, 0); a &= !part_ctl[0].mw; cc_val(13, 64);
        check(a && !part_ctl[0].mw && t->p[P_E5] == x0 && t->p[P_ATDST] == MD_CUT && t->p[P_MWDST] == MD_VIB, "the Juno's lever: sideways the filter, pushed the vibrato; pressing in opens the filter");
        set_engine_of(t, 0u); apply_preset_to(t, 0); frames(2); x0 = t->p[P_MAC1];
        cc_val(13, 127); a = t->p[P_MAC1] > x0; cc_val(13, 64); a &= t->p[P_MAC1] == x0; cc_val(13, 0); a &= t->p[P_MAC1] < x0; cc_val(13, 64);
        check(a && t->p[P_MAC1] == x0, "another synth: the stick is BRITE from where it was, and back");
        cc_val(73, 127); check(t->p[P_ATK] == TP[P_ATK].max, "and the first fader the attack");
        cc_val(4, 90); a = part_ctl[0].mw == 90; cc_val(4, 0); check(a && !part_ctl[0].mw, "the second pedal: as the mod wheel");
        set_engine_of(t, was); memcpy(t->p, keep, sizeof keep); frames(2);
    }
    {
        uint32_t tot, at = preset_pos(&tot), x, y;
        cc(116); run_f(1); frames(3); x = preset_pos(&tot); cc(115); run_f(1); frames(3); y = preset_pos(&tot);
        check(x != at && y == at && lp_n == 2u, "controller >> and <<: the next sound and back, the loop as it was");
        cc(113); run_f(2); x = lp_n; cc(114); run_f(2);
        check(x == 1u && lp_n == 2u, "controller 113 and 114: the last layer off, and back on");
    }
    cc(117); run_f(2); a = song.playing; cc(117); run_f(2); b = song.playing;
    check(!a && !b, "controller STOP stops, and only stops");
    cc(118); run_f(2);
    check(song.playing, "controller PLAY starts");
    song.g[G_ROUTE] = 1; cc(117); run_f(2);
    check(song.playing, "IN = CLOCK: its buttons are not taken");
    song.g[G_ROUTE] = 0;
    clear_all(); lp_clear();
    cc(119); note(60, 10, 20); a = ft_on; cc(117); run_f(20);
    check(a && !ft_on && !song.playing && lp_empty(), "controller STOP in a first take: dropped");
    {   /* SPLIT at C5: a controller's keys split, the FM-1's own never do */
        int16_t mode0 = trk[1].p[P_LYMODE], sp0 = trk[1].p[P_LYSPLIT], am0 = trk[0].p[P_AMODE], ch0 = trk[0].p[P_CHORD], st0 = trk[0].p[P_STRUM];
        uint32_t k, m0, m1, own = 0;
#define ON1(n) (held_on(0, n))
#define ON2(n) (held_on(1, n))
        go_home(); frames(3); lp_clear(); lp_drop(); song.playing = 0; run_f(4);
        trk[1].p[P_LYMODE] = LY_SPLIT; trk[1].p[P_LYSPLIT] = 72 + 4;
        fm1_in.notes |= 1u << k_of(60); run_f(3);
        check(ON1(60) && !ON2(60), "SPLIT: the FM-1's own C4 plays the main sound");
        fm1_in.notes = 0; run_f(3);
        check(!ON1(60) && !ON2(60), ".. and ends");
        um_byte(0x90), um_byte(60), um_byte(90); run_f(3);
        check(!ON1(60) && ON2(60), "SPLIT: the same key of a controller plays the layer");
        um_byte(0x80), um_byte(60), um_byte(0); run_f(3);
        check(!ON1(60) && !ON2(60), ".. and ends");
        for (k = 0; k < 2u; k++) {                   /* the arp: held here, then there */
            trk[0].p[P_AMODE] = 1; m0 = m1 = 0;
            if (k) um_byte(0x90), um_byte(60), um_byte(90); else fm1_in.notes |= 1u << k_of(60);
            for (i = 0; i < 40u; i++) { run_f(1); m0 += ON1(60); m1 += ON2(60); }
            fm1_in.notes = 0; if (k) um_byte(0x80), um_byte(60), um_byte(0);
            run_f(30);
            check(k ? m1 && !m0 : m0 && !m1, k ? "the arp from a controller: split" : "the arp from the own keys: the main sound");
            check(!ON1(60) && !ON2(60), ".. and ends");
        }
        trk[0].p[P_AMODE] = 0; trk[0].p[P_CHORD] = 1; trk[0].p[P_STRUM] = 40; m0 = m1 = 0;
        fm1_in.notes |= 1u << k_of(53);
        for (i = 0; i < 20u; i++) { run_f(1); for (k = 0; k < NVOICE; k++) m1 += trk[1].v[k].active && trk[1].v[k].gate; }
        m0 = gated(); fm1_in.notes = 0; run_f(10);
        check(m0 > 1u && !m1 && !gated(), "a strummed chord from the own keys: all of it on the main sound");
        trk[0].p[P_CHORD] = 0; trk[0].p[P_STRUM] = 0;
        cc(119); note(60, 8, 8); um_byte(0x90), um_byte(64), um_byte(90); run_f(8); um_byte(0x80), um_byte(64), um_byte(0); run_f(95);
        cc(119); run_f(4);
        for (i = 0; i < lp_cnt; i++) own += lp_ev[i].own;
        check(lp_cnt == 2u && own == 1u, "the loop keeps which note came from the own keys");
        for (i = 0, m0 = m1 = a = 0; i < 160u; i++) { run_f(1); m0 += ON1(60); m1 += ON2(64); a += ON2(60) + ON1(64); }
        check(m0 && m1 && !a, ".. and plays each back where it was");
        cc(117); run_f(6); lp_clear(); run_f(4);
        check(!gated() && !ON2(64), ".. nothing hangs");
        trk[1].p[P_LYMODE] = mode0; trk[1].p[P_LYSPLIT] = sp0; trk[0].p[P_AMODE] = am0; trk[0].p[P_CHORD] = ch0; trk[0].p[P_STRUM] = st0;
    }
    {   /* its pads: the MULTI layer's channel is in the loop too, and comes back on the layer */
        uint32_t i, pads = 0, keys = 0; int16_t mode0 = trk[1].p[P_LYMODE], lych0 = trk[1].p[P_LYCH];
        go_home(); frames(3); lp_clear(); lp_drop(); song.playing = 0; run_f(4);
        PADS->p[P_PDMODE] = PD_OFF; trk[1].p[P_LYMODE] = LY_MULTI; trk[1].p[P_LYCH] = 10;
        cc(119); check(rec_wait, "controller pads: REC arms");
        for (i = 0; i < 4; i++) {
            um_byte(0x99), um_byte(36 + i), um_byte(100); run_f(8);
            check(i || ft_on, "a pad starts the take");
            if (i == 2) um_byte(0x90), um_byte(64), um_byte(90);
            um_byte(0x89), um_byte(36 + i), um_byte(0); run_f(8);
        }
        um_byte(0x80), um_byte(64), um_byte(0); run_f(8);
        cc(119);
        for (i = 0; i < lp_cnt; i++) if (lp_ev[i].note & LP_PART) pads++; else keys++;
        check(song.playing && pads == 4 && keys == 1, "the take holds four pads and the key");
        for (i = 0, pads = 0, keys = 0; i < 400; i++) {
            uint32_t k; run_f(1);
            for (k = 0; k < LP_ACT; k++) if (lp_act[k].on) { if (lp_act[k].note & LP_PART) pads |= 1u << (lp_act[k].note & 3u); else keys = 1; }
        }
        check(pads == 15 && keys, "the loop plays all of them again");
        trk[1].p[P_LYMODE] = LY_OFF;
        for (i = 0; i < 400; i++) run_f(1);
        for (i = 0, pads = 0; i < LP_ACT; i++) pads += lp_act[i].on && (lp_act[i].note & LP_PART);
        check(!pads, "MULTI off: the pads' notes rest");
        cc(117); lp_clear(); lp_drop(); trk[1].p[P_LYMODE] = mode0; trk[1].p[P_LYCH] = lych0; run_f(4);
    }
    {   /* the pads: a drum machine of their own on channel 10, whatever the layer and its split do */
        uint32_t i, n, both = 0; int16_t mode0 = trk[1].p[P_LYMODE], sp0 = trk[1].p[P_LYSPLIT];
#define SND(tr, no) ({ uint32_t q, r = 0; for (q = 0; q < NVOICE; q++) r |= trk[tr].v[q].active && trk[tr].v[q].note == (no); r; })
        go_home(); frames(3); lp_clear(); lp_drop(); song.playing = 0; run_f(4);
        PADS->p[P_PDMODE] = PD_NEW; frames(2);
        check(pads_on() && pads_ch() == 10u && PADS->eng_req == ENGI_DRUMS, "the pads set themselves up: the drum machine, channel 10");
        PADS->eng_req = PADS->engine = 0;             /* (no audio runs here, so no drum would last: a synth's note does) */
        for (i = LY_LAYER; i <= LY_SPLIT; i++) {
            trk[1].p[P_LYMODE] = (int16_t)i; trk[1].p[P_LYSPLIT] = 64 + 4;
            um_byte(0x99), um_byte(36), um_byte(100); run_f(2);
            check(SND(2, 36) && !SND(0, 36) && !SND(1, 36), "a pad is a drum and no synth, with a layer and with a split");
            um_byte(0x89), um_byte(36), um_byte(0); run_f(126);
            um_byte(0x90), um_byte(40), um_byte(100); run_f(2);
            check(!SND(2, 40) && SND(1, 40), ".. and the keys still are the two sounds");
            um_byte(0x80), um_byte(40), um_byte(0); run_f(300);
        }
        um_byte(0xE0), um_byte(0), um_byte(127); run_f(2); check(part_ctl[0].bend && !part_ctl[2].bend, "the keys' wheel does not bend the drums");
        um_byte(0xE0), um_byte(0), um_byte(64); run_f(2);
        cc(119);
        for (i = 0; i < 4; i++) { um_byte(0x99), um_byte(36 + i), um_byte(100); run_f(8); um_byte(0x89), um_byte(36 + i), um_byte(0); run_f(8); }
        cc(119); cc(117); run_f(4);
        for (i = 0, n = 0; i < lp_cnt; i++) n += lp_ev[i].pad && !(lp_ev[i].note & LP_PART);
        check(n == 4u, "the loop knows the pads");
        cc(118); for (i = 0; i < 400; i++) { run_f(1); both |= SND(2, 36) | SND(0, 36) << 1 | SND(1, 36) << 2; }
        check(both == 1u, "it plays them on the drums only"); cc(117); run_f(200);
        PADS->p[P_PDMODE] = PD_OFF; um_byte(0x99), um_byte(36), um_byte(100); run_f(2);
        check(!SND(2, 36) && SND(1, 36), "PADS off: channel 10 plays as any other"); um_byte(0x89), um_byte(36), um_byte(0); run_f(4);
        /* a layer that was the pads (before they had their own part) */
        trk[1].p[P_LYMODE] = LY_MULTI; trk[1].p[P_LYCH] = 9; set_engine_of(&trk[1], ENGI_DRUMS); apply_preset_to(&trk[1], 3);
        for (i = 0; i < lp_cnt; i++) lp_ev[i].pad = 0, lp_ev[i].note |= LP_PART;
        PADS->p[P_PDMODE] = PD_NEW; frames(2);
        for (i = 0, n = 0; i < lp_cnt; i++) n += lp_ev[i].pad && !(lp_ev[i].note & LP_PART);
        check(pads_on() && pads_ch() == 9u && PADS->preset == 3 && trk[1].p[P_LYMODE] == LY_OFF && n == 4u, "it becomes the pads: kit, channel and loop");
        PADS->p[P_PDCH] = 10; lp_clear(); lp_drop(); trk[1].p[P_LYMODE] = mode0; trk[1].p[P_LYSPLIT] = sp0; set_engine_of(&trk[1], 0); apply_preset_to(&trk[1], 0); run_f(4);
    }
    {   /* its endless knobs: the FM-1's own (CC 102..108), the tempo (109) */
        int16_t *vp; int32_t v0, l0 = song.g[G_BPM]; uint32_t tot, at;
        go_home(); frames(3); lp_clear(); song.playing = 0;
        home_param(0, &vp); v0 = *vp;
        cc_val(105, 3); frames(2); a = *vp != v0;
        cc_val(105, 125); frames(2);
        check(a && *vp == v0, "controller KNOB 1: three steps right and back, what KNOB 1 turns on HOME");
        cc_val(109, 124); check(song.g[G_BPM] == l0 - 4, "controller TEMPO: four steps down");
        cc_val(109, 64); cc_val(105, 64); frames(1); check(song.g[G_BPM] == l0 - 4 && *vp == v0, "a value that is no step: nothing");
        cc_val(109, 4);
        at = preset_pos(&tot); cc_val(104, 1); frames(3); b = preset_pos(&tot); cc_val(104, 127); frames(3);
        check(b != at && preset_pos(&tot) == at, "controller PRESETS: the next sound and back");
        song.g[G_ROUTE] = 1; cc_val(109, 1); cc_val(105, 9); frames(2);
        check(song.g[G_BPM] == l0 && *vp == v0, "IN = CLOCK: its knobs are not taken"); song.g[G_ROUTE] = 0;
    }
    {   /* AFTERTOUCH = ROLL: a pad held and pressed in repeats, as hard as it is pressed */
        uint32_t i, n0, n1, n2, n3; int32_t soft = 0, hard = 0; int16_t mode0 = trk[1].p[P_LYMODE], lych0 = trk[1].p[P_LYCH], at0 = trk[1].p[P_ATDST];
        go_home(); frames(3); lp_clear(); lp_drop(); song.playing = 0; run_f(4);
        PADS->p[P_PDMODE] = PD_OFF; trk[1].p[P_LYMODE] = LY_MULTI; trk[1].p[P_LYCH] = 10; trk[1].p[P_ATDST] = MD_ROLL;
#define PZA(m) do { uint32_t q; for (q = 0, m = 0; q < NVOICE; q++) if (trk[1].v[q].age > m) m = trk[1].v[q].age; } while (0)
#define PZN(var) do { uint32_t a0, a1; PZA(a0); for (i = 0; i < 126u; i++) run_f(1); PZA(a1); var = a1 - a0; } while (0)
        um_byte(0x99), um_byte(38), um_byte(120); run_f(2); PZN(n0);
        um_byte(0xA9), um_byte(38), um_byte(50); run_f(2); PZN(n1);
        PZA(i); { uint32_t q; for (q = 0; q < NVOICE; q++) if (trk[1].v[q].age == i) soft = trk[1].v[q].vel; }
        um_byte(0xD9), um_byte(127); run_f(2); PZN(n2);
        PZA(i); { uint32_t q; for (q = 0; q < NVOICE; q++) if (trk[1].v[q].age == i) hard = trk[1].v[q].vel; }
        um_byte(0x89), um_byte(38), um_byte(0); run_f(2); PZN(n3);
        printf("looper: %u held, %u and %u pressed, %u let go; velocity %d, %d\n", n0, n1, n2, n3, (int)soft, (int)hard);
        check(!n0 && !n3, "a pad held is one hit; let go, nothing");
        check(n1 >= 12u && n1 <= 17u && n2 >= 12u && n2 <= 17u && hard > soft + 40, "pressed in, by itself or the channel's: it rolls, harder is louder");
        cc(119); um_byte(0x99), um_byte(38), um_byte(100); run_f(2); um_byte(0xA9), um_byte(38), um_byte(90); run_f(126);
        um_byte(0x89), um_byte(38), um_byte(0); run_f(4); cc(119);
        for (i = 0, n0 = 0; i < lp_cnt; i++) n0 += lp_ev[i].note == (38u | LP_PART);
        check(n0 >= 5u && !pz[0].on, "the roll is in the loop");
        trk[1].p[P_ATDST] = at0; cc(117); lp_clear(); lp_drop(); trk[1].p[P_LYMODE] = mode0; trk[1].p[P_LYCH] = lych0; run_f(4);
    }
    clear_all(); take();
    hits_clear();
    run_f(126u * 2u);
    check(hits[0] == 2u && hits[2] == 2u && hits[4] == 2u && hits[7] == 2u && !hits[1], "two times round: each note twice, no other");
    check(hits[0] == 2u && hits[2] == 2u && (hit_at[2][1] + 126u - hit_at[0][1]) % 126u >= 29u && (hit_at[2][1] + 126u - hit_at[0][1]) % 126u <= 34u, "as played: half a second apart, not on a grid");
    shot("loop-play-home");

    /* ---- layers ---- */
    btn(B_REC);
    check(song.rec && lp_n == 1u, "REC while it plays: layering, no empty layer yet");
    hits_clear();
    note(62, 10, 10);
    check(lp_n == 2u && !hits[1], "a note: the second layer; the loop does not play it again at once");
    shot("loop-layer");
    btn(B_REC);
    run_f(130);
    check(hits[1] == 1u && hits[0] >= 1u, "the next time round: both layers");
    btn(B_REC); note(71, 10, 0); btn(B_REC);
    check(lp_n == 3u, "a third layer");
    open_family(FAM_SEQ); run_f(20); shot("loop-3");
    combo(B_SEQ, B_OCTDN);
    check(lp_n == 2u && !strncmp(ui.msg, "LAYER OFF", 9), "SEQ + OCT-: the last layer off");
    combo(B_SEQ, B_OCTDN);
    hits_clear(); run_f(130);
    check(lp_n == 1u && !hits[1] && !hits[6] && hits[0], "again: only the first plays");
    combo(B_SEQ, B_OCTUP); combo(B_SEQ, B_OCTUP);
    hits_clear(); run_f(130);
    check(lp_n == 3u && hits[1] && hits[6], "SEQ + OCT+ twice: both back");
    combo(B_SEQ, B_OCTDN);
    btn(B_REC); note(69, 6, 4); btn(B_REC);
    combo(B_SEQ, B_OCTUP);
    hits_clear(); run_f(130);
    check(lp_n == 3u && hits[5] && !hits[6], "a new layer after an undo: the undone one is gone");
    down(B_SEQ); run_f(20); shot("loop-seq-held"); up(B_SEQ); run_f(4);

    /* ---- LEVEL, QUANT ---- */
    lp_level = 0; run_f(130); hits_clear(); run_f(130);
    check(!hits[0] && !hits[1], "LEVEL 0: the loop is silent");
    lp_level = 127;

    /* ---- PLAY, clear ---- */
    btn(B_PLAY); run_f(3);
    check(!song.playing && !gated() && lp_n == 3u, "PLAY: it stops, no note stays, the loop is kept");
    shot("loop-stop");
    hits_clear(); btn(B_PLAY); run_f(3);
    check(song.playing && hits[0] == 1u, "PLAY: from its top");
    down(B_REC); run_f(20); ppm("loop-clear-hold"); run_f(130); up(B_REC); run_f(3);
    check(lp_empty() && !song.rec && !strcmp(ui.msg, "LOOP CLEARED"), "REC held: cleared");
    run_f(20);
    check(!gated(), ".. no note stays");
    combo(B_SEQ, B_OCTUP);
    check(lp_n == 3u, "SEQ + OCT+: the whole loop back");

    /* ---- QUANT ---- */
    clear_all();
    btn(B_REC); note(60, 5, 29); note(64, 5, 30); note(67, 5, 22); note(72, 5, 22); btn(B_REC);
    lp_quant = 1;                                     /* 1/8 */
    hits_clear(); run_f(252);
    a = hits[0] > 1u ? hit_at[2][1] - hit_at[0][1] : 0;
    b = hits[0] > 1u ? hit_at[4][1] - hit_at[2][1] : 0;
    {   /* (the four starts, in eighths of the loop) */
        uint32_t loop = hit_at[0][1] - hit_at[0][0], e = 0, q;
        for (i = 0; i < 4u; i++) {
            static const uint8_t K[4] = {0, 2, 4, 7};
            q = (hit_at[K[i]][1] - hit_at[0][1]) % loop * 80u / loop % 10u;
            e += q > 1u && q < 9u;
        }
        check(a && b && !e, "QUANT 1/8: every note on an eighth");
        lp_quant = 0;
    }

    /* ---- a loop at a stop: REC, a note starts both ---- */
    clear_all(); take(); btn(B_PLAY); run_f(10);
    btn(B_REC);
    check(rec_wait && !song.playing, "stopped, REC: armed");
    hits_clear(); note(62, 5, 5);
    check(song.playing && song.rec && lp_n == 2u && hits[0] == 1u, "a note: the loop runs from its top, layering");
    btn(B_REC); run_f(60); hits_clear(); run_f(126);
    check(hits[1] == 1u && hits[0] == 1u && hit_at[1][0] == hit_at[0][0], "that note is at the loop's top");

    /* ---- PLAY drops a free take ---- */
    clear_all(); btn(B_REC); note(60, 10, 10); btn(B_PLAY); run_f(3);
    check(!ft_on && lp_empty() && !song.playing && !lp_cnt, "PLAY inside a free take: dropped");

    /* ---- on the clock ---- */
    clear_all(); btn(B_PLAY); run_f(150);
    btn(B_REC); note(60, 5, 60); note(64, 5, 60); note(67, 5, 90);
    check(lp_first && !ft_on, "the clock runs: the take is on it");
    shot("loop-take-clock");
    btn(B_REC); run_f(2);
    check(!lp_first && lp_len == 2u * LP_BAR && song.g[G_BPM] == 120 && lp_a0 % LP_BAR == 0u, ".. whole bars (2), the tempo stays");
    clear_all(); btn(B_PLAY); run_f(10); btn(B_REC); note(60, 5, 40); btn(B_PLAY); run_f(3);
    check(!song.playing && lp_n == 1u && lp_len == LP_BAR && !lp_first, "STOP inside such a take: it is kept");

    /* ---- a note held over the loop's end; one longer than the loop ---- */
    clear_all(); take();
    while (lp_pos() < lp_len * 9u / 10u) run_f(1);
    btn(B_REC); note(62, 40, 2); btn(B_REC);
    hits_clear(); run_f(300);
    check(hits[1] >= 2u && lp_ev[4].d < lp_len, "a note over the loop's end comes round whole");
    btn(B_REC); note(65, 200, 2); btn(B_REC); run_f(10);
    check(lp_ev[5].d <= lp_len, "a note longer than the loop: as long as the loop");
    btn(B_PLAY); run_f(3);
    check(!gated(), "STOP: nothing stays");

    {   /* the bars on top: the sound itself, not the volume knob */
        uint32_t was = song.master_q12;
        int32_t full, low, off;
        fm1_in.notes = 1u << k_of(60); song.master_q12 = 4092; run_f(30); full = gauge.px[0];
        song.master_q12 = 200; run_f(30); low = gauge.px[0];
        song.master_q12 = 0; run_f(30); off = gauge.px[0];
        {   /* its colours, dark and light */
            uint32_t th;
            for (th = 0; th < 2u; th++) {
                static const int32_t V[3] = {8, 13, 16};
                for (i = 0; i < 3u; i++) {
                    theme_light = (uint8_t)th;
                    gauge.px[0] = gauge.px[1] = V[i];
                    cv_begin(240, 24, C_BLACK);
                    gauge_draw(GAUGE_X, GAUGE_Y);
                    check(cv_px[6u * 240u + GAUGE_X + 17u] == swap16(VU_GRN) && (V[i] < 12) == (cv_px[6u * 240u + GAUGE_X + 26u] != swap16(VU_YEL)) && (V[i] < 15) == (cv_px[6u * 240u + GAUGE_X + 28u] != swap16(VU_RED)), "the level bars: green, yellow, red");
                }
            }
            theme_light = 0; ui.force = 1;
        }
        fm1_in.notes = 0; song.master_q12 = was; run_f(60);
        printf("meter: %d full volume, %d low, %d at 0\n", full, low, off);
        check(full > 2 && low > 2 && off > 2 && abs(full - low) <= 2 && abs(full - off) <= 2, "the level bars do not follow the volume");
    }

    /* ---- the arp: its notes, as heard ---- */
    clear_all(); trk[0].p[P_AMODE] = 1; run_f(3);
    btn(B_REC);
    fm1_in.notes = 1u << k_of(60) | 1u << k_of(64); run_f(122); fm1_in.notes = 0; run_f(1);
    btn(B_REC);
    run_f(20);
    b = 0;
    for (i = 0; i < lp_cnt; i++)
        b += lp_ev[i].d == LP_OPEN || lp_ev[i].d > LP_TPB;
    printf("arp: %u notes, %u odd, len %u\n", lp_cnt, b, lp_len);
    check(lp_cnt >= 10u && !b, "the arp in a take: its notes, each its own length");
    trk[0].p[P_AMODE] = 0; run_f(3); hits_clear(); run_f(126);
    check(hits[0] + hits[2] >= 10u, ".. and they play with the arp off");

    /* ---- the player's note wins ---- */
    clear_all(); take();
    fm1_in.notes = 1u << k_of(64); run_f(200);
    for (a = 0, i = 0; i < NVOICE; i++)
        a += trk[0].v[i].active && trk[0].v[i].gate && trk[0].v[i].note == 64;
    check(a == 1u, "a key held on a note of the loop: it goes on sounding, once");
    fm1_in.notes = 0; run_f(3);

    /* ---- no room ---- */
    clear_all(); take();
    for (i = 0; i < 20u; i++) { btn(B_REC); note(62, 2, 1); btn(B_REC); }
    check(lp_n == LP_LAYERS, "more layers than there are: the last one takes them");
    open_family(FAM_SEQ); shot("loop-full");
    btn(B_REC);
    for (i = 0; i < 2000u; i++) note(53u + i % 27u, 1, 0);
    check(lp_cnt == LP_MAX, "more notes than there is room for: the first 1920 are kept");
    shot("loop-max"); btn(B_REC); run_f(200); btn(B_PLAY); run_f(3);
    check(!gated(), ".. and nothing stays");

    {   /* ---- a whole song: a free take of 5 minutes, and one on the clock; every note once each time round, on time ---- */
        static uint32_t want[400]; uint32_t n, m, free, len, mx = 0, late;
        for (free = 0; free < 2u; free++) {
            clear_all(); song.g[G_BPM] = 120; lp_quant = 0;
            if (!free) { btn(B_PLAY); run_f(3); }
            btn(B_REC); n = 0;
            for (m = 0; m < 300u && (ft_on || lp_first || !m); m++) { n++; note(60u + m % 12u, 20, 42); }   /* one a second (62 frames and a half) */
            check(free ? ft_on != 0 : lp_first != 0, "5 minutes: the take still runs");
            if (free) shot("loop-song-take");
            btn(B_REC); run_f(40); len = lp_len;
            printf("song: %s: %u notes, %u bars, %d BPM, steps 1/%u\n", free ? "free" : "clock", lp_cnt, lp_len / LP_BAR, song.g[G_BPM], 1u << ft_sh);
            check(lp_cnt == n && len >= 140u * LP_BAR && len <= 160u * LP_BAR && song.g[G_BPM] == 120, "5 minutes: whole bars, the tempo stays");
            for (m = 0, late = 0; m < n; m++) {
                int32_t at = (int32_t)(m * (lp_ev[n - 1u].t - lp_ev[0].t) / (n - 1u)), d = (int32_t)(lp_ev[m].t - lp_ev[0].t) - at;
                late += (uint32_t)abs(d) > 4u;
            }
            printf("song: %u notes more than 10 ms off\n", late);
            check(!late, ".. every note where it was played");
            btn(B_REC); note(76, 30, 5); btn(B_REC);                            /* one on top, once in 5 minutes */
            check(lp_n == 2u && lp_cnt == n + 1u, ".. a layer on it");
            memset(want, 0, sizeof want);
            {   uint32_t had = 0, top = 0, f, e = 0, was_on[128] = {0};
                btn(B_PLAY); run_f(3); btn(B_PLAY); (void)had;
                for (f = 0; f < 300u * 64u && song.playing; f++) {
                    uint32_t k;
                    run_f(1);
                    if (f > 100u && lp_pos() < top) break;      /* (once round) */
                    top = lp_pos();
                    for (k = 0; k < LP_ACT; k++) if (lp_act[k].on && !was_on[lp_act[k].note & 127u]) was_on[lp_act[k].note & 127u] = 1, e++;
                    for (k = 0; k < 128u; k++) if (was_on[k] && !lp_has(k)) was_on[k] = 0;
                    if (f == 5000u) shot(free ? "loop-song" : "loop-song2");
                }
                mx = e;
            }
            printf("song: %u starts heard of %u\n", mx, n + 1u);
            check(mx == n + 1u, ".. it plays each of them once");
            btn(B_PLAY); run_f(3); check(!gated(), ".. STOP: nothing stays");
        }
        clear_all(); song.g[G_BPM] = 120;
        {   /* the lengths a free take makes */
            static const struct { uint16_t s10, bpm, bars; } W[] = {{80, 120, 4}, {160, 120, 8}, {240, 120, 12}, {320, 120, 16}, {600, 120, 30}, {3000, 120, 150}, {3200, 240, 160}, {202, 120, 8}, {42, 120, 2}};
            for (i = 0; i < sizeof W / sizeof W[0]; i++) {
                uint32_t bpm = 0, b1; song.g[G_BPM] = (int16_t)W[i].bpm;
                b1 = ft_fit((uint32_t)W[i].s10 * (FS / CTL) / 10u, &bpm);
                printf("fit: %u.%u s at %u: %u bars at %u\n", W[i].s10 / 10u, W[i].s10 % 10u, W[i].bpm, b1, bpm);
                check(b1 == W[i].bars && bpm >= 40u && bpm <= 240u, "a free take's bars");
            }
            song.g[G_BPM] = 120;
        }
    }

    {   /* the page with a song of four tracks in it: 128 bars */
        static const uint8_t CH[4][3] = {{57, 60, 64}, {53, 57, 60}, {55, 60, 64}, {55, 59, 62}};
        uint32_t bar, l = 0, q;
        clear_all(); lp_drop();
#define EV(l_, t_, d_, n_) (lp_ev[lp_cnt] = (lp_ev_t){.t = (t_), .note = (n_), .vel = 100, .lay = (l_)}, lp_dur_set(&lp_ev[lp_cnt], (d_)), lp_cnt++)
        for (l = 0; l < 4u; l++)
            for (bar = l == 0u ? 0u : l * 16u; bar < 128u - l * 4u; bar++) {
                uint32_t t = bar * LP_BAR, c = bar % 4u;
                if (l == 2u && bar / 16u % 2u) continue;
                if (l == 0u) for (q = 0; q < 3u; q++) EV(l, t, 700u, CH[c][q]);
                if (l == 1u) for (q = 0; q < 4u; q++) EV(l, t + q * 192u, 150u, CH[c][0] - 12u);
                if (l == 2u) for (q = 0; q < 4u; q++) EV(l, t + q * 192u + 96u, 90u, CH[c][q % 3u] + 12u + q);
                if (l == 3u) for (q = 0; q < 2u; q++) EV(l, t + q * 384u, 60u, 60u + q);
            }
        lp_len = 128u * LP_BAR; lp_link(); lp_n = lp_top = 4;
        printf("song page: %u notes\n", lp_cnt); check(lp_cnt < LP_MAX, "a song of four tracks fits");
        btn(B_PLAY); clk_beat += 4u * 52u + 1u; lp_last = lp_clock(); open_family(FAM_SEQ); run_f(20); shot("loop-song4");
        {   /* SEQ + PRESETS: through it, playing and stopped */
            uint32_t p0, p1, h, c0; int32_t step[] = {1, 1, -1, -3, 5, -60, 40};
            for (i = 0; i < sizeof step / sizeof step[0]; i++) {
                p0 = lp_pos(); c0 = lp_clock(); lp_seek(step[i]); run_f(1); p1 = lp_pos();
                h = (p0 + lp_len * 2u + (uint32_t)(step[i] * (int32_t)LP_BAR) + (lp_clock() - c0)) % lp_len;
                check(p1 == h, "SEQ + PRESETS, playing: whole bars on or back, in time");
                run_f(2); check(lp_has(64) || lp_has(60) || lp_has(62), ".. the chord that lasts there sounds");
                for (a = 0, q = 0; q < NVOICE; q++) a += trk[0].v[q].active && trk[0].v[q].gate;
                check(a <= 8u, ".. nothing of the place before stays");
            }
            btn(B_PLAY); run_f(3); check(!gated() && !lp_pos(), ".. STOP: nothing stays, back at the top");
            lp_seek(37); check(lp_pos() == 37u * LP_BAR, "stopped: PLAY's place moves"); run_f(2); shot("loop-seek");
            lp_seek(-40); check(lp_pos() == 125u * LP_BAR, ".. back over the top"); lp_seek(-88);
            btn(B_PLAY); run_f(2); check(lp_pos() >= 37u * LP_BAR && lp_pos() < 37u * LP_BAR + 60u, "PLAY starts there"); check(lp_has(CH[1][0]), ".. with its chord");
            btn(B_PLAY); run_f(3); btn(B_PLAY); run_f(2); check(lp_pos() < 60u, "PLAY again: from the top");
            /* by hand: SEQ held, PRESETS turned; the page does not change, no other sound */
            {   uint32_t pg = ui.page, pr = trk[0].preset, e; fm1_in.buttons |= 1u << panel.btn[B_SEQ]; run_f(5); p0 = lp_pos(); e = panel.enc[EN_PRESET];
                encs[e] += panel.dir[EN_PRESET]; run_f(2); p1 = lp_pos(); shot("loop-seek-held"); fm1_in.buttons = 0; run_f(5);
                printf("seek: %u -> %u\n", p0, p1); check(p1 - p0 >= LP_BAR && p1 - p0 < LP_BAR + 60u && ui.page == pg && trk[0].preset == pr, "SEQ held, PRESETS one click: one bar"); }
            btn(B_REC); run_f(5); note(76, 5, 3); lp_seek(2); run_f(3); btn(B_REC); check(lp_n == 5u, "moved while a layer is recorded: it goes on");
        }
        {   /* SEQ's other pages: TRACK (MUTE SOLO PITCH), TIME (PLACE, the count-in) */
            uint32_t pg, p0; int16_t *vp; const param_desc_t *d;
            ui.home = 0; pg = page_first(FAM_SEQ); ui.page = pg + 1u; page_entered(); lp_sel = 0; run_f(3);
            check(loop_track_page() && loop_sel() == lp_n, "TRACK: it is about the newest track until one is picked"); shot("seq-track");
            loop_pick(-1); loop_pick(-1); loop_pick(-1); loop_pick(-1); loop_pick(-1); loop_pick(-1); loop_pick(-1); check(loop_sel() == 1u, "TRACK: never KEYS");
            for (i = 0, a = 0; i < lp_cnt; i++) if (lp_ev[i].lay == 0 && lp_part(&lp_ev[i]) == 0) a = 1;
            check(a, "(track 1 is the instrument's)");
            lp_seek(4); run_f(3); check(gated(), "(it plays)"); q = 0; for (i = 0; i < LP_ACT; i++) q += lp_act[i].on && lp_act[i].lay == 0;
            check(q > 0, "(track 1 sounds)");
            edit_param(3, 12); run_f(2); check(lp_pit[0] == 12, "PITCH up an octave"); lp_seek(1); run_f(3);
            for (i = 0, a = 0; i < LP_ACT; i++) if (lp_act[i].on && lp_act[i].lay == 0) { uint32_t n = lp_act[i].note & 127u, hit = 0, j; for (j = 0; j < lp_cnt; j++) hit |= lp_ev[j].lay == 0 && (lp_ev[j].note & 127u) + 12u == n; a += !hit; }
            check(!a, ".. the notes sound an octave up");
            edit_param(1, 1); run_f(3); check(lp_mute == 1u && !lp_lev(0), "MUTE"); lp_seek(1); run_f(3); q = 0; for (i = 0; i < LP_ACT; i++) q += lp_act[i].on && lp_act[i].lay == 0; check(!q, ".. it starts no notes"); shot("seq-mute");
            edit_param(1, -1); run_f(3); q = 0; for (i = 0; i < LP_ACT; i++) q += lp_act[i].on && lp_act[i].lay == 0; check(q > 0 && !lp_mute, "MUTE off: what lasts there sounds at once");
            edit_param(2, 1); run_f(3); check(lp_solo == 1u && lp_lev(0) && !lp_lev(1), "SOLO: only this one"); shot("seq-solo"); edit_param(2, -1); run_f(3); check(!lp_solo && lp_lev(1), "SOLO off: all");
            lp_mute = 0; lp_pit[0] = 0;
            ui.page = pg + 2u; page_entered(); run_f(3); d = page_desc(cur_page(), 0, &vp); check(d && d->max == (int32_t)(lp_len / LP_BAR) && *vp == (int16_t)(1u + lp_pos() / LP_BAR), "TIME: PLACE is the bar"); p0 = lp_pos() / LP_BAR; edit_param(0, 1); run_f(2);
            check(lp_pos() / LP_BAR == p0 + 1u, ".. a click: the next bar"); shot("seq-time");
            ui.page = pg; page_entered(); run_f(3); shot("seq-loop");
            fm1_in.buttons |= 1u << panel.btn[B_SEQ]; run_f(20); encs[panel.enc[EN_ALGO]] += panel.dir[EN_ALGO]; p0 = loop_sel(); run_f(2); check(loop_sel() == p0 + 1u || p0 == lp_n, "SEQ held + ALGORITHM: the next track"); shot("held-seq"); fm1_in.buttons = 0; run_f(5);
            { static const uint8_t B[] = {B_FX, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP}; char nm[16]; for (i = 0; i < sizeof B; i++) { fm1_in.buttons |= 1u << panel.btn[B[i]]; run_f(25); sprintf(nm, "held-%u", i); shot(nm); if (B[i] == B_HOME) { encs[panel.enc[EN_K1]] += 1; run_f(3); shot("held-home-knob"); } fm1_in.buttons = 0; run_f(6); } }
            go_home(); run_f(3);
        }
        btn(B_PLAY); run_f(3); check(!gated(), ".. STOP: nothing stays"); clear_all();
    }

    /* ---- another sound: what is recorded keeps its own ---- */
    {
        track_t *t = &trk[0], *l = &trk[1];
        uint32_t e0, e1 = ENGI_JUNO, e2 = ENGI_STRINGS, n0, n1, k;
        int16_t p0[P_COUNT];
        pads_used = 0; trk[2].p[P_PDMODE] = PD_NEW;
        l->p[P_LYMODE] = LY_OFF;
        clear_all(); lp_drop(); set_engine_of(t, 0u); run_f(30);
        t->p[P_E0] = 77; t->p[P_LEVEL] = 90;                               /* (edited: kept as it is) */
        take();
        e0 = t->eng_req; memcpy(p0, t->p, sizeof p0);
        set_engine_of(t, e1); run_f(30);
        check(l->p[P_LYMODE] == LY_LOOP && l->eng_req == e0 && l->p[P_E0] == 77 && l->p[P_LEVEL] == 90 && t->eng_req == e1,
              "another synth: the loop keeps its sound, edits and level; the keys have the new one");
        for (n0 = n1 = 0, k = 0; k < 126u; k++) {
            run_f(1);
            for (i = 0; i < NVOICE; i++)
                n0 += t->v[i].active && t->v[i].gate, n1 += l->v[i].active && l->v[i].gate;
        }
        check(!n0 && n1 > 20u, ".. the loop is heard with it alone");
        fm1_in.notes = 1u << k_of(65); run_f(4);
        check(held_on(0, 65) && !held_on(1, 65), ".. a key plays the new sound alone");
        fm1_in.notes = 0; run_f(3);
        apply_preset_to(t, 1); run_f(3); apply_preset_to(t, 2); run_f(3);
        check(l->eng_req == e0 && l->p[P_E0] == 77, "looking through the sounds: the loop's stays");
        btn(B_REC); note(62, 10, 5); btn(B_REC); run_f(3);
        for (n0 = n1 = 0, i = 0; i < lp_cnt; i++)
            lp_ev[i].note & LP_PART ? n1++ : n0++;
        check(n0 == 1u && n1 == 4u && lp_n == 2u, "a layer with the new sound: the loop holds both");
        for (n0 = n1 = 0, k = 0; k < 252u; k++) {
            run_f(1);
            n0 |= held_on(0, 62) | held_on(1, 62) << 1;
            n1 |= held_on(1, lp_ev[0].note & 127u) | held_on(0, lp_ev[0].note & 127u) << 1;
        }
        check(n0 == 1u && n1 == 1u, ".. each recording on its own sound");
        open_family(FAM_SEQ); shot("loop-two"); go_home(); run_f(2);
        {   /* the midi channel of the layer is nobody's here */
            um_byte(0x91), um_byte(74), um_byte(100); run_f(3);
            check(held_on(0, 74) && !held_on(1, 74), "a MIDI keyboard on channel 2 plays the new sound, not the loop's");
            um_byte(0x81), um_byte(74), um_byte(0); run_f(3);
        }
        set_engine_of(t, e2); run_f(20);
        check(l->eng_req == e0 && t->eng_req == e2, "a third sound: the first is kept");
        check(trk[3].eng_req == e1 && trk[2].eng_req == ENGI_DRUMS && trk[2].p[P_PDMODE] != PD_LOOP, ".. (its synth in the loop's own part; the pads keep their drums)");
        btn(B_PLAY); run_f(60);
        btn(B_PLAY); run_f(10);
        layer_swap(); run_f(40);
        check(t->eng_req == e0 && l->eng_req == e2 && t->p[P_E0] == 77, "SWAP: the first sound is on the keys again");
        for (n0 = n1 = 0, k = 0; k < 252u; k++) {
            run_f(1);
            n0 |= held_on(3, 62) | (held_on(0, 62) | held_on(1, 62)) << 1;
            n1 |= held_on(0, lp_ev[0].note & 127u) | held_on(1, lp_ev[0].note & 127u) << 1;
        }
        check(n0 == 1u && n1 == 1u, ".. and every recording still plays as before");
        btn(B_PLAY); run_f(30);
        check(!gated(), ".. STOP: nothing stays");

        clear_all(); lp_drop(); l->p[P_LYMODE] = LY_OFF; set_engine_of(t, 0u); run_f(30);
        take(); btn(B_PLAY); run_f(5); lp_clear(); set_engine_of(t, e1); run_f(20);
        check(lp_redo() && lp_n == 1u && lp_ev[0].note & LP_PART && l->eng_req == 0u, "cleared, another sound, redo: it comes back with its own");
        clear_all(); take(); btn(B_PLAY); run_f(5);
        for (n1 = 0, i = 0; i < lp_cnt; i++) n1 += (lp_ev[i].note & LP_PART) != 0;
        check(!n1 && lp_cnt == 4u, "a new loop: on the sound played now");
        set_engine_of(t, e2); run_f(20);
        check(l->eng_req == e1, ".. and that one is kept next");

        clear_all(); lp_drop(); l->p[P_LYMODE] = LY_OFF; lp_follow = 1; take(); e0 = t->eng_req;
        set_engine_of(t, e1); run_f(20);
        check(l->p[P_LYMODE] == LY_OFF && !(lp_ev[0].note & LP_PART), "SOUND NEW: the loop plays the new sound, as before");
        lp_follow = 0; l->p[P_LYMODE] = LY_LAYER; set_engine_of(t, e2); run_f(20);
        check(l->p[P_LYMODE] == LY_LAYER && !(lp_ev[0].note & LP_PART), "the player's LAYER is left alone");
        l->p[P_LYMODE] = LY_OFF;

        /* the sound changed inside a take, a key down */
        clear_all(); lp_drop(); btn(B_REC); note(60, 10, 10);
        fm1_in.notes = 1u << k_of(64); run_f(10); set_engine_of(t, e1); run_f(10); fm1_in.notes = 0; run_f(10);
        note(67, 10, 20); btn(B_REC); run_f(20);
        for (n0 = n1 = 0, i = 0; i < lp_cnt; i++)
            lp_ev[i].d == LP_OPEN ? n0 += 100u : lp_ev[i].note & LP_PART ? n1++ : n0++;
        check(n1 == 2u && n0 == 1u, "changed inside a take: before it the one sound, after it the other");
        run_f(150); btn(B_PLAY); run_f(30);
        for (n1 = 0, i = 0; i < NVOICE; i++) n1 += l->v[i].active && l->v[i].gate;
        check(!gated() && !n1, ".. nothing stays");
    }
    {   /* ---- tracks: each its level and its synth ---- */
        track_t *t = &trk[0];
        uint32_t k, n[4], e; int32_t pk[4] = {0}, v0;
        clear_all(); lp_drop(); trk[1].p[P_LYMODE] = LY_OFF; run_f(3);
        check(trk[2].eng_req == ENGI_DRUMS && trk[2].p[P_PDMODE] == PD_ON, "the loop gone: the pads have their drums again");
        set_engine_of(t, ENGI_JUNO); run_f(30); take();
        btn(B_REC); note(62, 10, 5); btn(B_REC); run_f(3);
        go_home(); go_home(); open_family(FAM_SEQ); run_f(2);
        check(loop_page() && !loop_sel(), "the LOOP page: the keys first");
        edit_alg(1); check(loop_sel() == 1u, "ALGORITHM: track 1"); edit_alg(1); edit_alg(1);
        check(loop_sel() == 2u, ".. 2, and no further"); run_f(2); shot("loop-track");
        /* its level: the sound's, not the velocity's */
        for (e = 0; e < 4u; e++) {
            static const int16_t L[4] = {127, 64, 13, 0};
            int16_t *vp; (void)syn_desc(X_LPLEV, &vp); *vp = L[e]; run_f(20);
            for (k = 0, v0 = 0; k < 252u; k++) {
                run_f(1);
                for (i = 0; i < NVOICE; i++)
                    if (t->v[i].active && t->v[i].note == 62) { pk[e] = t->v[i].env_out > pk[e] ? t->v[i].env_out : pk[e]; v0 = t->v[i].vel; }
            }
            if (e == 1u) n[0] = (uint32_t)v0; if (!e) n[1] = (uint32_t)v0;
        }
        printf("track level 127, 64, 13, 0: %d %d %d %d\n", (int)pk[0], (int)pk[1], (int)pk[2], (int)pk[3]);
        check(n[0] == n[1] && abs(pk[1] * 127 / 64 - pk[0]) < pk[0] / 20 && abs(pk[2] * 127 / 13 - pk[0]) < pk[0] / 10 && !pk[3], "a track's level: its sound's, played as hard as before; 0 is silent");
        check(lp_lvl[0] == 127 && lp_level == 127, ".. the other track's and the loop's stay");
        lp_lvl[1] = 127;
        /* its synth */
        { int16_t *vp; const param_desc_t *d = syn_desc(X_LPSYN, &vp); int16_t was = *vp; *vp = (int16_t)(was ? was - 1 : was + 1); (void)d; syn_changed(X_LPSYN, vp); }
        run_f(30);
        check(t->eng_req == ENGI_JUNO && loop_trk() != t && loop_trk()->eng_req != ENGI_JUNO && lp_part(&lp_ev[0]) == 0u, "KNOB 4: track 2 has another synth, track 1 and the keys do not");
        e = loop_trk()->preset; loop_sound(1); run_f(20);
        check(loop_trk()->preset == (e + 1u) % ENGINES[loop_trk()->eng_req]->npresets && t->eng_req == ENGI_JUNO, "PRESETS: its next sound");
        edit_alg(-1); { int16_t *vp; (void)syn_desc(X_LPSYN, &vp); *vp = 0; syn_changed(X_LPSYN, vp); } run_f(30);
        check(lp_part(&lp_ev[0]) != 0u && lp_part(&lp_ev[0]) != lp_part(&lp_ev[lp_cnt - 1u]), "track 1 too: three synths");
        for (n[0] = n[1] = n[2] = n[3] = 0, k = 0; k < 252u; k++) { run_f(1); for (e = 0; e < 4u; e++) for (i = 0; i < NVOICE; i++) n[e] += trk[e].v[i].active && trk[e].v[i].gate; }
        check(!n[0] && n[1] && n[3] && !n[2] && trk[2].eng_req == ENGI_DRUMS, ".. both heard, the keys' synth free");
        run_f(2); shot("loop-three");
        /* a third: the pads' part; no fourth */
        edit_alg(-1); btn(B_REC); note(65, 10, 5); btn(B_REC); run_f(3); set_engine_of(t, ENGI_STRINGS); run_f(20);
        check(lp_n == 3u && lp_part(&lp_ev[lp_cnt - 1u]) == 2u && trk[2].p[P_PDMODE] == PD_LOOP && trk[2].eng_req == ENGI_JUNO, "a third recording: the pads lend their part last");
        btn(B_REC); note(69, 10, 5); btn(B_REC); run_f(3);
        for (n[0] = n[1] = n[2] = n[3] = 0, k = 0; k < 252u; k++) { run_f(1); for (e = 0; e < 4u; e++) for (i = 0; i < NVOICE; i++) n[e] += trk[e].v[i].active && trk[e].v[i].gate; }
        check(n[0] && n[1] && n[2] && n[3] && trk[0].eng_req != trk[1].eng_req && trk[1].eng_req != trk[3].eng_req && trk[3].eng_req != trk[2].eng_req, "four recordings, four synths, all heard");
        run_f(2); shot("loop-four");
        set_engine_of(t, ENGI_ACID); run_f(20);
        check(lp_n == 4u && lp_part(&lp_ev[lp_cnt - 1u]) == 0u, "no part left: the newest follows the keys");
        /* the same sound again shares its part */
        clear_all(); lp_drop(); run_f(3); trk[1].p[P_LYMODE] = LY_OFF; set_engine_of(t, 0u); run_f(30); take(); set_engine_of(t, ENGI_JUNO); run_f(20); set_engine_of(t, 0u); run_f(20);
        btn(B_REC); note(62, 10, 5); btn(B_REC); run_f(3); set_engine_of(t, ENGI_JUNO); run_f(20);
        check(lp_part(&lp_ev[0]) == 1u && lp_part(&lp_ev[lp_cnt - 1u]) == 1u && trk[2].eng_req == ENGI_DRUMS, "the same sound again: one part for both");
        /* pads in use: not lent */
        pads_used = 1; btn(B_REC); note(62, 10, 5); btn(B_REC); run_f(3); set_engine_of(t, ENGI_STRINGS); run_f(20);
        check(trk[2].eng_req == ENGI_DRUMS && trk[2].p[P_PDMODE] == PD_ON, "pads played: they keep their drums"); pads_used = 0;
        clear_all(); lp_drop(); run_f(3); trk[1].p[P_LYMODE] = LY_OFF; lp_sel = 0; go_home();
    }
    {   /* sounds, swaps, undo, takes at random while it plays */
        uint32_t s = 7, bad = 0, j, k;
        static const uint8_t E[6] = {0, ENGI_JUNO, ENGI_STRINGS, ENGI_FMX, ENGI_HYBRID, ENGI_ACID};
        for (j = 0; j < 2500u; j++) {
            s = s * 1664525u + 1013904223u;
            k = s >> 27;
            if (k < 3u) btn(B_REC);
            else if (k == 3u) btn(B_PLAY);
            else if (k == 4u) combo(B_SEQ, (s >> 9) & 1u ? B_OCTDN : B_OCTUP);
            else if (k < 8u) set_engine_of(&trk[0], E[(s >> 8) % 6u]);
            else if (k == 8u) apply_preset_to(&trk[0], (s >> 8) & 3u);
            else if (k == 9u) layer_swap();
            else if (k == 10u) trk[1].p[P_LYMODE] = (int16_t)((s >> 8) % 5u), part_let_go(1);
            else if (k == 11u) song.g[G_FXKEEP] = (int16_t)((s >> 8) & 1u);
            else if (k == 12u) { lp_sel = (uint8_t)((s >> 8) % 4u); if (loop_sel()) { if (s & 0x8000u) loop_sound(1); else { track_t *q = loop_own(); if (q) set_engine_of(q, E[(s >> 10) % 6u]); } } }
            else if (k == 13u) lp_lvl[(s >> 8) % 4u] = (int16_t)((s >> 12) & 127u);
            else { fm1_in.notes ^= 1u << ((s >> 8) % 27u); run_f(1 + (s >> 16) % 4u); }
            bad += lp_cnt > LP_MAX || lp_n > lp_top || lp_top > LP_LAYERS;
        }
        fm1_in.notes = 0; run_f(3);
        if (ft_on || song.playing) btn(B_PLAY);
        run_f(60);
        for (k = 0, i = 0; i < NVOICE; i++)
            k += (trk[3].v[i].active && trk[3].v[i].gate) || (trk[1].v[i].active && trk[1].v[i].gate) || (trk[2].v[i].active && trk[2].v[i].gate) || (trk[0].v[i].active && trk[0].v[i].gate);
        check(!bad && !k && !song.playing, "2500 random sounds, swaps, modes, takes: whole, and nothing stays sounding");
        song.g[G_FXKEEP] = 0; trk[1].p[P_LYMODE] = LY_OFF; lp_drop(); set_engine_of(&trk[0], 0u); run_f(30);
    }

    /* ---- random buttons and keys: never a stuck note, never out of its room ---- */
    {
        uint32_t s = 1, bad = 0, j;
        static const uint8_t B[5] = {B_REC, B_PLAY, B_SEQ, B_OCTDN, B_OCTUP};
        clear_all();
        for (j = 0; j < 3000u; j++) {
            s = s * 1664525u + 1013904223u;
            if ((s >> 28) < 3u) btn(B[(s >> 8) % 5u]);
            else if ((s >> 28) == 3u) combo(B_SEQ, (s >> 9) & 1u ? B_OCTDN : B_OCTUP);
            else if ((s >> 28) == 4u) lp_quant = (int16_t)((s >> 8) % 6u);
            else { fm1_in.notes ^= 1u << ((s >> 8) % 27u); run_f(1 + (s >> 16) % 6u); }
            bad += lp_cnt > LP_MAX || lp_n > lp_top || lp_top > LP_LAYERS || (lp_n && !ft_on && !lp_first && !lp_len);
            for (i = 0; i < lp_cnt; i++)
                bad += lp_len && !lp_first && lp_ev[i].t >= lp_len;
        }
        fm1_in.notes = 0; run_f(2);
        if (ft_on || song.playing) btn(B_PLAY);
        run_f(5);
        check(!bad, "3000 random presses: the loop stays whole");
        check(!gated() && !song.playing, ".. and nothing stays sounding");
    }
    /* COUNT (SEQ > TIME): REC, PLAY: a bar of clicks, then the take starts on the clock; with an empty loop too */
    {
        uint32_t f, n0;
        for (n0 = 0; n0 < 2u; n0++) {
            clear_all();
            if (n0)
                take(), btn(B_PLAY), run_f(20);
            rec_count = 1;
            btn(B_REC);
            check(rec_wait && !song.playing, n0 ? "COUNT, a loop there: REC waits" : "COUNT, an empty loop: REC waits");
            btn(B_PLAY);
            check(ci_on && !song.playing, ".. PLAY counts first");
            for (f = 0; f < 400u && ci_on; f++)
                run_f(1);
            check(f > 90u && f < 150u, ".. for one bar (2 s at 120)");
            check(song.playing && song.rec, ".. then it records");
            btn(B_PLAY), run_f(20);
            check(!song.playing && !ci_on && !song.rec, ".. and PLAY stops it");
        }
        rec_count = 0;
        clear_all();
    }
    printf("looper: %d failed\n", fails);
    return fails != 0;
}
