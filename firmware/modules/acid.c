/* SPDX-License-Identifier: GPL-3.0-only */
/* ACID: a bass line machine in the manner of the TB-303 */
/* eng_acid.c unchanged, with its own number (14). */
#include "module_sdk.h"
#include "eng_acid.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_14;
_Static_assert(sizeof TRIM == NELEM(ACID_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_acid = {&ENG_ACID, {ACID_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 14, 0, 1, "ACID", mod_desc_acid)
