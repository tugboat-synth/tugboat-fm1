/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: the synths as EDIT > ENGINE lists them, by kind, as the editor does (web/editor.html RK_ENG). The engine numbers
 * stay as they are (projects, user presets, favourites and the editor store them); names and icons: icons.c ENG_FACE */
#ifndef UI_SMALL
#define UI_SMALL                /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
#define PRESET_NONE 0xFEu       /* track_t.preset: a sound that is no factory preset (0xFF is taken: project.c) */
#if TUGBOAT_SYNTH
static const uint8_t ENG_ORDER[] = {
    0, ENGI_HYBRID, ENGI_JUNO, 6, ENGI_ACID, ENGI_STRINGS,              /* analog */
    ENGI_FM6, ENGI_FMX, 1, 2,                                           /* FM */
    ENGI_WAVE, ENGI_WSEQ, ENGI_VECTOR, ENGI_VPS, ENGI_TERRAIN, ENGI_MACRO,   /* waves */
    7, ENGI_PHYS, 5, 4, ENGI_GRAIN, ENGI_NOISE, 3,                      /* organ, strings, voice, samples .. */
#if FELUCCA_MODULES
    ENGI_MOD, ENGI_MOD + 1u, ENGI_MOD + 2u, ENGI_MOD + 3u,
#endif
};
_Static_assert(NELEM(ENG_ORDER) == NENGINES, "every engine once");
#endif
/* engine e is in the list (cur: the one playing, there even when its module is not) */
UI_SMALL static int eng_listed(uint32_t e, uint32_t cur) { (void)cur; return !mod_missing(e) || e == cur; }
UI_SMALL static const char *eng_label(uint32_t e) { return ENGINES[e % NENGINES]->name; }
/* the name of engine e's preset k */
UI_SMALL static const char *preset_name(uint32_t e, uint32_t k)
{
    const engine_t *en = ENGINES[e % NENGINES];
    return k == PRESET_NONE ? "NEW SOUND" : en->npresets ? en->presets[k % en->npresets].name : en->name;
}
