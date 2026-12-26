/* SPDX-License-Identifier: GPL-3.0-only */
/* TRIO: three oscillators with sync and ring modulation, for fat basses and leads */
/* eng_trio.c unchanged, with its own number (6). */
#include "module_sdk.h"
#include "eng_trio.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_6;
_Static_assert(sizeof TRIM == NELEM(TRIO_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_trio = {&ENG_TRIO, {TRIO_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 6, 0, 1, "TRIO", mod_desc_trio)
