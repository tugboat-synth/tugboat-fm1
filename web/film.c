/* SPDX-License-Identifier: GPL-3.0-only */
/* What the website's 3D FM-1 shows: the firmware's own screens and lights, recorded while its real UI is played
 * (knobs turned, buttons and keys pressed) on the harness of tests/ui_pages_test.c. tools/gen_film.py builds and
 * runs this and packs what it writes; web/site/index.html plays it.
 *   web/film.c's output (binary), a record per frame:  clip name (12 bytes), ms (u16), lights (u32 low, u32 high:
 *   the ids of fm1_input.h, 0..13 buttons, 14..40 keys), buttons down (u16), keys down (u32), the knobs' positions
 *   (7 x i16, detents: SELECT ALGORITHM PRESETS KNOB1..4), the screen (240 x 240 RGB565) */
#define UI_PAGES_HARNESS_ONLY
#include "../tests/ui_pages_test.c"

static FILE *out;
static const char *clip = "";
static int16_t pos[7];

static void put(const void *p, uint32_t n) { fwrite(p, 1, n, out); }
static void snap(uint32_t ms)
{
    char name[12] = {0};
    uint32_t c, r, id, led[2] = {0, 0}, k;
    uint16_t m = (uint16_t)ms, down = 0;
    int16_t q[7];
    strncpy(name, clip, 11);
    for (c = 0; c < FM1_NCOL; c++)
        for (r = 1; r < 5u; r++)
            if ((fm1_led[c] >> r & 1u) && FM1_KEYMAP[r][c] >= 0) {
                id = (uint32_t)FM1_KEYMAP[r][c];
                for (k = 0; k < NB; k++)              /* a button: as the panel labels it */
                    if (id < 14u && panel.btn[k] == id) { id = k; break; }
                led[id >> 5] |= 1u << (id & 31u);
            }
    for (k = 0; k < NB; k++)
        if (fm1_in.buttons & BT(k))
            down |= (uint16_t)(1u << k);
    memcpy(q, pos, sizeof q);
    put(name, 12); put(&m, 2); put(led, 8); put(&down, 2); put((const void *)&fm1_in.notes, 4); put(q, 14);
    put(screen, sizeof screen);
}
static void turn(uint32_t e, int32_t d) { encs[panel.enc[e]] += d; pos[e] = (int16_t)(pos[e] + d); }
static void start(const char *c)                      /* a clip begins on HOME, silent, the knobs where they are */
{
    clip = c;
    fm1_in.notes = 0; fm1_in.buttons = 0;
    go_home(); frames(150); ui.force = 1; frame();
}
static void knob(uint32_t e, int32_t d, uint32_t n, uint32_t ms) { while (n--) { turn(e, d); frames(12); snap(ms); } }
static void tap_shown(uint32_t b, uint32_t ms)        /* a button tapped: down, then its page */
{
    press(b); snap(ms / 3u);
    release(b); frames(2); snap(ms);
}
static uint32_t master(int32_t k) { const uint32_t q = (uint32_t)k * 1023u / 1000u; return q * q >> 8; }   /* the knob, 0..1000, as audio.c reads it */
static uint32_t knote(uint32_t n) { return 1u << n; }  /* key 0 = F3 */

int main(int argc, char **argv)
{
    static const uint8_t TUNE[16] = {7, 11, 14, 19, 14, 11, 7, 11, 4, 7, 11, 16, 11, 7, 4, 7};
    uint32_t i, j;
    out = fopen(argc > 1 ? argv[1] : "film.bin", "wb");
    assert(out);
    bank_resolve();
    panel = PANEL_DEFAULT;
    layers_init();
    settings.palette = 4;
    palette_set(4);
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    song.g[G_BPM] = 120;

    /* the update, step by step (ota_show), then HOME; the boot screen between them is the page's own (sea.js) */
    clip = "install";
    for (i = 1; i <= 5u; i++) { update_screen(i); snap(500); }
    go_home(); lcd_fill(0, 0, 240, 240, C_BLACK); ui.force = 1; frames(3); snap(900);

    start("sound"); snap(300);
    knob(EN_PRESET, 1, 12, 300);
    knob(EN_ALGO, 1, 5, 400);

    set_engine_of(TSEL, ENGI_HYBRID); apply_preset_to(TSEL, 0);
    start("play");
    for (j = 0; j < 2u; j++) {
        for (i = 0; i < 16u; i++) {
            fm1_in.notes = knote(TUNE[i]) | (i % 8u < 6u ? knote(i < 8u ? 7 : 4) : 0u);
            frames(4); snap(64); frames(5); snap(80);
            fm1_in.notes &= ~knote(TUNE[i]);
            frames(2); snap(32);
        }
        fm1_in.notes = 0;
        tap_shown(j ? B_OCTDN : B_OCTUP, 150);        /* once more an octave up, then back */
    }

    start("shape"); snap(300);
    for (i = 0; i < 4u; i++) knob(EN_K1 + i, i & 1u ? -1 : 1, 10, 120);

    start("deeper"); snap(300);
    tap_shown(B_FX, 700); tap_shown(B_EDIT, 700); tap_shown(B_ENV, 700); tap_shown(B_LFO, 700);
    knob(EN_SELECT, 1, 3, 600);

    start("keep"); snap(300);
    tap_shown(B_SAVE, 700); tap_shown(B_SAVE, 700);
    knob(EN_K1, 1, 2, 300);
    turn(EN_K4, 1); frames(2); snap(700);             /* (the first detent asks again) */
    turn(EN_K4, 1); frames(1);
    { char l[8]; up_slot_label(l, ui.uslot); ui_say("SAVED ", l); }   /* (upreset.c up_ui: the harness has no flash) */
    ui.force = 1; frames(1); snap(1200);

    start("loop"); snap(300);
    tap_shown(B_REC, 200);
    for (i = 0; i < 5u; i++) { frames(8); snap(128); }                /* armed: REC blinks */
    for (i = 0; i < 16u; i++) {
        fm1_in.notes = knote(TUNE[i]);
        frames(5); snap(80); fm1_in.notes = 0; frames(4); snap(64);
    }
    tap_shown(B_REC, 200);                                            /* recorded; it goes on playing */
    if (!song.playing) tap_shown(B_PLAY, 200);
    for (i = 0; i < 30u; i++) { frames(8); snap(128); }
    tap_shown(B_PLAY, 600);

    /* "made for playing": the looper, the chords, Bluetooth */
    lp_clear();
    set_engine_of(TSEL, ENGI_HYBRID); apply_preset_to(TSEL, 0);
    start("s:loop"); open_family(FAM_SEQ); frames(2); snap(900);
    tap(B_REC); frames(2); snap(900);
    for (j = 0; j < 4u; j++) {                        /* the take, then three layers */
        static const uint8_t L[4][8] = {{7, 14, 11, 14, 7, 14, 11, 14}, {19, 0, 23, 21, 19, 0, 18, 0}, {0, 26, 0, 23, 0, 26, 0, 21}, {2, 0, 0, 0, 4, 0, 0, 0}};
        for (i = 0; i < 8u; i++) {
            fm1_in.notes = L[j][i] ? knote(L[j][i]) : 0u;
            frames(8); snap(128); fm1_in.notes = 0; frames(7); snap(112);
        }
        tap(B_REC);
        for (i = 0; i < 8u && j < 3u; i++) { frames(14); snap(240); }
        if (j < 3u) tap(B_REC);
    }
    for (i = 0; i < 16u; i++) { frames(8); snap(128); }
    tap(B_PLAY); lp_clear(); frames(60);

    start("s:chords"); open_family(FAM_SCL); TSEL->p[P_CHORD] = CHORD_BUILD; frames(60); snap(900);
    {
        static const struct { uint8_t k, r; } C[] = {{4, 7}, {6, 7}, {38, 7}, {1, 12}, {9, 12}, {6, 16}, {4, 16}, {3, 14}, {35, 14}, {16, 14}, {1, 7}};
        for (i = 0; i < sizeof C / sizeof *C; i++) {
            fm1_in.notes = C[i].k; frames(3); snap(220);
            fm1_in.notes = C[i].k | knote(C[i].r); frames(4); ui.force = 1; frames(1); snap(900);
        }
        fm1_in.notes = 0; frames(4);
    }
    TSEL->p[P_CHORD] = 0;

    start("s:bt"); press(B_GLO); frames(30); snap(1200);
    fm1_in.notes = knote(key_of_white(9)); frames(3); fm1_in.notes = 0; release(B_GLO); frames(30); snap(1400);
    turn(EN_K3, 1); frames(4); snap(2600);
    ui.menu = 0; bt_cfg.on = 0; pos[EN_K3] = 0;

    /* the control map: what each control does */
    {
        static const struct { const char *n; uint8_t b; } T[] = {
            {"c:FX", B_FX}, {"c:SEL", B_SCL}, {"c:ENV", B_ENV}, {"c:LFO", B_LFO}, {"c:EDIT", B_EDIT}, {"c:GLO", B_GLO},
            {"c:SAVE", B_SAVE}, {"c:ARP", B_ARP}, {"c:SEQ", B_SEQ}, {"c:OCT-", B_OCTDN}, {"c:OCT+", B_OCTUP}};
        static const struct { const char *n; uint8_t e; int8_t d; } E[] = {
            {"c:SELECT", EN_SELECT, 1}, {"c:PRESETS", EN_PRESET, 1}, {"c:ALGORITHM", EN_ALGO, 1},
            {"c:KNOB 1", EN_K1, 1}, {"c:KNOB 2", EN_K2, 1}, {"c:KNOB 3", EN_K3, 1}, {"c:KNOB 4", EN_K4, 1}};
        lp_clear();
        set_engine_of(TSEL, ENGI_HYBRID); apply_preset_to(TSEL, 0);
        for (i = 0; i < sizeof T / sizeof *T; i++) {
            song.octave = 0;
            start(T[i].n); tap_shown(T[i].b, 300);
        }
        song.octave = 0;
        for (i = 0; i < sizeof E / sizeof *E; i++) {
            set_engine_of(TSEL, ENGI_HYBRID); apply_preset_to(TSEL, 0);
            song.g[G_BPM] = 120;
            start(E[i].n); memset(pos, 0, sizeof pos); knob(E[i].e, E[i].d, 10, 130);
        }
        set_engine_of(TSEL, ENGI_HYBRID); apply_preset_to(TSEL, 0); song.g[G_BPM] = 120;
        memset(pos, 0, sizeof pos);
        open_family(FAM_ENV); start("c:HOME"); press(B_HOME); snap(100); release(B_HOME); frames(2); snap(300);
        /* MASTER down to its stop, up to the other and back to 70 %, as the page turns the knob (web/site/index.html mapTick) */
        song.master_q12 = master(700); start("c:MASTER");
        for (i = 0; i < 30u; i++) {
            const int32_t u = (int32_t)(i + 1u) * 1000 / 30;
            song.master_q12 = master(u < 300 ? 700 - u * 7 / 3 : u < 750 ? (u - 300) * 20 / 9 : 1000 - (u - 750) * 6 / 5);
            frames(4); snap(60);
        }
        start("c:KEYS");
        for (i = 0; i < 27u; i++) { fm1_in.notes = knote(i); frames(4); snap(60); }
        fm1_in.notes = 0; frames(2); snap(100);
        start("c:PLAY");
        tap(B_REC);
        for (i = 0; i < 4u; i++) { fm1_in.notes = knote(TUNE[i]); frames(20); fm1_in.notes = 0; frames(11); }
        tap(B_REC); frames(30); tap(B_PLAY); frames(30);
        tap_shown(B_PLAY, 120);
        for (i = 0; i < 16u; i++) { frames(8); snap(128); }
        tap(B_PLAY); lp_clear(); frames(60);
        start("c:REC"); tap_shown(B_REC, 120);
        for (i = 0; i < 8u; i++) { frames(8); snap(128); }
    }
    fclose(out);
    return 0;
}
