/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Parameter descriptors, formatting and the page table. */
static const char *const N_LWAVE[] = {"SIN", "TRI", "SAW", "SQR", "S&H"};
static const char *const N_AMODE[] = {"OFF", "UP", "DN", "UPDN", "RND", "ORD",   /* (append-only: seq.c AM_*) */
                                       "REPEAT", "DNUP", "UP+8", "CONV", "DIVG", "PINKY", "THUMB", "WALK", "CHORD",
                                       "TURNG"};   /* (0.9: a Turing machine over the held notes) */
static const char *const N_MOUT[] = {"KEYS", "SEQ"};
static const char *const N_MIN[] = {"NOTES", "CLOCK"};  /* G_ROUTE: MIDI in, notes and clock, or the clock only (seq.c) */    /* G_MIDI: what goes to MIDI OUT (seq.c seq_out_on) */
static const char *const N_DIV[] = {"1/4", "1/8", "1/16", "1/32", "8T", "16T"};
static const char *const N_SDIV[] = {"1/4", "1/8", "1/16", "1/32", "8T", "16T", "1/2", "1BAR", "2BAR"};   /* core.h div_units */
static const char *const N_DLY[] = {"1/4", "1/8", "1/16", "1/32", "8T", "16T", "1/8D", "1/16D"};          /* core.h dly_units */
static const char *const N_SCALE[] = {"CHR", "MAJ", "MIN", "DOR", "MIX", "PEN", "MPEN", "HARM",
                                    "PHRY", "LYD", "LOC", "MEL", "BLUES", "WHOLE", "DIMHW", "DIMWH"};
static const char *const N_ONOFF[] = {"OFF", "ON"};
static const char *const N_QUANT[] = {"OFF", "SNAP", "WHITE"};   /* seq.c kb_map; 1 = SNAP as the old ON */
#if TUGBOAT_SYNTH
static const char *const N_VOICE[] = {"POLY", "MONO", "LEG", "UNI", "UNI2", "UNI4"};   /* V_POLY .. V_PUNI4 */
#else
static const char *const N_VOICE[] = {"POLY", "MONO", "LEG", "UNI"};   /* V_POLY .. V_UNISON */
#endif
static const char *const N_GLMODE[] = {"RATE", "TIME"};
static const char *const N_PRIO[] = {"LAST", "LOW", "HIGH"};
static const char *const N_ALLOC[] = {"ROT", "REUSE"};
static const char *const N_ORDER[] = {"NOTE", "PLAY"};
static const char *const N_CLICK[] = {"OFF", "REC", "ON"};   /* G_CLOCK is the metronome (seq.c click_tick) */
static const char *const N_NOTE[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const N_DASH[] = {"--"};
static const char *const N_SYNC[] = {"INT", "USB", "TRS"};   /* G_SYNC: the tempo and PLAY / STOP from (seq.c mclk) */
static const char *const N_GO[] = {TUGBOAT_SYNTH ? "TURN" : "--", TUGBOAT_SYNTH ? "TURN" : "GO"};
#define DESC_GO(d) ((d)->names == N_GO || ((d)->names && (d)->names[0] == (d)->names[1]))   /* an action: a turn to the right does it */
static const char *const N_SLCR[] = {"OFF", "GATE", "STUT"};             /* SL_OFF .. SL_STUT (slicer.c) */
static const char *const N_FMODEL[] = {"SVF", "MOOG", "MS20", "DIODE", "SEM", "NOTCH", "BP", "HP"};   /* P_FMODEL: FM_* */
static const char *const N_SLDIV[] = {"1/8", "1/16", "1/32", "8T", "16T", "32T"};   /* SL_DEN */
static const char *const N_CHORD[] = {"OFF", "TRIAD", "7TH", "9TH", "SUS4", "POWER",   /* seq.c CHORD_DEG */
#if TUGBOAT_SYNTH
                                      "BUILD",                                    /* 26.1: seq.c CHORD_BUILD */
#endif
};
static const char *const N_RTYPE[] = {"ROOM", "PLATE", "HALL", "SHIMR"};   /* (1.0: HALL, SHIMMER) */
static const char *const N_DMODE[] = {"MONO", "PING", "TAPE"};          /* (1.0) G_DMODE */
static const char *const N_E2LOOP[] = {"ONE", "LOOP"};
static const char *const N_MODDST[] = {"OFF", "VIB", "CUT", "SHAPE", "WAH", "TREM", "ROLL"};   /* MD_OFF .. MD_TREM */
#if TUGBOAT_SYNTH
/* Tugboat 0.6: the INSERT's types (fx.c IT_*; SLOOP 2.6's, same order: a SLOOP 2.6 sound keeps its INSERT). Its three
 * values A B C mean what the type says (ins_desc) */
#if FELUCCA_MODULES
#define ITYPE_CONST                      /* MOD_FX_FIRST ..: module.c puts the modules' names there */
#define FXM_NAMES(at) [(at) ... (at) + MOD_FX_N - 1u] = "-"
#else
#define ITYPE_CONST const                /* the project's own are built in (fx_mods.c) */
#include "fx_mods.h"
#define FXM_N1(id, sym, name) [id] = name,
#define FXM_N2(id, sym, name) [(id) - MOD_FX_FIRST + FT_MOD1] = name,
#endif
static const char *ITYPE_CONST N_ITYPE[] = {"OFF", "SOFT", "HARD", "FOLD", "FUZZ", "CRUSH", "PHASR", "FLANG", "CHOR",
                                     "JUNO1", "JUNO2", "JUN12",
#if FELUCCA_MODULES
                                     FXM_NAMES(MOD_FX_FIRST),
#else
                                     [MOD_FX_FIRST ... MOD_FX_FIRST + MOD_FX_N - 1u] = "-", FX_MODS(FXM_N1)
#endif
};   /* (0.8: the JUNO chorus, I II I+II, on any sound) */
/* CRUSH: BITS 1..16 and RATE (the held sample's rate) over the range in 16 even parts (0-terminated) */
static const char *const N_IBITS[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15",
                                      "16", 0};
static const char *const N_IRATE[] = {"689", "919", "1.1k", "1.4k", "1.8k", "2.2k", "2.8k", "3.7k", "4.4k", "5.5k",
                                      "7.4k", "8.8k", "11k", "15k", "22k", "44k", 0};
#endif
static const char *const N_LYMODE[] = {"OFF", "LAYER", "SPLIT", "MULTI", "LOOP"};   /* LY_OFF .. LY_LOOP */
static const char *const N_L2MODE[] = {"FREE", "KEY"};                  /* L2_FREE, L2_KEY */
static const char *const N_MSRC[] = {"OFF", "LFO1", "LFO2", "ENV1", "ENV2", "VEL", "KEY", "MW", "AT", "RAND", "SLIDE",
                                     "SEQ1", "SEQ2", "SEQ3", "SEQ4",   /* (0.8: the MOD SEQ's lanes) */
                                     "LFO3", "MAC1", "MAC2", "MAC3", "MAC4",   /* (1.0) */
                                     "BEND"};   /* 26.1 */
_Static_assert(sizeof N_MSRC / sizeof N_MSRC[0] == MS_NSRC && MS_NSRC <= 32, "a name for every source, five bits");
static const char *const N_MSRATE[] = {"1/32", "16T", "1/16", "8T", "1/8", "1/4", "1/2", "BAR", "2 BAR"};
static const char *const N_MSKEY[] = {"SYNC", "KEY"};
static const char *const N_MDST[] = {"OFF", "PITCH", "CUT", "SHAPE", "AMP", "PAN", "LFO2",
                                     "E1", "E2", "E3", "E4", "E5", "E6", "E7", "E8",   /* (track_desc: the engine's names) */
                                     "NEXT", "LFO1", "LFO3", "ATK", "DEC", "REL",      /* 26.1 */
                                     "FX1MX", "FX2MX", "FX3MX", "FX4MX", "FX1 A", "FX2 A", "FX3 A", "FX4 A", "FX FB",
                                     "FX1 B", "FX2 B", "FX3 B", "FX4 B"};
_Static_assert(sizeof N_MDST / sizeof N_MDST[0] == MT_COUNT, "a name for every destination");
static const char *const N_FXORD[] = {"D>I>F", "I>D>F", "D>F>I", "F>D>I", "I>F>D", "F>I>D"};   /* FO_* */
#ifndef ITYPE_CONST
#define ITYPE_CONST const
#endif
static const char *ITYPE_CONST N_FXT[] = {"OFF", "DRIVE", "SOFT", "HARD", "FOLD", "FUZZ", "CRUSH", "PHASR", "FLANG", "MCHOR",
                                         "JUNO1", "JUNO2", "JUN12", "FILT", "CHOR", "DELAY", "PING", "TAPE", "ROOM", "PLATE",
                                         "HALL", "SHIMR",
#if FELUCCA_MODULES
                                         FXM_NAMES(FT_MOD1),
#elif TUGBOAT_SYNTH
                                         [FT_MOD1 ... FT_N - 1] = "-", FX_MODS(FXM_N2)
#else
#endif
};   /* FT_* (the modules' names: module.c) */
_Static_assert(sizeof N_FXT / sizeof N_FXT[0] == FT_N, "a name for every effect");
static const char *const N_FXLAY[] = {"1>2>3>4", "1|2|3|4", "1>234", "123>4", "12|34", "1>2>34", "12>3>4", "1>23>4", "LOOP", "DUB"};   /* FL_* */
_Static_assert(sizeof N_FXLAY / sizeof N_FXLAY[0] == FL_N, "a name for every layout");
static const char *const N_FXMODE[] = {"INSERT", "SEND", "BYPASS"};
static const char *const N_ROLL[] = {"1/8", "1/16", "1/32", "32T", "1/64"};   /* seq.c ROLL_DEN */
static const char *const N_ENGNAME[] = {"ANALOG", "DIGITAL", "PHASE", "LOFI", "SAMPLE", "VOICE", "TRIO", "WHEEL", "GRAIN",
                                        "FM6", "PHYS", "NOISE", "HYBRID",
#if FELUCCA_SLICE
                                             "SLICE",
#endif
#if TUGBOAT_SYNTH
                                        "WAVE", "ACID", "STRINGS", "MACRO", "VPS", "TERRAIN", "FMX", "WSEQ",
                                        "JUNO", "VECTOR", "DRUMS",
                                        "PHAT", "GRAND", "TINES", "CLAVI", "TAPES", "FIVE", "OBIE", "BLADE", "LINEAR", "SUPER",
                                        "MONO1", "PIPES", "MALLET",
#endif
};

#define PD(l, f, mn, mx, df) {l, f, mn, mx, df, 0, 0}
#define PE(l, n, df) {l, F_ENUM, 0, (int16_t)(sizeof(n) / sizeof(n[0]) - 1), df, n, 0}

static const param_desc_t TP[P_COUNT] = {
    [P_LEVEL] = PD("LEVEL", F_DB, 0, 127, 104),
    [P_ATK] = PD("ATK", F_TIME, 0, 127, 10),
    [P_DEC] = PD("DEC", F_TIME, 0, 127, 70),
    [P_SUS] = PD("SUS", F_PCT, 0, 127, 90),
    [P_REL] = PD("REL", F_TIME, 0, 127, 60),
    [P_ED_FLT] = PD("CUT", F_BIPCT, -64, 63, 0),
    [P_ED_PIT] = PD("PITCH", F_BIPCT, -64, 63, 0),
    [P_ED_SHP] = PD("SHAPE", F_BIPCT, -64, 63, 0),
    [P_ED_FX] = PD("TRIM", F_INT, -64, 63, 0),   /* the sound's level trim, 1/2 dB (presets set it) */
    [P_LRATE] = PD("RATE", F_LFOHZ, 0, 127, 60),
    [P_LWAVE] = PE("WAVE", N_LWAVE, 0),
    [P_LPHASE] = PD("PHASE", F_INT, 0, 127, 0),
    [P_LFADE] = PD("FADE", F_TIME, 0, 127, 0),
    [P_LD_PIT] = PD("PITCH", F_BIPCT, -64, 63, 0),
    [P_LD_FLT] = PD("CUT", F_BIPCT, -64, 63, 0),
    [P_LD_SHP] = PD("SHAPE", F_BIPCT, -64, 63, 0),
    [P_LD_AMP] = PD("AMP", F_PCT, 0, 127, 0),
    [P_AMODE] = PE("MODE", N_AMODE, 0),
    [P_ARATE] = PE("RATE", N_DIV, 2),
    [P_AOCT] = PD("OCT", F_INT, 1, 4, 1),
    [P_AGATE] = PD("GATE", F_PCT, 1, 127, 64),
    [P_ASWING] = PD("SWING", F_SWING, 0, 100, 0),
    [P_APROB] = PD(TUGBOAT_SYNTH ? "CHANCE" : "PROB", F_PCT, 0, 127, 127),
    [P_AHOLD] = PE("HOLD", N_ONOFF, 0),
    [P_AORDER] = PE("ORD", N_ORDER, 0),
    [P_ROOT] = PD("ROOT", F_NOTE, 0, 11, 0),
    [P_SCALE] = PE("SCALE", N_SCALE, 0),
    [P_QUANT] = PE("QUANT", N_QUANT, 0),
    [P_TRANS] = PD("TRANS", F_SEMI, -24, 24, 0),
    [P_SLEN] = PD("LEN", F_STEPS, 1, NSTEP, 16),
    [P_SDIV] = PE("DIV", N_SDIV, 2),
    [P_SSWING] = PD("SWING", F_SWING, 0, 100, 0),
    [P_SGATE] = PD("GATE", F_PCT, 1, 127, 64),
    [P_DIST] = PD("DRIVE", F_PCT, 0, 127, 0),
    [P_CHOR] = PD("CHOR", F_PCT, 0, 127, 0),
    [P_DLY] = PD("DLY", F_PCT, 0, 127, 0),
    [P_REV] = PD("REV", F_PCT, 0, 127, 0),
    [P_VOICE] = PE("VOICE", N_VOICE, 0),
    [P_GLIDE] = PD("GLIDE", F_TIME, 0, 127, 0),
    [P_GLMODE] = PE("GLMOD", N_GLMODE, 0),
    [P_PRIO] = PE("PRIO", N_PRIO, 0),
    [P_ALLOC] = PE("ALLOC", N_ALLOC, 0),
    [P_DETUNE] = PD("DTUNE", F_INT, 0, 127, 40),
    [P_PAN] = PD("PAN", F_BIPCT, -64, 63, 0),
    [P_MUTE] = PE("MUTE", N_ONOFF, 0),
#if TUGBOAT_SYNTH                                  /* the sound's modulation (core.h P_VELF ..: voice.c) */
    [P_SLCR] = PD("VEL>F", F_BIPCT, -64, 63, 0),
    [P_SLPAT] = {"MODEL", F_ENUM, FM_SVF, FM_LAST, FM_SVF, N_FMODEL, 0},   /* P_FMODEL (core.h; 0.9: + MS20 DIODE SEM NOTCH BP HP) */
    [P_SLRATE] = PE("WHEEL", N_MODDST, MD_VIB),
    [P_SLDEPTH] = PE("AFTER", N_MODDST, MD_CUT),
#else
    [P_SLCR] = PE("SLCR", N_SLCR, 0),
    [P_SLPAT] = PD("PAT", F_INT, 1, 16, 1),        /* SL_PAT[] */
    [P_SLRATE] = PE("RATE", N_SLDIV, 1),
    [P_SLDEPTH] = PD("DEPTH", F_PCT, 0, 127, 127),
#endif
    [P_CHORD] = PE("CHORD", N_CHORD, 0),
    [P_TFLT] = PD("FILT", F_FILT, -64, 63, 0),
    [P_STRUM] = PD("STRUM", F_INT, -60, 60, 0),   /* ms a note: > 0 low to high (down), < 0 high to low */
    [P_VLEAD] = PE("VLEAD", N_ONOFF, 0),
#if TUGBOAT_SYNTH                                  /* Tugboat 0.4: LFO 2, ENV 2, the matrix (voice.c) */
    [P_L2RATE] = PD("RATE", F_LFOHZ, 0, 127, 60),
    [P_L2WAVE] = PE("WAVE", N_LWAVE, 0),
    [P_L2MODE] = PE("MODE", N_L2MODE, L2_FREE),
    [P_E2ATK] = PD("ATK", F_TIME, 0, 127, 0),
    [P_E2DEC] = PD("DEC", F_TIME, 0, 127, 70),
    [P_E2SUS] = PD("SUS", F_PCT, 0, 127, 0),
    [P_E2REL] = PD("REL", F_TIME, 0, 127, 60),
#define MXP(n) [P_M##n##SRC] = PE("SOURCE", N_MSRC, MS_OFF), [P_M##n##DST] = PE("DEST", N_MDST, MT_OFF), \
               [P_M##n##AMT] = PD("AMOUNT", F_BIPCT, -64, 63, 0)
    MXP(1), MXP(2), MXP(3), MXP(4), MXP(5), MXP(6),
    MXP(7), MXP(8), MXP(9), MXP(10), MXP(11), MXP(12),   /* 1.0 */
#undef MXP
    /* Tugboat 0.6: the sound's INSERT (fx.c track_insert, SLOOP 2.6's): TYPE OFF = as before. A B C as the editor
     * protocol names them; the device shows the type's own labels (ins_desc) */
    [P_ITYPE] = PE("INSRT", N_ITYPE, 0),
    [P_IA] = PD("INS A", F_PCT, 0, 127, 64),
    [P_IB] = PD("INS B", F_PCT, 0, 127, 96),
    [P_IC] = PD("INS C", F_PCT, 0, 127, 96),
    [P_IMIX] = PD("MIX", F_PCT, 0, 127, 127),
    /* Tugboat 0.8: the MOD SEQ (seq.c mseq_tick: the steps; the matrix's SEQ1..SEQ4 read them) and SPICE / DICE */
    [P_MSRATE] = PE("RATE", N_MSRATE, 2),
    [P_MSLEN] = PD("LENGTH", F_INT, 1, 16, 16),
    [P_MSSMTH] = PD("SMOOTH", F_PCT, 0, 127, 0),
    [P_MSKEY] = PE("START", N_MSKEY, 1),
    [P_SPICE] = PD("SPICE", F_PCT, 0, 127, 0),
    [P_DICE] = PD("DICE", F_INT, 0, 127, 0),
    [P_VINT] = PD("VINTG", F_PCT, 0, 127, 0),       /* 0.9 */
    [P_SLOOP] = PD("LOOP", F_INT, 1, 16, 16),
    /* Tugboat 1.0 */
    [P_SPREAD] = PD("WIDTH", F_PCT, 0, 127, 0),
    [P_L3RATE] = PD("RATE", F_LFOHZ, 0, 127, 40),
    [P_L3WAVE] = PE("WAVE", N_LWAVE, 0),
    [P_L3MODE] = PE("MODE", N_L2MODE, L2_FREE),
    [P_E2LOOP] = PE("LOOP 2", N_E2LOOP, 0),
    [P_MAC1] = PD("BRITE", F_BIPCT, -64, 63, 0),
    [P_MAC2] = PD("TIMBR", F_BIPCT, -64, 63, 0),
    [P_MAC3] = PD("MOVE", F_PCT, 0, 127, 0),
    [P_MAC4] = PD("SPACE", F_PCT, 0, 127, 0),
    [P_FXORD] = PE("ORDER", N_FXORD, FO_DIF),         /* 26.1 */
#endif
};
#if TUGBOAT_SYNTH
/* a project that Tugboat 0.3 did not write: its drum globals and slicer slots meant something else */
static void tugboat_proj_neutral(void)
{
    uint32_t k;
    song.g[G_EQLOW] = EQ_LOW_C;
    song.g[G_EQMID] = EQ_MID_C;
    song.g[G_EQHIGH] = EQ_HIGH_C;
    song.g[G_COMP] = 0;
    song.g[G_DMODE] = 0;
    for (k = 0; k < NPART; k++) {
        trk[k].p[P_VELF] = TP[P_VELF].def;
        trk[k].p[P_MWDST] = TP[P_MWDST].def;
        trk[k].p[P_ATDST] = TP[P_ATDST].def;
    }
    trk[1].p[P_LYMODE] = LY_OFF;
    trk[1].p[P_LYSPLIT] = 64;                         /* C4 */
    trk[1].p[P_LYOCT] = 2;                            /* 0 */
    trk[1].p[P_LYCH] = 2;                             /* MULTI: the layer on channel 2 */
}
#endif
/* a preset's extra parameters (preset_t.x) into p, each clamped to its range */
static void preset_extras(int16_t *p, const preset_t *pr)
{
    uint32_t i;
#if TUGBOAT_SYNTH
    int own = 0;
#endif
    for (i = 0; i + 1u < 8u; i += 2u) {
        int32_t id = pr->x[i] - 1;
        if (id >= 0 && id < P_E0)
            p[id] = (int16_t)clamp(pr->x[i + 1u], TP[id].min, TP[id].max);
#if TUGBOAT_SYNTH
        own |= id == P_SPREAD;
#endif
    }
#if TUGBOAT_SYNTH
    /* (1.0) the pads (a slow attack, a long release) and the unison sounds spread their voices a little, unless the
     * preset sets SPREAD itself */
    if (!own)
        p[P_SPREAD] = (int16_t)((pr->env[0] >= 50u && pr->env[3] >= 80u) || p[P_VOICE] >= V_UNISON ? 48 : TP[P_SPREAD].def);
#endif
}


static const param_desc_t GP[G_COUNT] = {
    [G_BPM] = PD("BPM", F_BPM, 40, 240, 90),
    [G_SWING] = PD("SWING", F_SWING, 0, 100, 0),
    [G_CLOCK] = PE("CLICK", N_CLICK, 0),            /* (the old CLK slot: projects keep their format) */
    [G_TUNE] = PD("TUNE", F_INT, -50, 50, 0),
    [G_DTIME] = PE("TIME", N_DLY, 1),
    [G_DFDBK] = PD("FDBK", F_PCT, 0, 120, 60),
    [G_DCOLOR] = PD("COLOR", F_PCT, 0, 127, 70),
    [G_DMIX] = PD("MIX", F_PCT, 0, 127, 90),
    [G_RSIZE] = PD("SIZE", F_PCT, 0, 127, 90),
    [G_RDAMP] = PD("DAMP", F_PCT, 0, 127, 60),
    [G_CRATE] = PD("RATE", F_LFOHZ, 0, 127, 40),
    [G_CDEPTH] = PD("DEPTH", F_PCT, 0, 127, 60),
    [G_MIDI] = PE("MIDI", N_MOUT, 0),           /* MIDI OUT: the keys, or the sequencer too (a setting of the FM-1) */
    [G_SYNC] = PE("SYNC", N_SYNC, 0),           /* a setting of the FM-1, not of a project (panel.c lights_sync) */
    [G_ROUTE] = PE(TUGBOAT_SYNTH ? "MIDI" : "IN", N_MIN, 0),             /* MIDI IN: NOTES (and the clock) or CLOCK only (a setting of the FM-1) */
    [G_INFO] = PD("CPU", F_INT, 0, 0, 0),
    [G_SLOT] = PD("SLOT", F_INT, 1, 4, 1),
    [G_NAME] = PE("NAME", N_DASH, 0),
    [G_LOAD] = PE("LOAD", N_GO, 0),
    [G_SAVE] = PE("SAVE", N_GO, 0),
    [G_ENGSEL] = PE("ENG", N_ENGNAME, 0),
    [G_ENGGO] = PE("SET", N_GO, 0),
    [G_CLRSEQ] = PE(TUGBOAT_SYNTH ? "LOOP" : "CLRSQ", N_GO, 0),
    [G_INITSND] = PE(TUGBOAT_SYNTH ? "SOUND" : "INIT", N_GO, 0),
#if TUGBOAT_SYNTH                                         /* the master bus (core.h G_EQLOW .., bus.c) */
    [G_DRCH] = PD("MID", F_CDB, EQ_MID_C - 10, EQ_MID_C + 10, EQ_MID_C),
    [G_DRLVL] = PD("LOW", F_CDB, EQ_LOW_C - 12, EQ_LOW_C + 12, EQ_LOW_C),
    [G_DRREV] = PD("HIGH", F_CDB, EQ_HIGH_C - 12, EQ_HIGH_C + 12, EQ_HIGH_C),
#else
    [G_DRCH] = PD("CH", F_INT, 0, 16, 10),            /* GM drum part MIDI channel, 0 = off */
    [G_DRLVL] = PD("LEVEL", F_INT, 0, 127, 100),
    [G_DRREV] = PD("REV", F_INT, 0, 127, 16),
#endif
    [G_DUST] = PD(TUGBOAT_SYNTH ? "LO-FI" : "DUST", F_PCT, 0, 127, 0),
#if TUGBOAT_SYNTH                                         /* G_RTYPE, G_RPRE (core.h): the reverb, fx.c */
    [G_DUCK] = PE("TYPE", N_RTYPE, RT_ROOM),
    [G_FILT] = PD("DJ FLT", F_FILT, -64, 63, 0),
    [G_ROLL] = {"PRE", F_INT, 0, 100, 0, 0, "ms"},
#else
    [G_DUCK] = PD("DUCK", F_PCT, 0, 127, 0),
    [G_FILT] = PD("FILT", F_FILT, -64, 63, 0),
    [G_ROLL] = PE("ROLL", N_ROLL, 1),
#endif
    [G_NEWPRJ] = PE(TUGBOAT_SYNTH ? "ALL" : "NEW", N_GO, 0),
#if TUGBOAT_SYNTH
    [G_DRDLY] = PD("COMP", F_PCT, 0, 127, 0),         /* G_COMP */
    [G_DMODE] = PE("MODE", N_DMODE, 0),                /* 1.0 */
    [G_FXLAY] = PE("LAYOT", N_FXLAY, FL_1234),          /* 26.1 */
    [G_FXKEEP] = {"KEEP", F_ONOFF, 0, 1, 0, 0, 0},     /* no setting: a song is on, a new sound leaves its effects as they are (loop_store.c LS_KEEP) */
    [G_FX1S] = PE("FX1", N_FXMODE, FM_INSERT), [G_FX2S] = PE("FX2", N_FXMODE, FM_INSERT),
    [G_FX3S] = PE("FX3", N_FXMODE, FM_INSERT), [G_FX4S] = PE("FX4", N_FXMODE, FM_INSERT),
    [G_FXFB] = PD("FDBK", F_PCT, 0, 127, 0),         /* (LOOP and DUB; edit_alg turns it up) */
#define PFX(n) [G_FX##n##T] = PE("FX" #n, N_FXT, FT_OFF), [G_FX##n##M] = PD("MIX", F_PCT, 0, 127, 0), \
    [G_FX##n##A] = PD("FX" #n " A", F_INT, -64, 127, 0), [G_FX##n##B] = PD("FX" #n " B", F_INT, 0, 127, 0), \
    [G_FX##n##C] = PD("FX" #n " C", F_INT, 0, 127, 0)   /* (what A B C are: fx_desc) */
    PFX(1), PFX(2), PFX(3), PFX(4),
#undef PFX
#else
    [G_DRDLY] = PD("DLY", F_INT, 0, 127, 0),
#endif
};

static const param_desc_t DRUM_KIT_DESC = PE("KIT", DRUM_KIT_NAMES, 0);
#if TUGBOAT_SYNTH
/* the INSERT's A B C as its TYPE means them (TP's ranges and defaults): the drives DRIVE TONE LEVEL, CRUSH BITS RATE
 * LPF, the swept ones RATE DEPTH FDBK; OFF TP's own (as SLOOP 2.6) */
#define PU(l, f, df, n, u) {l, f, 0, 127, df, n, u}
static const param_desc_t INS_DESC[4][3] = {
    {PU("DRIVE", F_PCT, 64, 0, 0), PU("TONE", F_CUTOFF, 96, 0, 0), PU("LEVEL", F_DB, 96, 0, 0)},
    {PU("BITS", F_INT, 64, N_IBITS, 0), PU("RATE", F_INT, 96, N_IRATE, "Hz"), PU("LPF", F_CUTOFF, 96, 0, 0)},
    {PU("RATE", F_LFOHZ, 64, 0, 0), PU("DEPTH", F_PCT, 96, 0, 0), PU("FDBK", F_PCT, 96, 0, 0)},
    {PU("WIDTH", F_PCT, 127, 0, 0), PU("TONE", F_CUTOFF, 100, 0, 0), PU("NOISE", F_PCT, 0, 0, 0)},   /* JUNO1 .. JUN12 */
};
#undef PU
static const param_desc_t *ins_desc(int32_t type, uint32_t k)
{
    if (type <= 0 || type >= (int32_t)(sizeof N_ITYPE / sizeof N_ITYPE[0]))
        return &TP[P_IA + k];
#if TUGBOAT_SYNTH
    if (type >= (int32_t)MOD_FX_FIRST)
        return mod_insert(type) ? &mod_insert(type)->p[k % 3u] : &TP[P_IA + k % 3u];
#endif
    return &INS_DESC[type < 5 ? 0 : type == 5 ? 1 : type < 9 ? 2 : 3][k % 3u];   /* (SOFT .. FUZZ, CRUSH, the swept
                                                                                * ones, the JUNO chorus) */
}

/* 26.1: the four slots. What A B C are for each TYPE; an effect with fewer than three values: 0 */
UI_SMALL static int fx_is_mod(int32_t ty) { return ty >= FT_MOD1 && ty < FT_N; }
static uint32_t fx_class(int32_t ty)              /* the effects there is one of (their lines in the pool): 1 the chorus, 2 the
                                                 * delay, 3 the reverb, 4 the JUNO chorus; 0 any number of them */
{
#if TUGBOAT_SYNTH
    if (fx_is_mod(ty))                          /* .. one that needs more room than its slot has takes the chorus' or the delay's line */
        return fxm_line(ty - FT_MOD1);
#endif
    return ty == FT_CHORUS ? 1u : ty >= FT_DELAY && ty <= FT_TAPE ? 2u : ty >= FT_ROOM && ty <= FT_SHIMMER ? 3u
           : ty >= FT_JUNO1 && ty <= FT_JUNO12 ? 4u : 0u;
}
UI_SMALL static const param_desc_t *fx_desc(int32_t ty, uint32_t j)   /* j: 0 1 2 = A B C */
{
    static const param_desc_t ONE = PD("DRIVE", F_PCT, 0, 127, 40);
    static const param_desc_t FLT[2] = {PD("CUT", F_FILT, -64, 63, 0), PD("RES", F_PCT, 0, 127, 40)};
    static const uint8_t BUS[3][3] = {{G_CRATE, G_CDEPTH, 0xFF}, {G_DTIME, G_DFDBK, G_DCOLOR}, {G_RSIZE, G_RDAMP, G_RPRE}};
    uint32_t c = fx_class(ty);
    if (ty <= FT_OFF || ty >= FT_N || j > 2u)
        return 0;
    if (ty == FT_DRIVE)
        return j ? 0 : &ONE;
    if (ty == FT_FILTER)
        return j > 1u ? 0 : &FLT[j];
    if (c && c < 4u && !fx_is_mod(ty))
        return BUS[c - 1u][j] == 0xFF ? 0 : &GP[BUS[c - 1u][j]];
#if TUGBOAT_SYNTH
    if (fx_is_mod(ty)) {
        const mod_fx_t *m = mod_insert((int32_t)MOD_FX_FIRST + ty - FT_MOD1);
        return m ? &m->p[j] : 0;
    }
#else
    if (fx_is_mod(ty))
        return 0;
#endif
    return &INS_DESC[c == 4u ? 3 : ty < FT_CRUSH ? 0 : ty == FT_CRUSH ? 1 : 2][j];
}
/* a global's description: GP's; a slot's value's as its TYPE names it (0: this effect has none there) */
UI_SMALL static const param_desc_t *gdesc(uint32_t id)
{
    if (id >= G_FX1T && id <= G_FX4C && (id - G_FX1T) % 5u >= 2u)
        return fx_desc(song.g[G_FXT((id - G_FX1T) / 5u)], (id - G_FX1T) % 5u - 2u);
    return &GP[id];
}
UI_SMALL static int32_t fx_mix_def(int32_t ty)
{
    uint32_t c = fx_class(ty);
    if (fx_is_mod(ty))
        return fxm_rings(ty) ? 44 : 127;
    return ty == FT_OFF ? 0 : c == 1u ? 64 : c == 2u ? 40 : c == 3u ? 44 : 127;
}
UI_SMALL static int32_t fx_mode_def(int32_t ty)   /* the ones that ring go beside the sound, the others replace it */
{
    uint32_t c = fx_class(ty);
    if (fx_is_mod(ty))
        return fxm_rings(ty) ? FM_SEND : FM_INSERT;
    return c && c < 4u ? FM_SEND : FM_INSERT;
}
UI_SMALL static int fx_have(int32_t ty)           /* the effect is there (a module's may not be, a built-in one may be taken off) */
{
    if (ty < 0 || ty >= FT_N)
        return 0;
#if TUGBOAT_SYNTH
    if (rack_no_fx(ty))
        return 0;
#endif
    return !fx_is_mod(ty) || fx_desc(ty, 0);
}
UI_SMALL static int fx_free(uint32_t k, int32_t ty)      /* slot k may take TYPE ty (there is one delay ..) */
{
    uint32_t i, c = fx_class(ty);
    for (i = 0; c && i < FX_SLOTS; i++)
        if (i != k && fx_class(song.g[G_FXT(i)]) == c)
            return 0;
    return fx_have(ty);
}
/* slot k becomes ty, its values where that effect starts */
UI_SMALL static void fx_set_type(uint32_t k, int32_t ty)
{
    int16_t *g = &song.g[G_FXT(k)];
    uint32_t j;
    for (j = 0; j < 3u; j++) {
        const param_desc_t *d = fx_desc(ty, j);
        g[2u + j] = d ? d->def : 0;
    }
    g[1] = (int16_t)fx_mix_def(ty);
    song.g[G_FXM(k)] = (int16_t)fx_mode_def(ty);
    g[0] = (int16_t)ty;
}
static int fx_find(uint32_t cls)                  /* the slot that has the chorus (1), the delay (2), the reverb (3); -1 */
{
    uint32_t k;
    for (k = 0; k < FX_SLOTS; k++)
        if (fx_class(song.g[G_FXT(k)]) == cls)
            return (int)k;
    return -1;
}
/* effect ty at MIX v: where one of its class is, else the first empty slot (for the sounds of older versions, MIDI's sends,
 * SPACE). -1: no room */
static int fx_place(int32_t ty, int32_t v)
{
    uint32_t c = fx_class(ty), k;
    int at = c ? fx_find(c) : -1;
    if (at < 0) {
        for (k = 0; k < FX_SLOTS && song.g[G_FXT(k)] != FT_OFF; k++)
            ;
        if (k == FX_SLOTS)
            return -1;
        fx_set_type(at = (int)k, ty);
    }
    song.g[G_FXT((uint32_t)at) + 1u] = (int16_t)clamp(v, 0, 127);
    return at;
}
/* MIDI's effect sends (CC 91 reverb, 93 chorus, 94 delay): the MIX of the slot that has it, one placed when it is not there */
static void fx_send(uint32_t cls, int32_t v)
{
    if (v || fx_find(cls) >= 0)
        fx_place(cls == 1u ? FT_CHORUS : cls == 2u ? FT_DELAY : FT_ROOM, v);
}
/* a sound of before 26.1, or a factory one: DRIVE, the INSERT, the FILTER (in its ORDER), the three sends and the project's
 * delay, reverb and chorus become slots, and are 0 from here on */
static void fx_from_old(void)
{
    static const uint8_t ORD[FO_N][3] = {{0, 1, 2}, {1, 0, 2}, {0, 2, 1}, {2, 0, 1}, {1, 2, 0}, {2, 1, 0}};
    int16_t *p = trk[1].p, *g;
    uint32_t i;
    int k;
    p[P_DIST] = p[P_ITYPE] = p[P_TFLT] = p[P_CHOR] = p[P_DLY] = p[P_REV] = 0;   /* (the layer goes through the same ones: none of
                                                     * its own, so SWAP brings none) */
    p = trk[0].p;
    if (!(p[P_DIST] | p[P_ITYPE] | p[P_TFLT] | p[P_CHOR] | p[P_DLY] | p[P_REV]))
        return;
    for (i = 0; i < 3u; i++) {
        uint32_t w = ORD[(uint32_t)p[P_FXORD] % FO_N][i];
        if (w == 0u && p[P_DIST] && (k = fx_place(FT_DRIVE, 127)) >= 0)
            song.g[G_FXT(k) + 2u] = p[P_DIST];
        if (w == 1u && p[P_ITYPE]) {
            int32_t ty = p[P_ITYPE] < 9 ? p[P_ITYPE] + FT_SOFT - 1 : p[P_ITYPE] < 12 ? p[P_ITYPE] - 9 + FT_JUNO1
                         : p[P_ITYPE] - 12 + FT_MOD1;
            if (ty < FT_N && (k = fx_place(ty, p[P_IMIX])) >= 0)
                g = &song.g[G_FXT(k)], g[2] = p[P_IA], g[3] = p[P_IB], g[4] = p[P_IC];
        }
        if (w == 2u && p[P_TFLT] && (k = fx_place(FT_FILTER, 127)) >= 0)
            song.g[G_FXT(k) + 2u] = p[P_TFLT];
    }
    if (p[P_CHOR] && (k = fx_place(FT_CHORUS, p[P_CHOR])) >= 0)
        g = &song.g[G_FXT(k)], g[2] = song.g[G_CRATE], g[3] = song.g[G_CDEPTH];
    if (p[P_DLY] && (k = fx_place(FT_DELAY + clamp(song.g[G_DMODE], 0, 2), (p[P_DLY] * song.g[G_DMIX] + 63) / 127)) >= 0)
        g = &song.g[G_FXT(k)], g[2] = song.g[G_DTIME], g[3] = song.g[G_DFDBK], g[4] = song.g[G_DCOLOR];
    if (p[P_REV] && (k = fx_place(FT_ROOM + clamp(song.g[G_RTYPE], 0, 3), p[P_REV])) >= 0)
        g = &song.g[G_FXT(k)], g[2] = song.g[G_RSIZE], g[3] = song.g[G_RDAMP], g[4] = song.g[G_RPRE];
    p[P_DIST] = p[P_ITYPE] = p[P_TFLT] = p[P_CHOR] = p[P_DLY] = p[P_REV] = 0;
    p[P_FXORD] = FO_DIF;
    p[P_IA] = TP[P_IA].def, p[P_IB] = TP[P_IB].def, p[P_IC] = TP[P_IC].def, p[P_IMIX] = TP[P_IMIX].def;
}
static volatile uint8_t fx_hold;                 /* (the main loop is at it: the audio interrupt leaves it alone) */
UI_SMALL static void fx_adopt(void)
{
    fx_hold = 1;
    fx_from_old();
    fx_hold = 0;
}
/* the effects belong to the sound: G_FXLAY .. G_FX4C, a byte each, less its minimum */
UI_SMALL static void fxs_take(uint8_t *b)
{
    uint32_t i;
    for (i = 0; i < FXS_N; i++)
        b[i] = (uint8_t)(song.g[G_FXLAY + i] - GP[G_FXLAY + i].min);
    b[G_FXKEEP - G_FXLAY] = 0;                   /* the MODEs, two bits each: 0 the usual one of its effect, else FM_* + 1 */
    for (i = 0; i < FX_SLOTS; i++)
        if (song.g[G_FXM(i)] != fx_mode_def(song.g[G_FXT(i)]))
            b[G_FXKEEP - G_FXLAY] |= (uint8_t)((song.g[G_FXM(i)] + 1) << (2u * i));
}
static uint8_t fx_space_seen;                    /* SPACE was up already (fx_slots.c) */
UI_SMALL static void fxs_put(const uint8_t *b)   /* 0: none */
{
    uint32_t i;
    for (i = 0; i < FXS_N; i++) {
        const param_desc_t *d = &GP[G_FXLAY + i];
        if (G_FXLAY + i == G_FXKEEP)             /* (the player's, no sound's) */
            continue;
        song.g[G_FXLAY + i] = b ? (int16_t)clamp(b[i] + d->min, d->min, d->max) : d->def;
    }
    for (i = 0; i < FX_SLOTS; i++) {             /* (within what each effect knows) */
        int16_t *g = &song.g[G_FXT(i)];
        uint32_t j, m = b ? b[G_FXKEEP - G_FXLAY] >> (2u * i) & 3u : 0u;
        song.g[G_FXM(i)] = (int16_t)(m ? (int32_t)m - 1 : fx_mode_def(g[0]));
        for (j = 0; j < 3u; j++) {
            const param_desc_t *d = fx_desc(g[0], j);
            if (d)
                g[2u + j] = (int16_t)clamp(g[2u + j], d->min, d->max);
            else if (g[0] < FT_MOD1)             /* (a module that is not in, as after an update: its values wait for it) */
                g[2u + j] = 0;
        }
    }
    if (!b)
        fx_space_seen = 0;
}
/* what an empty slot k becomes when its MIX is turned up: DRIVE CHOR DELAY ROOM, the FX page's four as they always were */
UI_SMALL static int32_t fx_usual(uint32_t k)
{
    static const uint8_t U[FX_SLOTS] = {FT_DRIVE, FT_CHORUS, FT_DELAY, FT_ROOM};
    return fx_free(k, U[k]) ? U[k] : FT_DRIVE;
}
UI_SMALL static void fx_wake(void)                 /* (ui_draw, once a pass) */
{
    uint32_t k;
    for (k = 0; k < FX_SLOTS; k++) {
        int16_t *g = &song.g[G_FXT(k)], m = g[1];
        if (g[0] == FT_OFF && m > 0)
            fx_set_type(k, fx_usual(k)), g[1] = m;
    }
}
/* a slot's MIX under the effect's own name (HOME, the FX page) */
UI_SMALL static const param_desc_t *fx_mix_desc(uint32_t k)
{
    static param_desc_t d[FX_SLOTS];
    static const char *const SLOT[FX_SLOTS] = {"FX 1", "FX 2", "FX 3", "FX 4"};
    int32_t ty = clamp(song.g[G_FXT(k)], 0, FT_N - 1);
    d[k] = GP[G_FXT(k) + 1u];
    d[k].label = ty == FT_OFF ? SLOT[k] : N_FXT[ty];
    return &d[k];
}
/* vp is the MIX or the mode of an empty slot: shown as EMPTY */
UI_SMALL static int fx_empty(const int16_t *vp)
{
    uint32_t k;
    for (k = 0; k < FX_SLOTS; k++)
        if ((vp == &song.g[G_FXT(k) + 1u] || vp == &song.g[G_FXM(k)]) && song.g[G_FXT(k)] == FT_OFF)
            return 1;
    return 0;
}
#endif
/* the organ's four values that can hold drawbars themselves (eng_drawbar.c DRW_OWN): which of them d is, or -1 */
static int32_t bar_desc(const param_desc_t *d)
{
    const param_desc_t *b = ENGINES[7]->edit;
    return TUGBOAT_SYNTH && d >= b && d < b + 4 && str_eq(ENGINES[7]->name, "WHEEL") ? (int32_t)(d - b) : -1;
}
static int32_t desc_clamp(const param_desc_t *d, int32_t v)   /* a stored or received value */
{
    int32_t e;
    if (v >= DRW_OWN && (e = bar_desc(d)) >= 0)
        return v > drw_own_max((uint32_t)e) ? drw_own_max((uint32_t)e) : v;
    return clamp(v, d->min, d->max);
}
static int32_t desc_turn(const param_desc_t *d, int32_t v, int32_t by)   /* a knob: own bars move together; REG leaves them */
{
    int32_t e;
    if (v >= DRW_OWN && (e = bar_desc(d)) >= 0)
        return e ? drw_move((uint32_t)e, v, by) : by > 0 ? d->min : d->max;
    return clamp(v + by, d->min, d->max);
}
static const char *desc_name(const param_desc_t *d, int32_t v)   /* an F_ENUM's */
{
    return v >= DRW_OWN && bar_desc(d) == 0 ? "OWN" : d->names[clamp(v, d->min, d->max) - d->min];
}
static const param_desc_t *track_desc(const track_t *t, uint32_t id)
{
    if(is_drum(t) && id==P_E0) return &DRUM_KIT_DESC;
#if TUGBOAT_SYNTH
    if ((id == P_SPICE || id == P_DICE) && t->p[P_AMODE] == 15) {   /* (0.9) the arp's TURNG (seq.c AM_TURING) */
        static param_desc_t d;
        d = TP[id];
        d.label = id == P_SPICE ? "MUTAT" : "SEED";
        return &d;
    }
    if (id >= P_IA && id <= P_IC)                     /* the INSERT's values as its TYPE names them */
        return ins_desc(t->p[P_ITYPE], id - P_IA);
    uint32_t mf;
    if (mx_slot_of(id, &mf) >= 0 && mf == 1u) {       /* a matrix DST: the engine's own names (26.1: slots 7..12 too) */
        static const char *names[MT_COUNT];
        static param_desc_t d;
        const engine_t *e = ENGINES[t->eng_req % NENGINES];
        uint32_t k;
        for (k = 0; k < MT_COUNT; k++)
            names[k] = k >= MT_E1 && k <= MT_E8 && e->edit[k - MT_E1].label && e->edit[k - MT_E1].label[0] &&
                       e->edit[k - MT_E1].label[0] != '-' ?
                       e->edit[k - MT_E1].label : N_MDST[k];
        d = TP[id];
        d.names = names;
        return &d;
    }
#endif
    if (id >= P_E0 && id <= P_E7) {                   /* the engine asked for (t->engine follows after a fade) */
        const engine_t *e = ENGINES[t->eng_req % NENGINES];
        const param_desc_t *d = e->desc ? e->desc(t, id - P_E0) : 0;   /* a mode-dependent label / names */
        return d ? d : &e->edit[id - P_E0];
    }
    return &TP[id];
}

/* value string (<= 5 chars) and unit for a parameter value */
static void param_format(const param_desc_t *d, int32_t v, char *val, const char **unit)
{
    *unit = "";
    switch (d->fmt) {
    case F_PCT:                                       /* of the range: 0 .. 100 % */
        fmt_int(val, d->max > 0 ? (v * 100 + d->max / 2) / d->max : v);
        *unit = "%";
        break;
    case F_SWING:                                     /* 0 straight .. 100 the most (2.5: it showed MPC's 50..75 %,
                                                       * the share of a step pair the first one gets: confusing) */
        fmt_int(val, clamp(v, 0, 100));
        break;
    case F_FILT:                                      /* LP 1..100 % closed, HP 1..100 % */
        if (!v) {
            str_cpy(val, "OFF", 6);
        } else {
            str_cpy(val, v < 0 ? "LP" : "HP", 6);
            fmt_int(val + 2, v < 0 ? (-v * 100 + 32) / 64 : (v * 100 + 31) / 63);
            *unit = "%";
        }
        break;
    case F_BIPCT:
        fmt_int(val, v * 100 / 64);
        if (v > 0) {
            char t[8];
            fmt_int(t, v * 100 / 64);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        }
        *unit = "%";
        break;
    case F_TIME: {
        uint32_t ms10 = TIME_MS_X10[v & 127];
        if (ms10 < 100u) {
            fmt_fix(val, (int32_t)ms10, 1);
            *unit = "ms";
        } else if (ms10 < 10000u) {
            fmt_int(val, (int32_t)((ms10 + 5u) / 10u));
            *unit = "ms";
        } else {
            fmt_fix(val, (int32_t)(ms10 / 100u), 2);
            if (ms10 >= 100000u)
                fmt_fix(val, (int32_t)(ms10 / 1000u), 1);
            *unit = "s";
        }
        break;
    }
    case F_LFOHZ: {
        uint32_t h = LFO_HZ_X100[v & 127];
        if (h < 1000u)
            fmt_fix(val, (int32_t)h, 2);
        else
            fmt_fix(val, (int32_t)(h / 10u), 1);
        *unit = "Hz";
        break;
    }
    case F_CUTOFF: {
        uint32_t h = CUTOFF_HZ[v & 127];
        if (h < 1000u) {
            fmt_int(val, (int32_t)h);
            *unit = "Hz";
        } else if (h < 10000u) {
            fmt_fix(val, (int32_t)(h / 100u), 1);
            *unit = "kHz";
        } else {
            fmt_int(val, (int32_t)((h + 500u) / 1000u));   /* "12 kHz": "12.5" would leave no room for the unit */
            *unit = "kHz";
        }
        break;
    }
    case F_DB:
        if (v <= 0) {
            str_cpy(val, "OFF", 6);
        } else if (LEVEL_DB_X10[v] > -100) {
            fmt_fix(val, LEVEL_DB_X10[v], 1);
            *unit = "dB";
        } else {
            fmt_int(val, (LEVEL_DB_X10[v] - 5) / 10);   /* "-12 dB": five characters leave no room for the unit */
            *unit = "dB";
        }
        break;
    case F_SEMI:
        fmt_int(val, v);
        if (v > 0) {
            char t[8];
            fmt_int(t, v);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        }
        *unit = "st";
        break;
    case F_ENUM:
        str_cpy(val, desc_name(d, v), 6);           /* (P_FMODEL: from 1) */
        if (d->unit)
            *unit = d->unit;
        break;
    case F_BPM:
        fmt_int(val, v);
        *unit = "BPM";
        break;
    case F_NOTE:
        str_cpy(val, N_NOTE[v % 12], 6);
        break;
    case F_ONOFF:
        str_cpy(val, N_ONOFF[v ? 1 : 0], 6);
        break;
    case F_STEPS:
        fmt_int(val, v);
        *unit = "STEP";
        break;
    case F_CDB: {                                     /* dB around the middle of the range */
        int32_t c = (d->min + d->max) / 2, x = v - c;
        if (x > 0) {
            char t[8];
            fmt_int(t, x);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        } else {
            fmt_int(val, x);
        }
        *unit = "dB";
        break;
    }
    case F_SPLIT: {                                   /* stored + 4: C4 = 60 + 4 */
        uint32_t k;
        v -= 4;
        if (v < 0)
            v = 0;
        str_cpy(val, N_NOTE[(uint32_t)v % 12u], 6);
        k = 0;
        while (val[k])
            k++;
        if (v < 12) {
            val[k++] = '-';
            val[k++] = '1';
        } else {
            val[k++] = (char)('0' + (v / 12 - 1) % 10);
        }
        val[k] = 0;
        break;
    }
    default:
        if (v >= DRW_OWN && bar_desc(d) >= 0) {       /* the organ's own bars: a digit each */
            uint32_t k, n = DRW_CNT[bar_desc(d)];
            for (k = 0; k < n; k++)
                val[k] = (char)('0' + drw_digit(v, k));
            val[k] = 0;
        } else if (d->names) {                        /* F_INT with a 0-terminated name list: the range */
            uint32_t k = 0;                           /* split evenly over the names (engine desc hooks) */
            while (d->names[k])
                k++;
            str_cpy(val, d->names[(uint32_t)(clamp(v, d->min, d->max) - d->min) * k / (uint32_t)(d->max - d->min + 1)], 6);
        } else {
            fmt_int(val, v);
        }
        if (d->unit)
            *unit = d->unit;
        break;
    }
}

/* ------------------------------------------------------------ pages --- */
enum { FAM_HOME, FAM_ENV, FAM_LFO, FAM_FX, FAM_SCL, FAM_EDIT, FAM_GLO, FAM_SAVE, FAM_ARP, FAM_SEQ, FAM_TRK,
       FAM_COUNT };
#define ID_CUT 0xFEu                          /* page_id: the engine's cutoff, its resonance */
#define ID_RES 0xFDu
enum { SC_TRACK, SC_GLOBAL, SC_ENGINE, SC_STEP, SC_TRK, SC_SONG, SC_DRUM, SC_SYN, SC_SET };   /* SC_SYN: ui_synth.c; SC_SET: settings of the FM-1 (ui_menu.c) */
enum { GR_NONE, GR_ADSR, GR_LFO, GR_STEPS, GR_ARP, GR_SCALE, GR_FX, GR_ROLL, GR_BROWSE, GR_SLOTS, GR_USER, GR_TRK,
       GR_SLCR, GR_LAYER, GR_MORPH, GR_MATRIX, GR_FMX, GR_HIST, GR_MSEQ, GR_LOOP, GR_ROUTE, GR_ENGS, GR_PADS, GR_SET };
#if TUGBOAT_SYNTH
#define G_SPKEQ 0xFCu                                   /* GLO > MASTER: the small speaker's EQ */
enum { MI_THEME, MI_COLOR, MI_ACCEL, MI_LIGHTS, MI_KEYS, MI_NOTES, MI_SERIAL, MI_RATE, MI_CLKOUT,
       MI_MPE, MI_BT, MI_FORGET, MI_CPU1, MI_PANEL, MI_ABOUT, MI_RESET, MI_COUNT };
#endif

typedef struct {
    const char *title;
    uint8_t fam, scope, graph;
    uint8_t id[4];               /* param ids; 0xFF = empty slot */
    uint8_t alg;                 /* 26.1: 1 + the parameter ALGORITHM turns here: which effect, layout, filter or operator the page is about.
                                  * 0: the synth, as everywhere else (ui.c synth_step) */
} page_t;
#define ALG(id) ((id) + 1u)

static const page_t PAGES[] = {
    {"ENV", FAM_ENV, SC_TRACK, GR_ADSR, {P_ATK, P_DEC, P_SUS, P_REL}},
#if TUGBOAT_SYNTH
    {"ENV DEST", FAM_ENV, SC_TRACK, GR_NONE, {P_ED_FLT, P_ED_PIT, P_ED_SHP, P_E2LOOP}},   /* (P_ED_FX: the level trim, no page) */
#else
    {"ENV DEST", FAM_ENV, SC_TRACK, GR_NONE, {P_ED_FLT, P_ED_PIT, P_ED_SHP, 0xFF}},
#endif
#if TUGBOAT_SYNTH
    {"ENV 2", FAM_ENV, SC_TRACK, GR_ADSR, {P_E2ATK, P_E2DEC, P_E2SUS, P_E2REL}},   /* (a modulation source: MATRIX) */
#endif
    {"LFO", FAM_LFO, SC_TRACK, GR_LFO, {P_LRATE, P_LWAVE, P_LPHASE, P_LFADE}},
    {"LFO DEST", FAM_LFO, SC_TRACK, GR_NONE, {P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP}},
#if TUGBOAT_SYNTH                                                        /* (velocity, mod wheel, aftertouch) */
    {"LFO 2", FAM_LFO, SC_TRACK, GR_LFO, {P_L2RATE, P_L2WAVE, P_L2MODE, 0xFF}},
    {"LFO 3", FAM_LFO, SC_TRACK, GR_LFO, {P_L3RATE, P_L3WAVE, P_L3MODE, 0xFF}},   /* (1.0) */
    {"TOUCH", FAM_LFO, SC_TRACK, GR_NONE, {P_VELF, P_MWDST, P_ATDST, 0xFF}},
    {"MATRIX", FAM_LFO, SC_SYN, GR_MATRIX, {15, 16, 17, 18}},   /* X_MSLOT X_MSRC X_MDST X_MAMT (ui_synth.c) */
    {"MOD SEQ", FAM_LFO, SC_SYN, GR_MSEQ, {43, 44, 45, 46}},    /* (0.8) X_QLANE X_QSTEP X_QVAL X_QFILL */
    {"MOD SEQ 2", FAM_LFO, SC_TRACK, GR_MSEQ, {P_MSRATE, P_MSLEN, P_MSSMTH, P_MSKEY}},
#endif
#if TUGBOAT_SYNTH                                                        /* 26.1: how the slots are wired, how much of each; each */
    {"FX", FAM_FX, SC_GLOBAL, GR_ROUTE, {G_FX1M, G_FX2M, G_FX3M, G_FX4M}, ALG(G_FXLAY)},
    {"FX 1", FAM_FX, SC_GLOBAL, GR_NONE, {G_FX1A, G_FX1B, G_FX1C, G_FX1M}, ALG(G_FX1T)},
    {"FX 2", FAM_FX, SC_GLOBAL, GR_NONE, {G_FX2A, G_FX2B, G_FX2C, G_FX2M}, ALG(G_FX2T)},
    {"FX 3", FAM_FX, SC_GLOBAL, GR_NONE, {G_FX3A, G_FX3B, G_FX3C, G_FX3M}, ALG(G_FX3T)},
    {"FX 4", FAM_FX, SC_GLOBAL, GR_NONE, {G_FX4A, G_FX4B, G_FX4C, G_FX4M}, ALG(G_FX4T)},
    {"FX MODE", FAM_FX, SC_GLOBAL, GR_ROUTE, {G_FX1S, G_FX2S, G_FX3S, G_FX4S}, ALG(G_FXLAY)},
    {"FX MORE", FAM_FX, SC_GLOBAL, GR_ROUTE, {G_FXFB, 0xFF, 0xFF, 0xFF}, ALG(G_FXLAY)},
#else
    {"FX", FAM_FX, SC_TRACK, GR_FX, {P_DIST, P_CHOR, P_DLY, P_REV}},
#endif
#if TUGBOAT_SYNTH                                                        /* (the sound's filter model too) */
    {"FILTER", FAM_FX, SC_TRACK, GR_NONE, {ID_CUT, ID_RES, 0xFF, P_FMODEL}, ALG(P_FMODEL)},   /* (26.1) page_id */
#else
    {"FILTER", FAM_FX, SC_TRACK, GR_NONE, {P_TFLT, 0xFF, 0xFF, 0xFF}},   /* the track's filter (drum track too) */
#endif
#if !TUGBOAT_SYNTH                                                       /* (Tugboat: no groovebox slicer) */
    {"SLICER", FAM_FX, SC_TRACK, GR_SLCR, {P_SLCR, P_SLPAT, P_SLRATE, P_SLDEPTH}},   /* drum track too */
#endif
#if !TUGBOAT_SYNTH
    {"DLY", FAM_FX, SC_GLOBAL, GR_NONE, {G_DTIME, G_DFDBK, G_DCOLOR, G_DMIX}},
#endif
#if !TUGBOAT_SYNTH
    {"REV/CHO", FAM_FX, SC_GLOBAL, GR_NONE, {G_RSIZE, G_RDAMP, G_CRATE, G_CDEPTH}},
#endif
#if TUGBOAT_SYNTH                                                        /* (26.1) what you play in, then what a key plays */
    {"SCALE", FAM_SCL, SC_TRACK, GR_SCALE, {P_ROOT, P_SCALE, P_QUANT, P_TRANS}},
    {"CHORD", FAM_SCL, SC_TRACK, GR_SCALE, {P_CHORD, P_STRUM, P_VLEAD, 0xFF}},
#else
    {"SEL", FAM_SCL, SC_TRACK, GR_SCALE, {P_ROOT, P_SCALE, P_QUANT, P_CHORD}, ALG(P_SCALE)},
    {"SEL 2", FAM_SCL, SC_TRACK, GR_SCALE, {P_TRANS, P_STRUM, P_VLEAD, 0xFF}},   /* (2.4: the chords played) */
#endif
    {"EDIT 1", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E0, P_E1, P_E2, P_E3}},
    {"EDIT 2", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E4, P_E5, P_E6, P_E7}},
#if TUGBOAT_SYNTH
    {"SYNTH", FAM_EDIT, SC_SYN, GR_ENGS, {57, 0xFF, 66, 67}},   /* (26.1) X_ENG: eng_list.c; X_ELEV X_EPAN: its LEVEL, PAN */
                                                           /* 0.6: FMX's own pages (ui_synth.c X_F*), on FMX only */
    {"OP", FAM_EDIT, SC_SYN, GR_FMX, {19, 20, 21, 22}, ALG(19u)},          /* X_FOP X_FWAVE X_FMODE X_FRATIO */
    {"OP 2", FAM_EDIT, SC_SYN, GR_FMX, {23, 24, 25, 26}, ALG(19u)},        /* X_FFINE X_FLEVEL X_FVEL X_FKSC */
    {"OP ENV", FAM_EDIT, SC_SYN, GR_FMX, {27, 28, 29, 30}, ALG(19u)},      /* X_FATK X_FDEC X_FSUS X_FREL */
    {"ROUTE", FAM_EDIT, SC_SYN, GR_FMX, {31, 32, 33, 34}},       /* X_FTO X_FFROM X_FAMT X_FOUT */
    {"FMX", FAM_EDIT, SC_SYN, GR_FMX, {35, 36, 37, 38}},         /* X_FDTN X_FFIX X_FPEG X_FPTIM */
    {"STORE", FAM_EDIT, SC_SYN, GR_FMX, {39, 40, 0xFF, 0xFF}},   /* X_FSLOT X_FSTORE */
#endif
    {"VOICE", FAM_EDIT, SC_TRACK, GR_NONE, {P_VOICE, P_GLIDE, P_GLMODE, P_PRIO}},
#if TUGBOAT_SYNTH                                                        /* (one instrument: nothing to mute) */
    {"VOICE 2", FAM_EDIT, SC_TRACK, GR_NONE, {P_ALLOC, P_DETUNE, P_SPREAD, P_VINT}},   /* (0.9: VINTAGE; 1.0: SPREAD) */
    {"MACROS", FAM_EDIT, SC_TRACK, GR_NONE, {P_MAC1, P_MAC2, P_MAC3, P_MAC4}},   /* (1.0) */
    {"LAYER", FAM_EDIT, SC_SYN, GR_LAYER, {0, 1, 2, 3}},         /* X_LYMODE X_LYSOUND X_LYSPLIT X_LYLEVEL */
    {"LAYER 2", FAM_EDIT, SC_SYN, GR_LAYER, {4, 5, 0xFF, 7}},    /* X_LYOCT X_LYPAN X_LYSWAP (26.1: the effects are the two sounds' together) */
    {"PADS", FAM_EDIT, SC_SYN, GR_PADS, {60, 61, 62, 63}},       /* X_PDON X_PDKIT X_PDCH X_PDLEV: a controller's pads */
    {"MORPH", FAM_EDIT, SC_SYN, GR_MORPH, {8, 9, 10, 0xFF}},     /* X_MORPH X_SETA X_SETB */
    {"RANDOM", FAM_EDIT, SC_SYN, GR_NONE, {11, 12, 13, 14}},     /* X_RNDAMT X_RNDWHAT X_RNDGO X_RNDBACK */
    {"UNDO", FAM_EDIT, SC_SYN, GR_HIST, {41, 42, 0xFF, 0xFF}},   /* (0.7) X_HPOS X_HCMP: the sound's history, COMPARE */
#else
    {"VOICE 2", FAM_EDIT, SC_TRACK, GR_NONE, {P_ALLOC, P_DETUNE, P_PAN, P_MUTE}},
#endif
#if !TUGBOAT_SYNTH
    {"GLOBAL", FAM_GLO, SC_GLOBAL, GR_NONE, {G_BPM, G_SWING, G_CLOCK, G_TUNE}},
#endif
#if TUGBOAT_SYNTH                                                        /* (no kick to duck to, no note repeat) */
    {"TEMPO", FAM_GLO, SC_GLOBAL, GR_NONE, {G_BPM, G_CLOCK, G_SYNC, G_ROUTE}},   /* (26.1: SWING is the arp's) */
    {"EQ+COMP", FAM_GLO, SC_GLOBAL, GR_NONE, {G_EQLOW, G_EQMID, G_EQHIGH, G_COMP}},   /* (the master bus: bus.c) */
    {"MASTER", FAM_GLO, SC_GLOBAL, GR_NONE, {G_FILT, G_DUST, G_SPKEQ, G_INFO}},
    {"TUNING", FAM_GLO, SC_SYN, GR_NONE, {47, 48, 49, 65}},   /* (0.9) X_TSYS X_TROOT (1.0: X_TA4): voice.c tune_cfg; X_GTUNE */
    {"MIDI", FAM_GLO, SC_SYN, GR_NONE, {50, 51, 52, 53}},   /* (1.0) X_MIN X_MOUT X_MBEND X_MLOCAL (seq.c midi_in_ch) */
    {"MIDI 2", FAM_GLO, SC_SYN, GR_NONE, {54, 55, 56, 64}},    /* (1.0) X_MPROG X_MCCO X_MBRTH X_GMIDI */
    {"BT+MPE", FAM_GLO, SC_SET, GR_SET, {MI_BT, MI_FORGET, MI_MPE, MI_CLKOUT}},   /* (26.1: the settings are pages like the others) */
    {"LOOK", FAM_GLO, SC_SET, GR_SET, {MI_THEME, MI_COLOR, 0xFF, 0xFF}},
    {"LIGHTS", FAM_GLO, SC_SET, GR_SET, {MI_LIGHTS, MI_KEYS, MI_NOTES, 0xFF}},
    {"USB+CPU", FAM_GLO, SC_SET, GR_SET, {MI_RATE, MI_SERIAL, MI_CPU1, 0xFF}},
    {"SYSTEM", FAM_GLO, SC_SET, GR_SET, {MI_ACCEL, MI_PANEL, MI_ABOUT, MI_RESET}},
#else
    {"MASTER", FAM_GLO, SC_GLOBAL, GR_NONE, {G_DUST, G_DUCK, G_FILT, G_ROLL}},
    {"SYSTEM", FAM_GLO, SC_GLOBAL, GR_NONE, {G_MIDI, G_SYNC, G_ROUTE, G_INFO}},
    {"DRUMS", FAM_GLO, SC_GLOBAL, GR_NONE, {G_DRCH, G_DRLVL, G_DRREV, G_DRDLY}},   /* GM kit on MIDI ch 10 */
#endif
    {"PRESETS", FAM_SAVE, SC_GLOBAL, GR_BROWSE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* browser: PRESETS knob / KNOB 1 */
    {"USER", FAM_SAVE, SC_GLOBAL, GR_USER, {0xFF, 0xFF, 0xFF, 0xFF}},       /* user presets: SLOT LOAD ERASE SAVE */
#if !TUGBOAT_SYNTH                                   /* (Tugboat 1.0: no projects on the FM-1: one instrument, kept by
                                                     * the autosave; the sounds by the user presets) */
    {"PROJECT", FAM_SAVE, SC_GLOBAL, GR_SLOTS, {G_SLOT, 0xFF, G_LOAD, G_SAVE}},
#endif
    {TUGBOAT_SYNTH ? "CLEAR" : "TOOLS", FAM_SAVE, SC_GLOBAL, GR_NONE, {G_CLRSEQ, G_INITSND, 0xFF, G_NEWPRJ}},
    {"ARP", FAM_ARP, SC_TRACK, GR_ARP, {P_AMODE, P_ARATE, P_AOCT, P_AGATE}},
    {"ARP 2", FAM_ARP, SC_TRACK, GR_NONE, {P_ASWING, P_APROB, P_AHOLD, P_AORDER}},
#if TUGBOAT_SYNTH
    {"SPICE", FAM_ARP, SC_TRACK, GR_NONE, {P_SPICE, P_DICE, P_SLOOP, 0xFF}},   /* (0.8) the arp's notes
                                                                                * vary; (0.9) TURNG: MUTAT SEED LOOP */
#endif
#if TUGBOAT_SYNTH
    {"LOOP", FAM_SEQ, SC_SYN, GR_LOOP, {58, 59, 68, 69}},   /* (26.1) X_LPLEV X_LPQNT X_LPSND X_LPSYN: looper.c */
    {"TRACK", FAM_SEQ, SC_SYN, GR_LOOP, {58, 70, 71, 72}},   /* .. X_LPLEV X_LPMUTE X_LPSOLO X_LPPIT: the track ALGORITHM picks */
    {"TIME", FAM_SEQ, SC_SYN, GR_LOOP, {73, 74, 75, 76}},   /* .. X_LPAT X_LPBPM X_LPCLK X_LPCNT */
#else
    {"NOTES", FAM_SEQ, SC_STEP, GR_ROLL, {0, 1, 2, 3}},   /* (1.0, after SLOOP 2.7.2: the NOTES editor; "STEP" before) */
    {"PATTERN", FAM_SEQ, SC_TRACK, GR_STEPS, {P_SLEN, P_SDIV, P_SSWING, P_SGATE}},
    {"SONG", FAM_SEQ, SC_SONG, GR_NONE, {0xFF, 0xFF, 0xFF, 0xFF}},   /* (Tugboat: no song, tracks or drum grid) */
    {"TRACKS", FAM_TRK, SC_TRK, GR_TRK, {0, 1, 2, 3}},   /* REC button; TRACK LEVEL LEN PAN */
    {"DRUMS", FAM_TRK, SC_DRUM, GR_NONE, {0xFF,0xFF,0xFF,0xFF}},
#endif
};
#define NPAGES (sizeof(PAGES) / sizeof(PAGES[0]))
/* a page not there for the sound selected (0.6: FMX's own pages on another engine): the page walks pass it */
static int page_hidden(uint32_t i)
{
#if TUGBOAT_SYNTH
    return i < NPAGES && PAGES[i].graph == GR_FMX && TSEL->eng_req != ENGI_FMX;
#else
    (void)i;
    return 0;
#endif
}

/* the drum track has no sound of its own: it uses the global pages (not the preset
 * pages, nor TOOLS > INIT: page_desc), STEP, PATTERN, SLICER and TRACKS; every other page
 * shows "DRUM TRACK" */
static int page_for_drum(const page_t *pg)
{
    if (pg->scope == SC_STEP)                       /* (2.4) the synth steps' roll: the drums have their grid. Reached */
        return 0;                                   /* by ALGO from a synth track, it drew the drum steps as notes */
    if (pg->scope == SC_GLOBAL)
        return pg->graph != GR_BROWSE && pg->graph != GR_USER;
    return pg->scope != SC_ENGINE && (pg->scope != SC_TRACK || pg->fam == FAM_SEQ || pg->graph == GR_SLCR);
}

#if TUGBOAT_SYNTH
static const param_desc_t *syn_desc(uint32_t id, int16_t **valp);   /* ui_synth.c */
static const param_desc_t *mi_desc(uint32_t i, int16_t **valp);     /* ui_menu.c */
static int16_t spk_eq_on(void);
#endif
#if TUGBOAT_SYNTH
/* 26.1, FX > FILTER: KNOB 1 the sound's own cutoff (or what brightens it), KNOB 2 its resonance, the ones CC 74 and 71 find
 * (seq.c) */
static uint32_t cc74_slot(const engine_t *e);
static uint32_t cc71_slot(const engine_t *e);
static uint32_t page_id(const page_t *pg, uint32_t slot)
{
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    uint32_t id = pg->id[slot], cut;
    if (pg->scope != SC_TRACK || (pg->id[0] != ID_CUT && id != ID_CUT))
        return id;
    cut = cc74_slot(e);
    if (id == ID_CUT)
        return cut < 8u ? P_E0 + cut : 0xFFu;
    if (id == ID_RES)
        return cc71_slot(e) < 8u ? P_E0 + cc71_slot(e) : 0xFFu;
    return id;
}
#else
#define page_id(pg, slot) ((uint32_t)(pg)->id[slot])
#endif
#if TUGBOAT_SYNTH
/* 26.1: the macros by name: the one you gave it (from the editor: editor_home.c; kept with the settings, by sound), else what
 * it moves: the matrix's destination, on HYBRID its patch's own ("+": more than one). A macro without a route: BRITE .. */
#define MN_MAGIC 0x314E434Du                          /* "MCN1" */
#define MN_N 48u
#define MN_LEN 7u
typedef struct {
    uint32_t magic;
    struct { uint8_t eng, preset, user, mac; char s[MN_LEN + 1u]; } n[MN_N];   /* s "": free */
    uint32_t crc;
} mac_names_t;
static mac_names_t mac_names;
static char mac_to[4][MN_LEN + 1u];                   /* what each moves, without the + (its picture: ui_draw.c) */
static param_desc_t mac_d[4];
static int mac_of(const param_desc_t *d) { return d >= mac_d && d < mac_d + 4 ? (int)(d - mac_d) : -1; }
UI_SMALL static int mac_find(uint32_t e, uint32_t preset, uint32_t user, uint32_t m)
{
    uint32_t i;
    for (i = 0; i < MN_N; i++)
        if (mac_names.n[i].s[0] && mac_names.n[i].eng == e && mac_names.n[i].mac == m && mac_names.n[i].user == user &&
            (user || mac_names.n[i].preset == preset))
            return (int)i;
    return -1;
}
UI_SMALL static void mac_name_put(uint32_t e, uint32_t preset, uint32_t user, uint32_t m, const char *s)   /* "": none of its own */
{
    int at = mac_find(e, preset, user, m);
    uint32_t i;
    if (at < 0) {
        if (!s[0])
            return;
        for (at = 0; at < (int)MN_N && mac_names.n[at].s[0]; at++)
            ;
        if (at == (int)MN_N) {                        /* full: the oldest goes */
            for (i = 1; i < MN_N; i++)
                mac_names.n[i - 1u] = mac_names.n[i];
            at--;
        }
    }
    mac_names.n[at].eng = (uint8_t)e, mac_names.n[at].preset = (uint8_t)(user ? 0u : preset);
    mac_names.n[at].user = (uint8_t)user, mac_names.n[at].mac = (uint8_t)m;
    str_cpy(mac_names.n[at].s, s, MN_LEN + 1u);
}
/* a sound stored in user slot k (0..), or erased (keep 0): its macros' names with it */
UI_SMALL static void mac_names_store(const track_t *t, uint32_t k, int keep)
{
    uint32_t m, i;
    char s[4][MN_LEN + 1u];
    for (m = 0; m < 4u; m++) {
        int at = keep ? mac_find(t->eng_req, t->preset, t->user, m) : -1;
        str_cpy(s[m], at < 0 ? "" : mac_names.n[at].s, MN_LEN + 1u);
    }
    for (i = 0; i < MN_N; i++)
        if (mac_names.n[i].user == k + 1u)
            mac_names.n[i].s[0] = 0;
    for (m = 0; m < 4u; m++)
        mac_name_put(t->eng_req, 0, k + 1u, m, s[m]);
}
UI_SMALL static int mac_index(const track_t *t, uint32_t id)   /* the macro 0..3 parameter id is, -1 */
{
    return id >= P_MAC1 && id <= P_MAC4 ? (int)(id - P_MAC1) : t->eng_req == ENGI_HYBRID && id >= P_E4 && id <= P_E7 ? (int)(id - P_E4) : -1;
}
UI_SMALL static const param_desc_t *mac_desc(const track_t *t, uint32_t id)
{
    const param_desc_t *d = track_desc(t, id);
    int m = mac_index(t, id), at;
    uint32_t j, n = 0, l;
    const char *to = 0;
    static char nm[4][MN_LEN + 1u];
    if (m < 0 || mod_missing(t->eng_req))
        return d;
    if (id >= P_E0) {
        const hy_patch_t *q = &hy_cur[(uint32_t)(t - trk) % NPART];
        for (j = 0; j < HY_NSLOT; j++)
            if (q->mod[j].dst && q->mod[j].amt && (q->mod[j].src == HS_M1 + (uint32_t)m || q->mod[j].via == HS_M1 + (uint32_t)m) && !n++)
                to = N_HY_DST[q->mod[j].dst % HD_N];
    } else {
        for (j = 0; j < MX_SLOTS; j++) {
            const int16_t *q = &t->p[mx_pid(j)];
            if ((uint32_t)q[0] == MS_MAC1 + (uint32_t)m && q[1] && q[2] && !n++)
                to = track_desc(t, mx_pid(j) + 1u)->names[clamp(q[1], 0, MT_COUNT - 1)];
        }
    }
    at = mac_find(t->eng_req, t->preset, t->user, (uint32_t)m);
    if (!to && at < 0)
        return d;
    str_cpy(mac_to[m], to ? to : d->label, MN_LEN + 1u);
    str_cpy(nm[m], at < 0 ? mac_to[m] : mac_names.n[at].s, MN_LEN + 1u);
    l = str_len(nm[m]);
    if (at < 0 && n > 1u && l < MN_LEN)
        nm[m][l] = '+', nm[m][l + 1u] = 0;
    mac_d[m] = *d;
    mac_d[m].label = nm[m];
    return &mac_d[m];
}
#endif
static const param_desc_t *page_desc(const page_t *pg, uint32_t slot, int16_t **valp)
{
    uint32_t id = page_id(pg, slot);
    if (id == 0xFFu || (is_drum(TSEL) && (!page_for_drum(pg) || (pg->scope == SC_GLOBAL && id == G_INITSND)))) {
        *valp = 0;
        return 0;
    }
    if (pg->scope == SC_STEP || pg->scope == SC_TRK || (!TUGBOAT_SYNTH && pg->scope == SC_SET)) {
        *valp = 0;
        return 0;
    }
    if (pg->scope == SC_GLOBAL) {
#if TUGBOAT_SYNTH
        if (id == G_SPKEQ) {                          /* a setting, not the sound's: ui_input.c keeps it */
            static const param_desc_t D = {"SPK EQ", F_ONOFF, 0, 1, 0, 0, 0};
            static int16_t v;
            v = spk_eq_on();
            *valp = &v;
            return &D;
        }
#endif
        *valp = &song.g[id];
#if TUGBOAT_SYNTH
        if (pg->graph == GR_ROUTE && slot < FX_SLOTS && pg->id[0] == G_FX1M)
            return fx_mix_desc(slot);
        if (id > G_FX1T && id <= G_FX4C && (id - G_FX1T) % 5u && song.g[G_FXT((id - G_FX1T) / 5u)] == FT_OFF)
            return 0;                                 /* (an empty slot: only its TYPE) */
        return gdesc(id);
#endif
        return &GP[id];
    }
#if TUGBOAT_SYNTH
    if (pg->scope == SC_SYN)
        return syn_desc(id, valp);
    if (pg->scope == SC_SET)
        return mi_desc(id, valp);
#endif
    *valp = &TSEL->p[id];
#if TUGBOAT_SYNTH
    return mac_desc(TSEL, id);
#else
    return track_desc(TSEL, id);
#endif
}
#if TUGBOAT_SYNTH
/* 26.1: ALGORITHM picks what the four knobs belong to. On most pages that is the synth (0 here: ui.c synth_step); on page pg
 * with one of its own the effect, their layout, the filter or FMX's operator: *id that parameter */
static const param_desc_t *page_alg(const page_t *pg, int16_t **valp, uint32_t *id)
{
    page_t a = *pg;
    if (!pg->alg)
        return 0;
    a.id[0] = (uint8_t)(pg->alg - 1u);
    *id = a.id[0];
    return page_desc(&a, 0, valp);
}
#endif
