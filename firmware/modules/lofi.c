/* SPDX-License-Identifier: GPL-3.0-only */
/* LOFI: the sound chips of old games and home computers */
/* eng_lofi.c unchanged, with its own number (3). */
#include "module_sdk.h"
#include "eng_lofi.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_3;
_Static_assert(sizeof TRIM == NELEM(LOFI_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_lofi = {&ENG_LOFI, {LOFI_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 3, 0, 1, "LOFI", mod_desc_lofi)
