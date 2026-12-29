/* SPDX-License-Identifier: GPL-3.0-only */
/* GRAND: A grand piano, an upright, a felt piano, a stage piano */
#include "module_sdk.h"
#include "eng_grand.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_25;
_Static_assert(sizeof TRIM == NELEM(GRAND_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_grand = {&ENG_GRAND, {GRAND_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 25, sizeof(grand_t), 1, "GRAND", mod_desc_grand)
