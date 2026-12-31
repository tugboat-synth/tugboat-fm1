/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* DRUMS: a drum machine as a synth (26.1), for pads: a note is a drum, by the General MIDI map (36 kick, 38 snare, 42 hat
 * ..; every other note: a near one, tuned). The sounds are the synthesised kits (drum_model.c), twelve of them
 * (tools/gen_drumkits.py RACK). A hit plays to its end: letting go does nothing; a closed or pedal hat ends the open one.
 * EDIT 1  KIT  TUNE  DECAY  TONE      EDIT 2  KICK  SNARE  HATS  PERC: the levels, 100: as the kit has it
 * Notes 27..34 are effects, the same in every kit: zap, sub drop, laser, fall, noise hit, blip, siren, gong.
 * AFTERTOUCH ROLL (seq.c pz_block): a pad held and pressed in rolls, as hard as it is pressed.
 * The pitch wheel and the LFOs' PITCH move the tones, their CUT the brightness.
 * State: a dr_voice_t per voice in the part's arena: the voice_t's own fields are not used. */
#include "drum_model.c"
#include "felucca_drumkits_rack.h"               /* DR_KITS[], DR_NKITS, DR_KIT_NAMES */
typedef struct {
    dsv_t s;
    dsnd_t d;                    /* the sound as TUNE, DECAY and TONE leave it: s.d */
    int32_t cut;                 /* its filter without the modulation */
    int32_t lp;                  /* TONE's low-pass */
    int32_t last, tail;          /* the last sample; what a hit over a sounding one leaves, fading (no click) */
    uint8_t lane, live;
} dr_voice_t;
#define DR_ARENA (NVOICE * sizeof(dr_voice_t))
#ifndef DR_MEM                   /* (../modules/drums.c: the module's) */
_Static_assert(DR_ARENA <= 8600u, "in the part's arena");
#define DR_MEM(t) eng_arena_of(t, ENGI_DRUMS)
#endif
static dr_voice_t *dr_of(const track_t *t, const voice_t *v)
{
    dr_voice_t *m = (dr_voice_t *)DR_MEM(t);
    return m ? &m[(uint32_t)(v - t->v) % NVOICE] : 0;
}
static const char *const DR_NAMES[DR_NKITS] = {DR_KIT_NAMES};
/* a lane's level: P_E4 + .. (KICK SNARE HATS PERC) */
static const uint8_t DR_GROUP[DS_LANES + 1u] = {0, 1, 1, 2, 2, 3, 3, 2, 2, 3, 3, 1, 3, 3, 0, 1, 3};   /* (the last: the effects) */

static void drm_note_on(track_t *t, voice_t *v)
{
    dr_voice_t *q = dr_of(t, v), *m = (dr_voice_t *)DR_MEM(t);
    const int16_t *p = t->p;
    const dkit_t *k = &DR_KITS[clamp(p[P_E0], 0, (int32_t)DR_NKITS - 1)];
    int32_t semi, left;
    uint32_t lane = ds_lane(v->note, &semi), i, fx = (uint32_t)v->note - DR_FX0;
    if (!q)
        return;
    if (fx < DR_NFX)
        lane = DS_LANES, semi = 0;
    if (lane == 3u)                                     /* a closed hat: the open one ends */
        for (i = 0; i < NVOICE; i++)
            if (m[i].live && m[i].lane == 4u)
                m[i].s.kn = m[i].s.ka = ds_k32(8), m[i].s.hold = m[i].s.nhold = 0;
    left = q->live && (v->env || v->env_out) ? q->last : 0;   /* (a voice taken away has faded: nothing left) */
    for (i = 0; i < sizeof q->d; i++)                   /* (no memcpy: a module has none) */
        ((uint8_t *)&q->d)[i] = ((const uint8_t *)(fx < DR_NFX ? &DR_FX[fx] : &k->s[lane]))[i];
    q->d.decay = (uint8_t)clamp(q->d.decay + p[P_E2] / 2, 0, 127);
    q->d.ndec = (uint8_t)clamp(q->d.ndec + p[P_E2] / 2, 0, 127);
    if (p[P_E3] > 0) {                                  /* TONE up: more of the noise and of the attack */
        q->d.nlev = (uint8_t)(q->d.nlev ? clamp(q->d.nlev + p[P_E3], 0, 127) : 0);
        q->d.click = (uint8_t)(q->d.click ? clamp(q->d.click + p[P_E3], 0, 127) : 0);
        q->d.tlev = (uint8_t)(q->d.nlev ? q->d.tlev - q->d.tlev * p[P_E3] / 160 : q->d.tlev);
    }
    ds_hit(&q->s, &q->d, k->crush, v->note, semi + p[P_E1], v->vel);
    q->s.lg = q->s.lg * clamp(p[P_E4 + DR_GROUP[lane]], 0, 127) / 100;
    if (p[P_E3] < 0 || q->s.fmode != DF_HP)
        q->s.cut += p[P_E3] * 96;                       /* TONE: the sound's own filter .. */
    q->cut = q->s.cut;
    q->lp = 0;
    q->tail = left;
    q->last = 0;
    q->lane = (uint8_t)lane;
    q->live = 1;
}

static void drm_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    dr_voice_t *q = dr_of(t, v);
    int32_t b[CTL], c, a, lp, tail, y = 0, base;
    uint32_t i;
    if (!q || !q->live)
        return;
    base = q->s.base16;
    q->s.base16 += m->pitch16 - (int32_t)v->note * 16;  /* the wheel, the LFOs, the part's tuning */
    q->s.cut = q->cut + m->cutoff;
    if (n > CTL)
        n = CTL;
    q->live = (uint8_t)ds_render(&q->s, b, n);
    q->s.base16 = base;
    c = clamp((127 << 8) + (t->p[P_E3] < 0 ? t->p[P_E3] * 256 : 0) + (m->cutoff < 0 ? m->cutoff : 0), 24 << 8, 127 << 8);
    a = c >= 126 << 8 ? 32768 : ds_onepole((uint32_t)c >> 8);   /* .. and below the middle a low-pass over everything */
    lp = q->lp;
    tail = q->tail;
    if (tail / 24)
        for (i = 0; i < n; i++) {
            lp += mulq15(b[i] - lp, a);
            y = lp + tail;
            tail -= tail / 24;                          /* (0.5 ms) */
            out[i] += mulq15(mulq15(y, amp_at(m, i)), VOICE_FS);
        }
    else {                                              /* (nearly always: it no longer falls) */
        int32_t d = m->amp1 - m->amp0, e = d < 0 ? CTL - 1 : 0;   /* (amp_at, step by step) */
        EACH4(i, n, {
            lp += mulq15(b[i] - lp, a);
            y = lp + tail;
            out[i] += mulq15(mulq15(y, m->amp0 + (e >> CTL_LOG2)), VOICE_FS);
            e += d;
        })
    }
    q->lp = lp;
    q->tail = tail / 24 ? tail : 0;
    q->last = y;
}
static int drm_done(track_t *t, voice_t *v)
{
    const dr_voice_t *q = dr_of(t, v);
    return !q || !q->live;
}

static const preset_t DRUMS_PRESETS[] = {
    /* {KIT, TUNE, DECAY, TONE, KICK, SNARE, HATS, PERC}, (no ADSR), POLY */
#define DRP(n, k, tu, de, to, rev) {n, {k, tu, de, to, 100, 100, 100, 100}, {0, 64, 127, 40}, 0, 0, FX(0, 0, 0, rev), XP(P_ATDST + 1, MD_ROLL)}
    DRP("KIT 808", 0, 0, 0, 0, 10),     DRP("KIT 909", 1, 0, 0, 0, 14),      DRP("KIT 606", 2, 0, 0, 0, 14),
    DRP("KIT 80S", 3, 0, 0, 0, 28),    DRP("RHYTHM BOX", 4, 0, 0, 0, 18),  DRP("KIT TRAP", 5, 0, 0, 0, 12),
    DRP("BOOM BAP", 6, 0, 0, 0, 14),    DRP("LOFI KIT", 7, 0, 0, 0, 16),     DRP("KIT TECHNO", 8, 0, 0, 0, 16),
    DRP("KIT DISCO", 9, 0, 0, 0, 18),    DRP("KIT JAZZ", 11, 0, 0, 0, 24),
#undef DRP
};

/* UNISON (voice.c unison_spread): the tones start r (Q32) of a turn further on (the noise has its own seed at every hit) */
static void drm_spread(track_t *t, voice_t *v, uint32_t r)
{
    dr_voice_t *q = dr_of(t, v);
    if (q)
        q->s.ph += r, q->s.ph2 += r * 3u, q->s.ph3 += r * 5u;
}
#define DRUMS_MORE MODF_TWO_CORES, 0, drm_spread, 0
static const engine_t ENG_DRUMS = {
    .name = "DRUMS", .page_title = {"KIT", "MIX"},
    .edit = {
        {"KIT", F_ENUM, 0, (int16_t)DR_NKITS - 1, 0, DR_NAMES, 0},
        {"TUNE", F_SEMI, -24, 24, 0, 0, 0},
        {"DECAY", F_BIPCT, -64, 63, 0, 0, 0},
        {"TONE", F_BIPCT, -64, 63, 0, 0, 0},
        {"KICK", F_INT, 0, 127, 100, 0, 0},
        {"SNARE", F_INT, 0, 127, 100, 0, 0},
        {"HATS", F_INT, 0, 127, 100, 0, 0},
        {"PERC", F_INT, 0, 127, 100, 0, 0},
    },
    .presets = DRUMS_PRESETS, .npresets = NELEM(DRUMS_PRESETS), .fil_page = -1,
    .note_on = drm_note_on, .render = drm_render, .color = 0xFD20, .macro = {P_E0, P_E1, P_E2, P_E3},
    .ownenv = 1, .done = drm_done,
};
