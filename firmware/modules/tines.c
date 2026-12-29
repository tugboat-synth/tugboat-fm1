/* SPDX-License-Identifier: GPL-3.0-only */
/* TINES: Electric pianos with tines or reeds, from pure to barking */
#include "module_sdk.h"
#include "eng_tines.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_26;
_Static_assert(sizeof TRIM == NELEM(TINES_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_tines = {&ENG_TINES, {TINES_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 26, sizeof(tines_t), 1, "TINES", mod_desc_tines)
