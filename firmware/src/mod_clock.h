/* SPDX-License-Identifier: GPL-3.0-only */
/* What the base tells an effect module about time, and which line a big one borrows (engines.c, both kinds of build) */
static uint32_t beat_ph;                /* where in the bar (4/4, 2^32 a bar): runs on with TEMPO, from 0 when a song starts */
static uint32_t beat_inc(void) { return (uint32_t)song.g[G_BPM] * 25972u >> 6; }   /* a sample */
static uint32_t mod_beat(uint32_t *inc) { *inc = beat_inc(); return beat_ph; }
#define MOD_INS_RAM 512u                /* an effect's own state: ins_t.line (fx.c) */
#define MOD_CHO_RAM 4096u               /* .. more: the chorus' line, */
#define MOD_DLY_RAM 65536u              /*    or the delay's (fx.c asserts both) */
static uint32_t fxm_line(int32_t k);    /* fx_class of effect module k: 0 its slot's own state, 1 the chorus', 2 the delay's */
static int fxm_rings(int32_t ty);       /* effect type ty (FT_*) gives its wet alone and rings on */
