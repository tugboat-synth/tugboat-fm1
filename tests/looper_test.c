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
    check(!strcmp(cur_page()->title, "LOOP") && fam_pages(FAM_SEQ, (uint8_t[24]){0}, 24, &a) == 1u, "SEQ has one page: LOOP");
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
    for (i = 0; i < 700u; i++) note(53u + i % 27u, 1, 0);
    check(lp_cnt == LP_MAX, "more notes than there is room for: the first 512 are kept");
    btn(B_REC); run_f(200); btn(B_PLAY); run_f(3);
    check(!gated(), ".. and nothing stays");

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
    printf("looper: %d failed\n", fails);
    return fails != 0;
}
