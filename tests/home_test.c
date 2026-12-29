/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* HOME's four knobs, put where you want them (ui.c home_cfg, ui_input.c home_assign, editor_home.c) on
 * tests/editor_host.c: by hand, from the editor, kept over a power cycle and in a backup, each engine its own.
 *   home_test [DIR]: the screens as DIR/home-*.ppm */
static unsigned char tx[65536];
static unsigned tx_n;
#define ED_RX_BYTE(b) do { if (tx_n < sizeof tx) tx[tx_n++] = (b); } while (0)
#include "editor_host.c"

static int fails;
static const char *dir;
static void check(int ok, const char *what) { printf("home: %-100s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static uint8_t an[600];
static uint32_t ask(const uint8_t *a, uint32_t na)      /* HOME as the editor sends it; the answer's rc (255: none) */
{
    uint8_t f[16] = {ED_HDR0, ED_HDR1, ED_HDR2, ED_HOME};
    uint32_t i, n = 0;
    memcpy(f + 4, a, na);
    rx_take(), tx_n = 0;
    usb_sysex(f, 4 + na);
    for (i = 0; i + 6u < tx_n && !(tx[i] == 0xF0 && tx[i + 4] == ED_HOME); i++) ;
    if (i + 6u >= tx_n) return 255;
    for (i += 5; i < tx_n && tx[i] != 0xF7 && n < sizeof an; i++) an[n++] = tx[i];
    return n == 19u ? an[1] : 254;
}
#define ASK(...) ask((const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}))
static uint32_t shown(uint32_t k) { return an[3 + 4 * k] ? 128u + an[4 + 4 * k] : an[4 + 4 * k] + 1u; }
static void fr(uint32_t n) { while (n--) ui_frame(); }
static void turn(uint32_t e, int32_t s) { encs[panel.enc[e]] = panel.dir[e] * s; fr(1); }
static void hold(int on)                                /* HOME */
{
    uint32_t b = 1u << panel.btn[B_HOME];
    if (on) edges_btn |= b, fm1_in.buttons |= b; else fm1_in.buttons &= ~b;
    fr(1);
    if (!on) fr(30);                                    /* (a layer let go: the knobs rest a moment) */
}
static void page(uint32_t fam, const char *t)
{
    uint32_t n = 0;
    go_home(); fr(1);
    do { open_family(fam); fr(1); } while (strcmp(cur_page()->title, t) && ++n < 40u);
}
static void ppm(const char *n)
{
    char p[300]; FILE *f; uint32_t i;
    if (!dir) return;
    ui.force = 1; ui_draw();
    snprintf(p, sizeof p, "%s/home-%s.ppm", dir, n);
    if (!(f = fopen(p, "wb"))) return;
    fprintf(f, "P6\n240 240\n255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint32_t c = swap16(screen[i]);
        fputc((int)((c >> 11) * 255 / 31), f), fputc((int)((c >> 5 & 63) * 255 / 63), f), fputc((int)((c & 31) * 255 / 31), f);
    }
    fclose(f);
}
static uint32_t put_back(const void *p, uint32_t n)      /* object 17 of a backup */
{
    memcpy(ED_BK_RAW, p, n);
    ed_bk_id = 17, ed_bk_len = ed_bk_pos = n, ed_bk_crc = st_crc32(p, n);
    return ed_bk_commit();
}
static void power_cycle(void)
{
    memset(&home_cfg, 0, sizeof home_cfg), memset(&settings, 0xA5, sizeof settings);
    settings.magic = 0;
    persist_boot(), settings_init();
}

static uint32_t favs(const uint8_t *a, uint32_t na)      /* FAVS as the editor sends it; the answer's rc (255: none) */
{
    uint8_t f[40] = {ED_HDR0, ED_HDR1, ED_HDR2, ED_FAVS};
    uint32_t i, n = 0;
    memcpy(f + 4, a, na);
    rx_take(), tx_n = 0;
    usb_sysex(f, 4 + na);
    for (i = 0; i + 6u < tx_n && !(tx[i] == 0xF0 && tx[i + 4] == ED_FAVS); i++) ;
    if (i + 6u >= tx_n) return 255;
    for (i += 5; i < tx_n && tx[i] != 0xF7 && n < sizeof an; i++) an[n++] = tx[i];
    return an[0];
}
#define FAVS(...) favs((const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}))
static uint32_t fav_name(uint32_t k, uint32_t e, const char *n)
{
    uint8_t a[24] = {(uint8_t)k, (uint8_t)e, 0};
    uint32_t l = (uint32_t)strlen(n);
    memcpy(a + 3, n, l);
    return favs(a, 3 + l);
}
static void favs_test(void)
{
    uint32_t k, e, i, bad = 0;
    uint16_t was[FAV_N];
    memcpy(was, fav, sizeof fav);
    check(!FAVS(0) && an[1] == 0 && an[2] == ENGI_GRAND && !strcmp((char *)an + 4, "GRAND PIANO"), "FAVS: the live set's first");
    for (i = 0; i < NBANK; i++)
        bad += fav_name(i % FAV_N, BANK[i].e, BANK[i].name) != 0 || BANK[fav[i % FAV_N]].e != BANK[i].e || strcmp(BANK[fav[i % FAV_N]].name, BANK[i].name) || an[2] != BANK[i].e || strcmp((char *)an + 4, BANK[i].name);
    check(!bad, "FAVS: every factory sound can be put there, by its synth and name");
    settings_later = 0;
    check(!fav_name(3, ENGI_HYBRID, "WOBBLE") && settings_later, "FAVS: kept with the settings");
    k = fav[3];
    check(!strcmp(BANK[k].name, "WOBBLE") && BANK[k].e == ENGI_HYBRID, "FAVS: WOBBLE of HYBRID, not the other one");
    check(fav_name(3, ENGI_HYBRID, "WOBB") == 1 && fav_name(3, ENGI_HYBRID, "WOBBLEX") == 1 && fav_name(3, ENGI_GRAND, "WOBBLE") == 1 && FAVS(3, ENGI_PHAT) == 1 && FAVS(3, ENGI_PHAT, 0) == 1 && fav[3] == k, "FAVS: a name that is not there changes nothing");
    check(FAVS(16) == 1 && FAVS(16, 126) == 1 && FAVS(127, 126) == 1 && favs(0, 0) == 1, "FAVS: no such place");
    for (e = 0; e < UP_SLOTS && up_used(e); e++) ;
    check(FAVS(4, 127, (uint8_t)e) == 1 && FAVS(4, 127) == 1 && FAVS(4, 127, 127) == 1, "FAVS: an empty user preset is refused");
    check(!FAVS(3, 126) && fav[3] == FAV_NONE && an[2] == 126 && !an[4], "FAVS: taken away");
    memcpy(fav, was, sizeof fav);
}

int main(int argc, char **argv)
{
    uint32_t i, k, e, bad = 0, own[4];
    int16_t *vp, v0;
    dir = argc > 1 ? argv[1] : 0;
    harness_init(); settings.magic = SETTINGS_MAGIC; go_home(); fr(2);
    e = home_eng();
    for (k = 0; k < 4u; k++) own[k] = home_own(k), bad += home_at(k) != own[k] || home_param(k, &vp)->label == 0;
    check(!bad, "to start with the engine's own four");

    hold(1); turn(EN_K1, 3); hold(0);
    check(home_at(0) == own[0] && ui.home && !ui.menu, "HOME + KNOB 1 before any value was turned: nothing changes, no menu, no tap");
    page(FAM_FX, "FX");
    turn(EN_K1 + 1, 2);                                  /* a value of the page */
    i = home_last;
    check(i >= 128u, "a value turned on the FX page is the last one, one every sound shares");
    k = (uint32_t)ui.page;
    hold(1); turn(EN_K1 + 2, 1);
    check(home_at(2) == own[2], "HOME + KNOB 3: one step is not enough");
    turn(EN_K1 + 2, 1);
    check(home_at(2) == i && !ui.menu, "two: the value is on KNOB 3");
    ppm("message");
    fr(80);
    check(!ui.menu && ui.layer == LY_HOME, "HOME still held: its keys");
    hold(0); fr(1);
    check(!ui.home && ui.page == k && !ui.menu, "let go: still on the page, not a tap");
    go_home(); fr(1); ppm("mapped");
    v0 = song.g[i - 128u];
    turn(EN_K1 + 2, 1);
    check(song.g[i - 128u] != v0, "KNOB 3 on HOME turns it");
    hold(1); fr(80);
    check(ui.layer == LY_HOME && !ui.menu, "HOME held alone: its groups on the keys");
    ppm("keys");
    turn(EN_K1, 1); turn(EN_K1, 1);
    check(home_at(0) == i && !ui.menu, "a knob there: the value is on it too");
    hold(0);
    hold(1); turn(EN_K1, -1); turn(EN_K1, -1); hold(0);
    check(home_at(0) == own[0] && home_at(2) == i, "left: the engine's own again, the other stays");

    check(!ASK(0) && an[2] == ed_eng(TSEL) && shown(2) == i && shown(0) == own[0] && an[14] == own[2] - 1u, "the editor reads them");
    check(!ASK(1, 1, 0, P_MAC1) && shown(1) == P_MAC1 + 1u && home_at(1) == P_MAC1 + 1u && settings_later, "the editor puts a macro on KNOB 2");
    check(ASK(1, 1, 0, P_MUTE) == 1 && ASK(1, 1, 1, G_LOAD) == 1 && ASK(1, 1, 1, G_SLOT) == 1 && ASK(1, 4, 0, 1) == 1 && ASK(1, 1, 0, 127) == 1 &&
          ASK(1, 1, 2, 1) == 1 && ASK(1, 1) == 1 && ASK(4) == 1 && home_at(1) == P_MAC1 + 1u, "nothing that is not a value, nothing half sent");
    set_engine((e + 1u) % NENGINES); fr(3);
    bad = 0;
    for (k = 0; k < 4u; k++) bad += home_at(k) != home_own(k);
    check(!bad && !ASK(0) && an[2] == ed_eng(TSEL), "another engine has its own four");
    set_engine(e); fr(3);
    check(home_at(2) == i && home_at(1) == P_MAC1 + 1u, "back: as they were put");

    {   /* SELECT on HOME: the groups */
        uint32_t was = song.sel, eng = TSEL->eng_req, bpm = (uint32_t)song.g[G_BPM], b[9], j, n = 0, left;
        const param_desc_t *d;
        const char *nm;
        uint8_t id[4];
        int16_t *vp;
        (void)was;
        go_home(); set_engine(7); fr(3);
        n = home_groups(255u, id, &nm);
        for (j = 0; j < 9u; j++) b[j] = (uint32_t)drw_level(TSEL->p, j);
        turn(EN_SELECT, 1); fr(2);
        d = home_param(2, &vp);
        check(ui.home && n >= 5u && home_group() == 1 && home_bars() == 1 && !strcmp(d->label, "8'") && *vp == (int)b[2], "SELECT on HOME: the organ's drawbars, a knob each");
        ppm("bars");
        turn(EN_K1 + 1, b[1] < 8 ? 1 : -1);
        for (j = left = 0; j < 9u; j++) left += drw_level(TSEL->p, j) != (int)b[j];
        check(left == 1 && drw_level(TSEL->p, 1) != (int)b[1], "a knob moves its drawbar and no other");
        ppm("bars1");
        turn(EN_SELECT, 1); turn(EN_SELECT, 1); fr(2);
        d = home_param(0, &vp);
        check(home_bars() == 9 && !strcmp(d->label, "1'") && !strcmp(home_param(1, &vp)->label, "PERC"), "the ninth, with the percussion, the click and the rotor");
        ppm("bars3");
        turn(EN_SELECT, 1); fr(2);
        check(!strcmp(home_param(0, &vp)->label, "ATK") && vp == &TSEL->p[P_ATK], "then the envelope");
        turn(EN_SELECT, 1); turn(EN_SELECT, 1); turn(EN_SELECT, 1); fr(2);
        check(home_group() == n - 1u && !strcmp(home_param(3, &vp)->label, song.g[G_FXT(3)] ? N_FXT[song.g[G_FXT(3)]] : "FX 4") && !strcmp(home_param(1, &vp)->label, song.g[G_FXT(1)] ? N_FXT[song.g[G_FXT(1)]] : "FX 2") && song.g[G_BPM] == (int)bpm, "then the effects, and no further; the tempo stays");
        ppm("fx");
        hold(1); hold(0); fr(3);
        check(!home_group() && ui.home, "HOME: its own four again");
        for (j = 0, left = 0; j < NENGINES; j++) {
            uint32_t q;
            if (mod_missing(j)) continue;
            set_engine(j); go_home();
            n = home_groups(255u, id, &nm);
            for (q = 0; q < n; q++) {
                uint32_t c;
                home_groups(q, id, &nm);
                if (!nm || !nm[0]) left++, printf("  %s: group %u has no name\n", ENGINES[j]->name, q);
                hg_eng = (uint8_t)j, hg_n = (uint8_t)q;
                for (c = 0; c < 4u; c++) { d = home_param(c, &vp); left += !d || !vp || !d->label; }
            }
            if (n < 3u) left++, printf("  %s: %u groups\n", ENGINES[j]->name, n);
        }
        check(!left, "every engine has its groups, each with a name");
        turn(EN_SELECT, 1); set_engine(0); fr(2);
        check(!home_group(), "another engine: HOME's four first");
        set_engine(eng); go_home(); fr(3);
    }
    fr(500);                                             /* (written when quiet) */
    bt_cfg.on = 1, bt_cfg.addr[0] = 0x5A; settings_save();
    bt_cfg.on = 0, bt_cfg.addr[0] = 0;
    power_cycle();
    check(home_at(2) == i && home_at(1) == P_MAC1 + 1u && bt_cfg.on && bt_cfg.addr[0] == 0x5A, "kept over a power cycle, and Bluetooth's part with it");
    {   /* what a version before this one leaves: Bluetooth's part alone */
        persist_t p;
        persist_fill(&p); bt_fill(&bt_out);
        st_tail = &bt_out, st_tail_len = sizeof bt_out;
        st_save3(OBJ_SETTINGS, &p, sizeof p, &dsu, sizeof dsu, set_tail, set_tail_n), st_tail = 0;
        power_cycle();
        check(home_at(2) == own[2] && bt_cfg.on && bt_cfg.addr[0] == 0x5A, "settings of a version before: the engine's own, Bluetooth as it was");
    }
    {
        uint32_t n;
        const uint8_t *p;
        home_cfg_t h[2];                             /* (the engines from 32 on: the second) */
        home_put(3, P_CHOR + 1u);
        p = ed_bk_obj(17, &n);
        memcpy(h, p, n);
        home_put(3, 0);
        check(n == sizeof h && !put_back(h, n) && home_at(3) == P_CHOR + 1u, "a backup brings them back");
        h[1].m[0][0] ^= 1u;
        check(put_back(h, n) == 2 && home_at(3) == P_CHOR + 1u, "a damaged one is refused");
        check(!put_back(h, sizeof h[0]) && home_at(3) == P_CHOR + 1u, "one from before the library: taken");
        check(!put_back(h, 0) && home_at(3) == own[3], "an empty one: every engine's own");
    }
    {   /* a wheel, the pitch wheel, a key pressed in: HOME held and moved, it moves the value turned last */
        uint32_t k; int16_t *p = TSEL->p;
        set_engine(0); go_home(); fr(3);
        for (k = 0; k < MX_SLOTS; k++) p[mx_pid(k)] = p[mx_pid(k) + 1u] = p[mx_pid(k) + 2u] = 0;
        p[P_MWDST] = MD_VIB; part_ctl[0].mw = part_ctl[0].at = 0; part_ctl[0].bend = 0;
        home_last = P_E0 + 2u;
        part_ctl[0].mw = 100; fr(2);
        check(!p[P_M1SRC], "a wheel by itself: nothing");
        part_ctl[0].mw = 0; hold(1); fr(1); part_ctl[0].mw = 90; fr(3); part_ctl[0].mw = 0; fr(3);
        check(p[P_M1SRC] == MS_MW && p[P_M1DST] == MT_E1 + 1 && p[P_M1AMT] == 32 && !p[P_MWDST] && !p[P_M2SRC], "HOME + the mod wheel: on the value, its vibrato off");
        ppm("wheel");
        part_ctl[0].bend = 20000; fr(2); part_ctl[0].bend = 0; fr(2); hold(0); fr(2);
        check(p[P_M2SRC] == MS_BEND && p[P_M2DST] == MT_E1 + 1, "HOME + the pitch wheel, the same hold");
        hold(1); fr(1); part_ctl[0].mw = 90; fr(2); hold(0); part_ctl[0].mw = 0; fr(2);
        check(!p[P_M1SRC] && !p[P_M1AMT] && p[P_M2SRC] == MS_BEND, "once more: off again");
        home_last = P_VOICE + 1u;
        hold(1); fr(1); part_ctl[0].at = 90; fr(2); hold(0); part_ctl[0].at = 0; fr(2);
        check(!p[P_M1SRC] && !p[P_M3SRC], "a value no wheel can move: nothing");
        p[P_M1SRC] = MS_MAC1, p[P_M1DST] = MT_E1, p[P_M1AMT] = 32, p[P_M3SRC] = MS_MAC1, p[P_M3DST] = MT_E1 + 1, p[P_M3AMT] = -20;
        home_put(0, P_MAC1 + 1u);
        check(mac_routed(p) == 1u && !strncmp(home_param(0, &vp)->label, ENGINES[0]->edit[0].label, 3) && strchr(home_param(0, &vp)->label, '+') && vp == &p[P_MAC1],
              "a knob that moves several values: named after the first, and a +");
        ppm("several");
        home_put(0, 0);
        for (k = 0; k < MX_SLOTS; k++) p[mx_pid(k)] = p[mx_pid(k) + 1u] = p[mx_pid(k) + 2u] = 0;
    }
    {   /* the macros' names: yours for this sound, over a power cycle, in a stored sound; else what the macro moves */
        static mac_names_t keep;
        uint32_t tot, at;
        set_engine(0); apply_preset(3); go_home(); fr(3); at = preset_pos(&tot);
        int16_t *p = TSEL->p; k = mx_pid(11); p[k] = MS_MAC2, p[k + 1u] = MT_CUT, p[k + 2u] = 30;
        ASK(2);
        check(an[0] == 2 && !an[1] && !an[3] && an[4] == 5 && !memcmp(an + 5, "BRITE", 5) && an[11] == 3 && !memcmp(an + 12, "CUT", 3), "macros: BRITE, and the one routed is called what it moves");
        settings_later = 0; ASK(3, 1, 'G', 'R', 'O', 'W', 'L');
        check(!an[1] && an[10] == 1 && an[11] == 5 && !memcmp(an + 12, "GROWL", 5) && settings_later, "macros: a name of your own");
        check(str_eq(mac_desc(TSEL, P_MAC2)->label, "GROWL") && icon_for_label(mac_to[1]) == ICON_CUTOFF, ".. on the screen, with the picture of what it moves");
        ASK(3, 4, 'A'); bad = an[1] == 1; ASK(3, 0, 'A', 7); bad &= an[1] == 1; ASK(3, 0, 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H'); bad &= an[1] == 1;
        check(bad && mac_find(TSEL->eng_req, TSEL->preset, TSEL->user, 0) < 0, "macros: a fifth one, a control character, eight letters: no");
        preset_go(list_walk(at, tot, 1)); check(!str_eq(mac_desc(TSEL, P_MAC2)->label, "GROWL"), "the next sound has its own");
        preset_go(at); check(mac_find(TSEL->eng_req, TSEL->preset, TSEL->user, 1) >= 0, ".. and back");
        up_store(5, "MINE"); up_load(5); check(str_eq(mac_desc(TSEL, P_MAC2)->label, "GROWL"), "a stored sound keeps them");
        mac_fill(&keep); check(mac_valid(&keep), "a record that checks out"); keep.n[0].s[0] ^= 1; check(!mac_valid(&keep), ".. and one that does not");
        for (i = 0; i < 60u; i++) mac_name_put(1, i, 0, 0, "X");
        check(mac_find(1, 59, 0, 0) >= 0 && mac_find(1, 0, 0, 0) < 0, "full: the oldest goes");
        memset(&mac_names, 0, sizeof mac_names);
    }
    bad = 0;
    for (e = 0; e < NENGINES; e++) {                    /* every value on every engine: drawn, turned, never outside its range */
        set_engine(e); go_home(); fr(3);
        for (i = 1; i < 256u; i++) {
            if (!home_put(i & 3u, i)) {
                const param_desc_t *e8 = i - 1u >= P_E0 && i - 1u < P_E0 + 8u ? track_desc(TSEL, i - 1u) : 0;
                bad += e8 && e8->label && e8->label[0] != '-' && e8->max > e8->min;   /* (the engine's own eight: all of them) */
                continue;
            }
            const param_desc_t *d = home_param(i & 3u, &vp);
            bad += !d || !d->label || d->max <= d->min;
            ui.force = 1; fr(1);
            turn(EN_K1 + (i & 3u), 1); turn(EN_K1 + (i & 3u), -1);
            home_param(i & 3u, &vp);
            home_put(i & 3u, 0);
        }
    }
    check(!bad, "every value there is, on every engine");
    printf("home: %s\n", fails ? "FAILED" : "ok");
    favs_test();
    return fails != 0;
}
