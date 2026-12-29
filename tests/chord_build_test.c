/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* SEL > CHORD > BUILD (firmware/src/seq.c chord_build_notes), with the real keys: the seven lowest pick the kind, any other
 * key is the root; the chord follows the left hand; a plain note with none held; MIDI roots; nothing stays sounding */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"
static void notes(char *b)                            /* the notes held, low to high, from C4 = 0 */
{
    uint32_t n, i;
    *b = 0;
    for (n = 0; n < 128u; n++)
        for (i = 0; i < NVOICE; i++)
            if (trk[0].v[i].active && trk[0].v[i].gate && trk[0].v[i].note == n) {
                sprintf(b + strlen(b), "%s%d", *b ? " " : "", (int)n - 60);
                break;
            }
}
static void is(const char *want, const char *what)
{
    char b[80], w[160];
    frames(3);
    notes(b);
    snprintf(w, sizeof w, "%s: %s", what, want[0] ? want : "nothing");
    if (strcmp(b, want)) printf("  heard: %s\n", b);
    check(!strcmp(b, want), w);
}
enum { Fk = 1, Fs = 2, Gk = 4, Gs = 8, Ak = 16, As = 32, Bk = 64 };
#define C4 (1u << 7)
int main(int argc, char **argv)
{
    static const struct { uint32_t k; const char *n, *w; } T[] = {
        {0, "0", "no kind: the note"}, {Fk, "0 4 7", "MAJ"}, {Gk, "0 3 7", "MIN"}, {Ak, "0 5 7", "SUS"}, {Bk, "0 3 6", "DIM"},
        {Fk | Fs, "0 4 7 10", "7"}, {Fk | Gs, "0 4 7 11", "M7"}, {Gk | Fs, "0 3 7 10", "MIN 7"}, {Fk | Fs | Gs, "0 4 7 9", "7 + M7: the 6th"},
        {Fk | As, "0 4 7 14", "9"}, {Gk | Fs | As, "0 3 10 14", "MIN 7 9"}, {Bk | Fs, "0 3 6 9", "DIM 7"}, {Fs, "0 4 7 10", "7 alone: on a major"}};
    uint32_t i, r;
    outdir = argc > 1 ? argv[1] : ".";
    bank_resolve(); panel = PANEL_DEFAULT; layers_init(); settings.palette = 4; palette_set(4); host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    TSEL->p[P_VOICE] = V_POLY; go_home(); frames(5);
    open_family(FAM_SCL); frame(); encs[panel.enc[EN_SELECT]] = 1; frame();
    for (i = 0; i < 9u; i++) { encs[panel.enc[EN_K1]] = 1; frame(); }
    check(TSEL->p[P_CHORD] == CHORD_BUILD, "SEL > CHORD, KNOB 1 to its end: BUILD");
    ui.hot_t = 0; ui.force = 1; frame(); ppm("chord-build");
    for (i = 0; i < sizeof T / sizeof *T; i++) {
        fm1_in.notes = T[i].k; frames(2);
        fm1_in.notes = T[i].k | C4;
        is(T[i].n, T[i].w);
        if (i == 10u) { ui.hot_t = 0; ui.force = 1; frame(); ppm("chord-build-play"); }
        fm1_in.notes = 0; frames(2);
    }
    fm1_in.notes = Fk; is("", "the left hand alone");
    fm1_in.notes = Fk | C4 << 2; is("2 6 9", "D: a root off the white scale steps, no key needed");
    fm1_in.notes = Gk | C4 << 2; is("2 5 9", "the left hand changes under it");
    fm1_in.notes = C4 << 2; is("2", "let go: the root alone");
    fm1_in.notes = 0; is("", "all up");
    TSEL->p[P_VLEAD] = 1;
    fm1_in.notes = Fk; frame(); fm1_in.notes = Fk | C4; frames(3); fm1_in.notes = Fk; frames(2);
    fm1_in.notes = Fk | C4 << 7; is("-1 2 7", "VLEAD: G after C, the nearest one");
    fm1_in.notes = 0; frames(2); fm1_in.notes = C4 << 7; is("7", "VLEAD: a plain note stays where it is");
    fm1_in.notes = 0; frames(2); TSEL->p[P_VLEAD] = 0;
    fm1_in.notes = Gk; frame(); midi_in_event(0x09u | 0x90u << 8 | 62u << 16 | 100u << 24);
    is("2 5 9", "a root from MIDI, the kind from the keys");
    midi_in_event(0x08u | 0x80u << 8 | 62u << 16); fm1_in.notes = 0; is("", "its note-off ends the chord");
    for (i = 0, r = 7; i < 4000u; i++) { r = r * 1664525u + 1013904223u; fm1_in.notes ^= 1u << ((r >> 9) % 27u); frame(); }
    fm1_in.notes = 0; is("", "4000 random keys, then none");
    printf("chord: %d failed\n", fails);
    return fails != 0;
}
