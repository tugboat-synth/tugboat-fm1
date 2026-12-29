/* SPDX-License-Identifier: GPL-3.0-only */
/* The manual's pictures: the firmware's real screens, one of every page, on the harness of tests/ui_pages_test.c.
 * generate.mjs builds and runs this and makes the PNGs.  screens OUT_DIR -> OUT_DIR/NAME.ppm */
#define UI_PAGES_HARNESS_ONLY
#include "../../tests/ui_pages_test.c"

static void shot(const char *name)
{
    char f[64];
    uint32_t i;
    for (i = 0; name[i] && i < 63u; i++)
        f[i] = name[i] == ' ' || name[i] == '+' || name[i] == '/' ? '-' : (char)(name[i] >= 'A' && name[i] <= 'Z' ? name[i] + 32 : name[i]);
    f[i] = 0;
    ui.msg_t = 0; ui.force = 1; frame(); ui.msg_t = 0; ui.force = 1; frames(24);
    ppm(f);
}
static void sound(uint32_t e, uint32_t p) { set_engine_of(TSEL, e); apply_preset_to(TSEL, p); TSEL->engine = TSEL->eng_req; }

int main(int argc, char **argv)
{
    static const uint8_t FAM[9] = {FAM_FX, FAM_SCL, FAM_ENV, FAM_LFO, FAM_EDIT, FAM_GLO, FAM_SAVE, FAM_ARP, FAM_SEQ};
    uint32_t i, n;
    char name[64];
    assert(argc > 1);
    outdir = argv[1];
    bank_resolve();
    panel = PANEL_DEFAULT;
    layers_init();
    settings.palette = 4;
    palette_set(4);
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    set_engine_of(PADS, ENGI_DRUMS);
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    song.g[G_BPM] = 120;
    go_home(); ui.force = 1; frames(200);

    for (i = 0; i < 9u; i++)
        for (n = 0; n < NPAGES; n++) {
            int fmx = PAGES[n].graph == GR_FMX;
            if (PAGES[n].fam != FAM[i])
                continue;
            if (fmx)
                sound(ENGI_FMX, 0);
            if (FAM[i] == FAM_FX)                     /* (the usual four, as the words beside them: tools/menu_map.c) */
                fx_set_type(0, FT_DRIVE), fx_set_type(1, FT_CHORUS), fx_set_type(2, FT_DELAY), fx_set_type(3, FT_ROOM);
            if (!page_hidden(n)) {
                go_home(); frame(); open_family(FAM[i]); frame();
                ui.page = (uint8_t)n; page_entered();
                snprintf(name, sizeof name, "%s_%s", FAM_NAME[FAM[i]], PAGES[n].title);
                shot(name);
            }
            if (fmx)
                sound(TRK_DEF[0][0], TRK_DEF[0][1]);
        }
    sound(TRK_DEF[0][0], TRK_DEF[0][1]);
    for (i = 0; i < NENGINES; i++) {                  /* every synth: HOME with its first sound */
        if (!ENGINES[i] || !ENGINES[i]->name)
            continue;
        sound(i, 0);
        go_home(); frames(30);
        snprintf(name, sizeof name, "synth_%s", ENGINES[i]->name);
        shot(name);
    }
    sound(TRK_DEF[0][0], TRK_DEF[0][1]);
    go_home(); frames(30);
    shot("home");
    encs[panel.enc[EN_PRESET]] = 1; frames(6); ppm("sound-list"); frames(300);
    return 0;
}
