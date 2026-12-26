/* SPDX-License-Identifier: GPL-3.0-only */
/* TERRAIN: wave terrain: a path over a landscape, always moving */
/* eng_terrain.c unchanged, with its own number (18). */
#include "module_sdk.h"
#include "eng_terrain.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_18;
_Static_assert(sizeof TRIM == NELEM(TERRAIN_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_terrain = {&ENG_TERRAIN, {TERRAIN_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 18, 0, 1, "TERRAIN", mod_desc_terrain)
