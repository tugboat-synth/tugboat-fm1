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
    {"REL", ICON_RELEASE}, {"PITCH", ICON_PITCH}, {"SHAPE", ICON_SHAPE}, {"FX", ICON_MOD}, {"RATE", ICON_RATE},
    {"WAVE", ICON_WAVE}, {"PHASE", ICON_PHASE}, {"FADE", ICON_FADE}, {"AMP", ICON_LEVEL},
    /* arp, scale */
    {"MODE", ICON_ARP}, {"OCT", ICON_OCTAVE}, {"GATE", ICON_GATE}, {"SWING", ICON_SWING}, {"PROB", ICON_PROB},
    {"HOLD", ICON_HOLD}, {"ORD", ICON_ORDER}, {"ROOT", ICON_PITCH}, {"SCALE", ICON_SCALE},
    {"QUANT", ICON_QUANTIZE}, {"TRANS", ICON_TRANSPOSE}, {"LEN", ICON_LENGTH}, {"DIV", ICON_DIVISION},
    {"CHORD", ICON_SCALE}, {"STRUM", ICON_STEPS}, {"VLEAD", ICON_ORDER}, {"SPICE", ICON_PROB},
    {"DICE", ICON_PROB}, {"SPLIT", ICON_SCALE},
    /* fx, voice */
    {"CHOR", ICON_CHORUS}, {"DLY", ICON_DELAY}, {"REV", ICON_REVERB}, {"VOICE", ICON_VOICE},
    {"GLIDE", ICON_GLIDE}, {"GLMOD", ICON_GLIDE}, {"PRIO", ICON_ORDER}, {"ALLOC", ICON_VOICE},
    {"DTUNE", ICON_DETUNE}, {"PAN", ICON_PAN}, {"MUTE", ICON_MUTE}, {"WIDTH", ICON_PAN}, {"VINTG", ICON_TAPE},
    {"FILT", ICON_CUTOFF}, {"DJ FLT", ICON_CUTOFF}, {"ORDER", ICON_ORDER}, {"CHAIN", ICON_ALGORITHM},
    /* macros, matrix, MOD SEQ */
    {"BRITE", ICON_TONE}, {"TIMBR", ICON_SHAPE}, {"MOVE", ICON_VIBRATO}, {"SPACE", ICON_REVERB},
    {"SRC", ICON_MOD}, {"DEST", ICON_MOD}, {"AMT", ICON_LEVEL}, {"LANE", ICON_STEPS}, {"VALUE", ICON_LEVEL},
    {"SMTH", ICON_GLIDE}, {"M1", ICON_MOD}, {"M2", ICON_MOD}, {"M3", ICON_MOD}, {"M4", ICON_MOD},
    {"MORPH", ICON_SHAPE},
    /* global */
    {"BPM", ICON_TEMPO}, {"CLK", ICON_TEMPO}, {"CLICK", ICON_ATTACK}, {"TUNE", ICON_TUNE}, {"TIME", ICON_TIME},
    {"FDBK", ICON_FEEDBACK}, {"COLOR", ICON_TONE}, {"MIX", ICON_MIX}, {"SIZE", ICON_SIZE}, {"DAMP", ICON_DAMP},
    {"MIDI", ICON_MIDI}, {"SYNC", ICON_TEMPO}, {"CPU", ICON_CHIP}, {"SLOT", ICON_SAVE}, {"LOAD", ICON_LOAD},
    {"SAVE", ICON_SAVE}, {"ENG", ICON_WAVE}, {"TYPE", ICON_WAVE}, {"SOUND", ICON_SAVE}, {"CLRSQ", ICON_CLEAR},
    {"CLRLP", ICON_CLEAR}, {"INIT", ICON_CLEAR}, {"ERASE", ICON_CLEAR}, {"CH", ICON_MIDI}, {"LOW", ICON_TONE},
    {"MID", ICON_TONE}, {"HIGH", ICON_TONE}, {"COMP", ICON_LEVEL}, {"DUST", ICON_NOISE}, {"LO-FI", ICON_NOISE}, {"PRE", ICON_TIME},
    {"USB", ICON_MIDI}, {"IN", ICON_MIDI}, {"OUT", ICON_MIDI}, {"A4", ICON_TUNE}, {"UNDO", ICON_LOOP},
    /* engines (eng_*.c edit[] labels) */
    {"NOISE", ICON_NOISE}, {"CUT", ICON_CUTOFF}, {"RES", ICON_RESO}, {"DRIVE", ICON_DRIVE},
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

/* 2-bit icon, ink levels 1..3 = a third .. all of colour c (blended onto black, like cv_text) */
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c)
{
    uint16_t ramp[4];
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u, a, i, j;
    const uint8_t *p;
    if (id >= FELUCCA_ICONS_N)
        return;
    for (a = 0; a < 4u; a++)
        ramp[a] = (uint16_t)(((r * a / 3u) << 11) | ((g * a / 3u) << 5) | (b * a / 3u));
    p = ICON_DATA[id];
    for (j = 0; j < ICON_CELL; j++)
        for (i = 0; i < ICON_CELL; i++) {
            uint32_t k = j * ICON_CELL + i, v = (p[k >> 2] >> (6u - 2u * (k & 3u))) & 3u;
            if (v)
                cv_pset(x + (int32_t)i, y + (int32_t)j, ramp[v]);
        }
}
#else
UI_SMALL static uint32_t icon_for_label(const char *l) { (void)l; return ICON_NONE; }
UI_SMALL static uint32_t param_icon(const param_desc_t *d, int32_t v) { (void)d; (void)v; return ICON_NONE; }
UI_SMALL static uint32_t engine_icon(const char *name) { (void)name; return ICON_NONE; }
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c) { (void)x; (void)y; (void)id; (void)c; }
#endif
