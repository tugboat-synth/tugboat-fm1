/* SPDX-License-Identifier: GPL-3.0-only */
/* Playing and changing things at the wrong moment (26.1), on the harness of tests/ui_pages_test.c: a take that starts a
 * little early, aftertouch rolls of chords, a layer or pad note held while its way in changes, overlapping MIDI chords
 * with HOLD, a stick that is up while a sound is stored or an UNDO comes, lost MIDI, sounds of synths taken off. */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"

static void m3(uint32_t a, uint32_t b, uint32_t c) { um_byte(a); um_byte(b); um_byte(c); }
static uint32_t gated(uint32_t ti)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[ti].v[i].active && trk[ti].v[i].gate;
    return n;
}
static void kd(uint32_t n) { fm1_in.notes |= 1u << (n - 53u); }
static void ku(uint32_t n) { fm1_in.notes &= ~(1u << (n - 53u)); }
static void reset(void)
{
    uint32_t i;
    fm1_in.notes = 0; fm1_in.buttons = 0; transport_req = 2; frames(2); panic_req = 15;
    for (i = 0; i < 3u; i++) { track_defaults(&trk[i]); set_engine_of(&trk[i], 0); trk[i].p[P_SUS] = 127; trk[i].p[P_VOICE] = V_POLY; }
    frames(30); lp_clear(); lp_drop(); song.rec = 0; rec_wait = 0; song.g[G_BPM] = 120;
    memset(lay_live, 0, sizeof lay_live);
    go_home(); frames(3);
}
static void t_early(void)                            /* PLAY, REC, the first note up to 1/8 bar before the bar line */
{
    int32_t d; uint32_t bad = 0;
    for (d = -18; d <= 6; d += 6) {
        reset(); tap(B_PLAY); while (clk_beat != 2) frame();
        tap(B_REC);
        while (lp_clock() < (uint32_t)(4 * 192 + d * 3)) frame();
        kd(60); frames(6); ku(60); frames(20);
        bad += !song.rec || lp_len;
        tap(B_REC); frames(3);
        bad += lp_len != LP_BAR;
    }
    check(!bad, "REC on the clock: a first note a little early does not end the take");
}
static void t_roll(void)
{
    uint32_t k, bad = 0;
    for (k = 0; k < 2u; k++) {
        reset(); trk[0].p[P_ATDST] = MD_ROLL; trk[0].p[P_SCALE] = 1; trk[0].p[k ? P_QUANT : P_CHORD] = 1;
        m3(0x90, 61, 100); frames(2);
        um_byte(0xD0); um_byte(100); frames(60); um_byte(0xD0); um_byte(0);
        m3(0x80, 61, 0); frames(60);
        bad += gated(0);
    }
    check(!bad, "AFTERTOUCH = ROLL with CHORD or QUANT: nothing stays after the key");
}
static void t_held(void)                              /* the layer's channel, the pads: held while the way in changes */
{
    uint32_t k, bad = 0;
    for (k = 0; k < 5u; k++) {
        int16_t v = 0;
        uint32_t ti = k < 2u ? 1u : 2u, n = 60;
        reset(); PADS->p[P_PDMODE] = PD_OFF; trk[1].p[P_LYMODE] = LY_OFF;
        if (ti == 1u) { trk[1].p[P_LYMODE] = LY_MULTI; trk[1].p[P_LYCH] = 2; m3(0x91, n, 100); }
        else { n = 38; PADS->eng_req = PADS->engine = 0; PADS->p[P_PDMODE] = PD_ON; PADS->p[P_PDCH] = 10; m3(0x99, n, 100); }
        frames(3); bad += !gated(ti);
        if (k == 0) { trk[1].p[P_LYCH] = v = 3; syn_changed(X_LYSPLIT, &v); }
        if (k == 1) { trk[1].p[P_LYMODE] = LY_OFF; syn_changed(X_LYMODE, &v); }
        if (k == 2) syn_changed(X_PDON, &v);
        if (k == 3) { v = 11; syn_changed(X_PDCH, &v); }
        if (k == 4) { midi_in_lost = 1; }
        frames(3); m3(ti == 1u ? 0x81 : 0x89, n, 0); frames(20);
        bad += gated(ti) + lay_has(n | (ti == 2u ? LP_PAD : LP_PART));
    }
    PADS->p[P_PDMODE] = PD_OFF; trk[1].p[P_LYMODE] = LY_OFF;
    check(!bad, "a layer or pad note held as its channel, mode or MIDI goes: it ends, in the loop too");
}
static void t_hold(void)
{
    uint32_t bad;
    reset(); trk[0].p[P_CHORD] = 1; trk[0].p[P_SCALE] = 1; trk[0].p[P_AHOLD] = 1; frames(2);
    m3(0x90, 60, 100); frames(3); m3(0x90, 64, 100); frames(3); m3(0x80, 60, 0); frames(3); m3(0x80, 64, 0); frames(3);
    bad = kh_phys[0];
    m3(0x90, 65, 100); frames(3); m3(0x80, 65, 0); frames(3);
    bad += gated(0) != 3u;
    reset(); trk[0].p[P_AMODE] = 1; trk[0].p[P_CHORD] = 1; trk[0].p[P_SCALE] = 1; frames(2);
    m3(0x90, 60, 100); frames(3); m3(0x90, 64, 100); frames(3); m3(0x90, 64, 100); frames(3); m3(0x80, 60, 0); frames(3); m3(0x80, 64, 0); frames(3);
    bad += trk[0].arp_phys + trk[0].nheld;
    check(!bad, "MIDI chords that overlap: HOLD takes the new one, the arp ends with the last key");
}
static void t_stick(void)                             /* the stick's bend is no part of the sound */
{
    int16_t was, one = 1;
    uint32_t bad;
    reset(); frames(100); was = trk[0].p[P_MAC1];
    m3(0xB0, 13, 127); frames(100);
    bad = trk[0].p[P_MAC1] == was;                    /* (it does bend) */
    syn_changed(X_SETA, &one);
    m3(0xB0, 13, 64); frames(100);
    bad += trk[0].p[P_MAC1] != was || syn_a.p[P_MAC1] != was;
    km_undo(0, 0); frames(3); bad += trk[0].p[P_MAC1] != was;
    check(!bad, "a stick held up while a sound is set as A or undone: the sound as it rests");
}
static void t_missing(void)                           /* the base's synths only */
{
    uint32_t i, k, n, bad = 0, b[FAV_N];
    reset(); fav_live(); rack_set(MOD_LEFT_RACK, 0); n = fav_list(b);
    for (i = 0; i < 14u; i++) { preset_kind_jump(1); bad += mod_missing(TSEL->eng_req); }
    for (i = 0; i < 14u; i++) { preset_kind_jump(-1); bad += mod_missing(TSEL->eng_req); }
    for (i = 0; i < NENGINES; i++) { br_filter_step(1); bad += !br_count(&k); }
    br_eng = BR_ALL;
    set_engine_of(TSEL, 0); frames(3);
    for (i = 0; i < n; i++) { preset_go(i); frames(1); bad += mod_missing(TSEL->eng_req); }
    press(B_SAVE); frames(20); release(B_SAVE); frames(3);
    for (i = 0; i < NBANK && !mod_missing(BANK[i].e); i++) ;
    set_engine_of(TSEL, BANK[i].e); TSEL->preset = 2; frames(3);
    for (k = 0; k < 4u; k++) { encs[panel.enc[EN_PRESET]] = 1; frames(2); }
    rack_set(0, 0); set_engine_of(TSEL, 0); frames(3);
    check(!bad, "synths taken off: KIND, ENG, the favourites and PRESETS go past their sounds");
}
static void t_arp_take(void)                          /* another sound in the middle of a take of the arp */
{
    uint32_t i, bad = 0;
    reset(); trk[0].p[P_AMODE] = 1; arp_snd[0] = 1; frames(2); tap(B_PLAY); while (clk_beat < 4) frame();
    tap(B_REC); kd(60); kd(64); kd(67); frames(4); for (i = 0; i < 60u && !trk[0].arp_note; i++) frame();
    sound_step(1); frames(200);
    for (i = 0; i < lp_cnt; i++) bad += lp_ev[i].d == LP_OPEN;
    fm1_in.notes = 0; tap(B_REC); frames(3); tap(B_PLAY); arp_snd[0] = 0;
    check(!bad, "another sound while the arp is recorded: no note left open in the loop");
}
int main(int argc, char **argv)
{
    uint32_t i;
    outdir = argc > 1 ? argv[1] : "build/host";
    bank_resolve(); panel = PANEL_DEFAULT; layers_init(); host_tracks_init();
    for (i = 0; i < NPART; i++) {
        set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req;
    }
    go_home(); frames(5);
    t_early(); t_roll(); t_held(); t_hold(); t_stick(); t_missing(); t_arp_take();
    printf(fails ? "hunt: %d FAILED\n" : "hunt: all passed\n", fails);
    return fails != 0;
}
