/* SPDX-License-Identifier: GPL-3.0-only */
/* SUPER: Seven saws at once */
#include "module_sdk.h"
#include "eng_super.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_33;
_Static_assert(sizeof TRIM == NELEM(SUPER_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_super = {&ENG_SUPER, {SUPER_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 33, sizeof(super_t), 1, "SUPER", mod_desc_super)
