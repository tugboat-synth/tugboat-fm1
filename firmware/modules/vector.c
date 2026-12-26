/* SPDX-License-Identifier: GPL-3.0-only */
/* VECTOR: four waves and a joystick between them, in the manner of the Prophet VS */
/* eng_vector.c unchanged, with its own number (22). */
#include "module_sdk.h"
#include "eng_vector.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_22;
_Static_assert(sizeof TRIM == NELEM(VECTOR_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_vector = {&ENG_VECTOR, {VECTOR_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 22, 0, 1, "VECTOR", mod_desc_vector)
