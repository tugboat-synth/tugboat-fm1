/* SPDX-License-Identifier: GPL-3.0-only */
/* FIVE: The five-voice poly of 1978: sync, poly mod, a ladder filter */
#include "module_sdk.h"
#include "eng_five.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_29;
_Static_assert(sizeof TRIM == NELEM(FIVE_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_five = {&ENG_FIVE, {FIVE_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 29, sizeof(five_t), 1, "FIVE", mod_desc_five)
