/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Parameter icons: a 12 x 12 px, 2-bit glyph left of each column label.
 * Art: assets/icons.svg + icons.json -> build/gen/felucca_icons.h
 * (tools/gen_icons.py). Which icon a parameter gets is decided here, by its label.
 * FELUCCA_ICONS=0 turns them off (labels get their full width back). */
#ifndef UI_SMALL
#define UI_SMALL                                   /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
#include "felucca_icons.h"
#ifndef FELUCCA_ICONS
#define FELUCCA_ICONS (FELUCCA_ICONS_N > 0)   /* on when the atlas has icons */
#endif
#if FELUCCA_ICONS && FELUCCA_ICONS_N == 0
#error "FELUCCA_ICONS=1 but felucca_icons.h has no icons (assets/icons.svg missing?)"
#endif
#define ICON_NONE 0xFFu                   /* no icon (empty column) */
#define ICON_AUTO 0xFEu                   /* draw_column: look the label up */
#define ICON_GAP 2                        /* px between the icon and the label */

#if FELUCCA_ICONS
typedef struct {
    const char *label;
    uint8_t icon;
} icon_map_t;

/* label -> icon. Labels shared by several parameters (RATE, WAVE, SET) are
 * told apart by descriptor in param_icon(). Unknown labels get ICON_GENERIC. */
static const icon_map_t ICON_MAP[] = {
    /* track: ENV, LFO, destinations */
    {"LEVEL", ICON_LEVEL}, {"ATK", ICON_ATTACK}, {"DEC", ICON_DECAY}, {"SUS", ICON_SUSTAIN},
    {"REL", ICON_RELEASE}, {"PITCH", ICON_PITCH}, {"SHAPE", ICON_SHAPE}, {"FX", ICON_MOD},
#if TUGBOAT_SYNTH                                       /* (the drum machine's, the effects' own names) */
    {"KICK", ICON_LEVEL}, {"SNARE", ICON_LEVEL}, {"HATS", ICON_LEVEL}, {"DELAY", ICON_DELAY}, {"PING", ICON_DELAY}, {"ROOM", ICON_REVERB},
    {"PLATE", ICON_REVERB}, {"HALL", ICON_REVERB}, {"SHIMR", ICON_REVERB}, {"FUZZ", ICON_DRIVE}, {"SOFT", ICON_DRIVE}, {"HARD", ICON_DRIVE},
    {"MCHOR", ICON_CHORUS}, {"JUNO1", ICON_CHORUS}, {"JUNO2", ICON_CHORUS}, {"JUN12", ICON_CHORUS}, {"PHASR", ICON_CHORUS}, {"FLANG", ICON_CHORUS},
    {"DECAY", ICON_DECAY},
#endif
    {"RATE", ICON_RATE},
    {"WAVE", ICON_WAVE}, {"PHASE", ICON_PHASE}, {"FADE", ICON_FADE}, {"AMP", ICON_LEVEL},
    /* arp, scale */
    {"MODE", ICON_ARP}, {"OCT", ICON_OCTAVE}, {"GATE", ICON_GATE}, {"SWING", ICON_SWING}, {"PROB", ICON_PROB}, {"CHANCE", ICON_PROB},
    {"HOLD", ICON_HOLD}, {"ORD", ICON_ORDER}, {"ROOT", ICON_PITCH}, {"SCALE", ICON_SCALE},
    {"QUANT", ICON_QUANTIZE}, {"TRANS", ICON_TRANSPOSE}, {"LEN", ICON_LENGTH}, {"LENGTH", ICON_LENGTH}, {"DIV", ICON_DIVISION},
    {"CHORD", ICON_SCALE}, {"STRUM", ICON_STEPS}, {"VLEAD", ICON_ORDER}, {"SPICE", ICON_PROB},
    {"DICE", ICON_PROB}, {"SPLIT", ICON_SCALE},
    /* fx, voice */
    {"CHOR", ICON_CHORUS}, {"DLY", ICON_DELAY}, {"REV", ICON_REVERB}, {"VOICE", ICON_VOICE},
    {"GLIDE", ICON_GLIDE}, {"GLMOD", ICON_GLIDE}, {"PRIO", ICON_ORDER}, {"ALLOC", ICON_VOICE},
    {"DTUNE", ICON_DETUNE}, {"PAN", ICON_PAN}, {"MUTE", ICON_MUTE}, {"WIDTH", ICON_PAN}, {"VINTG", ICON_TAPE},
    {"FILT", ICON_CUTOFF}, {"DJ FLT", ICON_CUTOFF}, {"ORDER", ICON_ORDER}, {"CHAIN", ICON_ALGORITHM},
    /* macros, matrix, MOD SEQ */
    {"BRITE", ICON_TONE}, {"TIMBR", ICON_SHAPE}, {"MOVE", ICON_VIBRATO}, {"SPACE", ICON_REVERB},
    {"SRC", ICON_MOD}, {"SOURCE", ICON_MOD}, {"DEST", ICON_MOD}, {"AMT", ICON_LEVEL}, {"AMOUNT", ICON_LEVEL}, {"LANE", ICON_STEPS}, {"VALUE", ICON_LEVEL},
    {"SMTH", ICON_GLIDE}, {"SMOOTH", ICON_GLIDE}, {"M1", ICON_MOD}, {"M2", ICON_MOD}, {"M3", ICON_MOD}, {"M4", ICON_MOD},
    {"MORPH", ICON_SHAPE},
#if TUGBOAT_SYNTH                                       /* (where a macro goes) */
    {"P1", ICON_PITCH}, {"P2", ICON_PITCH}, {"P3", ICON_PITCH}, {"LVL1", ICON_LEVEL}, {"LVL2", ICON_LEVEL}, {"LVL3", ICON_LEVEL},
    {"CUT1", ICON_CUTOFF}, {"CUT2", ICON_CUTOFF}, {"RES1", ICON_RESO}, {"RES2", ICON_RESO}, {"LFO1", ICON_RATE}, {"LFO2", ICON_RATE},
    {"LFO3", ICON_RATE}, {"FBAL", ICON_MIX}, {"RING", ICON_FOLD}, {"SHP1", ICON_FOLD}, {"SHP2", ICON_FOLD}, {"SHP3", ICON_FOLD},
    {"FX1MX", ICON_MIX}, {"FX2MX", ICON_MIX}, {"FX3MX", ICON_MIX}, {"FX4MX", ICON_MIX},
#endif
    /* global */
    {"BPM", ICON_TEMPO}, {"CLK", ICON_TEMPO}, {"CLICK", ICON_ATTACK}, {"TUNE", ICON_TUNE}, {"TIME", ICON_TIME},
    {"FDBK", ICON_FEEDBACK}, {"COLOR", ICON_TONE}, {"MIX", ICON_MIX}, {"SIZE", ICON_SIZE}, {"DAMP", ICON_DAMP},
    {"MIDI", ICON_MIDI}, {"SYNC", ICON_TEMPO}, {"CPU", ICON_CHIP}, {"SLOT", ICON_SAVE}, {"LOAD", ICON_LOAD},
    {"SAVE", ICON_SAVE}, {"ENG", ICON_WAVE}, {"TYPE", ICON_WAVE}, {"SOUND", ICON_SAVE}, {"CLRSQ", ICON_CLEAR},
    {"CLRLP", ICON_CLEAR}, {"INIT", ICON_CLEAR}, {"ERASE", ICON_CLEAR}, {"CH", ICON_MIDI}, {"LOW", ICON_TONE},
    {"MID", ICON_TONE}, {"HIGH", ICON_TONE}, {"COMP", ICON_LEVEL}, {"DUST", ICON_NOISE}, {"LO-FI", ICON_NOISE}, {"PRE", ICON_TIME},
    {"USB", ICON_MIDI}, {"IN", ICON_MIDI}, {"OUT", ICON_MIDI}, {"A4", ICON_TUNE}, {"UNDO", ICON_UNDO},
    /* engines (eng_*.c edit[] labels) */
    {"NOISE", ICON_NOISE}, {"CUT", ICON_CUTOFF}, {"RES", ICON_RESO}, {"DRIVE", ICON_DRIVE},
    {"GAIN", ICON_DRIVE}, {"DIST", ICON_DRIVE}, {"SUST", ICON_DRIVE}, {"FUZZ", ICON_DRIVE}, {"OCTAVE", ICON_OCTAVE}, {"FILTER", ICON_CUTOFF}, {"BIAS", ICON_SHAPE},
    {"TRACK", ICON_KEYTRACK}, {"ALG", ICON_ALGORITHM}, {"R2", ICON_RATIO}, {"R3", ICON_RATIO},
    {"R4", ICON_RATIO}, {"IDX", ICON_MOD}, {"MDEC", ICON_DECAY}, {"CHIP", ICON_CHIP}, {"DUTY", ICON_PULSE},
    {"CRUSH", ICON_BITS}, {"SWEEP", ICON_SWEEP}, {"VIB", ICON_VIBRATO}, {"ARP", ICON_ARP}, {"TONE", ICON_TONE},
    {"SET", ICON_SAMPLE}, {"BITS", ICON_BITS}, {"LOOP", ICON_LOOP}, {"WAVE2", ICON_WAVE}, {"DCW", ICON_SHAPE},
    {"ENV", ICON_ENV}, {"FENV", ICON_ENV}, {"VENV", ICON_ENV}, {"LINE", ICON_MIX}, {"SUB", ICON_SUB},
    {"FOLD", ICON_FOLD}, {"WAV#", ICON_WAVE}, {"INT2", ICON_TRANSPOSE}, {"INT3", ICON_TRANSPOSE},
    {"PW", ICON_PULSE}, {"REG", ICON_DRAWBAR}, {"BODY", ICON_LEVEL}, {"TOP", ICON_TONE}, {"PERC", ICON_DECAY},
    {"ROTOR", ICON_VIBRATO}, {"START", ICON_STEPS}, {"PATCH", ICON_SAVE}, {"POS", ICON_PHASE},
    {"DENS", ICON_GRAIN}, {"VOWEL", ICON_MOUTH}, {"VOWL2", ICON_MOUTH}, {"TALK", ICON_SWEEP},
    {"SHIFT", ICON_TRANSPOSE}, {"BUZZ", ICON_PULSE}, {"AIR", ICON_NOISE}, {"Q", ICON_RESO}, {"RAND", ICON_PROB},
    {"MLVL", ICON_LEVEL}, {"MRAT", ICON_RATIO}, {"MEG", ICON_ENV}, {"VMOD", ICON_MOD}, {"MOD", ICON_MOD},
    {"VEL", ICON_ACCENT}, {"STRUC", ICON_PHYSICAL}, {"BOW", ICON_GLIDE}, {"EXC", ICON_ATTACK},
    {"FREQ", ICON_CUTOFF}, {"DRIFT", ICON_VIBRATO}, {"TABLE", ICON_TABLE}, {"MODEL", ICON_MACRO},
    {"HARM", ICON_RATIO}, {"LPG", ICON_GATE}, {"ENS", ICON_CHORUS}, {"16'", ICON_OCTAVE}, {"8'", ICON_OCTAVE},
    {"4'", ICON_OCTAVE}, {"HPF", ICON_CUTOFF}, {"TERR", ICON_TERRAIN}, {"RAD", ICON_SIZE}, {"ORB", ICON_SIZE},
    {"SEQ", ICON_STEPS}, {"XFADE", ICON_FADE}, {"OSC2", ICON_WAVE},
    /* fixed columns drawn by ui_draw.c */
    {"NOTE", ICON_PITCH}, {"STEP", ICON_STEPS}, {"FLAG", ICON_ACCENT}, {"ACC", ICON_ACCENT},
    {"SLD", ICON_SLIDE}, {"SLCR", ICON_SLICE}, {"PAT", ICON_STEPS}, {"DEPTH", ICON_MOD},
};

UI_SMALL static uint32_t icon_for_label(const char *l)
{
    uint32_t i;
    if (!l || !l[0] || l[0] == '-')
        return ICON_NONE;
    for (i = 0; i < sizeof(ICON_MAP) / sizeof(ICON_MAP[0]); i++)
        if (str_eq(l, ICON_MAP[i].label))
            return ICON_MAP[i].icon;
    return ICON_GENERIC;
}

/* WAVE / WAVE2 set to a shape: that shape's icon (value names of the engines and the LFO) */
static const icon_map_t WAVE_ICON[] = {
    {"SIN", ICON_W_SIN}, {"TRI", ICON_W_TRI}, {"SAW", ICON_W_SAW}, {"SQR", ICON_W_SQR},
    {"PLS", ICON_W_PLS}, {"PWM", ICON_W_PWM}, {"S&H", ICON_W_SH}, {"NOIS", ICON_NOISE},
    {"DSIN", ICON_W_DSIN}, {"SPLS", ICON_W_SPLS}, {"RSAW", ICON_W_RSAW}, {"RTRI", ICON_W_RTRI},
    {"RTRP", ICON_W_RTRP},
};

UI_SMALL static uint32_t param_icon(const param_desc_t *d, int32_t v)
{
    uint32_t i;
    if (!d)
        return ICON_NONE;
    if (d->fmt == F_ENUM && d->names && v >= d->min && v <= d->max &&
        (str_eq(d->label, "WAVE") || str_eq(d->label, "WAVE2")))
        for (i = 0; i < sizeof(WAVE_ICON) / sizeof(WAVE_ICON[0]); i++)
            if (str_eq(d->names[v], WAVE_ICON[i].label))
                return WAVE_ICON[i].icon;
    if (TUGBOAT_SYNTH && !d->names && str_eq(d->label, "PERC"))
        return ICON_LEVEL;                    /* (the drum machine's; the organ's is a list) */
    if (d == &TP[P_LWAVE])
        return ICON_LFO_WAVE;                 /* "WAVE" is also the oscillator wave */
    if (d == &TP[P_ARATE] || d == &TP[P_SLRATE])
        return ICON_DIVISION;                 /* arp / SLICER RATE is a note division, not Hz */
    if ((d->names && d->names == ENGINES[6]->edit[4].names) || d == &TP[P_SLPAT])
        return ICON_CUTOFF;                   /* TRIO's MODE and the FILTER page's MODEL: the filter type */
#if FELUCCA_SLICE
    if (d->names == N_SLC_DIV)
        return ICON_SLICE;                    /* SLICE: DIV is the slicing, MODE the gate, REV the direction */
    if (d->names == N_SLC_MODE)
        return ICON_GATE;
    if (d->names == N_SLC_REV)
        return ICON_ORDER;
#endif
    return icon_for_label(d->label);
}

/* the synths: the name ENGINES[] has -> its icon, and what the player reads (the editor: the same, from here:
 * tools/gen_brand.py) */
static const struct { const char *name; uint8_t icon; const char *title; } ENG_FACE[] = {
    {"ANALOG", ICON_WAVE, "ANALOG"},
    {"HYBRID", ICON_HYBRID, "HYBRID ANALOG"},
    {"JUNO", ICON_CHORUS, "JUNO"},
    {"TRIO", ICON_TRIO, "THREE OSCILLATORS"},
    {"ACID", ICON_ACID, "ACID BASS"},
    {"STRINGS", ICON_STRINGS, "STRING MACHINE"},
    {"PHAT", ICON_PHAT, "PHAT BASS"},
    {"FIVE", ICON_FIVE, "FIVE-VOICE POLY"},
    {"OBIE", ICON_OBIE, "EIGHT-VOICE POLY"},
    {"BLADE", ICON_BLADE, "BRASS POLY"},
    {"SUPER", ICON_SUPER, "SUPERSAW"},
    {"MONO1", ICON_MONO, "BASSLINE MONO"},
    {"GRAND", ICON_GRAND, "GRAND PIANO"},
    {"TINES", ICON_TINE, "ELECTRIC PIANO"},
    {"CLAVI", ICON_CLAVI, "CLAV + GUITAR"},
    {"TAPES", ICON_TAPE, "TAPE KEYS"},
    {"MALLET", ICON_MALLET, "MALLETS + BELLS"},
    {"PIPES", ICON_PIPES, "PIPE ORGAN"},
    {"LINEAR", ICON_LINEAR, "LINEAR DIGITAL"},
    {"FM6", ICON_ALGORITHM, "SIX-OPERATOR FM"},
    {"FMX", ICON_FM_FREE, "FREE-ROUTED FM"},
    {"DIGITAL", ICON_FM_FOUR, "FOUR-OPERATOR FM"},
    {"PHASE", ICON_PHASE, "PHASE DISTORTION"},
    {"WAVE", ICON_TABLE, "WAVETABLE"},
    {"WSEQ", ICON_STEPS, "WAVE SEQUENCE"},
    {"VECTOR", ICON_VECTOR, "VECTOR"},
    {"VPS", ICON_W_SPLS, "VECTOR PHASE"},
    {"TERRAIN", ICON_TERRAIN, "WAVE TERRAIN"},
    {"MACRO", ICON_DIAL, "MACRO OSCILLATOR"},
    {"WHEEL", ICON_DRAWBAR, "TONEWHEEL ORGAN"},
    {"PHYS", ICON_BELL, "STRINGS AND BELLS"},
    {"VOICE", ICON_MOUTH, "SINGING VOICE"},
    {"SAMPLE", ICON_KEYS, "SAMPLED KEYS"},
    {"GRAIN", ICON_GRAIN, "GRAIN CLOUD"},
    {"NOISE", ICON_NOISE, "NOISE AND WIND"},
    {"LOFI", ICON_CONSOLE, "GAME CONSOLE"},
    {"SLICE", ICON_SLICE, "SLICED LOOPS"},
    {"DRUMS", ICON_DRUM, "DRUM MACHINE"},
    {"DRUM", ICON_DRUM, "DRUMS"},
};
UI_SMALL static uint32_t eng_face(const char *name)
{
    uint32_t i;
    for (i = 0; i < NELEM(ENG_FACE) && !str_eq(name, ENG_FACE[i].name); i++)
        ;
    return i;
}
UI_SMALL static uint32_t engine_icon(const char *name)
{
    uint32_t i = eng_face(name);
    return i < NELEM(ENG_FACE) ? ENG_FACE[i].icon : ICON_GENERIC;
}
UI_SMALL static const char *engine_title(const char *name)   /* (a module of somebody else's: its own name) */
{
    uint32_t i = eng_face(name);
    return i < NELEM(ENG_FACE) ? ENG_FACE[i].title : name;
}

/* 2-bit icon, ink levels 1..3 = a third .. all of colour c on bg (like cv_text) */
UI_SMALL static void cv_icon_on(int32_t x, int32_t y, uint32_t id, uint16_t c, uint16_t bg)
{
    uint16_t ramp[4];
#if TUGBOAT_SYNTH
    if (!C_WHITE)
        c = ink_text(c, x, y), bg = cv_under(x, y);
#endif
    int32_t r = c >> 11, g = (c >> 5) & 63, b = c & 31, r0 = bg >> 11, g0 = (bg >> 5) & 63, b0 = bg & 31;
    uint32_t i, j;
    const uint8_t *p;
    if (id >= FELUCCA_ICONS_N)
        return;
    for (i = 0; i < 4u; i++)
        ramp[i] = (uint16_t)(((r0 + (r - r0) * (int32_t)i / 3) << 11) | ((g0 + (g - g0) * (int32_t)i / 3) << 5) | (b0 + (b - b0) * (int32_t)i / 3));
    p = ICON_DATA[id];
    for (j = 0; j < ICON_CELL; j++)
        for (i = 0; i < ICON_CELL; i++) {
            uint32_t k = j * ICON_CELL + i, v = (p[k >> 2] >> (6u - 2u * (k & 3u))) & 3u;
            if (v)
                cv_pset(x + (int32_t)i, y + (int32_t)j, ramp[v]);
        }
}
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c) { cv_icon_on(x, y, id, c, 0); }
#if TUGBOAT_SYNTH
/* a page's or a settings section's icon by its name, + 256 x the digit beside it (where there is room); 255: the digit alone */
#define TAB(icon, digit) (uint16_t)((icon) + ((digit) << 8))
UI_SMALL static uint32_t tab_icon(const char *title)
{
    static const struct { const char *t; uint16_t i; } T[] = {
        {"HOME", ICON_DIAL},
        {"ENV", ICON_ENV}, {"ENV DEST", ICON_DEST}, {"ENV 2", TAB(ICON_ENV, '2')},
        {"LFO", ICON_LFO_WAVE}, {"LFO DEST", ICON_DEST}, {"LFO 2", TAB(ICON_LFO_WAVE, '2')}, {"LFO 3", TAB(ICON_LFO_WAVE, '3')},
        {"TOUCH", ICON_TOUCH}, {"MATRIX", ICON_MOD}, {"MOD SEQ", ICON_STEPS}, {"MOD SEQ 2", TAB(ICON_STEPS, '2')},
        {"FX", ICON_ALGORITHM}, {"FX 1", TAB(255u, '1')}, {"FX 2", TAB(255u, '2')}, {"FX 3", TAB(255u, '3')}, {"FX 4", TAB(255u, '4')},
        {"FX MODE", ICON_MIX}, {"FX MORE", ICON_FEEDBACK}, {"FILTER", ICON_CUTOFF},
        {"SCALE", ICON_SCALE}, {"CHORD", ICON_KEYS}, {"SYNTH", ICON_LIST},
        {"OP", ICON_FM_FOUR}, {"OP 2", ICON_LEVEL}, {"OP ENV", ICON_ENV}, {"ROUTE", ICON_ALGORITHM}, {"FMX", ICON_FM_FREE}, {"STORE", ICON_SAVE},
        {"VOICE", ICON_VOICE}, {"VOICE 2", ICON_DETUNE}, {"MACROS", ICON_MACRO}, {"LAYER", ICON_LAYER}, {"LAYER 2", ICON_PAN},
        {"PADS", ICON_PADS}, {"MORPH", ICON_SWEEP}, {"RANDOM", ICON_DICE}, {"UNDO", ICON_UNDO},
        {"TEMPO", ICON_TEMPO}, {"EQ+COMP", ICON_CONSOLE}, {"MASTER", ICON_LEVEL}, {"TUNING", ICON_TUNE}, {"MIDI", ICON_MIDI}, {"MIDI 2", TAB(ICON_MIDI, '2')},
        {"PRESETS", ICON_LIST}, {"USER", ICON_K_USER}, {"CLEAR", ICON_CLEAR},
        {"ARP", ICON_ARP}, {"ARP 2", ICON_SWING}, {"SPICE", ICON_DICE}, {"LOOP", ICON_LOOP}, {"TRACK", ICON_LAYER}, {"TIME", ICON_TEMPO},
        {"LOOK", ICON_SCREEN}, {"LIGHTS", ICON_LIGHT}, {"USB+CPU", ICON_CHIP}, {"SYSTEM", ICON_DIAL}, {"BT+MPE", ICON_BT}};
    uint32_t i;
    for (i = 0; i < NELEM(T); i++)
        if (str_eq(title, T[i].t))
            return T[i].i;
    return ICON_GENERIC;
}
#endif
/* a sound's kind (ui.c preset_kind) */
UI_SMALL static uint32_t kind_icon(const char *k)
{
    static const icon_map_t K[] = {{"BASS", ICON_K_BASS}, {"KEYS", ICON_KEYS}, {"ORGN", ICON_K_ORGAN}, {"PAD", ICON_K_PAD}, {"LEAD", ICON_K_LEAD},
                                   {"PLCK", ICON_K_PLUCK}, {"BRAS", ICON_K_STAB}, {"STRG", ICON_STRINGS}, {"FX", ICON_K_FX}, {"DRUM", ICON_DRUM}, {"USER", ICON_K_USER},
                                   {"FAV", ICON_K_FAV}};
    uint32_t i;
    for (i = 0; i < NELEM(K); i++)
        if (str_eq(k, K[i].label))
            return K[i].icon;
    return ICON_GENERIC;
}
#else
#define TAB(icon, digit) 0u
UI_SMALL static uint32_t tab_icon(const char *title) { (void)title; return ICON_NONE; }
UI_SMALL static void cv_icon_on(int32_t x, int32_t y, uint32_t id, uint16_t c, uint16_t bg) { (void)x; (void)y; (void)id; (void)c; (void)bg; }
UI_SMALL static uint32_t icon_for_label(const char *l) { (void)l; return ICON_NONE; }
UI_SMALL static uint32_t param_icon(const param_desc_t *d, int32_t v) { (void)d; (void)v; return ICON_NONE; }
UI_SMALL static uint32_t engine_icon(const char *name) { (void)name; return ICON_NONE; }
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c) { (void)x; (void)y; (void)id; (void)c; }
#endif
