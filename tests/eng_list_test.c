/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: EDIT > ENGINE, every synth in one list (firmware/src/eng_list.c, ui_draw.c graph_engines), and a song's hold on the effects, on the
 * harness of tests/editor_host.c.
 *   ENGINE   KNOB 1 goes through every synth once, by kind; each has an icon and a whole name that fits the screen
 *   PRESETS  the filter shows one synth's sounds
 *   KEEP     a new sound (a factory one, another synth, a user preset) leaves the effects as they are; off: brings its own;
 *            UNDO and the project have it right
 *   screens: DIR/engine-*.ppm */
static unsigned char tx[65536];
static unsigned tx_n;
#define ED_RX_BYTE(b) do { if (tx_n < sizeof tx) tx[tx_n++] = (b); } while (0)
#include "editor_host.c"

static int fails;
static const char *dir;
static void ok(int c, const char *what) { printf("synths: %-100s %s\n", what, c ? "ok" : "FAIL"); fails += !c; }
static void fr(uint32_t n) { while (n--) ui_frame(); }
static void turn(uint32_t e, int32_t s) { encs[panel.enc[e]] = panel.dir[e] * s; fr(1); }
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
    snprintf(p, sizeof p, "%s/engine-%s.ppm", dir, n);
    if (!(f = fopen(p, "wb"))) return;
    fprintf(f, "P6\n240 240\n255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint32_t c = swap16(screen[i]);
        fputc((int)((c >> 11) * 255 / 31), f), fputc((int)((c >> 5 & 63) * 255 / 63), f), fputc((int)((c & 31) * 255 / 31), f);
    }
    fclose(f);
}
static void load(uint32_t e, uint32_t pi)
{
    set_engine_of(&trk[0], e);
    apply_preset_to(&trk[0], pi);
    trk[0].engine = trk[0].eng_req;
}

int main(int argc, char **argv)
{
    static uint8_t seen[NENGINES];
    track_t *t = &trk[0];
    uint32_t i, k, n, good, total, x;
    uint8_t fx[FXS_N], now[FXS_N];
    dir = argc > 1 ? argv[1] : 0;
    harness_init(); settings.magic = SETTINGS_MAGIC; go_home(); fr(2);

    for (i = n = 0; i < NENGINES; i++)
        n += eng_listed(i, 0);
    load(0, 0);
    page(FAM_EDIT, "SYNTH");
    for (i = 0; i < n; i++) {
        seen[t->eng_req]++;
        good = i;
        
        if (i == 0) ppm("first");
        if (i == 11) ppm("middle");
        turn(EN_K1, 1);
    }
    for (i = 0, good = 1; i < NENGINES; i++)
        good &= seen[i] == (eng_listed(i, 0) ? 1u : 0u);
    if (getenv("V")) for (i = 0; i < NENGINES; i++) printf("%s %u\n", ENGINES[i]->name, seen[i]);
    ok(good && t->eng_req == ENG_ORDER[n - 1u], "ENGINE: one knob goes through every synth, each once, and stops at the last");
    for (i = 0, good = 1; i < NENGINES; i++)
        if (eng_listed(i, 0)) {
            k = eng_face(ENGINES[i]->name);
            good &= k < NELEM(ENG_FACE) && 26 + text_w(&FONT_S, ENG_FACE[k].title) <= 236;
            for (x = 0; x < NENGINES; x++)
                good &= x == i || !eng_listed(x, 0) || strcmp(engine_title(ENGINES[x]->name), engine_title(ENGINES[i]->name));
        }
    ok(good, "every synth has its icon and its own whole name, no wider than the screen");

    for (br_eng = 0, good = 1; br_eng < NENGINES; br_eng++)
        good &= !eng_listed(br_eng, 0) || br_count(&x) == ENGINES[br_eng]->npresets;
    ok(good, "PRESETS: the filter shows the sounds of one synth");
    br_eng = BR_ALL;

    fxs_put(0);
    fx_set_type(0, FT_FUZZ), fx_set_type(2, FT_HALL);
    song.g[G_FXLAY] = 3, song.g[G_FX1A] = 99, song.g[G_FXM(2)] = FM_INSERT;
    fxs_take(fx);
    lp_n = 1, song.g[G_FXKEEP] = 1;                     /* (a song is on: loop_store.c LS_KEEP) */
    for (i = 0, good = 1; i < NENGINES; i++)
        for (k = 0; k < ENGINES[i]->npresets; k++) {
            load(i, k);
            fxs_take(now);
            good &= !memcmp(fx, now, sizeof fx) && !t->p[P_DIST] && !t->p[P_CHOR] && !t->p[P_DLY] && !t->p[P_REV] && !t->p[P_ITYPE];
        }
    preset_pos(&total);
    ok(good, "a song on: every factory sound leaves the effects as they are, and adds none of its own");
    k = (uint32_t)up_store(3, "KEPT");
    song.g[G_FX1A] = 12, song.g[G_FXLAY] = 5;
    fxs_take(fx);
    good = !k && !up_load(3);
    fxs_take(now);
    ok(good && !memcmp(fx, now, sizeof fx), "a user preset too");
    {
        static project_t p;
        proj_capture(&p);
        lp_n = 0, song.g[G_FXKEEP] = 0;
        proj_x10s[proj_x10_at(&p)].w[FXS_N] = 1;
        proj_apply(&p, 1);
        ok(song.g[G_FXKEEP] == 0, "a project with KEEP on, from before 26.1-beta33: off");
    }
    song.g[G_FXKEEP] = 1;                               /* (the song was cleared) */
    good = !up_load(3);
    ok(good && song.g[G_FX1A] == 99 && song.g[G_FXLAY] == 3 && song.g[G_FXM(2)] == FM_INSERT, "the song cleared: the preset brings its own");
    fr(70);
    load(0, 1);
    ok(song.g[G_FX1T] != FT_FUZZ, "and a factory sound brings its own");
    hist_step(-1);
    ok(song.g[G_FX1T] == FT_FUZZ && song.g[G_FX1A] == 99, "UNDO: the sound before, with its effects");
    page(FAM_FX, "FX MORE");
    ppm("fxmore");
    turn(EN_K1 + 1, 1);
    ok(song.g[G_FXKEEP] == 0, "FX > FX MORE: no KEEP");
    printf(fails ? "engine list: %d FAILED\n" : "engine list: all passed\n", fails);
    return fails != 0;
}
