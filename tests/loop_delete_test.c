/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* Any track of the loop removed and put back (firmware/src/looper.c lp_take_off, lp_redo) on the harness of
 * tests/ui_pages_test.c, with the real buttons: the track chosen on the LOOP page goes, the others keep their notes, sound,
 * LEVEL, PITCH and MUTE; it comes back in its place, SOLO too; its synth is free for a new sound; random steps */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"

typedef struct { uint32_t notes, eng; int level, pitch, mute; } track_sig_t;   /* what must not change when others go */
typedef struct { uint32_t n; track_sig_t t[LP_LAYERS]; } tracks_t;

static uint32_t rs = 11;
static uint32_t rn(uint32_t n) { rs = rs * 1664525u + 1013904223u; return (rs >> 8) % n; }

/* ---- the buttons and keys ---- */
static void down(uint32_t b) { edges_btn |= BT(b); fm1_in.buttons |= BT(b); frames(1); }
static void up(uint32_t b) { fm1_in.buttons &= ~BT(b); frames(1); }
static void btn(uint32_t b) { down(b); up(b); }
static void combo(uint32_t a, uint32_t b) { down(a); down(b); up(b); up(a); frames(5); }
static void note(uint32_t n, uint32_t on, uint32_t off)      /* a key: frames down, then up */
{
    fm1_in.notes |= 1u << (n - 53u);
    frames(on);
    fm1_in.notes &= ~(1u << (n - 53u));
    frames(off);
}
static void sound(uint32_t engine)                   /* another sound on the keys */
{
    go_home();
    set_engine_of(&trk[0], engine);
    apply_preset_to(&trk[0], 0);
    frames(30);
}
static void record(uint32_t n)                       /* one more track, of one note */
{
    btn(B_REC); frames(4);
    note(n, 8, 8);
    btn(B_REC); frames(24);
}
static void choose(uint32_t l)                       /* the LOOP page, ALGORITHM: track l, 0 the keys */
{
    uint32_t i;
    go_home(); frames(2);
    open_family(FAM_SEQ); frames(2);
    for (i = 0; i < LP_LAYERS && loop_sel() != l; i++)
        edit_alg(loop_sel() < l ? 1 : -1);
    frames(2);
}
static void four_tracks(void)                        /* four sounds, a LEVEL and a PITCH of their own */
{
    static const uint8_t N[4] = {60, 64, 67, 72};
    uint32_t i;
    if (song.playing)
        btn(B_PLAY);
    lp_drop();
    song.rec = 0, rec_wait = 0;
    trk[1].p[P_LYMODE] = LY_OFF;
    frames(20);
    sound(0);
    btn(B_REC);
    for (i = 0; i < 4u; i++)
        note(N[i], 10, i < 3u ? 21 : 20);
    btn(B_REC); frames(20);
    sound(ENGI_FM6); record(60);
    sound(ENGI_JUNO); record(64);
    sound(ENGI_STRINGS); record(67);
    lp_lvl[2] = 90, lp_pit[3] = 5;
}

/* ---- the tracks compared ---- */
static track_sig_t sig(uint32_t l)
{
    track_sig_t s = {0, 0, lp_lvl[l], lp_pit[l], lp_mute >> l & 1};
    uint32_t i;
    for (i = 0; i < lp_cnt; i++)
        if (lp_ev[i].lay == l) {
            s.notes += (lp_ev[i].t * 131u + (lp_ev[i].note & 127u) * 7919u + lp_ev[i].vel) * 2654435761u;
            s.eng = trk[lp_part(&lp_ev[i])].eng_req;
        }
    return s;
}
static tracks_t tracks(void)
{
    tracks_t a = {.n = lp_n};
    uint32_t l;
    for (l = 0; l < lp_n; l++)
        a.t[l] = sig(l);
    return a;
}
static int same(track_sig_t a, track_sig_t b)
{
    return a.notes == b.notes && a.eng == b.eng && a.level == b.level && a.pitch == b.pitch && a.mute == b.mute;
}
static int is_all(const tracks_t *a)                 /* the loop is a */
{
    uint32_t l;
    for (l = 0; l < lp_n && same(sig(l), a->t[l]); l++)
        ;
    return lp_n == a->n && l == lp_n;
}
static int is_without(const tracks_t *a, uint32_t gone)      /* the loop is a without one track, 0 .. */
{
    uint32_t l;
    for (l = 0; l < lp_n && same(sig(l), a->t[l < gone ? l : l + 1u]); l++)
        ;
    return lp_n + 1u == a->n && l == lp_n;
}
static uint32_t sounding(void)
{
    uint32_t k, i, n = 0;
    for (k = 0; k < NPART; k++)
        for (i = 0; i < NVOICE; i++)
            n += trk[k].v[i].active && trk[k].v[i].gate;
    return n;
}

/* ---- the tests ---- */
static void test_buttons(void)
{
    tracks_t a, b[3];
    uint32_t i, ok = 1;
    four_tracks();
    a = tracks();
    check(a.n == 4u, "four tracks");
    choose(2);
    combo(B_SEQ, B_OCTDN);
    check(is_without(&a, 1) && !strncmp(ui.msg, "TRACK 2 OFF", 11), "SEQ + OCT-: track 2, chosen, goes; the others as before");
    check(!loop_sel() && song.playing, ".. none is chosen now, the loop plays on");
    combo(B_SEQ, B_OCTUP);
    check(is_all(&a) && !strncmp(ui.msg, "TRACK 2 BACK", 12), "SEQ + OCT+: back in its place");
    check(loop_sel() == 2u, ".. and chosen");

    for (i = 0; i < 3u; i++) {
        static const uint8_t GO[3] = {1, 2, 1};
        b[i] = tracks();
        choose(GO[i]);
        combo(B_SEQ, B_OCTDN);
        ok &= is_without(&b[i], GO[i] - 1u);
    }
    while (i--) {
        combo(B_SEQ, B_OCTUP);
        ok &= is_all(&b[i]);
    }
    check(ok, "three removed, three times SEQ + OCT+: each in its place");

    choose(0);
    combo(B_SEQ, B_OCTDN);
    check(is_without(&a, 3) && !strncmp(ui.msg, "LAYER OFF", 9), "none chosen: the last one goes");
    combo(B_SEQ, B_OCTUP);
    check(is_all(&a) && !loop_sel(), ".. and comes back");
    choose(1);
    go_home(); frames(2);
    combo(B_SEQ, B_OCTDN);
    check(is_without(&a, 3), "HOME: the last one, whatever was chosen");
    combo(B_SEQ, B_OCTUP);
}
static void test_synth_free(void)
{
    tracks_t a, b;
    four_tracks();
    a = tracks();
    choose(2);
    combo(B_SEQ, B_OCTDN);
    sound(ENGI_ACID);
    record(71);
    b = tracks();
    check(b.n == 4u && same(b.t[0], a.t[0]) && same(b.t[1], a.t[2]) && same(b.t[2], a.t[3]) && b.t[3].eng == ENGI_ACID, "a removed track's synth is free: a fourth sound again");
    combo(B_SEQ, B_OCTUP);
    check(is_all(&b), ".. and the removed track is gone for good");
}
static void test_solo(void)
{
    uint32_t l, n, off = 1, back = 1;
    four_tracks();
    n = lp_n;
    for (l = 0; l < n; l++) {
        lp_solo = (uint8_t)(l + 1u);
        frames(3);
        lp_take_off(l);
        frames(3);
        off &= !lp_solo && lp_lev(0) > 0;
        lp_redo();
        back &= lp_n == n && lp_solo == l + 1u;
    }
    check(off, "a track with SOLO removed: the others are heard");
    check(back, ".. put back: SOLO again");
    lp_solo = 3;
    lp_take_off(0);
    off = lp_solo == 2u;
    lp_redo();
    check(off && lp_solo == 3u, "another track's SOLO stays with it");
    lp_solo = 2;
    lp_take_off(1);
    lp_solo = 1;
    lp_redo();
    check(lp_solo == 1u, "another one with SOLO meanwhile: it stays");
    lp_solo = (uint8_t)n;
    lp_clear();
    frames(3);
    lp_redo();
    check(lp_n == n && lp_solo == n, "the loop cleared and put back: SOLO too");
    lp_solo = 0;
}
static uint32_t random_step(void)                    /* 1: something is not as it must be */
{
    static tracks_t a[6];
    uint32_t i, l, c, bad = 0;
    if (lp_n < 2u)
        four_tracks();
    if (!rn(5) && lp_n < 9u) {                       /* one more */
        go_home();
        record(53u + rn(20));
        l = lp_n - 1u;
        lp_lvl[l] = (int16_t)(20 + rn(100)), lp_pit[l] = (int8_t)((int32_t)rn(9) - 4);
        lp_mute ^= (uint16_t)(rn(2) << l);
        return 0;
    }
    if (!rn(10)) {                                   /* while one is recorded */
        btn(B_REC);
        note(60, 3, 1);
    }
    c = 1u + rn(lp_n < 5u ? lp_n : 5u);              /* some go, all come back */
    for (i = 0; i < c; i++) {
        a[i] = tracks();
        l = rn(lp_n);
        bad |= !lp_take_off(l) || !is_without(&a[i], l);
        frames(rn(6));
    }
    while (i--) {
        bad |= !lp_redo() || !is_all(&a[i]);
        frames(rn(3));
    }
    if (rn(2))                                       /* and one stays away */
        lp_take_off(rn(lp_n));
    frames(1u + rn(6));
    return bad;
}

int main(void)
{
    uint32_t i, bad = 0;
    bank_resolve(); panel = PANEL_DEFAULT; layers_init();
    settings.palette = 4; palette_set(4);
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    song.g[G_BPM] = 120;
    go_home(); frames(5);

    test_buttons();
    test_synth_free();
    test_solo();
    for (i = 0; i < 3000u; i++)
        bad += random_step();
    check(!bad, "3000 random steps: removed, put back, recorded, muted");
    if (song.playing)
        btn(B_PLAY);
    frames(200);
    check(!sounding(), "stopped: no note left sounding");
    printf("loop delete: %d failed\n", fails);
    return fails != 0;
}
