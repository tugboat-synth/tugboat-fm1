/* SPDX-License-Identifier: GPL-3.0-only */
/* NOISE: noise and metal: wind, rain, hits and effects */
/* eng_noise.c unchanged, with its own number (11). */
#include "module_sdk.h"
#include "eng_noise.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_11;
_Static_assert(sizeof TRIM == NELEM(NOISE_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_noise = {&ENG_NOISE, {NOISE_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 11, 0, 1, "NOISE", mod_desc_noise)
