/* SPDX-License-Identifier: GPL-3.0-only */
/* DRUMS: a drum machine for pads: twelve kits, 808 to jazz */
/* eng_drums.c unchanged, with its own number (23). The voices lie in the part's arena, as built in. */
#include "module_sdk.h"
#define DR_MEM(t) (MODH->arena(t))
#include "eng_drums.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_23;
_Static_assert(sizeof TRIM == NELEM(DRUMS_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_drums = {&ENG_DRUMS, {DRUMS_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 23, DR_ARENA, 1, "DRUMS", mod_desc_drums)
