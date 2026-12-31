/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Engine table: order = PRESETS browsing order (and the engine numbers of the editor protocol). */
#include "dsp.c"
/* SLOOP 2.5: the big per-part state of GRAIN, FM6 and PHYS shares one arena per synth part (a part plays one
 * engine at a time: on a switch the old engine fades out, its voices end, then the new one starts, voice.c
 * engine_block). The first engine to ask for it after another one gets it cleared, as at power-on. */
static void *eng_arena_of(const track_t *t, uint32_t eng);
#include "eng_common.c"
/* 0.7: the second core renders some of a part's voices (voice.c track_render) into vs_buf while this core renders the
 * others: an engine's scratch that is not on the stack is one per core, picked by C1_IX(out) (1: the second core's) */
static int32_t vs_buf[CTL] __attribute__((aligned(8)));
#if TUGBOAT_SYNTH                       /* (1.0) SPREAD: a voice alone into a scratch first (voice.c vrender), one a core */
static int32_t vs_tmp[2][CTL] __attribute__((aligned(8)));
#define C1_IX(out) ((out) == vs_buf || (out) == vs_tmp[1] ? 1u : 0u)
#else
#define C1_IX(out) ((out) == vs_buf ? 1u : 0u)
#endif
/* (pitch_inc: felucca_tables.h, SLOOP 2.5: from the top octave) */

#include "eng_analog.c"
#if ENG_OUT(1)
#define ENG_AT_1 ENG_NONE
#define DIGITAL_MORE 0
#else
#include "eng_digital.c"
#define ENG_AT_1 ENG_DIGITAL
#endif
#if ENG_OUT(2)
#define ENG_AT_2 ENG_NONE
#define PHASE_MORE 0
#else
#include "eng_phase.c"
#define ENG_AT_2 ENG_PHASE
#endif
#if ENG_OUT(3)
#define ENG_AT_3 ENG_NONE
#define LOFI_MORE 0
#else
#include "eng_lofi.c"
#define ENG_AT_3 ENG_LOFI
#endif
#include "eng_sample.c"
#if ENG_OUT(5)
#define ENG_AT_5 ENG_NONE
#define FORMANT_MORE 0
#else
#include "eng_formant.c"
#define ENG_AT_5 ENG_FORMANT
#endif
#if ENG_OUT(6)
#define ENG_AT_6 ENG_NONE
#define TRIO_MORE 0
#else
#include "eng_trio.c"
#define ENG_AT_6 ENG_TRIO
#endif
#include "eng_drawbar.c"
#if ENG_OUT(7)
#define ENG_AT_7 ENG_NONE
#define DRAWBAR_MORE 0
#else
#define ENG_AT_7 ENG_DRAWBAR
#endif
#include "eng_grain.c"
#include "eng_fm6.c"            /* FM6: 6-operator FM, msfa ported (fm6_core.c, Apache-2.0); SLOOP 2.4 */
/* PHYS: physical models, from Felucca 1.0 (DaisySP, Rings: MIT); SLOOP 2.5 */
#if ENG_OUT(10)
#define ENG_AT_10 ENG_NONE
#define PHYS_MORE 0
#else
#include "eng_phys.c"
#define ENG_AT_10 ENG_PHYS
#endif
/* NOISE: from Felucca 1.0; SLOOP 2.5 */
#if ENG_OUT(11)
#define ENG_AT_11 ENG_NONE
#define NOISE_MORE 0
#else
#include "eng_noise.c"
#define ENG_AT_11 ENG_NOISE
#endif
#include "eng_hybrid.c"         /* HYBRID: the Tugboat voice (3 oscillators, 2 filters, the matrix) */
#if TUGBOAT_SYNTH
#include "eng_wave.c"           /* WAVE: wavetables (Tugboat 0.2) */
/* ACID: a 303-style bass line */
#if ENG_OUT(14)
#define ENG_AT_14 ENG_NONE
#define ACID_MORE 0
#else
#include "eng_acid.c"
#define ENG_AT_14 ENG_ACID
#endif
/* STRINGS: a string machine */
#if ENG_OUT(15)
#define ENG_AT_15 ENG_NONE
#define STRINGS_MORE 0
#else
#include "eng_strings.c"
#define ENG_AT_15 ENG_STRINGS
#endif
/* MACRO: chords, swarm, additive, speech (after Plaits) */
#if ENG_OUT(16)
#define ENG_AT_16 ENG_NONE
#define MACRO_MORE 0
#else
#include "eng_macro.c"
#define ENG_AT_16 ENG_MACRO
#endif
/* VPS: vector phaseshaping (Tugboat 0.5) */
#if ENG_OUT(17)
#define ENG_AT_17 ENG_NONE
#define VPS_MORE 0
#else
#include "eng_vps.c"
#define ENG_AT_17 ENG_VPS
#endif
/* TERRAIN: wave terrain, lite (Tugboat 0.5) */
#if ENG_OUT(18)
#define ENG_AT_18 ENG_NONE
#define TERRAIN_MORE 0
#else
#include "eng_terrain.c"
#define ENG_AT_18 ENG_TERRAIN
#endif
#include "eng_fmx.c"            /* FMX: six operators, waves, PM / FM / RING, any routing (Tugboat 0.6) */
#include "eng_wseq.c"           /* WSEQ: wave sequencing (Tugboat 0.6) */
/* JUNO: the Juno poly, its chorus in fx.c (Tugboat 0.8) */
#if ENG_OUT(21)
#define ENG_AT_21 ENG_NONE
#define JUNO_MORE 0
#else
#include "eng_juno.c"
#define ENG_AT_21 ENG_JUNO
#endif
/* VECTOR: vector synthesis (Tugboat 0.8) */
#if ENG_OUT(22)
#define ENG_AT_22 ENG_NONE
#define VECTOR_MORE 0
#else
#include "eng_vector.c"
#define ENG_AT_22 ENG_VECTOR
#endif
/* DRUMS: a drum machine for pads (26.1) */
#if ENG_OUT(23)
#define ENG_AT_23 ENG_NONE
#define DRUMS_MORE 0
#else
#include "eng_drums.c"
#define ENG_AT_23 ENG_DRUMS
#endif
#if !FELUCCA_MODULES
#include "eng_new.c"            /* the library of 26.1: with modules they are all modules */
#endif
#endif

typedef union {
    gr_part_t grain;
    fm6_note_t fm6[FM6_POLY];
#if !ENG_OUT(10)
    uint32_t phys[PHYS_ARENA / 4u];      /* eng_phys.c: two SYMP slots or three small ones */
#endif
#if TUGBOAT_SYNTH
    uint32_t module[8600u / 4u];         /* what an engine module may ask for: PHYS needs the most */
#endif
    hy_part_t hybrid;                    /* eng_hybrid.c: the voices */
#if TUGBOAT_SYNTH
    fmx_part_t fmx;                      /* eng_fmx.c: the voices */
#endif
} eng_arena_t;
static eng_arena_t eng_arena[NPART] __attribute__((section(".pool")));
static uint8_t eng_arena_own[NPART];            /* the engine + 1 whose state is in it, 0 = none */
#ifdef ARENA_STATS
static uint32_t eng_arena_claims, eng_arena_bad;   /* host tests: claims, accesses by an engine the part does not play */
#endif
static void *eng_arena_of(const track_t *t, uint32_t eng)
{
    uint32_t p = (uint32_t)(t - trk);
    if (p >= NPART)
        return 0;
#ifdef ARENA_STATS
    if (t->engine != eng)
        eng_arena_bad++;
#endif
    if (eng_arena_own[p] != eng + 1u) {
        memset(&eng_arena[p], 0, sizeof eng_arena[p]);
        eng_arena_own[p] = (uint8_t)(eng + 1u);
#ifdef ARENA_STATS
        eng_arena_claims++;
#endif
    }
    return &eng_arena[p];
}
#if FELUCCA_SLICE
#include "eng_slice.c"
static void slice_spread(track_t *t, voice_t *v, uint32_t r) { (void)t, (void)v, (void)r; }   /* (as played) */
#endif

#if TUGBOAT_SYNTH
/* a number whose module is not there, or that is taken off (rack_set): silent, its sounds keep their values (module.c) */
static void none_note_on(track_t *t, voice_t *v) { (void)t, (void)v; }
static void none_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    (void)t, (void)v, (void)out, (void)n, (void)m;
}
static const preset_t NONE_PRESETS[] = {{.name = "NO MODULE", .env = {0, 64, 127, 40}}};
#define NONE_P {"-", F_INT, -128, 127, 0, 0, 0}
static const engine_t ENG_NONE = {
    .name = "MISSING", .page_title = {"NO MODULE", "NO MODULE"},
    .edit = {NONE_P, NONE_P, NONE_P, NONE_P, NONE_P, NONE_P, NONE_P, NONE_P}, .presets = NONE_PRESETS, .npresets = 1,
    .note_on = none_note_on, .render = none_render, .fil_page = -1, .color = 0x8410, .macro = {P_E0, P_E1, P_E2, P_E3},
};
#define ENGINES_CONST
#else
#define ENGINES_CONST const
#define mod_missing(e) 0
#endif
static const engine_t *ENGINES_CONST ENGINES[NENGINES] = {&ENG_ANALOG, &ENG_AT_1, &ENG_AT_2, &ENG_AT_3, &ENG_SAMPLE,
                                                    &ENG_AT_5, &ENG_AT_6, &ENG_AT_7, &ENG_GRAIN,
                                                    &ENG_FM6,    /* 9 (ENGI_FM6): always; SLICE after it (core.h) */
                                                    &ENG_AT_10, &ENG_AT_11, &ENG_HYBRID,
#if FELUCCA_SLICE
                                                    &ENG_SLICE,
#endif
#if TUGBOAT_SYNTH
                                                    &ENG_WAVE,   /* 13 (ENGI_WAVE) */
                                                    &ENG_AT_14, &ENG_AT_15, &ENG_AT_16,   /* 14, 15, 16 */
                                                    &ENG_AT_17, &ENG_AT_18,                /* 17, 18 */
                                                    &ENG_FMX, &ENG_WSEQ,                   /* 19, 20 */
                                                    &ENG_AT_21, &ENG_AT_22,                /* 21, 22 */
                                                    &ENG_AT_23,                            /* 23 */
#if FELUCCA_MODULES
                                                    [ENGI_MOD ... NENGINES - 1u] = &ENG_NONE,      /* 24 .. */
#else
                                                    ENG_NEW_LIST
#endif
#endif
};
#if TUGBOAT_SYNTH
static int mod_missing(uint32_t e) { return ENGINES[e % NENGINES] == &ENG_NONE; }
#endif
/* what voice.c asks about each (core.h eng_more_t) */
static const eng_more_t ENG_MORE[NENGINES] = {
    [0] = {MODF_TWO_CORES, 0x03u, analog_spread, 0},    /* s[]: the filter */
    [1] = {DIGITAL_MORE}, [2] = {PHASE_MORE}, [3] = {LOFI_MORE},
    [4] = {0, 0, sample_spread, 0},
    [5] = {FORMANT_MORE}, [6] = {TRIO_MORE}, [7] = {DRAWBAR_MORE},
    [ENGI_FM6] = {MODF_TWO_CORES, 0, fm6_spread, 0},
    [ENGI_PHYS] = {PHYS_MORE}, [ENGI_NOISE] = {NOISE_MORE},
    [ENGI_HYBRID] = {MODF_TWO_CORES, 0, hybrid_spread, 0},
#if FELUCCA_SLICE
    [ENGI_SLICE] = {0, 0, slice_spread, 0},
#endif
#if TUGBOAT_SYNTH
    [ENGI_WAVE] = {MODF_TWO_CORES, 0, wave_spread, 0},
    [ENGI_ACID] = {ACID_MORE}, [ENGI_STRINGS] = {STRINGS_MORE}, [ENGI_MACRO] = {MACRO_MORE}, [ENGI_VPS] = {VPS_MORE},
    [ENGI_TERRAIN] = {TERRAIN_MORE},
    [ENGI_FMX] = {MODF_TWO_CORES, 0, fmx_spread, 0},
    [ENGI_WSEQ] = {MODF_TWO_CORES, 0, wseq_spread, 0},
    [ENGI_JUNO] = {JUNO_MORE}, [ENGI_VECTOR] = {VECTOR_MORE}, [ENGI_DRUMS] = {DRUMS_MORE},
#if !FELUCCA_MODULES
    ENG_NEW_MORES
#endif
#endif
};
#if TUGBOAT_SYNTH
#include "mod_clock.h"
#if FELUCCA_MODULES
_Static_assert(ENGI_MOD == 24u && MOD_ENG_N >= ENG_NEW, "a place per module number");
#include "module.c"
#else
#include "fx_mods.c"
#endif
static uint32_t fxm_line(int32_t k)
{
    return !mod_fx[k] || fxm_ram[k] <= MOD_INS_RAM ? 0u : fxm_ram[k] <= MOD_CHO_RAM ? 1u : 2u;
}
static int fxm_rings(int32_t ty) { return ty >= FT_MOD1 && ty < FT_N && mod_fx[ty - FT_MOD1] && fxm_kind[ty - FT_MOD1] == MODK_SEND; }
#endif
#if TUGBOAT_SYNTH
/* 26.1: what is built in can be taken off the FM-1 as a module can (editor_rack.c): it is not listed and does not play, its
 * sounds say NO MODULE and keep their values. A bit per engine number, a bit per FT_*. Kept with the settings (project.c) */
#define RACK_MAGIC 0x314B4352u                        /* "RCK1" */
typedef struct { uint32_t magic, eng, fx, crc; } rack_cfg_t;
static rack_cfg_t rack_cfg;
#define RACK_NE (NENGINES < 24u ? NENGINES : 24u)            /* (the module numbers after them: always modules) */
#define RACK_ENG (((1u << RACK_NE) - 1u) & ~(FELUCCA_MODULES ? MOD_LEFT : ENG_GONE))   /* the engines in this program */
#define RACK_FX ((1u << FT_MOD1) - 2u)                       /* the effects in it */
#define rack_no_fx(ty) ((ty) < FT_MOD1 && (rack_cfg.fx & RACK_FX & 1u << (ty)))
static const engine_t *rack_own[RACK_NE];                    /* those off, to put back */
static int32_t desc_clamp(const param_desc_t *d, int32_t v);
static void rack_set(uint32_t eng, uint32_t fx)
{
    uint32_t e, i, k;
    fm1_irq_off();                                           /* (between two blocks: no core is in one) */
    for (e = 0; e < RACK_NE; e++) {
        int off = (eng & RACK_ENG) >> e & 1u;
        if (off == (rack_own[e] != 0))
            continue;
        if (off)
            rack_own[e] = ENGINES[e], ENGINES[e] = &ENG_NONE;
        else {
            for (i = 0; i < NPART; i++)                      /* (values kept while it was off, from another version maybe) */
                for (k = 0; k < 8u && trk[i].eng_req == e; k++)
                    trk[i].p[P_E0 + k] = (int16_t)desc_clamp(&rack_own[e]->edit[k], trk[i].p[P_E0 + k]);
            ENGINES[e] = rack_own[e], rack_own[e] = 0;
        }
        for (i = 0; i < NPART; i++)                          /* its voices end: their state is the other one's */
            for (k = 0; k < NVOICE && trk[i].engine == e; k++) {
                voice_t *v = &trk[i].v[k];
                v->active = v->gate = v->stage = 0;
                v->env = v->env_out = 0;
            }
    }
    rack_cfg.eng = eng & RACK_ENG, rack_cfg.fx = fx & RACK_FX;
    fm1_irq_on();
}
#endif
static const eng_more_t *eng_more(uint32_t e)
{
#if FELUCCA_MODULES
    if (mod_eng[e])
        return &mod_eng[e]->more;
#endif
    return &ENG_MORE[e];
}
#if TUGBOAT_SYNTH
_Static_assert(ENGI_WAVE == 13u && ENGI_ACID == 14u && ENGI_STRINGS == 15u && ENGI_MACRO == 16u && ENGI_VPS == 17u &&
               ENGI_TERRAIN == 18u && ENGI_FMX == 19u && ENGI_WSEQ == 20u && ENGI_JUNO == 21u && ENGI_VECTOR == 22u &&
               ENGI_DRUMS == 23u,
               "ENGINES[] order (Tugboat)");
/* (eng_wave.c) the table of the instrument: track 1's, else its layer's (one table in RAM: two WAVE sounds share
 * track 1's); while a sound fades out after a change (voice.c sound_fade_begin) its table stays */
static int32_t wt_wanted(void)
{
    uint32_t k;
    for (k = 0; k < NPART; k++) {
        const track_t *t = &trk[k];
        if (k == 2u ? t->p[P_PDMODE] != PD_LOOP : k == 1u && (t->p[P_LYMODE] != LY_LAYER && t->p[P_LYMODE] != LY_SPLIT && !layer_multi()))
            continue;
        if (t->xf_on && ENGINES[t->engine % NENGINES] == &ENG_WAVE)
            return wt_have;
        if (ENGINES[t->eng_req % NENGINES] == &ENG_WAVE)
            return wt_tab_eff[k] ? wt_tab_eff[k] - 1 : (int32_t)((uint32_t)t->p[P_E0] % WT_NALL);   /* (0.9: after the duck) */
    }
    return -1;
}
#endif
_Static_assert(ENGI_FM6 == 9u, "ENGINES[ENGI_FM6] is FM6");
_Static_assert(ENGI_GRAIN == 8u && ENGI_PHYS == 10u && ENGI_NOISE == 11u && ENGI_HYBRID == 12u && ENGI_SLICE == 13u, "ENGINES[] order");

/* every factory sound as loud as the others: a level trim per preset, 1/2 dB, measured on a phrase
 * that fits the sound (tools/level_presets.py writes preset_trim.h); a track keeps it in P_ED_FX */
#include "preset_trim.h"
#if TUGBOAT_SYNTH
#include "preset_trim_tugboat.h"
#endif
static int16_t preset_trim(uint32_t e, uint32_t pi)
{
#if FELUCCA_MODULES
    if (mod_place(e)) {
        const mod_engine_t *m = mod_eng[e];
        return m && m->trim && pi < m->eng->npresets ? m->trim[pi] : 0;
    }
#endif
#if TUGBOAT_SYNTH
    if (e >= PTC_FIRST)                              /* Tugboat's own engines: their table (preset_trim_tugboat.h) */
        return e - PTC_FIRST < PTC_ENGINES && pi < PTC_MAX ? PRESET_TRIM_CL[e - PTC_FIRST][pi] : 0;
#endif
    return e < PT_ENGINES && pi < PT_MAX ? PRESET_TRIM[e][pi] : 0;
}
#include "eng_list.c"           /* 26.1: the synths as the FM-1 and the editor list them */
