/* SPDX-License-Identifier: GPL-3.0-only */
/* Engine and effect modules: what the base (module.c) and a module (../modules/module_sdk.h) agree on.
 * docs/modules.md explains it. After core.h. */
#ifndef FELUCCA_MODULE_H
#define FELUCCA_MODULE_H
#define MOD_ABI 0u               /* 0: experimental, any change of MOD_LAYOUT ends it; 1 will be the first frozen one */
#define MOD_MAGIC 0x444F4D54u    /* "TMOD" */
#define MOD_PAGE 256u            /* a module starts at a flash page */
#define MOD_HEAD 64u
enum { MODK_ENGINE = 1, MODK_INSERT = 2, MODK_SEND = 3, MODK_STEREO = 4 };
/* mod_hdr_t.state: only ever clears bits, so it changes without an erase */
#define MOD_ST_WRITING 0xFFFFFFFFu
#define MOD_ST_ON 0xFFFF0000u
#define MOD_ST_GONE 0u

typedef struct {                 /* the first 64 bytes of a module, little endian */
    uint32_t magic;
    uint16_t abi;
    uint8_t kind, id;            /* MODK_*; the engine's number (P_ITYPE's value for an insert): for good, docs/modules.md */
    uint32_t layout;             /* MOD_LAYOUT it was built with */
    uint32_t need;               /* sizeof(mod_host_t) it was built with */
    uint32_t size;               /* all of it: head, code, relocations; a multiple of 4 */
    uint32_t link;               /* the CPU address it is linked at: its place in flash, or in the modules' RAM */
    uint32_t desc;               /* the address of its mod_engine_t / mod_fx_t */
    uint32_t ram;                /* bytes of state: the part's arena (engine), an insert's state */
    uint32_t version;
    char name[12];               /* 0-terminated */
    uint16_t nrel, pad;          /* relocations: the last nrel uint16_t (rounded up to 4 bytes) of the module: where / 2 */
    uint32_t crc;                /* CRC-32 of [64, size) */
    uint32_t hcrc;               /* CRC-32 of the 56 bytes before */
    uint32_t state;              /* MOD_ST_*, in neither CRC */
} mod_hdr_t;
_Static_assert(sizeof(mod_hdr_t) == MOD_HEAD, "a module's head");

/* What a module gets: at one address in every base with modules (../modules/module_sdk.h MOD_HOST_ADDR). Append only */
typedef struct {
    uint32_t abi, size;
    const int16_t *sine;         /* SINE[1025] ... (tools/gen_tables.py): their values are part of the ABI */
    const int16_t *tanh_q15;
    const uint16_t *svf_g;
    const uint32_t *pitch_oct;
    const uint16_t *level_q12;
    const uint32_t *lfo_inc, *env_lin;
    const uint16_t *env_exp, *decay_k;
    void *(*arena)(const track_t *t);   /* the part's state (mod_hdr_t.ram bytes or more), cleared when the engine changes */
    uint32_t (*rng)(void);       /* a random number; not from a render on two cores */
    uint32_t (*beat)(uint32_t *inc);    /* where in the bar, 2^32 a bar; *inc a sample (TEMPO) */
    /* 26.1-beta14: what many synths are made of, once in the base instead of a copy in each (eng_common.c, fx_common.c, eng_lib.c,
     * eng_modal.c: the same names, and what they do) */
    uint32_t (*saw)(int32_t *y, uint32_t n, uint32_t ph, uint32_t inc);
    uint32_t (*pulse)(int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, uint32_t pw);
    void (*out)(int32_t *out, const int32_t *y, uint32_t n, const vmod_t *m);
    void (*ladder)(int32_t *y, uint32_t n, int32_t cut, int32_t res, int32_t *ls);
    void (*svf_set)(void *c, int32_t cut, int32_t k);
    void (*svf)(const void *c, void *z, const int32_t *x, int32_t *lp, int32_t *bp, uint32_t n);
    int32_t (*exp2)(int32_t x);
    uint32_t (*semi)(uint32_t inc, int32_t st);
    void (*add_make)(void *a, uint32_t key, int32_t (*amp)(uint32_t key, uint32_t h));
    void (*add_pair)(const void *a, uint32_t b, int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, int32_t g0, int32_t g1);
    void (*add_band)(const void *a, uint32_t b, int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, int32_t g0, int32_t g1);
    void (*add_band2)(const void *a, uint32_t b, int32_t *y, uint32_t n, uint32_t ph, uint32_t inc, const int32_t *g0, const int32_t *g1);
    void (*md_add)(void *s, uint32_t inc, int32_t dec, int32_t in, int32_t g);
    void (*md_run)(void *s, int32_t *y, uint32_t n, int32_t bend);
    void (*up2)(int32_t *z, const int32_t *x, int32_t *y, uint32_t n);      /* the drives: to twice the sample rate, and back */
    void (*dn2)(int32_t *z, const int32_t *x, int32_t *y, uint32_t n);
    void (*cut)(int32_t *z, int32_t *l, uint32_t n, int32_t k);
    void (*gain)(int32_t *g, int32_t to, int32_t *u, uint32_t n, int32_t lim);
} mod_host_t;

/* A module's own page, declared: the base draws it and handles knobs and keys (docs/modules.md). Checked, not drawn yet */
enum { MODW_KNOBS = 1, MODW_BARS, MODW_ADSR, MODW_FILTER, MODW_WAVE, MODW_MATRIX, MODW_METER, MODW_N };
enum { MODKEY_PLAY, MODKEY_PICK, MODKEY_SET, MODKEY_N };   /* the white keys: notes, pick a control, set the picked one */
typedef struct {
    const char *title;
    uint8_t widget, keys;        /* MODW_*, MODKEY_* */
    uint8_t first, n;            /* its values: P_E0 + first .. (an effect: A + first ..) */
    const int8_t *data;          /* MODW_WAVE: n shapes of 64 points; else 0 */
} mod_page_t;
typedef struct { const mod_page_t *page; uint32_t npages; } mod_ui_t;

/* What a module gives back */
typedef struct {
    const engine_t *eng;
    eng_more_t more;             /* core.h */
    const int8_t *trim;          /* a level trim per preset, 1/2 dB; 0: none */
    const mod_ui_t *ui;          /* 0: the standard pages */
} mod_engine_t;
typedef struct {
    const char *name;
    param_desc_t p[3];           /* A B C, 0..127 each */
    uint32_t tail;               /* blocks it may ring on after the input ends; INSERT: 1 when its sound comes 2 samples late (fx_up2) */
    /* st: mod_hdr_t.ram bytes, zeroed at the start (over 512: the chorus' or the delay's line, one such effect at a time; not zeroed
     * again when it rested). INSERT: l the middle, in place, r and in 0. SEND: in to l and r (0 before). STEREO: l and r in place.
     * All wet: the base mixes and fades */
    void (*run)(void *st, const int16_t *abc, const int32_t *in, int32_t *l, int32_t *r, uint32_t n);
    const mod_ui_t *ui;
} mod_fx_t;

/* The shapes and numbers compiled into both sides, folded into one word: a base whose structs differ refuses the module
 * instead of running it */
#define MOD_O(t, f) ((uint32_t)__builtin_offsetof(t, f))
#define MOD_L(h, v) (((h) ^ (uint32_t)(v)) * 16777619u)
#define MOD_LAY1 MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(2166136261u, MOD_ABI), FS), CTL), VOICE_FS), P_E0), P_ITYPE)
#define MOD_LAY2 MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(MOD_LAY1, sizeof(voice_t)), MOD_O(voice_t, env)), MOD_O(voice_t, env_out)), \
                 MOD_O(voice_t, pitch16)), MOD_O(voice_t, fine))
#define MOD_LAY3 MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(MOD_LAY2, MOD_O(voice_t, ph)), MOD_O(voice_t, s)), MOD_O(voice_t, note)), \
                 MOD_O(voice_t, vel)), MOD_O(voice_t, age))
#define MOD_LAY4 MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(MOD_LAY3, sizeof(vmod_t)), MOD_O(vmod_t, pitch16)), MOD_O(vmod_t, amp0)), \
                 MOD_O(vmod_t, cutoff)), MOD_O(vmod_t, envq15)), MOD_O(vmod_t, fine))
#define MOD_LAY5 MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(MOD_LAY4, sizeof(engine_t)), MOD_O(engine_t, presets)), \
                 MOD_O(engine_t, render)), MOD_O(engine_t, macro)), MOD_O(engine_t, amp)), MOD_O(engine_t, done))
#define MOD_LAY6 MOD_L(MOD_L(MOD_L(MOD_L(MOD_L(MOD_LAY5, sizeof(param_desc_t)), MOD_O(param_desc_t, names)), sizeof(preset_t)), \
                 MOD_O(preset_t, x)), MOD_O(track_t, p))
#define MOD_LAY7 MOD_L(MOD_L(MOD_L(MOD_LAY6, MOD_O(track_t, v)), MOD_O(track_t, fm_eff)), NVOICE)
#define MOD_LAYOUT MOD_L(MOD_L(MOD_L(MOD_L(MOD_LAY7, sizeof(mod_engine_t)), sizeof(mod_fx_t)), sizeof(mod_page_t)), F_SPLIT)
#endif
