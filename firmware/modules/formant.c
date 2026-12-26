/* SPDX-License-Identifier: GPL-3.0-only */
/* VOICE: a singing voice from five vowels, with breath, buzz and a talking glide */
/* eng_formant.c unchanged, with its own number (5). Its noise lies in the part's arena: built in, two parts share one. */
#include "module_sdk.h"
#define FMT_NZ(t) (*fmt_noise(t))
static int32_t *fmt_noise(const track_t *t);
#include "eng_formant.c"
static int32_t *fmt_noise(const track_t *t)     /* the xorshift is never 0 once it has a seed */
{
    int32_t *z = MODH->arena(t);
    if (!*z)
        *z = FMT_SEED;
    return z;
}
#include "mod_trim.h"
static const int8_t TRIM[] = TRIM_5;
_Static_assert(sizeof TRIM == NELEM(FORMANT_PRESETS), "a trim per preset");
const mod_engine_t mod_desc_formant = {&ENG_FORMANT, {FORMANT_MORE}, TRIM, 0};
MODULE(MODK_ENGINE, 5, 4, 1, "VOICE", mod_desc_formant)
