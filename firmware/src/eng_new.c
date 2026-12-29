/* SPDX-License-Identifier: GPL-3.0-only */
/* The synths of the 26.1 library built in, for a build without modules (the host tests, the browser's simulator) */
#define eng_ram(t) eng_arena_of(t, (t)->engine)
#include "eng_phat.c"
#include "eng_grand.c"
#include "eng_tines.c"
#include "eng_clavi.c"
#include "eng_tapes.c"
#include "eng_five.c"
#include "eng_obie.c"
#include "eng_blade.c"
#include "eng_linear.c"
#include "eng_super.c"
#include "eng_mono1.c"
#include "eng_pipes.c"
#include "eng_mallet.c"
#define ENG_NEW_LIST &ENG_PHAT, &ENG_GRAND, &ENG_TINES, &ENG_CLAVI, &ENG_TAPES, &ENG_FIVE, &ENG_OBIE, &ENG_BLADE, &ENG_LINEAR, &ENG_SUPER, &ENG_MONO1, &ENG_PIPES, &ENG_MALLET
#define ENG_NEW_MORES [24] = {PHAT_MORE}, [25] = {GRAND_MORE}, [26] = {TINES_MORE}, [27] = {CLAVI_MORE}, [28] = {TAPES_MORE}, [29] = {FIVE_MORE}, [30] = {OBIE_MORE}, [31] = {BLADE_MORE}, [32] = {LINEAR_MORE}, [33] = {SUPER_MORE}, [34] = {MONO1_MORE}, [35] = {PIPES_MORE}, [36] = {MALLET_MORE},
