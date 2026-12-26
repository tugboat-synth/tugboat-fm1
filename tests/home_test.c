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
    check(!ui.menu, "HOME still held: no map after it");
    hold(0); fr(1);
    check(!ui.home && ui.page == k && !ui.menu, "let go: still on the page, not a tap");
    go_home(); fr(1); ppm("mapped");
    v0 = song.g[i - 128u];
    turn(EN_K1 + 2, 1);
    check(song.g[i - 128u] != v0, "KNOB 3 on HOME turns it");
    hold(1); fr(80);
    check(ui.menu == 4, "HOME held alone: the map, as ever");
    ppm("map");
    turn(EN_K1, 1); turn(EN_K1, 1);
    check(home_at(0) == i && !ui.menu, "from the map too; it closes");
    hold(0);
    hold(1); turn(EN_K1, -1); turn(EN_K1, -1); hold(0);
    check(home_at(0) == own[0] && home_at(2) == i, "left: the engine's own again, the other stays");

    check(!ASK(0) && an[2] == ed_eng(TSEL) && shown(2) == i && shown(0) == own[0] && an[14] == own[2] - 1u, "the editor reads them");
    check(!ASK(1, 1, 0, P_MAC1) && shown(1) == P_MAC1 + 1u && home_at(1) == P_MAC1 + 1u && settings_later, "the editor puts a macro on KNOB 2");
    check(ASK(1, 1, 0, P_MUTE) == 1 && ASK(1, 1, 1, G_LOAD) == 1 && ASK(1, 1, 1, G_SLOT) == 1 && ASK(1, 4, 0, 1) == 1 && ASK(1, 1, 0, 127) == 1 &&
          ASK(1, 1, 2, 1) == 1 && ASK(1, 1) == 1 && ASK(2) == 1 && home_at(1) == P_MAC1 + 1u, "nothing that is not a value, nothing half sent");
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
        check(home_group() == n - 1u && !strcmp(home_param(3, &vp)->label, "ROOM") && !strcmp(home_param(1, &vp)->label, "CHOR") && song.g[G_BPM] == (int)bpm, "then the effects, and no further; the tempo stays");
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
        home_cfg_t h;
        home_put(3, P_CHOR + 1u);
        p = ed_bk_obj(17, &n);
        memcpy(&h, p, n);
        home_put(3, 0);
        check(n == sizeof h && !put_back(&h, n) && home_at(3) == P_CHOR + 1u, "a backup brings them back");
        h.m[0][0] ^= 1u;
        check(put_back(&h, n) == 2 && home_at(3) == P_CHOR + 1u, "a damaged one is refused");
        check(!put_back(&h, 0) && home_at(3) == own[3], "an empty one: every engine's own");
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
    return fails != 0;
}
