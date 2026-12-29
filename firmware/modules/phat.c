/* SPDX-License-Identifier: GPL-3.0-only */
/* PHAT: Basses with punch: 808, saws, reese, picked, FM, a drive and a clean sub */
#include "module_sdk.h"
#include "eng_phat.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_24;
_Static_assert(sizeof TRIM == NELEM(PHAT_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_phat = {&ENG_PHAT, {PHAT_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 24, sizeof(phat_t), 1, "PHAT", mod_desc_phat)
