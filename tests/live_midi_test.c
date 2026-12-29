/* SPDX-License-Identifier: GPL-3.0-only */
/* Tugboat as a live synth (TUGBOAT_SYNTH 1), on the harness of tests/ui_pages_test.c (the real UI and keys, the audio
 * between frames). MIDI comes in byte by byte through the TRS parser (midi_uart.c um_byte), as from the jack:
 *   IN CH     another channel plays nothing, MPE on too (#54)
 *   CLOCK     the TRS clock sets the tempo; START, STOP, CONTINUE, MMC play / stop (TRS and USB); SYNC INT ignores them
 *   PEDAL     a note held by the pedal sounds as one held by its key (#38); with the arp on, the pedal keeps the arp's
 *             notes and its steps are not piled up (#15)
 *   CHORDS    a chord let go as the next comes: the shared notes stay (#65), from the keys and from MIDI
 *   OCT       OCT- / OCT+ move the TUNING's degrees a period (#4)
 *   MIDI      chord mode and QNT on MIDI notes, not on MPE (#16) */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"

static void trs(const uint8_t *b, uint32_t n) { while (n--) um_byte(*b++); }
static void trs3(uint32_t a, uint32_t b, uint32_t c) { um_byte(a); um_byte(b); if ((a & 0xE0u) != 0xC0u) um_byte(c); }
static uint32_t gated(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[0].v[i].active && trk[0].v[i].gate;
    return n;
}
static int sounds(uint32_t note)                     /* a gated voice plays note */
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (trk[0].v[i].active && trk[0].v[i].gate && trk[0].v[i].note == note)
            return 1;
    return 0;
}
static int32_t env_of(uint32_t note)
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (trk[0].v[i].active && trk[0].v[i].gate && trk[0].v[i].note == note)
            return trk[0].v[i].env;
    return -1;
}
static void all_off(void)
{
    trs3(0xB0, 64, 0);
    trs3(0xB0, 123, 0);
    frames(40);
}
static void sound(uint32_t e, const char *name)
{
    uint32_t p;
    for (p = 0; p < ENGINES[e]->npresets && strcmp(ENGINES[e]->presets[p].name, name); p++)
        ;
    set_engine_of(TSEL, e);
    apply_preset_to(TSEL, p % ENGINES[e]->npresets);
    trk[1].p[P_LYMODE] = LY_OFF;
    frames(10);
}

static void t_in_ch(void)
{
    uint32_t a, b, c, d;
    midi_in_ch = 3;
    trs3(0x90, 60, 100); frames(2); a = gated(); trs3(0x80, 60, 0);
    trs3(0x92, 62, 100); frames(2); b = gated(); trs3(0x82, 62, 0); frames(20);
    check(a == 0 && b >= 1, "IN CH 3 (#54): from the TRS jack, channel 1 plays nothing, channel 3 plays");
    mpe_mode = 1;
    trs3(0x90, 60, 100); frames(2); c = gated(); trs3(0x80, 60, 0);
    trs3(0x92, 62, 100); frames(2); d = gated(); trs3(0x82, 62, 0); frames(20);
    check(c == 0 && d >= 1, "IN CH 3 with MPE on (#54): channel 1 still plays nothing, channel 3 plays");
    mpe_mode = 0;
    midi_in_ch = 0;
    all_off();
}

/* pulses at bpm from the TRS jack for ms, between the frames (a frame: 16 ms) */
static double clk_t;
static void clock_for(double bpm, uint32_t ms)
{
    double per = 60000.0 / bpm / 24.0, end = fm1_ms + ms;
    while (fm1_ms < end) {
        while (clk_t <= fm1_ms) {
            um_byte(0xF8);
            clk_t += per;
        }
        frame();
    }
}
static void t_clock(void)
{
    uint32_t tick0;
    int ok;
    song.g[G_SYNC] = 2;                                   /* TRS */
    clk_t = fm1_ms;
    clock_for(100.0, 6000);
    check(song.g[G_BPM] == 100 && !song.playing, "TRS clock at 100 BPM: the tempo is 100, stopped until START");
    um_byte(0xFA); clock_for(100.0, 500);
    ok = song.playing != 0;
    tick0 = song.tick;
    clock_for(100.0, 1000);
    check(ok && song.tick > tick0 && song.g[G_BPM] == 100, "TRS START: playing at the clock's tempo");
    um_byte(0xFC); clock_for(100.0, 200);
    ok = !song.playing;
    um_byte(0xFB); clock_for(100.0, 200);
    check(ok && song.playing, "TRS STOP stops, CONTINUE plays on");
    um_byte(0xF8); um_byte(0xFE); um_byte(0xFC); clock_for(100.0, 200);   /* (active sensing among them) */
    ok = !song.playing;
    trs((const uint8_t[]){0xF0, 0x7F, 0x7F, 0x06, 0xF8, 0x02, 0xF7}, 7); clock_for(100.0, 200);   /* MMC play (a pulse in it) */
    ok &= song.playing != 0;
    trs((const uint8_t[]){0xF0, 0x7F, 0x7F, 0x06, 0x01, 0xF7}, 6); clock_for(100.0, 200);
    check(ok && !song.playing, "TRS MMC play and stop (an MPK mini's transport): START and STOP");
    song.g[G_SYNC] = 1;                                   /* USB */
    {
        static const uint8_t play[] = {0xF0, 0x7F, 0x7F, 0x06, 0x02, 0xF7}, stop[] = {0xF0, 0x7F, 0x7F, 0x06, 0x01, 0xF7};
        uint32_t i;
        for (i = 0; i < 6u; i++) sysex_byte(play[i]);
        frames(10);
        ok = song.playing != 0;
        for (i = 0; i < 6u; i++) sysex_byte(stop[i]);
        frames(10);
        check(ok && !song.playing, "USB MMC play and stop: START and STOP");
    }
    song.g[G_SYNC] = 0;                                   /* INT: the transport from outside is not taken */
    um_byte(0xFA); frames(10);
    check(!song.playing, "SYNC INT: a START from the jack is ignored");
    {   /* 26.1: MMC is a button: it works without SYNC, record too */
        static const uint8_t M[3] = {2, 1, 6};
        int is[3]; uint32_t i;
        for (i = 0; i < 3u; i++) {
            trs((const uint8_t[]){0xF0, 0x7F, 0x7F, 0x06, M[i], 0xF7}, 6); frames(10);
            is[i] = i == 2u ? rec_wait != 0 : song.playing != 0;
        }
        check(is[0] && !is[1] && is[2], "SYNC INT: MMC play, stop and record from the jack work");
        rec_toggle();
    }
    transport_req = 2; frames(5);
}

static void t_pedal(void)
{
    int32_t held, ped;
    sound(1, "RHODES");
    trs3(0x90, 60, 100); frames(150);
    held = env_of(60);
    trs3(0x80, 60, 0); frames(200);
    trs3(0xB0, 64, 127); trs3(0x90, 60, 100); frames(2); trs3(0x80, 60, 0); frames(148);
    ped = env_of(60);
    check(held > 0 && ped == held, "pedal (#38): a note the pedal holds fades as one held by its key (same level)");
    trs3(0xB0, 64, 0); frames(5);
    check(gated() == 0, "pedal up: its notes let go");
    all_off();
}

static void t_arp_pedal(void)
{
    uint32_t pile = 0, k, kept;
    sound(1, "RHODES");
    TSEL->p[P_AMODE] = 1;                                 /* UP */
    trs3(0xB0, 64, 127);
    trs3(0x90, 60, 100); trs3(0x90, 64, 100); frames(4);
    trs3(0x80, 60, 0); trs3(0x80, 64, 0);
    for (k = 0; k < 120u; k++) {                           /* ~2 s with the keys up, the pedal down */
        frame();
        if (gated() > pile)
            pile = gated();
    }
    kept = trk[0].nheld;
    check(kept == 2u && pile <= 2u, "arp + pedal (#15): the pedal keeps the arp going, its steps are not piled up");
    trs3(0xB0, 64, 0); frames(60);
    check(trk[0].nheld == 0 && gated() == 0, "arp + pedal up: the arp stops");
    trs3(0x90, 62, 100); frames(30); trs3(0x80, 62, 0); frames(60);
    check(trk[0].nheld == 0 && gated() == 0, "arp without the pedal: a key let go ends it, as before");
    TSEL->p[P_AMODE] = 0;
    all_off();
}

static void t_chords(void)
{
    uint32_t c = 7, a = 4;                                /* the keys of C4 and A3 (white keys walk the scale) */
    sound(1, "RHODES");
    TSEL->p[P_CHORD] = 1, TSEL->p[P_SCALE] = 1, TSEL->p[P_ROOT] = 0;   /* triads in C major */
    fm1_in.notes |= 1u << c; frames(3);
    fm1_in.notes |= 1u << a; frames(3);                   /* A minor: A C E, C and E shared with C major */
    fm1_in.notes &= ~(1u << c); frames(3);
    check(sounds(57) && sounds(60) && sounds(64) && gated() == 3u,
          "chords (#65): C let go as Am comes, Am keeps its three notes (A C E)");
    fm1_in.notes = 0; frames(40);
    check(gated() == 0, "chords: Am let go, nothing left");
    /* MIDI (#16): the same chord mode on notes from the jack; shared notes too */
    trs3(0x90, 60, 100); frames(2);
    check(sounds(60) && sounds(64) && sounds(67), "MIDI + chord mode (#16): C4 plays C E G");
    trs3(0x90, 57, 100); frames(2);
    trs3(0x80, 60, 0); frames(3);
    check(sounds(57) && sounds(60) && sounds(64) && gated() == 3u, "MIDI chords: C let go as Am comes, A C E go on");
    trs3(0x80, 57, 0); frames(40);
    check(gated() == 0, "MIDI chords: Am let go, nothing left");
    TSEL->p[P_CHORD] = 1;
    trs3(0x90, 60, 100); frames(2);
    TSEL->p[P_CHORD] = 0;                                 /* changed while held: its note-off still ends its chord */
    trs3(0x80, 60, 0); frames(40);
    check(gated() == 0, "MIDI chords: chord mode off while held, the chord still ends");
    TSEL->p[P_QUANT] = 1;
    trs3(0x90, 61, 100); frames(2);
    check(sounds(60) && gated() == 1u, "MIDI + QNT (#16): C#4 snaps to C4 in C major");
    trs3(0x80, 61, 0); frames(40);
    mpe_mode = 1, TSEL->p[P_CHORD] = 1;
    trs3(0x92, 61, 100); frames(2);
    check(sounds(61) && gated() == 1u, "MIDI + chord mode + QNT, MPE on: the note as it comes");
    trs3(0x82, 61, 0); frames(40);
    mpe_mode = 0;
    TSEL->p[P_CHORD] = 0, TSEL->p[P_QUANT] = 0, TSEL->p[P_SCALE] = 0;
    all_off();
}

static void t_oct(void)
{
    static const struct { uint8_t sys, n; int8_t steps; } T[] = {
        {TU_EQUAL, 0, 12}, {TU_JUST, 0, 12}, {TU_SLENDRO, 0, 5}, {TU_PELOG, 0, 7}, {TU_19, 0, 19}, {TU_24, 0, 24},
        {TU_31, 0, 12}, {TU_USER, 13, 13}, {TU_USER, 17, 17}, {TU_USER, 41, 12}};
    uint32_t i, ok = 1;
    tune_t keep = tune_cfg;
    for (i = 0; i < NELEM(T); i++) {
        int32_t lo, hi;
        tune_cfg.sys = T[i].sys;
        if (T[i].n)
            tune_cfg.n = T[i].n;
        tune_build();
        song.octave = 0; lo = (int32_t)kb_map(TSEL, 7);
        song.octave = 1; hi = (int32_t)kb_map(TSEL, 7);
        if (hi - lo != T[i].steps) {
            printf("oct: %s (n %u): OCT+ moved %d, want %d\n", N_TUNE[T[i].sys], T[i].n, hi - lo, T[i].steps);
            ok = 0;
        }
    }
    song.octave = 0;
    tune_cfg = keep;
    tune_build();
    check(ok, "OCT+ (#4): 12 steps, 5 SLENDRO, 7 PELOG, 19 / 24-EDO, USER 13 / 17; 31-EDO and USER 41 (> 26 keys): 12");
}

int main(int argc, char **argv)
{
    uint32_t i;
    outdir = argc > 1 ? argv[1] : "build/host";
    bank_resolve();
    panel = PANEL_DEFAULT;
    layers_init();
    host_tracks_init();
    for (i = 0; i < NPART; i++) {
        set_engine_of(&trk[i], TRK_DEF[i][0]);
        apply_preset_to(&trk[i], TRK_DEF[i][1]);
        trk[i].engine = trk[i].eng_req;
    }
    go_home(); frames(3);
    t_in_ch();
    t_clock();
    t_pedal();
    t_arp_pedal();
    t_chords();
    t_oct();
    printf(fails ? "live: %d FAILED\n" : "live: all passed\n", fails);
    return fails != 0;
}
