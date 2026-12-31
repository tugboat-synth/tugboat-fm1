/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The built-in synths and effects taken off the FM-1 and put back (firmware/src/engines.c rack_set, editor_rack.c) on
 * tests/editor_host.c: not listed, silent, nothing lost, kept over a power cycle, and an older firmware's settings. */
static unsigned char tx[65536];
static unsigned tx_n;
#define ED_RX_BYTE(b) do { if (tx_n < sizeof tx) tx[tx_n++] = (b); } while (0)
#include "editor_host.c"

static int fails;
static void check(int ok, const char *what) { printf("rack: %-100s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static uint32_t in_eng, off_eng, in_fx, off_fx;
static uint32_t frame(uint32_t cmd, const uint8_t *a, uint32_t na, uint32_t *at)      /* the reply's place in tx */
{
    uint8_t f[24] = {ED_HDR0, ED_HDR1, ED_HDR2, (uint8_t)cmd};
    uint32_t i;
    memcpy(f + 4, a, na);
    rx_take(), tx_n = 0;
    usb_sysex(f, 4 + na);
    for (i = 0; i + 6u < tx_n && !(tx[i] == 0xF0 && tx[i + 4] == cmd); i++) ;
    *at = i + 5u;
    return i + 6u < tx_n;
}
static uint32_t ask(int put, uint32_t e, uint32_t f)     /* RACK's rc; 255: no answer */
{
    uint8_t a[10];
    uint32_t i, at;
    for (i = 0; i < 5u; i++) a[i] = (uint8_t)(e >> 7u * i & 127u), a[5 + i] = (uint8_t)(f >> 7u * i & 127u);
    if (!frame(ED_RACK, a, put ? 10u : 0u, &at)) return 255;
    in_eng = ed_bk_r32(tx + at + 1), off_eng = ed_bk_r32(tx + at + 6), in_fx = ed_bk_r32(tx + at + 11), off_fx = ed_bk_r32(tx + at + 16);
    return tx[at];
}
static double play(uint32_t n)                           /* a chord on what is set, its loudness over n blocks */
{
    int32_t o[CTL * 2]; double e = 0; uint32_t i, j;
    trk_note_on(&trk[0], 48, 110), trk_note_on(&trk[0], 60, 110);
    for (i = 0; i < n; i++) { mix_block(o, CTL); for (j = 0; j < 2u * CTL; j++) e += (double)o[j] * o[j]; }
    return sqrt(e / (n * 2.0 * CTL));
}
static void rest(void)                                 /* .. with the main loop's share: FM6's patch waits for it when a sound still rang */
{
    int32_t o[CTL * 2]; uint32_t i;
    trk_all_off(&trk[0]);
    for (i = 0; i < 6000u; i++) { mix_block(o, CTL); fm6_poll(); }
}
static void power_cycle(void)
{
    rack_set(0, 0);
    settings.magic = 0;
    persist_boot(), settings_init();
    rack_set(rack_cfg.eng, rack_cfg.fx);                 /* (main.c) */
}
int main(void)
{
    uint32_t e, k, bad = 0, all, at, n = 0;
    double loud[NENGINES];
    harness_init(); settings.magic = SETTINGS_MAGIC; go_home(); ui_frame();
    check(!ask(0, 0, 0) && in_eng == RACK_ENG && in_fx == RACK_FX && !off_eng && !off_fx, "at first: everything built in is on");
    all = in_eng;
    for (e = 0; e < 32u; e++) {                      /* (a bit each; the ones from 32 on are only ever modules) */
        if (!(all >> e & 1u)) continue;
        set_engine(e); rest();
        loud[e] = play(200); rest();
        bad += loud[e] < 1;
    }
    check(!bad, "every synth sounds");
    for (e = bad = 0; e < 32u; e++) {
        if (!(all >> e & 1u)) continue;
        set_engine(e); rest(); play(40);                 /* taken off, and put back, under sounding voices (JUNO's
                                                          * chorus, an effect, hisses on) */
        bad += ask(1, 1u << e, 0) != 0 || off_eng != 1u << e || !mod_missing(e) || strcmp(eng_label(e), "MISSING") != 0;
        rest();
        bad += play(200) > 5; ui.force = 1; ui_frame();
        for (k = 0; k < 32u; k++) bad += k != e && (all >> k & 1u) && mod_missing(k);
        bad += ask(1, 0, 0) != 0 || mod_missing(e);
        rest();
        bad += play(200) < loud[e] / 4; rest();
    }
    check(!bad, "each synth off while it plays: silent, the others stay; back: it sounds");
    ask(1, all, in_fx); ui.force = 1; ui_frame(); ui_frame();
    check(off_eng == all && play(100) <= 5, "all of them off: silent, no harm");
    rest(); ask(1, 0, 0); set_engine(0); rest();
    for (k = 0; k < FX_SLOTS; k++) fx_set_type(k, FT_OFF);
    for (e = 1, bad = 0; e < FT_MOD1; e++) {
        bad += ask(1, 0, 1u << e) != 0 || fx_free(0, (int32_t)e) || !fx_free(0, e == FT_DRIVE ? FT_SOFT : FT_DRIVE);
        fx_set_type(0, (int32_t)e); play(20);
        bad += fs[0].type != FT_OFF; rest();
        ask(1, 0, 0); play(40);
        bad += fs[0].type != e || song.g[G_FX1T] != (int16_t)e; rest();
    }
    check(!bad, "each effect off: not to be chosen, the sound passes, its slot keeps it; back: it runs");
    check(ask(1, 1u << 26, 0) == 1 && ask(1, 0, 1u << FT_MOD1) == 1 && !off_eng && !off_fx, "a number that is not built in is refused");
    ask(1, 1u << ENGI_HYBRID | 1u, 1u << FT_FUZZ);
    frame(ED_INFO, (const uint8_t *)"", 0, &at);
    for (k = at; k + 7u < tx_n; k++) n += !memcmp(tx + k, "MISSING", 7);
    for (e = k = 0; e < NENGINES; e++) k += (uint32_t)mod_missing(e);
    check(n == k && mod_missing(0) && mod_missing(ENGI_HYBRID), "the editor's list says so");
    {   /* LAYER: the layer's sound from the editor */
        enum { ENGI_SAMPLE = 4 };                      /* (engines.c: ENGINES) */
        uint8_t q[2] = {ENGI_SAMPLE, 1}; uint32_t e1 = trk[0].eng_req, ok;
        ok = frame(ED_LAYER, q, 0, &at) && !tx[at] && tx[at + 1] == trk[1].eng_req && tx[at + 2] == trk[1].preset;
        ok = ok && frame(ED_LAYER, q, 2, &at) && !tx[at] && tx[at + 1] == ENGI_SAMPLE && tx[at + 2] == 1u && trk[1].eng_req == ENGI_SAMPLE && trk[1].preset == 1u && trk[0].eng_req == e1;
        check((int)ok, "LAYER: asked and set, the main sound stays");
        q[0] = ENGI_HYBRID; ok = frame(ED_LAYER, q, 2, &at) && tx[at] == 1u;
        q[0] = ENGI_SAMPLE, q[1] = 99; ok = ok && frame(ED_LAYER, q, 2, &at) && tx[at] == 1u;
        q[0] = 127, q[1] = 0; ok = ok && frame(ED_LAYER, q, 2, &at) && tx[at] == 1u && trk[1].eng_req == ENGI_SAMPLE;
        check((int)ok, "LAYER: a synth taken off, a sound or a user sound there is not: refused");
    }
    home_put(1, P_MAC1 + 1u);
    settings_save();
    power_cycle();
    check(rack_cfg.eng == (1u << ENGI_HYBRID | 1u) && rack_cfg.fx == 1u << FT_FUZZ && mod_missing(0) && home_at(1) == P_MAC1 + 1u, "kept over a power cycle");
    {   /* what beta 12 leaves: Bluetooth's part and HOME's, no rack */
        persist_t p;
        persist_fill(&p); bt_fill(&tail_out.bt); home_fill(&tail_out.home, 0);
        st_tail = &tail_out, st_tail_len = __builtin_offsetof(__typeof__(tail_out), rack);
        st_save3(OBJ_SETTINGS, &p, sizeof p, &dsu, sizeof dsu, set_tail, set_tail_n), st_tail = 0;
        memset(&home_cfg, 0, sizeof home_cfg);
        power_cycle();
        check(!rack_cfg.eng && !rack_cfg.fx && !mod_missing(0) && home_at(1) == P_MAC1 + 1u, "settings of a version before: everything on, HOME as it was");
    }
    printf("rack: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
