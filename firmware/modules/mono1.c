/* SPDX-License-Identifier: GPL-3.0-only */
/* MONO1: One oscillator, four faders, a filter that whistles */
#include "module_sdk.h"
#include "eng_mono1.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_34;
_Static_assert(sizeof TRIM == NELEM(MONO1_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_mono1 = {&ENG_MONO1, {MONO1_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 34, sizeof(mono1_t), 1, "MONO1", mod_desc_mono1)
