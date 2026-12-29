/* SPDX-License-Identifier: GPL-3.0-only */
/* MALLET: Marimba, xylophone, vibraphone, glockenspiel, celesta, kalimba, music box and bells, struck and simulated */
#include "module_sdk.h"
#include "eng_mallet.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_36;
_Static_assert(sizeof TRIM == NELEM(MALLET_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_mallet = {&ENG_MALLET, {MALLET_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 36, sizeof(mallet_t), 1, "MALLET", mod_desc_mallet)
