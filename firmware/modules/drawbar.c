/* SPDX-License-Identifier: GPL-3.0-only */
/* WHEEL: a tonewheel organ with nine drawbars, percussion, key click and a rotary speaker */
/* eng_drawbar.c unchanged, with its own number (7). Its rotors and wheels lie in the part's arena: they start again when
 * the part's engine changes (built in, they run on). */
#include "module_sdk.h"
#define DRW_T(t) ((drw_trk_t *)MODH->arena(t))           /* the part's, then the voices' */
#define DRW_V(t) ((drw_vc_t *)(DRW_T(t) + 1))
#include "eng_drawbar.c"
#include "mod_trim.h"
static const int8_t TRIM[] = TRIM_7;
_Static_assert(sizeof TRIM == NELEM(DRAWBAR_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_drawbar = {&ENG_DRAWBAR, {DRAWBAR_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 7, sizeof(drw_trk_t) + NVOICE * sizeof(drw_vc_t), 1, "WHEEL", mod_desc_drawbar)
