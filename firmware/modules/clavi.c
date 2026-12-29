/* SPDX-License-Identifier: GPL-3.0-only */
/* CLAVI: a clavinet with its pickups, a harpsichord, guitars and a bass */
#include "module_sdk.h"
#define MD_NO_HAMMER 1
#include "eng_clavi.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_27;
_Static_assert(sizeof TRIM == NELEM(CLAVI_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_clavi = {&ENG_CLAVI, {CLAVI_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 27, sizeof(clavi_t), 1, "CLAVI", mod_desc_clavi)
