/* SPDX-License-Identifier: GPL-3.0-only */
/* OBIE: The big American poly: four saws, a two-pole filter that morphs */
#include "module_sdk.h"
#include "eng_obie.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_30;
_Static_assert(sizeof TRIM == NELEM(OBIE_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_obie = {&ENG_OBIE, {OBIE_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 30, sizeof(obie_t), 1, "OBIE", mod_desc_obie)
