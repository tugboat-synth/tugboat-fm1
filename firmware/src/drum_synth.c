/* SPDX-License-Identifier: GPL-3.0-only */
/* The drum track's synthesised kits (drums.c kits DRUM_SAMPLED..): DS_KITS, and your own. A sound: drum_model.c */
#include "drum_model.c"
#include "felucca_drumkits.h"    /* DS_KITS[], DS_NKITS (tools/gen_drumkits.py) */
static void ds_on(dsv_t *s, const dsnd_t *snd, uint32_t crush, uint32_t note, uint32_t vel)
{
    int32_t semi;
    uint32_t lane = ds_lane(note, &semi);
    ds_hit(s, &snd[lane], crush, note, semi, vel);
}

/* ---- SLOOP 2.5: your own synthesised kits, SYN1..SYN4 (drums.c DRUM_SYN..), edited in the web editor's DRUM
 * SYNTH page (editor_dsyn.c). Each is a kit as DS_KITS has them: 16 dsnd_t and the crush, with a name. They live
 * in RAM (the drum voices play them from there, so an edit is heard at once) and in flash after the settings
 * (project.c settings_write: one A/B object, so a cut-off write keeps the last copy). Never stored: copies of
 * 808, 909, TRAP and TECHNO. Every value from outside (the editor, a backup, flash) goes through dsu_fix, so the
 * voices only ever see values the factory kits could hold. */
#define DSU_N 4u
#define DSU_MAGIC 0x31555344u                     /* "DSU1" */
typedef struct {
    char name[8];                                 /* ASCII, 0-padded (not terminated when 8 long) */
    uint8_t crush, src, rsv[2];                   /* the kit's crush; src: the factory kit it started from */
    dsnd_t s[DS_LANES];
} dsu_kit_t;
typedef struct {
    uint32_t magic;
    uint16_t ver, n;                              /* 1, DSU_N */
    dsu_kit_t k[DSU_N];
} dsu_bank_t;
_Static_assert(sizeof(dsnd_t) == 22u && sizeof(dsu_kit_t) == 364u && sizeof(dsu_bank_t) == 1464u, "drum synth bank layout");
static dsu_bank_t dsu;
static volatile uint8_t dsu_dirty;                /* RAM differs from flash (an edit not stored yet) */
static const uint8_t DSU_DEF[DSU_N] = {0, 1, 5, 12};   /* 808, 909, TRAP, TECHNO */

static void dsu_from_factory(uint32_t k, uint32_t src)
{
    dsu_kit_t *u = &dsu.k[k % DSU_N];
#if TUGBOAT_SYNTH && !BOARD_SMK37   /* (Tugboat 1.2 on the FM-1: no drum machine (the SMK-37 plays drums on its outer keys): the 32 kits are left out of the image, 11.6 KB of flash; the settings
                     * object keeps its shape: empty kits) */
    memset(u, 0, sizeof *u);
    u->src = (uint8_t)(src % DS_NKITS);
#else
    const dkit_t *f = &DS_KITS[src % DS_NKITS];
    uint32_t i;
    memset(u, 0, sizeof *u);
    for (i = 0; i < 8u && f->name[i]; i++)
        u->name[i] = f->name[i];
    u->crush = f->crush;
    u->src = (uint8_t)(src % DS_NKITS);
    memcpy(u->s, f->s, sizeof u->s);
#endif
}
static void dsu_defaults(void)
{
    uint32_t k;
    dsu.magic = DSU_MAGIC;
    dsu.ver = 1;
    dsu.n = DSU_N;
    for (k = 0; k < DSU_N; k++)
        dsu_from_factory(k, DSU_DEF[k]);
}
/* a sound into the ranges the voices expect (ds_on / ds_render index tables with them) */
static void dsu_fix_sound(dsnd_t *d)
{
    if (d->wave > DW_BELL) d->wave = DW_SINE;
    if ((d->src & 15u) > DN_CHIP || (d->src & ~(uint8_t)(15u | DN_CLAP))) d->src = DN_WHITE;
    if (d->pitch > 127u) d->pitch = 127;
    d->fine &= 15u;
    if (d->bend > 96u) d->bend = 96;
    d->btime &= 127u; d->decay &= 127u; d->ndec &= 127u;
    if (d->tlev > 127u) d->tlev = 127;
    if (d->t2lev > 127u) d->t2lev = 127;
    if (d->click > 127u) d->click = 127;
    if (d->nlev > 127u) d->nlev = 127;
    d->fcut &= 127u; d->hpf &= 127u; d->chip &= 127u;
    if (d->drive > 127u) d->drive = 127;
}
static void dsu_fix_kit(dsu_kit_t *u)
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        if (u->name[i] && (u->name[i] < 32 || u->name[i] > 126))
            u->name[i] = ' ';
    u->src %= DS_NKITS;
    u->rsv[0] = u->rsv[1] = 0;
    for (i = 0; i < DS_LANES; i++)
        dsu_fix_sound(&u->s[i]);
}
static int dsu_valid(const dsu_bank_t *b) { return b->magic == DSU_MAGIC && b->ver == 1u && b->n == DSU_N; }
static const dsu_kit_t *dsu_kit(uint32_t k)       /* (RAM never set up: the defaults, e.g. without flash) */
{
    if (!dsu_valid(&dsu))
        dsu_defaults();
    return &dsu.k[k % DSU_N];
}
/* the GM note each synthesised lane answers to with no pitch offset (DS_MAP): the editor's audition */
static const uint8_t DS_LANE_NOTE[DS_LANES] = {36, 38, 39, 42, 46, 43, 48, 49, 51, 70, 63, 37, 56, 75, 35, 40};
