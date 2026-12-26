/* SPDX-License-Identifier: GPL-3.0-only */
/* DIGITAL: four-operator FM: electric pianos, bells and basses */
/* eng_digital.c unchanged, with its own number (1). */
#include "module_sdk.h"
#include "eng_digital.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_1;
_Static_assert(sizeof TRIM == NELEM(DIGITAL_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_digital = {&ENG_DIGITAL, {DIGITAL_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 1, 0, 1, "DIGITAL", mod_desc_digital)
