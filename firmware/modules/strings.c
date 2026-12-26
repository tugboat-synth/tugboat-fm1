/* SPDX-License-Identifier: GPL-3.0-only */
/* STRINGS: a string machine of the 1970s with its ensemble */
/* eng_strings.c unchanged, with its own number (15). Its ensemble's two LFOs lie in the part's arena: they start again when
 * the part's engine changes (built in, they run on). */
#include "module_sdk.h"
#define STR_LFO(t) ((uint32_t *)MODH->arena(t))
#include "eng_strings.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_15;
_Static_assert(sizeof TRIM == NELEM(STRINGS_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_strings = {&ENG_STRINGS, {STRINGS_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 15, 2 * sizeof(uint32_t), 1, "STRINGS", mod_desc_strings)
