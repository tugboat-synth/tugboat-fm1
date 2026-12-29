/* SPDX-License-Identifier: GPL-3.0-only */
/* PIPES: A church organ with its stops */
#include "module_sdk.h"
#include "eng_pipes.c"
#include "mod_trim.h"                         /* (tools/build_module.py) */
static const int8_t TRIM[] = TRIM_35;
_Static_assert(sizeof TRIM == NELEM(PIPES_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_pipes = {&ENG_PIPES, {PIPES_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 35, sizeof(pipes_t), 1, "PIPES", mod_desc_pipes)
