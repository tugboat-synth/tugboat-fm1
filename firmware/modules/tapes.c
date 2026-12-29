/* SPDX-License-Identifier: GPL-3.0-only */
/* TAPES: The tape keyboard: strings, flute, choir, cello, brass */
#include "module_sdk.h"
#include "eng_tapes.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_28;
_Static_assert(sizeof TRIM == NELEM(TAPES_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_tapes = {&ENG_TAPES, {TAPES_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 28, sizeof(tapes_t), 1, "TAPES", mod_desc_tapes)
