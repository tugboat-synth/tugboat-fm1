/* SPDX-License-Identifier: GPL-3.0-only */
/* VPS: vector phase shaping: formants and hard digital waves */
/* eng_vps.c unchanged, with its own number (17). */
#include "module_sdk.h"
#include "eng_vps.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_17;
_Static_assert(sizeof TRIM == NELEM(VPS_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_vps = {&ENG_VPS, {VPS_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 17, 0, 1, "VPS", mod_desc_vps)
