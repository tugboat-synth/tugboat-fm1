/* SPDX-License-Identifier: GPL-3.0-only */
/* JUNO: one oscillator, sub and noise, in the manner of the Juno. Its chorus stays in the base */
/* eng_juno.c unchanged, with its own number (21). */
#include "module_sdk.h"
#include "eng_juno.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_21;
_Static_assert(sizeof TRIM == NELEM(JUNO_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_juno = {&ENG_JUNO, {JUNO_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 21, 0, 1, "JUNO", mod_desc_juno)
