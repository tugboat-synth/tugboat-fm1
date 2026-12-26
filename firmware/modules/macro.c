/* SPDX-License-Identifier: GPL-3.0-only */
/* MACRO: chords, a swarm, harmonics or speech, one MODEL at a time */
/* eng_macro.c unchanged, with its own number (16). The swarm's clock lies in the part's arena: it starts again when the
 * part's engine changes (built in, it runs on). */
#include "module_sdk.h"
#define MAC_T(t) (*(uint32_t *)MODH->arena(t))
#include "eng_macro.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_16;
_Static_assert(sizeof TRIM == NELEM(MACRO_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_macro = {&ENG_MACRO, {MACRO_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 16, sizeof(uint32_t), 1, "MACRO", mod_desc_macro)
