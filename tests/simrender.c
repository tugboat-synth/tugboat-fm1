/* SPDX-License-Identifier: GPL-3.0-only */
/* The synth's audio path (engines, voices, FX, the mix) on its own, freestanding, as hostsim.c sets
 * it up: compiled for the host and for pi32v2 by each compiler, so that the pi32v2 builds can run in
 * a simulator and their output be compared with the host's (tests/simrender.py).
 *   sr_setup(e, pi)   defaults, engine e's factory preset pi on part 1
 *   sr_note(n, v)     input_on (v > 0) or input_off on part 1
 *   sr_run(nb)        nb blocks of CTL frames; returns the FNV-1a hash of all output so far */
#include <stdint.h>
#include <stddef.h>
#ifdef SIMRENDER_HOST
#include <string.h>
#define __attribute__(x)                /* (as hostsim.c: the firmware's ELF sections) */
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#endif
#include "felucca_tables.h"
#include "../firmware/src/libc.c"
#ifdef SIMRENDER_HOST
#undef memset
#undef memcpy
#undef memcmp
#endif
static struct { volatile uint32_t notes, buttons; } fm1_in;
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
#if defined(__clang__) && __clang_major__ >= 9 && !defined(SIMRENDER_HOST)   /* as felucca.c */
#define COLD_BEGIN _Pragma("clang attribute push (__attribute__((minsize)), apply_to = function)")
#define COLD_END _Pragma("clang attribute pop")
#else
#define COLD_BEGIN
#define COLD_END
#endif
#include "../firmware/src/core.h"
#include "../firmware/src/cpu1.h"

/* the second core as tests/cpu1_host.c runs it by default (CORES=1): the job runs at cpu1_wait */
static cpu1_job_t c1_fn;
static uint32_t c1_arg, c1_pending, c1_live = 1;
static int cpu1_on(void) { return (int)c1_live; }
static uint32_t cpu1_ticks(void) { return 0; }
static void cpu1_drop(void) { c1_live = 0; }
static uint32_t c1_q[2];                       /* (as tests/cpu1_host.c: core 1 the even pieces, core 0 the odd) */
static void cpu1_deal(void) { c1_q[0] = 1, c1_q[1] = 0; }
static uint32_t cpu1_next(uint32_t core) { uint32_t k = c1_q[core & 1u]; c1_q[core & 1u] = k + 2u; return k; }
static int cpu1_run(cpu1_job_t fn, uint32_t arg)
{
    if (!c1_live)
        return 0;
    c1_fn = fn;
    c1_arg = arg;
    c1_pending = 1;
    return 1;
}
static int cpu1_wait(void)
{
    if (c1_pending) {
        c1_pending = 0;
        c1_fn(c1_arg);
    }
    return 0;
}

#include "../firmware/src/engines.c"
#include "../firmware/src/drums.c"
COLD_BEGIN
#include "../firmware/src/params.c"
COLD_END
#include "../firmware/src/voice.c"
#include "../firmware/src/slicer.c"
#include "../firmware/src/fx.c"
COLD_BEGIN
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#include "../firmware/src/usb.c"
#include "../firmware/src/midi_uart.c"
#if FELUCCA_ARRANGER
#include "../firmware/src/arranger.c"
#endif
#include "../firmware/src/seq.c"
#if defined(__PI32V2__) && TUGBOAT_SYNTH
lp_ev_t lp_ev[LP_MAX];                  /* (project.c's on the FM-1) */
#endif
COLD_END

static uint32_t sr_hash = 2166136261u;
static int32_t sr_out[2 * CTL];

void sr_setup(uint32_t e, uint32_t pi)          /* hostsim.c host_tracks_init + host_preset */
{
    static const uint8_t FX_DEF[4] = {0, 24, 28, 36};
    track_t *t = &trk[0];
    const preset_t *p;
    uint32_t i, k;
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    song.g[G_BPM] = 120;
    for (k = 0; k < NTRK; k++) {
        for (i = 0; i < P_E0; i++)
            trk[k].p[i] = TP[i].def;
        steps_clear(&trk[k]);
    }
    song.master_q12 = 4096;
    pi %= ENGINES[e]->npresets;
    p = &ENGINES[e]->presets[pi];
    t->eng_req = (uint8_t)e;
    t->preset = (uint8_t)pi;
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = p->e[i];
    t->p[P_ATK] = p->env[0];
    t->p[P_DEC] = p->env[1];
    t->p[P_SUS] = p->env[2];
    t->p[P_REL] = p->env[3];
    t->p[P_ED_FLT] = p->fenv;
    t->p[P_ED_FX] = preset_trim(e, pi);
    t->p[P_VOICE] = p->mono ? V_LEGATO : V_POLY;
    for (i = 0; i < 4u; i++) {
        t->p[P_DIST + i] = (int16_t)(p->fx[i] ? p->fx[i] - 1 : FX_DEF[i]);
        t->p[P_AMODE + i] = (int16_t)(p->arp[i] ? p->arp[i] - 1 : TP[P_AMODE + i].def);
    }
    preset_extras(t->p, p);
#if TUGBOAT_SYNTH
    mseq_init(t);
#endif
    fm6_track_loaded(t);
    t->engine = (uint8_t)e;
}

void sr_note(uint32_t note, uint32_t vel)
{
    if (vel)
        input_on(&trk[0], note, vel);
    else
        input_off(&trk[0], note);
}

uint32_t sr_run(uint32_t nb)
{
    uint32_t i, k;
    while (nb--) {
#if TUGBOAT_SYNTH
        wt_service();
#endif
        mix_block(sr_out, CTL);
        for (i = 0; i < 2u * CTL; i++)
            for (k = 0; k < 4u; k++) {
                sr_hash ^= ((uint32_t)sr_out[i] >> (8u * k)) & 0xFFu;
                sr_hash *= 16777619u;
            }
    }
    return sr_hash;
}

uint32_t sr_engines(void) { return NENGINES; }
uint32_t sr_presets(uint32_t e) { return ENGINES[e]->npresets; }

#ifdef SIMRENDER_HOST
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv)         /* simrender E PI BLOCKS: the phrase tests/simrender.py plays */
{
    uint32_t e, pi, nb;
    if (argc < 4) {                     /* no arguments: the number of engines */
        printf("%u\n", (unsigned)sr_engines());
        return 0;
    }
    e = (uint32_t)atoi(argv[1]), pi = (uint32_t)atoi(argv[2]), nb = (uint32_t)atoi(argv[3]);
    sr_setup(e, pi);
    sr_note(60, 100);
    sr_run(nb / 2u);
    sr_note(64, 90);
    sr_run(nb / 4u);
    sr_note(60, 0);
    printf("%08x\n", sr_run(nb - nb / 2u - nb / 4u));
    return 0;
}
#endif
