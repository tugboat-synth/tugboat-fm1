/* SPDX-License-Identifier: GPL-3.0-only */
/* For a module's source: the base's types, its tables through mod_host, the DSP blocks of dsp.c, and the head.
 * One .c file is one module (tools/build_module.py). No writable static data: the state is voice_t.ph / .s, the arena
 * (MODH->arena, engines) or st (effects). Of track_t a module may read p[], fm_eff (fm_model) and
 * where v[] lies; the rest is the base's. docs/modules.md */
#ifndef MODULE_SDK_H
#define MODULE_SDK_H
#include <stdint.h>
#include <stddef.h>
#define pitch_inc sdk_unused_pitch_inc          /* (the generated one brings its table along) */
#include "felucca_tables.h"
#undef pitch_inc
#include "core.h"
#undef MOD_LEFT                                  /* (here the engine is built) */
#define MOD_LEFT 0u
#include "module.h"
#ifdef MOD_NATIVE                               /* the host tests: linked with the base */
extern const mod_host_t mod_host;
#define MODH (&mod_host)
#else
#define MOD_HOST_ADDR 0x02000200u               /* the base puts it there: app.ld .modhost, checked by tools/build.py */
#define MODH ((const mod_host_t *)MOD_HOST_ADDR)
#endif
#define SINE (MODH->sine)
#define TANH_Q15 (MODH->tanh_q15)
#define SVF_G (MODH->svf_g)
#define LEVEL_Q12 (MODH->level_q12)
#define LFO_INC (MODH->lfo_inc)
#define ENV_LIN (MODH->env_lin)
#define ENV_EXP (MODH->env_exp)
#define DECAY_K (MODH->decay_k)
static inline uint32_t pitch_inc(uint32_t p)    /* as felucca_tables.h */
{
    uint32_t k;
    if (p > 2047u)
        p = 2047u;
    k = (2047u - p) / 192u;
    return MODH->pitch_oct[p + 192u * k - (2048u - 192u)] >> k;
}
#define MOD_SHARED 1                             /* the base's own of what many are made of */
#include "dsp.c"
#include "eng_common.c"
#include "fx_common.c"
#define rng() (MODH->rng())
#define mod_beat(inc) (MODH->beat(inc))          /* where in the bar, 2^32 a bar; *inc a sample */
#define eng_ram(t) (MODH->arena(t))              /* an engine's state of the part (mod_hdr_t.ram bytes) */

#ifdef MOD_NATIVE
#define MODULE(kind_, id_, ram_, version_, name_, desc_) \
    extern const uint32_t mod_native_id; \
    const uint32_t mod_native_id = (id_);
#else
extern const char _mod_start[], _mod_end[];
#define MODULE(kind_, id_, ram_, version_, name_, desc_) \
    __attribute__((section(".modhdr"), used)) const mod_hdr_t mod_hdr = { \
        MOD_MAGIC, MOD_ABI, kind_, id_, MOD_LAYOUT, sizeof(mod_host_t), 0 /* size */, (uint32_t)_mod_start, (uint32_t)&(desc_), \
        ram_, version_, name_, 0, 0, 0, 0, MOD_ST_WRITING};
#endif
#endif
