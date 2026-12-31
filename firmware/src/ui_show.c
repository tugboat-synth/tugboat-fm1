/* SPDX-License-Identifier: GPL-3.0-only */
/* 26.1: what is below the four columns shows what they do, not their values once more: the colour schemes as small screens, the
 * lights on the buttons and keys, the arpeggio's notes, how the voices share the keys... One picture a page, 2..98 high (the
 * settings: ..66, a line of words below) */
UI_SMALL static void show_arrow(int32_t x, int32_t y, int32_t w, uint16_t c)
{
    int32_t i;
    for (i = 0; i < w - 6; i += 4)
        cv_rect(x + i, y, 2, 2, c);
    for (i = 0; i < 5; i++)
        cv_rect(x + w - 5 + i, y - 4 + i, 1, 10 - 2 * i, c);
}
UI_SMALL static void show_box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rr(x, y, w, h, c), cv_rr(x + 1, y + 1, w - 2, h - 2, C_BLACK);
}
UI_SMALL static void show_fm1(int32_t x, int32_t y)       /* the FM-1, 44 x 28 */
{
    int32_t i;
    show_box(x, y, 44, 28, C_GRAY);
    cv_rect(x + 4, y + 4, 12, 9, TE_MID[0]);
    for (i = 0; i < 4; i++)
        cv_rect(x + 20 + i * 5, y + 5, 3, 3, C_GRAY);
    for (i = 0; i < 9; i++)
        cv_rect(x + 4 + i * 4, y + 16, 3, 8, C_GRAY);
}
/* LOOK: every colour (a column) dark and light (a row) */
UI_SMALL static void show_look(void)
{
    uint32_t i, k, n = PAL_N, w = 240u / n;
    uint16_t ink[4] = {ink_hi[0], ink_hi[1], ink_at[0], ink_at[1]};
    for (i = 0; i < n; i++)
        for (k = 0; k < 2u; k++) {
            int32_t x = (int32_t)(i * w) + 3, y = 3 + (int32_t)k * 32, cw = (int32_t)w - 6;
            int on = i == settings.palette && k == theme_light;
            palette_t p, q;
            if (i < NPALETTES)
                p = PALETTES[i];
            else
                theme_make(&p, &theme);
            if (k)
                palette_paper(&q, &p), p = q;
            if (on)
                cv_rr(x - 3, y - 3, cw + 6, 32, C_WHITE), cv_rect(x - 1, y - 1, cw + 2, 28, C_BLACK);
            else
                cv_rect(x - 1, y - 1, cw + 2, 28, C_LINE);
            cv_rect(x, y, cw, 26, k ? PAPER : 0);
            cv_rect(x + 3, y + 3, cw / 2, 4, p.t[0]);
            cv_rect(x + cw - 8, y + 3, 5, 4, p.where);
            cv_rect(x + 3, y + 18, cw - 6, 5, p.t[2]);
            cv_rect(x + 3, y + 11, cw - 6, 7, p.t[1]);
            cv_rect(x + 3, y + 10, cw - 6, 2, p.t[0]);
        }
    ink_hi[0] = ink[0], ink_hi[1] = ink[1], ink_at[0] = ink[2], ink_at[1] = ink[3];
}
/* LIGHTS: the buttons and the keys as they are lit; the notes played: C E G */
UI_SMALL static void show_lights(void)
{
    static const uint8_t BL[11] = {1, 2, 3, 5, 6, 8, 9, 10, 12, 13, 15};      /* black keys, left of white key .. */
    uint16_t lv[4] = {TE_G2, TE_DIM[0], TE_MID[0], TE_COL[0]}, on = lv[lights_lvl & 3u];
    uint32_t i, k = lights_lvl ? lights_keys : 0u;
    for (i = 0; i < 12u; i++)
        cv_rr(4 + (int32_t)i * 20, 4, 14, 9, on);
    for (i = 0; i < 16u; i++) {                          /* F .. G: C at 4 and 11 */
        int c = i == 4u || i == 11u, play = lights_notes && (i == 4u || i == 6u || i == 8u);
        uint16_t q = play ? C_WHERE : c && lights_c && lights_lvl ? TE_COL[0] : k >= 2u ? (lights_c ? lv[lights_lvl > 1u ? lights_lvl - 1u : 1u] : on) : TE_G2;
        cv_rect((int32_t)i * 15, 20, 14, 44, q);
    }
    for (i = 0; i < 11u; i++) {
        cv_rect(BL[i] * 15 - 6, 20, 11, 27, C_BLACK);
        cv_rect(BL[i] * 15 - 5, 20, 9, 25, k >= 3u ? (lights_c ? lv[lights_lvl > 1u ? lights_lvl - 1u : 1u] : on) : TE_G1);
    }
}
/* USB+CPU: the FM-1, its sound on the way to the computer, the two processors */
UI_SMALL static void show_usb(void)
{
    int32_t i, h;
    show_fm1(2, 14);
    for (i = 0; i < 12; i++) {
        h = 4 + (int32_t)face_hash((uint32_t)i) * 18 / 1023;
        cv_rect(54 + i * 6, 28 - h / 2, 3, h, TE_COL[0]);
    }
    show_box(132, 14, 36, 22, C_GRAY), cv_rect(127, 38, 46, 3, C_GRAY);
    text_r(168 - 4, 17, usb_rate == 1u ? "44" : usb_rate == 2u ? "48" : "PC", C_GRAY);
    if (usb_serial) {
        cv_text(56, 46, &FONT_S, "> READY_", C_GRAY);
    }
    for (i = 0; i < 2; i++) {
        int on = !i || !cpu1_off;
        for (h = 0; h < 4; h++)
            cv_rect(188 + h * 6 + i * 28, 14, 2, 34, on ? C_GRAY : C_LINE);
        cv_rr(185 + i * 28, 18, 25, 26, on ? TE_MID[0] : C_LINE);
        cv_text(193 + i * 28, 23, &FONT_S, i ? "2" : "1", on ? C_BLACK : C_DIM);
    }
}
/* BT+MPE: the FM-1 and the phone or keyboard; how far a note bends */
UI_SMALL static void show_bt(void)
{
    uint32_t st = bt_state(), n = MPE_RANGE[mpe_mode % MPE_MODES], i;
    uint16_t c = st == BT_READY ? TE_COL[0] : st == BT_OFF ? C_LINE : TE_MID[0];
    show_fm1(2, 4);
    show_arrow(52, 17, 24, c), cv_icon(82, 11, ICON_BT, st == BT_OFF ? C_DIM : C_HI), show_arrow(102, 17, 24, c);
    show_box(132, 4, 18, 28, st == BT_READY ? TE_COL[0] : bt_known() ? C_GRAY : C_LINE);
    cv_icon(170, 11, ICON_TEMPO, clk_out ? C_HI : C_LINE), show_arrow(190, 17, 20, clk_out ? TE_COL[0] : C_LINE), cv_text(214, 10, &FONT_S, "PC", clk_out ? C_GRAY : C_LINE);
    cv_rect(20, 50, 200, 2, C_LINE);
    for (i = 0; i <= 16u; i++)                           /* (an octave each) */
        cv_rect(20 + (int32_t)i * 25 / 2, 47, 1, 8, C_LINE);
    if (n)
        cv_rect(120 - (int32_t)n * 100 / 96, 48, (int32_t)n * 200 / 96, 6, TE_MID[0]);
    cv_disc(120, 51, 6, n ? TE_COL[0] : C_LINE);
}
UI_SMALL static void show_system(void)
{
    char v[16];
    vg_place(VG_MARK, VG_MARK_BOX, 6, -4, 72, 0, 32768);
    cv_text(92, 14, &FONT_S, "TUGBOAT", C_HI);
    str_cpy(v, &FELUCCA_VERSION[8], sizeof v);
    cv_text(92, 32, &FONT_S, v, C_GRAY);
}
/* TEMPO: a metronome, the beats it clicks, where the tempo comes from */
UI_SMALL static void show_tempo(void)
{
    static const char *const FROM[3] = {"ITS OWN TEMPO", "TEMPO FROM USB", "TEMPO FROM MIDI"};
    uint32_t beat = song.playing ? clk_beat : 0u, i;
    int32_t dx = !song.playing ? 0 : beat & 1u ? 24 : -24, h = clamp(song.g[G_BPM], 40, 240) * 40 / 240;
    cv_seg(4608, 24064, 9216, 1536, 512, C_GRAY), cv_seg(19968, 24064, 15360, 1536, 512, C_GRAY), cv_seg(9216, 1536, 15360, 1536, 512, C_GRAY), cv_seg(4608, 24064, 19968, 24064, 512, C_GRAY);
    cv_seg(12288, 21504, (48 + dx) * 256, 3584, 512, TE_COL[0]);
    cv_disc(48 + dx * (h + 12) / 70, 72 - h, 6, TE_COL[0]);
    for (i = 0; i < 4u; i++)                             /* (it clicks: full) */
        cv_disc(112 + (int32_t)i * 34, 24, song.playing && (beat & 3u) == i ? 11 : 8,
                song.playing && (beat & 3u) == i ? C_WHERE : song.g[G_CLOCK] == 2 ? TE_COL[0] : song.g[G_CLOCK] ? TE_MID[0] : C_LINE);
    cv_text(102, 48, &FONT_S, FROM[clamp(song.g[G_SYNC], 0, 2)], C_HI);
    cv_text(102, 66, &FONT_S, song.g[G_ROUTE] ? "MIDI IN: CLOCK" : "MIDI IN: NOTES", C_GRAY);
}
/* TUNING: how far each note is from equal temperament */
UI_SMALL static void show_tuning(void)
{
    uint32_t i;
    cv_rect(0, 40, 240, 1, C_DIM);
    for (i = 0; i < 12u; i++) {
        int32_t v = clamp(tun_tab[60u + i] * 36 / 2048, -36, 36), x = (int32_t)i * 20 + 3;
        uint16_t c = i == tune_cfg.root % 12u ? C_WHERE : TE_COL[0];
        cv_rect(x + 6, v > 0 ? 40 - v : 40, 2, v > 0 ? v : -v, TE_MID[0]);
        cv_rr(x, 38 - v, 14, 5, c);
        cv_text(x + 7 - text_w(&FONT_S, N_NOTE[i]) / 2, 80, &FONT_S, N_NOTE[i], i == tune_cfg.root % 12u ? C_WHERE : C_GRAY);
    }
}
UI_SMALL static void show_midi(void)
{
    uint32_t i, k;
    for (k = 0; k < 2u; k++) {
        cv_text(4, 6 + (int32_t)k * 24, &FONT_S, k ? "OUT" : "IN", C_GRAY);
        for (i = 0; i < 16u; i++) {
            int on = k ? i == (midi_out_ch & 15u) : !midi_in_ch || i + 1u == midi_in_ch;
            cv_rr(34 + (int32_t)i * 13, 6 + (int32_t)k * 24, 11, 16, on ? TE_COL[0] : C_LINE);
        }
    }
    for (i = 0; i < 9u; i++)                             /* the keys: to the sound, or only out */
        cv_rect(4 + (int32_t)i * 6, 62, 5, 26, C_GRAY);
    show_arrow(66, 74, 40, midi_local_off ? C_LINE : TE_COL[0]);
    cv_text(114, 58, &FONT_S, "SOUND", midi_local_off ? C_DIM : C_HI);
    cv_text(114, 76, &FONT_S, "MIDI OUT", C_HI);
}
UI_SMALL static void show_midi2(void)
{
    list_line(0, 0, ICON_MIDI, "MIDI PICKS SOUNDS", "IN", !midi_pc_off);
    list_line(1, 0, ICON_MIDI, "KNOBS SEND MIDI", "OUT", midi_cc_out != 0u);
    list_line(2, 0, ICON_MIDI, midi_breath == 2u ? "BREATH: LOUDER, BRIGHTER" : "BREATH: LOUDER", "IN", midi_breath != 0u);
    list_line(3, 0, ICON_MIDI, "KEYS SEND NOTES", "OUT", 1);
    list_line(4, 0, ICON_MIDI, "THE LOOP SENDS NOTES", "OUT", song.g[G_MIDI] != 0);
}
/* VOICE: three keys, each held into the next (outlined): what sounds (full) */
UI_SMALL static void show_voice(const track_t *t)
{
    static const uint8_t ON[3] = {6, 78, 150}, OFF[3] = {120, 192, 234}, Y[3] = {78, 28, 54};
    uint32_t m = voice_mode(t), pr = (uint32_t)t->p[P_PRIO], i, k, n = m == V_UNISON ? 4u : m == V_PUNI2 ? 2u : m == V_PUNI4 ? 4u : 1u;
    int32_t gl = t->p[P_GLIDE] * t->p[P_GLIDE] / 340, x, y = 0, last = -1;
    for (i = 0; i < 3u; i++)
        cv_rr(ON[i], Y[i] - 9, OFF[i] - ON[i], 20, C_LINE), cv_rr(ON[i] + 1, Y[i] - 8, OFF[i] - ON[i] - 2, 18, C_BLACK);
    if (voice_poly((int)m)) {
        for (i = 0; i < 3u; i++)
            for (x = ON[i]; x < OFF[i]; x++) {
                int32_t from = i ? Y[i - 1u] : Y[0], d = x - ON[i];
                y = gl && d < gl ? from + (Y[i] - from) * d / gl : Y[i];
                for (k = 0; k < n; k++)
                    cv_rect(x, y - 1 + ((int32_t)k * 2 - (int32_t)n + 1) * 2, 1, n > 1u ? 2 : 4, TE_COL[0]);
            }
        return;
    }
    for (x = ON[0]; x < OFF[2]; x++) {
        int32_t now = -1;
        for (i = 0; i < 3u; i++)
            if (x >= ON[i] && x < OFF[i] && (now < 0 || pr == 0u || (pr == 1u ? Y[i] > Y[now] : Y[i] < Y[now])))
                now = (int32_t)i;
        if (now != last) {
            if (last < 0 || !gl)
                y = Y[now] * 256;
            if (last < 0 || m == V_MONO)                 /* (it starts again) */
                cv_rect(x, Y[now] - 9, 2, 20, C_WHERE);
            last = now;
        }
        if (gl)
            y += clamp(Y[now] * 256 - y, -50 * 256 / gl, 50 * 256 / gl);
        for (k = 0; k < n; k++)
            cv_rect(x, y / 256 - 1 + ((int32_t)k * 2 - (int32_t)n + 1) * 2, 1, n > 1u ? 2 : 4, TE_COL[0]);
    }
}
/* VOICE 2: eight voices from left to right (WIDTH), sharp and flat (DTUNE), none quite like the other (VINTG) */
UI_SMALL static void show_voices(const track_t *t)
{
    int32_t i;
    cv_rect(120, 4, 1, 80, C_LINE), cv_rect(10, 44, 220, 1, C_LINE);
    cv_text(4, 82, &FONT_S, "L", C_GRAY), cv_text(228, 82, &FONT_S, "R", C_GRAY);
    for (i = 0; i < 8; i++) {
        int32_t v = t->p[P_VINT], x = 120 + (i * 2 - 7) * t->p[P_SPREAD] * 14 / 127, y = 44 + ((i * 5 % 8) * 2 - 7) * t->p[P_DETUNE] * 5 / 127;
        x += ((int32_t)face_hash((uint32_t)i) - 512) * v / 4000, y += ((int32_t)face_hash((uint32_t)i + 9u) - 512) * v / 6000;
        cv_disc(clamp(x, 8, 232), clamp(y, 6, 82), 5, i & 1 ? TE_COL[0] : TE_MID[0]);
    }
}
/* ARP, ARP 2, SPICE: a bar of it on C E G, as the knobs set it */
UI_SMALL static void show_arp(const track_t *t)
{
    static const uint8_t PER[6] = {4, 8, 16, 32, 12, 24}, SEMI[3] = {0, 4, 7};
    uint32_t mode = (uint32_t)t->p[P_AMODE], n = PER[clamp(t->p[P_ARATE], 0, 5)], len = 3u * (uint32_t)clamp(t->p[P_AOCT], 1, 4), i, k, w = 0;
    int32_t top = 12 * clamp(t->p[P_AOCT], 1, 4) + (t->p[P_SPICE] ? 12 : 0), step = 240 / (int32_t)n;
    uint32_t cyc = 2u * len - 2u;
    for (i = 0; i <= 4u; i++)
        cv_rect(i == 4u ? 239 : (int32_t)i * 60, 2, 1, 96, C_LINE);
    for (i = 0; i < n; i++) {
        uint32_t j = i % (uint32_t)clamp(t->p[P_SLOOP], 1, 16), a = i % cyc, at, r = face_hash(j * 7u + (uint32_t)t->p[P_DICE] * 13u + 3u);
        int32_t x = (int32_t)i * step + ((i & 1u) ? step * t->p[P_ASWING] / 200 : 0), g = clamp((step - 1) * t->p[P_AGATE] / 127, 2, step), s;
        uint16_t c = mode ? TE_COL[0] : C_DIM;
        switch (mode) {
        case AM_DN: at = len - 1u - i % len; break;
        case AM_UPDN: at = a < len ? a : cyc - a; break;
        case AM_DNUP: at = a < len ? len - 1u - a : a - (len - 1u); break;
        case AM_RND: case AM_TURING: at = face_hash(j + 40u) % len; break;
        case AM_CONV: a = i % len, at = a & 1u ? len - 1u - a / 2u : a / 2u; break;
        case AM_DIVG: a = len - 1u - i % len, at = a & 1u ? len - 1u - a / 2u : a / 2u; break;
        case AM_PINKY: at = a & 1u ? len - 1u : a / 2u; break;
        case AM_THUMB: at = a & 1u ? 1u + a / 2u : 0u; break;
        case AM_WALK: w = !i ? 0u : !w ? 1u : w == len - 1u || face_hash(i + 80u) & 1u ? w - 1u : w + 1u; at = w; break;
        default: at = i % len; break;
        }
        if ((int32_t)(face_hash(i + 200u) >> 3) > t->p[P_APROB])   /* (CHANCE: left out) */
            c = C_LINE;
        for (k = 0; k < (mode == AM_CHORD ? 3u : 1u); k++) {
            uint32_t q = mode == AM_CHORD ? k : at;
            s = SEMI[q % 3u] + 12 * (int32_t)(q / 3u) + (mode == AM_UP8 && i % (len + 1u) == len ? 12 : 0);
            if ((int32_t)(r >> 3) < t->p[P_SPICE])       /* (SPICE: another note) */
                s += r & 1u ? 12 : 7, c = c == C_LINE ? c : C_WHERE;
            cv_rr(x, 90 - clamp(s, 0, top) * 82 / top, g < 3 ? 3 : g, 6, c);
        }
    }
}
/* TOUCH: what each does */
UI_SMALL static void show_touch(const track_t *t)
{
    static const char *const FROM[3] = {"KEY SPEED", "MOD WHEEL", "KEY PRESSURE"};
    static const char *const TO[] = {"OFF", "VIBRATO", "BRIGHTNESS", "SHAPE", "WAH", "TREMOLO", "ROLL"};
    uint32_t k;
    for (k = 0; k < 3u; k++) {
        int32_t v = t->p[k == 0u ? P_VELF : k == 1u ? P_MWDST : P_ATDST], y = 6 + (int32_t)k * 32;
        uint16_t c = v ? TE_COL[0] : C_LINE;
        cv_text(4, y, &FONT_S, FROM[k], v ? C_GRAY : C_DIM);
        show_arrow(112, y + 8, 24, c);
        cv_text(146, y, &FONT_S, !k ? (v < 0 ? "DARKER" : v ? "BRIGHTER" : "OFF") : TO[(uint32_t)v % NELEM(TO)], v ? C_HI : C_DIM);
    }
}
/* RANDOM: which parts change, how far */
UI_SMALL static void show_random(void)
{
    static const char *const PART[5] = {"SYNTH", "ENV", "MOD", "FX", "OPS"};
    static const uint8_t MASK[7] = {1, 3, 15, 2, 4, 8, 16};
    uint32_t i, m = MASK[(uint32_t)xv[X_RNDWHAT] % 7u];
    int32_t x = 4, a = xv[X_RNDAMT];
    for (i = 0; i < (m & 16u ? 5u : 4u); i++) {
        int32_t w = text_w(&FONT_S, PART[i]) + 8;
        cv_rr(x, 2, w, 18, m >> i & 1u ? TE_COL[0] : C_LINE);
        cv_text(x + 4, 3, &FONT_S, PART[i], m >> i & 1u ? C_BLACK : C_DIM);
        x += w + 6;
    }
    for (i = 0; i < 20u; i++) {                          /* where a knob is, how far a roll can take it, where it may land */
        int32_t y = 60 + ((int32_t)face_hash(i + 30u) - 512) / 40, r = a * 30 / 127, to = y + ((int32_t)face_hash(i + 60u) - 512) * r / 512;
        cv_rect(4 + (int32_t)i * 12, clamp(y - r, 26, 96), 4, clamp(2 * r, 2, 70), TE_DIM[0]);
        cv_rect(2 + (int32_t)i * 12, clamp(to, 26, 94) - 1, 8, 4, TE_COL[0]);
    }
}
UI_SMALL static void show_clear(void)
{
    list_knob(0, 0, "EMPTIES THE LOOP");
    list_knob(1, 1, "A PLAIN SOUND");
    list_knob(2, 3, "BOTH");
}
/* the picture of page pg; 0: it has none */
UI_SMALL static int std_show(const page_t *pg)
{
    const track_t *t = TSEL;
    switch (pg->fam) {
    case FAM_ARP: show_arp(t); return 1;
    case FAM_SAVE: show_clear(); return 1;
    case FAM_LFO:
        if (pg->id[0] != P_VELF)
            return 0;
        show_touch(t);
        return 1;
    case FAM_EDIT:
        if (pg->scope == SC_SYN && pg->id[0] == X_RNDAMT)
            show_random();
        else if (pg->scope == SC_TRACK && pg->id[0] == P_VOICE)
            show_voice(t);
        else if (pg->scope == SC_TRACK && pg->id[0] == P_ALLOC)
            show_voices(t);
        else
            return 0;
        return 1;
    case FAM_GLO: break;
    default: return 0;
    }
    if (pg->scope == SC_SET)
        switch (pg->id[0]) {
        case MI_THEME: show_look(); return 1;
        case MI_LIGHTS: show_lights(); return 1;
        case MI_RATE: show_usb(); return 1;
        case MI_BT: show_bt(); return 1;
        default: show_system(); return 1;
        }
    if (pg->scope == SC_GLOBAL && pg->id[0] == G_BPM)
        show_tempo();
    else if (pg->scope == SC_SYN)
        pg->id[0] == X_TSYS ? show_tuning() : pg->id[0] == X_MIN ? show_midi() : show_midi2();
    else
        return 0;
    return 1;
}
