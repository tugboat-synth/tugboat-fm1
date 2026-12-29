/* SPDX-License-Identifier: GPL-3.0-only */
/* BLADE: The Japanese giant: two filters, a sine beside them, brass that swells */
#include "module_sdk.h"
#include "eng_blade.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_31;
_Static_assert(sizeof TRIM == NELEM(BLADE_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_blade = {&ENG_BLADE, {BLADE_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 31, sizeof(blade_t), 1, "BLADE", mod_desc_blade)
