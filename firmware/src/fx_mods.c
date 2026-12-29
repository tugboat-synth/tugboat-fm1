/* SPDX-License-Identifier: GPL-3.0-only */
/* The effect modules built in, for a build without modules (the host tests, the browser's simulator): the same sources, and
 * what the base asks about them. With modules module.c has its own. Included by engines.c */
#include "module.h"
#include "fx_mods.h"
#include "fx_common.c"
#define MODULE_SDK_H                    /* (module_sdk.h: all of it is here already) */
#define MODULE(kind_, id_, ram_, version_, name_, desc_) enum { desc_##_kind = (kind_), desc_##_ram = (ram_), desc_##_id = (id_) };
#include "../modules/fx_ring.c"
#include "../modules/fx_vowel.c"
#include "../modules/fx_tubes.c"
#include "../modules/fx_rat.c"
#include "../modules/fx_muff.c"
#include "../modules/fx_octfz.c"
#include "../modules/fx_amp.c"
#include "../modules/fx_reel.c"
#include "../modules/fx_opto.c"
#include "../modules/fx_ott.c"
#include "../modules/fx_pump.c"
#include "../modules/fx_gate.c"
#include "../modules/fx_wah.c"
#include "../modules/fx_laddr.c"
#include "../modules/fx_comb.c"
#include "../modules/fx_pultc.c"
#include "../modules/fx_air.c"
#include "../modules/fx_trem.c"
#include "../modules/fx_pan.c"
#include "../modules/fx_rotor.c"
#include "../modules/fx_ensem.c"
#include "../modules/fx_dimen.c"
#include "../modules/fx_vibe.c"
#include "../modules/fx_shift.c"
#include "../modules/fx_octav.c"
#include "../modules/fx_harmo.c"
#include "../modules/fx_echo.c"
#include "../modules/fx_bbd.c"
#include "../modules/fx_revrs.c"
#include "../modules/fx_sprng.c"
#include "../modules/fx_gated.c"
#include "../modules/fx_cloud.c"
#include "../modules/fx_stutr.c"
#include "../modules/fx_lofi.c"
#include "../modules/fx_wide.c"
#include "../modules/fx_valve.c"
#include "../modules/fx_chain.c"
#undef MODULE
#define X(id, sym, name) [(id) - MOD_FX_FIRST] = &mod_desc_##sym,
static const mod_fx_t *const mod_fx[MOD_FX_N] = {FX_MODS(X)};
#undef X
#define X(id, sym, name) [(id) - MOD_FX_FIRST] = mod_desc_##sym##_kind,
static const uint8_t fxm_kind[MOD_FX_N] = {FX_MODS(X)};
#undef X
#define X(id, sym, name) [(id) - MOD_FX_FIRST] = mod_desc_##sym##_ram,
static const uint32_t fxm_ram[MOD_FX_N] = {FX_MODS(X)};
#undef X
#define X(id, sym, name) _Static_assert(mod_desc_##sym##_id == (id), "fx_mods.h: the number of " name);
FX_MODS(X)
#undef X
static const mod_fx_t *mod_insert(int32_t ty)
{
    return ty >= (int32_t)MOD_FX_FIRST && ty < (int32_t)(MOD_FX_FIRST + MOD_FX_N) ? mod_fx[ty - (int32_t)MOD_FX_FIRST] : 0;
}
