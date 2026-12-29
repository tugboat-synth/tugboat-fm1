/* SPDX-License-Identifier: GPL-3.0-only */
/* LINEAR: A short attack over a plain synth, the sound of 1987 */
#include "module_sdk.h"
#include "eng_linear.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_32;
_Static_assert(sizeof TRIM == NELEM(LINEAR_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_linear = {&ENG_LINEAR, {LINEAR_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 32, sizeof(linear_t), 1, "LINEAR", mod_desc_linear)
