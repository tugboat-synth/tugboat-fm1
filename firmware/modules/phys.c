/* SPDX-License-Identifier: GPL-3.0-only */
/* PHYS: plucked strings, bells, bars and drums, modelled */
/* eng_phys.c unchanged, with its own number (10). The voices lie in the part's arena, as built in; which of the two layouts
 * they are in, behind them. */
#include "module_sdk.h"
#define PHYS_MEM(t) (MODH->arena(t))
#define PHYS_LAY(t) ((uint8_t *)MODH->arena(t) + PHYS_ARENA)
#include "eng_phys.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_10;
_Static_assert(sizeof TRIM == NELEM(PHYS_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_phys = {&ENG_PHYS, {PHYS_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 10, PHYS_ARENA + 4u, 1, "PHYS", mod_desc_phys)
