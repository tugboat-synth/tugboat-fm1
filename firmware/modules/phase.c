/* SPDX-License-Identifier: GPL-3.0-only */
/* PHASE: phase distortion in the manner of the Casio CZ */
/* eng_phase.c unchanged, with its own number (2). */
#include "module_sdk.h"
#include "eng_phase.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_2;
_Static_assert(sizeof TRIM == NELEM(PHASE_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_phase = {&ENG_PHASE, {PHASE_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 2, 0, 1, "PHASE", mod_desc_phase)
