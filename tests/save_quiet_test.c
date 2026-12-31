/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The FM-1 saves the sound by itself, which stops the audio for a moment: never between the notes of somebody who plays a MIDI
 * keyboard, never in a reverb's tail; soon after, though, and also under a hum that never ends */
#include "editor_host.c"
static uint32_t bad;
static void go(uint32_t ms)                          /* the audio, and the main loop every 16 ms */
{
    int32_t o[2 * CTL];
    uint32_t n = FS / 1000 * ms / CTL, i;
    static uint32_t frac, ui_at;
    for (i = 0; i < n; i++) {
        mix_block(o, CTL);
        frac += CTL * 1000u, fm1_ms += frac / FS, frac %= FS;
        if (fm1_ms - ui_at >= 16u)
            ui_at = fm1_ms, autosave_tick(), sections_flush();
    }
}
static void key(int n, int v) { midi_in_q[mi_w % MQ] = (v ? 0x9u : 0x8u) | (v ? 0x90u : 0x80u) << 8 | (uint32_t)n << 16 | (uint32_t)v << 24; mi_w++; }
static void ck(const char *w, int ok, double v) { printf("save: %s (%.1f)%*s\n", w, v, 4, ok ? "ok" : "FAIL"), bad += !ok; }
int main(void)
{
    uint32_t i, s, t0;
    harness_init();
    settings.magic = SETTINGS_MAGIC;
    go_home(), ui_frame(), bank_resolve();
    song.master_q12 = 1024;
    song.g[G_FXT(3)] = FT_HALL, song.g[G_FXT(3) + 1] = 127, song.g[G_FXT(3) + 2] = 120, song.g[G_FXT(3) + 3] = 20, song.g[G_FXT(3) + 4] = 0;
    go(25000);
    s = autosave_ms;
    for (i = 0; i < 40; i++)                         /* a note, a gap of 0.8 s; the sound changes as one plays */
        TSEL->p[P_E4] = (int16_t)(60 + i), song_dirty = 1, key(48 + (int)(i % 12u), 100), go(250), key(48 + (int)(i % 12u), 0), go(800);
    ck("none in 42 s of playing from a keyboard", autosave_ms == s && song_dirty, (autosave_ms - s) / 1000.);
    t0 = fm1_ms;
    for (i = 0; i < 600 && autosave_ms == s; i++)
        go(50);
    ck("then one, when the last note and its hall are gone, seconds after", autosave_ms != s && fm1_ms - t0 > 2000u && fm1_ms - tail_ms >= 500u,
       (fm1_ms - t0) / 1000.);
    go(6000);
    ck("the settings too", !song_dirty, song_dirty);
    s = autosave_ms, TSEL->p[P_E4] = 33;
    t0 = fm1_ms;
    for (i = 0; i < 900 && autosave_ms == s; i++)    /* a hum */
        go(50), vis_tap[0] = 500, still_watch(), vis_tap[0] = 0;
    ck("a hum that never ends: it saves all the same", autosave_ms != s && fm1_ms - t0 < 32000u, (fm1_ms - t0) / 1000.);
    return bad != 0;
}
