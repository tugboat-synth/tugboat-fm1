/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* Tugboat 0.3: the synth's own pages (scope SC_SYN, params.c): the LAYER, the A/B MORPH and the RANDOMIZER.
 *   LAYER    MODE (OFF, LAYER, SPLIT, MULTI), SOUND (any factory or user sound for track 2), SPLIT (track 1 from that
 *            note up, track 2 below; MULTI: CH, the MIDI channel track 2 answers on its own, every other channel and
 *            the keys playing track 1: bi-timbral, 0.6), LEVEL; LAYER 2: OCT, PAN, FILT (track 2's), SWAP (the two sounds trade places: the
 *            way to edit the layer's sound with every page, then SWAP back). The routing: voice.c trk_note_on.
 *   MORPH    SET A, SET B: the sound now as A, as B; MORPH 0..127 between them (every continuous value on the line
 *            between, the switches at half way; A and B on two engines: the engine changes at half way). MIDI CC 20.
 *   RANDOM   AMT (how far from the sound now), WHAT (EDIT: the engine's 8 values; +ENV: and the envelopes; ALL: and
 *            the LFO, its destinations and the sends), RAND, BACK (the sound before the last RAND).
 * Track 2's settings are its own parameters (core.h P_LYMODE ..); the others live here (not in the project). */
#ifndef UI_SMALL
#define UI_SMALL                                   /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
enum { X_LYMODE, X_LYSOUND, X_LYSPLIT, X_LYLEVEL, X_LYOCT, X_LYPAN, X_LYFILT, X_LYSWAP,
       X_MORPH, X_SETA, X_SETB, X_RNDAMT, X_RNDWHAT, X_RNDGO, X_RNDBACK,
       X_MSLOT, X_MSRC, X_MDST, X_MAMT,                /* (X_MSRC..X_MAMT: the slot's P_MnSRC..P_MnAMT) */
       /* 0.6: FMX (eng_fmx.c): the selected operator's values, the routing, the patch, STORE (the part's patch) */
       X_FOP, X_FWAVE, X_FMODE, X_FRATIO, X_FFINE, X_FLEVEL, X_FVEL, X_FKSC, X_FATK, X_FDEC, X_FSUS, X_FREL,
       X_FTO, X_FFROM, X_FAMT, X_FOUT, X_FDTN, X_FFIX, X_FPEG, X_FPTIM, X_FSLOT, X_FSTORE,
       X_HPOS, X_HCMP,                                 /* 0.7: UNDO (the place in the sound's history), COMPARE */
       X_QLANE, X_QSTEP, X_QVAL, X_QFILL,              /* 0.8: the MOD SEQ: the lane, the step, its value, a SHAPE */
       X_TSYS, X_TROOT,                                /* 0.9: the TUNING (voice.c tune_cfg; kept with the settings) */
       X_TA4,                                          /* 1.0: its reference A4 in Hz */
       X_MIN, X_MOUT,                                  /* 1.0: GLO > MIDI, the instrument's channels (seq.c midi_in_ch) */
       X_MBEND, X_MLOCAL, X_MPROG, X_MCCO,             /* 1.0: the bend range (voice.c midi_bend), LOCAL, PROG, CC OUT */
       X_MBRTH,                                        /* 1.0: EWI (seq.c midi_breath) */
       X_ENG,                                          /* 26.1: the engine (eng_list.c) */
       X_LPLEV, X_LPQNT,                               /* 26.1: the loop's LEVEL and QUANT (looper.c) */
       X_PDON, X_PDKIT, X_PDCH, X_PDLEV,               /* 26.1: the pads (core.h PADS) */
       X_GMIDI, X_GTUNE,                               /* 26.1: MIDI OUT takes the loop too; the fine tuning (song.g's own) */
       X_ELEV, X_EPAN,                                 /* 26.1: the sound's LEVEL and PAN, beside its synth */
       X_LPSND,                                        /* 26.1: the loop keeps its sound, or plays the new one (looper.c lp_follow) */
       X_LPSYN,                                        /* .. the synth of its track chosen, or the keys' */
       X_LPMUTE, X_LPSOLO, X_LPPIT,                    /* 26.1: SEQ > TRACK */
       X_LPAT, X_LPBPM, X_LPCLK, X_LPCNT,              /* .. SEQ > TIME: the place, the tempo, the click, a bar of it before a take */
       X_COUNT };
static void mseq_fill(struct track *t, uint32_t l, uint32_t f);
static const char *const N_QFILL[] = {"--", "RAMP+", "RAMP-", "TRI", "SINE", "SQR", "RND", "FLAT", "INVRT", "SHIFT"};
enum { QF_NONE, QF_UP, QF_DOWN, QF_TRI, QF_SINE, QF_SQR, QF_RND, QF_FLAT, QF_INV, QF_SHIFT, QF_N };
static const char *const N_RNDWHAT[] = {"EDIT", "+ENV", "ALL", "ENV", "MOD", "FX", "OPS"};   /* (0.7: one section, as the
                                                        * Hydrasynth's; OPS: FMX's operators, opsix style) */
static const char *const N_OCTS[] = {"-2", "-1", "0", "+1", "+2"};
static int16_t xv[X_COUNT] = {[X_RNDAMT] = 40, [X_RNDWHAT] = 1, [X_MSLOT] = 1, [X_FOP] = 1, [X_FTO] = 1, [X_FFROM] = 2,
                              [X_FSLOT] = 1, [X_QLANE] = 1, [X_QSTEP] = 1};
static const char *const N_FRATIO[32] = {"0.5", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13",
                                         "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26",
                                         "27", "28", "29", "30", "31"};
static const char *const N_FFIXC[4] = {"1Hz", "10Hz", "100Hz", "1kHz"};
_Static_assert(X_FOP == 19 && X_FSTORE == 40 && X_HPOS == 41 && X_QLANE == 43 && X_TSYS == 47 && QF_N == NELEM(N_QFILL),
               "params.c PAGES: FMX's ids, UNDO's, MOD SEQ's");
static const char *const N_CMP[] = {"EDIT", "ORIG"};
static const char *const N_MIN_CH[17] = {"OMNI", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14",
                                         "15", "16"};
static const char *const N_MBEND[26] = {"AUTO", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13",
                                        "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "OFF"};
static const char *const N_MLOOP[] = {"KEYS", "+LOOP"};   /* (the arp too) */
static const char *const N_MCCO[] = {"OFF", "CC"};   /* (5 characters a value: "IN+OUT" did not fit) */
static const char *const N_MBRTH[] = {"OFF", "VOL", "V+AT"};
_Static_assert(X_MIN == 50 && X_MOUT == 51 && X_MBEND == 52 && X_MCCO == 55 && X_MBRTH == 56 && X_ENG == 57 && X_LPLEV == 58 && X_LPQNT == 59 && X_PDLEV == 63 && X_GMIDI == 64 && X_GTUNE == 65 && X_ELEV == 66 && X_EPAN == 67 && X_LPSND == 68 && X_LPSYN == 69 && X_LPMUTE == 70 && X_LPAT == 73 && X_LPCNT == 76,
               "params.c PAGES: MIDI's ids, ENGINE's");
static const char *const N_LPQ[] = {"OFF", "1/8", "8T", "1/16", "16T", "1/32"};   /* (looper.c LP_Q) */
static const char *const N_LPSND[] = {"KEEP", "NEW"};
static param_desc_t xd_sound = {"SOUND", F_INT, 0, 0, 0, 0, 0};   /* (its range: the list's length, syn_desc) */
static const param_desc_t XD[X_COUNT] = {
    [X_LYMODE] = PE("MODE", N_LYMODE, LY_OFF),
    [X_LPLEV] = PD("LEVEL", F_PCT, 0, 127, 127),
    [X_LPQNT] = PE("QUANT", N_LPQ, 0),
    [X_LPSND] = PE("SOUND", N_LPSND, 0),
    [X_LPMUTE] = PE("MUTE", N_ONOFF, 0),
    [X_LPSOLO] = PE("SOLO", N_ONOFF, 0),
    [X_LPPIT] = PD("PITCH", F_INT, -24, 24, 0),
    [X_LPCNT] = PE("COUNT", N_ONOFF, 0),
    [X_PDON] = PE("PADS", N_ONOFF, 1),
    [X_PDCH] = PD("CH", F_INT, 1, 16, 10),
    [X_PDLEV] = PD("LEVEL", F_DB, 0, 127, 104),
    [X_LYSPLIT] = {"SPLIT", F_SPLIT, 16, 127, 64, 0, 0},
    [X_LYLEVEL] = PD("LEVEL", F_DB, 0, 127, 104),
    [X_LYOCT] = PE("OCT", N_OCTS, 2),
    [X_LYPAN] = PD("PAN", F_BIPCT, -64, 63, 0),
    [X_LYFILT] = PD("FILT", F_FILT, -64, 63, 0),
    [X_LYSWAP] = PE("SWAP", N_GO, 0),
    [X_MORPH] = PD("MORPH", F_PCT, 0, 127, 0),
    [X_SETA] = PE("SET A", N_GO, 0),
    [X_SETB] = PE("SET B", N_GO, 0),
    [X_RNDAMT] = PD("AMOUNT", F_PCT, 0, 127, 40),
    [X_RNDWHAT] = PE("WHAT", N_RNDWHAT, 1),
    [X_RNDGO] = PE("ROLL", N_GO, 0),
    [X_RNDBACK] = PE("BACK", N_GO, 0),
    [X_MSLOT] = PD("SLOT", F_INT, 1, 12, 1),   /* (1.0: 12) */
    [X_FOP] = PD("OP", F_INT, 1, 6, 1),
    [X_FWAVE] = PE("WAVE", N_FMX_WAVE, 0),
    [X_FMODE] = PE("MODE", N_FMX_MODE, 0),
    [X_FRATIO] = PE("RATIO", N_FRATIO, 1),
    [X_FFINE] = PD("FINE", F_INT, 0, 99, 0),
    [X_FLEVEL] = PD("LEVEL", F_INT, 0, 127, 127),
    [X_FVEL] = PD("VEL", F_PCT, 0, 127, 0),
    [X_FKSC] = PD("KSC", F_PCT, 0, 127, 0),
    [X_FATK] = PD("ATK", F_TIME, 0, 127, 0),
    [X_FDEC] = PD("DEC", F_TIME, 0, 127, 70),
    [X_FSUS] = PD("SUS", F_PCT, 0, 127, 127),
    [X_FREL] = PD("REL", F_TIME, 0, 127, 40),
    [X_FTO] = PD("TO", F_INT, 1, 6, 1),
    [X_FFROM] = PD("FROM", F_INT, 1, 6, 2),
    [X_FAMT] = PD("AMOUNT", F_INT, 0, 127, 0),
    [X_FOUT] = PD("OUT", F_INT, 0, 127, 0),
    [X_FDTN] = PD("DTUNE", F_INT, -7, 7, 0),
    [X_FFIX] = PE("FREQ", N_FMX_FIX, 0),
    [X_FPEG] = PD("PEG", F_BIPCT, -64, 63, 0),
    [X_FPTIM] = PD("PTIM", F_TIME, 0, 127, 40),
    [X_FSLOT] = PD("SLOT", F_INT, 1, FM6_BANK_N, 1),
    [X_QLANE] = PD("LANE", F_INT, 1, 4, 1),
    [X_QSTEP] = PD("STEP", F_INT, 1, 16, 1),
    [X_QVAL] = PD("VALUE", F_INT, -8, 7, 0),
    [X_QFILL] = PE("SHAPE", N_QFILL, 0),
    [X_TSYS] = PE("TEMPER", N_TUNE, 0),
    [X_TROOT] = PE("ROOT", N_NOTE, 0),
    [X_TA4] = {"A4", F_INT, 400, 480, 440, 0, "Hz"},
    [X_MIN] = PE("IN CH", N_MIN_CH, 0),
    [X_MOUT] = PD("OUT", F_INT, 1, 16, 1),          /* (the channel out: "OUT CH" does not fit the column) */
    [X_MBEND] = PE("BEND", N_MBEND, 0),
    [X_MLOCAL] = PE("LOCAL", N_ONOFF, 1),
    [X_MPROG] = PE("PROG", N_ONOFF, 1),
    [X_MCCO] = PE("SEND", N_MCCO, 0),
    [X_MBRTH] = PE("EWI", N_MBRTH, 0),       /* (a breath controller, CC 2) */
    [X_GMIDI] = PE("NOTES", N_MLOOP, 0),
    [X_GTUNE] = {"FINE", F_INT, -50, 50, 0, 0, "ct"},
    [X_FSTORE] = PE("STORE", N_GO, 0),
    [X_HPOS] = PD("UNDO", F_INT, -16, 0, 0),
    [X_HCMP] = PE("HEAR", N_CMP, 0),
};

/* ---- a sound (engine + every parameter) as a snapshot */
typedef struct {
    uint8_t ok, eng, preset, user;
    int16_t p[P_COUNT];
    int8_t ms[MSEQ_LANES][MSEQ_STEPS];               /* (0.8) the MOD SEQ's steps */
    uint8_t fxs[FXS_N];                              /* (26.1) its effects (params.c) */
} syn_snap_t;
static syn_snap_t syn_a, syn_b, syn_back;

UI_SMALL static void snap_take(syn_snap_t *s, const track_t *t)
{
    s->ok = 1;
    s->eng = t->eng_req;
    s->preset = t->preset;
    s->user = t->user;
    memcpy(s->p, t->p, sizeof s->p);
    ctl_rest(s->p, t->p, P_COUNT);                    /* (not what a stick bends just now) */
    memcpy(s->ms, t->ms, sizeof s->ms);
    fxs_take(s->fxs);
}
/* a snapshot's sound into t (its mix and pattern parameters stay: param_kept) */
UI_SMALL static void snap_put(track_t *t, const syn_snap_t *s)
{
    uint32_t i;
    if (!s->ok)
        return;
    sound_fade_begin(t);
    fm1_irq_off();
    t->eng_req = s->eng;
    for (i = 0; i < P_COUNT; i++)
        if (i >= P_E0 || !param_kept(i))
            t->p[i] = s->p[i];
    t->preset = s->preset;
    t->user = s->user;
    memcpy(t->ms, s->ms, sizeof t->ms);
    if (t == &trk[0])
        fxs_put(s->fxs);
    fm1_irq_on();
    fm6_track_loaded(t);
    ui.force = 1;
}

/* ---- 0.7: the sound's history (UNDO page) and COMPARE. What researchers of synth users hear most: "no undo, no
 * compare, my edits are lost". Every change of the sound (a knob, the editor, RANDOM, MORPH, a sound loaded) becomes a
 * step once it rests HIST_REST ms (a sweep of a knob is one step), or at once before a sound is loaded; up to HIST_N
 * steps back (UNDO turned left), and forward again (right) until something new is changed. The FMX patch goes with
 * the steps. COMPARE: the sound as it was loaded (ORIG) against the edits (EDIT); a change made while comparing ends
 * it (the edits stay one step back). HOME marks an edited sound with a star; PRESETS asks before it leaves one */
#define HIST_N 16u
#define HIST_REST 900u
typedef struct {
    syn_snap_t s;
    fmx_patch_t fx;                                   /* (the part's FMX patch, eng_fmx.c fmx_cur) */
} hist_t;
static hist_t hist[HIST_N] __attribute__((section(".lowram")));   /* a ring: hist_n steps back, then hist_r steps
                                                                  * forward (1.0: in the pool, RAM is near full) */
static hist_t hist_cur, hist_orig, hist_cmp;          /* the step now (committed), the sound as loaded, the edits */
static uint32_t hist_head, hist_n, hist_r, hist_t0;   /* hist_head: the next free place; hist_t0: the last change */
static uint8_t hist_pend, hist_ready, hist_cmp_on, hist_edited, hist_load_req;
static int16_t hist_pos;                              /* the UNDO knob: 0 the newest, -k k steps back */
UI_SMALL static void hist_take(hist_t *h)
{
    snap_take(&h->s, &trk[0]);
    h->fx = fmx_cur[0];
}
UI_SMALL static int hist_same(const hist_t *a, const hist_t *b)  /* the same sound (its mix, pattern and key aside) */
{
    uint32_t i;
    if (a->s.eng != b->s.eng)
        return 0;
    for (i = 0; i < P_COUNT; i++)
        if ((i >= P_E0 || !param_kept(i)) && i != P_ED_FX && a->s.p[i] != b->s.p[i])
            return 0;
    if (memcmp(a->s.ms, b->s.ms, sizeof a->s.ms))
        return 0;                                     /* (0.8: a MOD SEQ step) */
    if (memcmp(a->s.fxs, b->s.fxs, sizeof a->s.fxs))
        return 0;
    return a->s.eng != ENGI_FMX || !memcmp(&a->fx, &b->fx, sizeof a->fx);
}
UI_SMALL static void hist_put(const hist_t *h)
{
    snap_put(&trk[0], &h->s);
    if (h->s.eng == ENGI_FMX) {                       /* its patch as it was (not PTCH's again: fmx_block) */
        fm1_irq_off();
        fmx_cur[0] = h->fx;
        fmx_dirty[0] = 1;
        fmx_slot_seen[0] = (int16_t)(clamp(h->s.p[P_E0], 0, (int32_t)FMX_NSLOT - 1) + 1);
        fmx_reload &= (uint8_t)~1u;
        fm1_irq_on();
    }
}
UI_SMALL static void hist_push(void)                           /* hist_cur one step back; nothing forward any more */
{
    hist[hist_head % HIST_N] = hist_cur;
    hist_head = (hist_head + 1u) % HIST_N;
    if (hist_n < HIST_N)
        hist_n++;
    hist_r = 0;
}
UI_SMALL static void hist_commit(void)                         /* what changed since the last step: a step */
{
    hist_t now;
    hist_take(&now);
    if (hist_ready && !hist_same(&now, &hist_cur)) {
        hist_push();
        hist_cur = now;
    }
    hist_pend = 0;
}
/* before a sound is loaded (ui.c apply_preset_to, upreset.c up_load_to): the edits a step of their own, and the
 * sound loaded the new ORIG (hist_poll, the next frame) */
UI_SMALL static void hist_before_load(void)
{
    if (!TUGBOAT_SYNTH || !hist_ready || hist_load_req)
        return;                                       /* (a load under way this frame: one step for all of it) */
    if (hist_cmp_on)                                  /* (comparing: the edits back first, as a step) */
        hist_cur = hist_cmp, hist_cmp_on = 0;
    hist_commit();
    hist_load_req = 1;
}
UI_SMALL static void hist_poll(void)                           /* once a UI frame */
{
    hist_t now;
    if (!hist_ready) {
        hist_take(&hist_cur);
        hist_orig = hist_cur;
        hist_ready = 1;
        return;
    }
    hist_take(&now);
    if (hist_load_req) {                              /* a sound loaded: a step, and the new ORIG */
        hist_load_req = 0;
        if (!hist_same(&now, &hist_cur)) {
            hist_push();
            hist_cur = now;
        }
        hist_orig = now;
        hist_pend = 0;
        hist_edited = 0;
        hist_pos = 0;
        return;
    }
    if (hist_cmp_on) {                                /* comparing: a change ends it (the edits a step back) */
        hist_edited = 0;
        if (!hist_same(&now, &hist_orig)) {
            hist_cmp_on = 0;
            xv[X_HCMP] = 0;
            hist_cur = hist_cmp;
            hist_push();
            hist_cur = now;
            ui_message("COMPARE OFF");
        }
        return;
    }
    {
        static hist_t seen;                           /* the sound last frame: still moving, the rest from now */
        if (!hist_same(&now, &seen))
            hist_t0 = fm1_ms;
        seen = now;
    }
    if (!hist_same(&now, &hist_cur)) {
        hist_pend = 1;
        if (fm1_ms - hist_t0 >= HIST_REST) {
            hist_push();
            hist_cur = now;
            hist_pend = 0;
            hist_pos = 0;
        }
    } else {
        hist_pend = 0;
    }
    hist_edited = (uint8_t)!hist_same(&now, &hist_orig);
}
UI_SMALL static void hist_step(int32_t d)                      /* d < 0: undo -d steps; > 0: redo */
{
    if (hist_cmp_on)
        return;
    hist_commit();
    while (d < 0 && hist_n) {                         /* back: hist_cur forward (redo), the newest back step now */
        hist_head = (hist_head + HIST_N - 1u) % HIST_N;
        hist_t prev = hist[hist_head];
        hist[hist_head] = hist_cur;                   /* (the ring keeps it: hist_r counts it as forward) */
        hist_cur = prev;
        hist_n--, hist_r++;
        d++;
    }
    while (d > 0 && hist_r) {
        hist_t next = hist[hist_head];
        hist[hist_head] = hist_cur;
        hist_head = (hist_head + 1u) % HIST_N;
        hist_cur = next;
        hist_n++, hist_r--;
        d--;
    }
    hist_put(&hist_cur);
    hist_pos = (int16_t)-(int32_t)hist_r;
}
UI_SMALL static void hist_compare(int on)
{
    if (on == hist_cmp_on)
        return;
    if (on) {
        hist_commit();
        hist_cmp = hist_cur;
        hist_cmp_on = 1;
        hist_put(&hist_orig);
        ui_message("COMPARE: AS LOADED");
    } else {
        hist_cmp_on = 0;
        hist_put(&hist_cmp);
        ui_message("COMPARE: YOUR EDITS");
    }
}
/* what changed from step a to step b, in a few letters: the first two values that differ (their labels) */
UI_SMALL static void hist_label(const hist_t *a, const hist_t *b, char *out, uint32_t cap)
{
    uint32_t i, n = 0;
    out[0] = 0;
    if (a->s.eng != b->s.eng || a->s.preset != b->s.preset || a->s.user != b->s.user) {
        const engine_t *e = ENGINES[b->s.eng % NENGINES];
        if (b->s.user && b->s.user <= UP_SLOTS && up_used(b->s.user - 1u))
            up_name(b->s.user - 1u, out);
        else
            str_cpy(out, b->s.preset == PRESET_NONE ? e->name : preset_name(b->s.eng, b->s.preset), cap);
        return;
    }
    for (i = 0; i < P_COUNT; i++)
        if ((i >= P_E0 || !param_kept(i)) && i != P_ED_FX && a->s.p[i] != b->s.p[i]) {
            const param_desc_t *d = i >= P_E0 ? &ENGINES[b->s.eng % NENGINES]->edit[i - P_E0] : track_desc(&trk[0], i);
            if (n < 2u && d && d->label) {
                if (n)
                    str_cpy(out + str_len(out), " ", cap - str_len(out));
                str_cpy(out + str_len(out), d->label, cap - str_len(out));
            }
            n++;
        }
    for (i = 0; i < FXS_N; i++)                       /* (26.1: the effects') */
        if (a->s.fxs[i] != b->s.fxs[i]) {
            if (n < 2u) {
                if (n)
                    str_cpy(out + str_len(out), " ", cap - str_len(out));
                str_cpy(out + str_len(out), GP[G_FXLAY + i].label, cap - str_len(out));
            }
            n++;
        }
    if (!n && memcmp(a->s.ms, b->s.ms, sizeof a->s.ms))
        str_cpy(out, "MOD SEQ", cap);
    else if (!n && b->s.eng == ENGI_FMX)
        str_cpy(out, "FMX PATCH", cap);
    else if (n > 2u) {
        char k[8] = " +";
        fmt_int(k + 2, (int32_t)n - 2);
        str_cpy(out + str_len(out), k, cap - str_len(out));
    }
}

/* a value's kind for MORPH and RANDOM: 1 a switch (the names), 0 a continuous one */
UI_SMALL static const param_desc_t *syn_pdesc(uint32_t eng, uint32_t i)
{
    return i >= P_E0 ? &ENGINES[eng % NENGINES]->edit[i - P_E0] : &TP[i];
}
UI_SMALL static int syn_switch(const param_desc_t *d) { return d->fmt == F_ENUM || d->fmt == F_ONOFF || d->names; }

/* the values MORPH and RANDOM move: the sound, not its mix, pattern, key or voice mode */
UI_SMALL static int syn_sound_param(uint32_t i)
{
    if (i >= P_E0)
        return i <= P_E7;
    return !param_kept(i) && i != P_ED_FX && i != P_VOICE && i != P_PRIO && i != P_ALLOC && i != P_GLMODE &&
           !(i >= P_AMODE && i <= P_AORDER);
}

UI_SMALL static void syn_morph_apply(int32_t m)
{
    track_t *t = &trk[0];
    uint32_t i;
    if (!syn_a.ok || !syn_b.ok)
        return;
    if (syn_a.eng != syn_b.eng) {                     /* two engines: the one of the nearer end */
        const syn_snap_t *s = m < 64 ? &syn_a : &syn_b;
        if (t->eng_req != s->eng)
            snap_put(t, s);
        return;
    }
    if (t->eng_req != syn_a.eng)
        snap_put(t, &syn_a);
    for (i = 0; i < P_COUNT; i++) {
        const param_desc_t *d = syn_pdesc(syn_a.eng, i);
        int32_t a = syn_a.p[i], b = syn_b.p[i];
        if (!syn_sound_param(i) || a == b)
            continue;
        t->p[i] = (int16_t)(syn_switch(d) ? (m < 64 ? a : b) : a + ((b - a) * m + (b > a ? 63 : -63)) / 127);
    }
    {   /* 26.1: the effects: the nearer end's; the same one in both: its values on the way */
        uint8_t fx[FXS_N];
        const uint8_t *x = syn_a.fxs, *y = syn_b.fxs;
        memcpy(fx, m < 64 ? x : y, sizeof fx);
        for (i = 0; i < 5u * FX_SLOTS; i++)
            if (i % 5u && x[3u + i - i % 5u] == y[3u + i - i % 5u] && !(i % 5u == 2u && fx_class(x[3u + i - i % 5u]) == 2u))
                fx[3u + i] = (uint8_t)(x[3u + i] + ((y[3u + i] - x[3u + i]) * m + (y[3u + i] > x[3u + i] ? 63 : -63)) / 127);
        if (memcmp(x, y, sizeof fx))
            fxs_put(fx);
    }
    ui.force = 1;
}

/* ---- the randomizer */
static uint32_t syn_seed = 0x9E3779B9u;
UI_SMALL static uint32_t syn_rnd(void)
{
    syn_seed ^= syn_seed << 13;
    syn_seed ^= syn_seed >> 17;
    syn_seed ^= syn_seed << 5;
    return syn_seed;
}
/* the range a random value may take: kept musical (no endless attack, no siren of pitch modulation) */
UI_SMALL static void syn_rnd_range(uint32_t i, const param_desc_t *d, int32_t *lo, int32_t *hi)
{
    *lo = d->min;
    *hi = d->max;
    switch (i) {
    case P_ATK: *hi = 90; break;
    case P_REL: *hi = 105; break;
    case P_ED_PIT: *lo = -8, *hi = 8; break;
    case P_LD_PIT: *lo = -6, *hi = 6; break;
    case P_LD_AMP: *hi = 60; break;
    case P_DIST: *hi = 70; break;
    default: break;
    }
    uint32_t mf;
    if (mx_slot_of(i, &mf) >= 0) {                    /* a matrix slot's amount: moderate, the pitch finer */
        int32_t r = trk[0].p[i - 1u] == MT_PITCH ? 6 : 40;
        *lo = -r;
        *hi = r;
    }
    if (i >= P_E0 && d->names) {                      /* no empty user slot (WAVE's USR1..4 and the like) */
        while (*hi > *lo && d->names[*hi - d->min] && d->names[*hi - d->min][0] == 'U' && d->names[*hi - d->min][1] == 'S')
            (*hi)--;
    }
}
UI_SMALL static int syn_rnd_in(uint32_t i, uint32_t what)
{
    int edit = i >= P_E0 && i <= P_E7;
    int env = (i >= P_ATK && i <= P_REL) || (i >= P_ED_FLT && i <= P_ED_SHP) || (i >= P_E2ATK && i <= P_E2REL);
    uint32_t mf;
    int mod = (i >= P_LRATE && i <= P_LD_AMP) || i == P_VELF || (i >= P_L2RATE && i <= P_L2MODE) ||
              (i >= P_L3RATE && i <= P_L3MODE) ||       /* (1.0: LFO 3, slots 7..12) */
              (mx_slot_of(i, &mf) >= 0 && mf == 2u && trk[0].p[i - 2u] != MS_OFF && trk[0].p[i - 1u] != MT_OFF);
    int fx = (i >= P_DIST && i <= P_REV) || (trk[0].p[P_ITYPE] && i >= P_IA && i <= P_IMIX);   /* (0.7: the INSERT's
                                                         * values, its TYPE kept) */
    switch (what) {
    case 0: return edit;
    case 1: return edit || ((i >= P_ATK && i <= P_REL) || (i >= P_ED_FLT && i <= P_ED_SHP));
    case 3: return env;                                  /* 0.7: one section */
    case 4: return mod;
    case 5: return fx;
    case 6: return trk[0].eng_req == ENGI_FMX ? 0 : edit;   /* (OPS: the FMX patch, syn_rnd_fmx; another engine: EDIT) */
    default: return edit || env || mod || fx;            /* ALL (0.4: LFO 2, ENV 2, the amounts of the slots in use) */
    }
}
/* 0.7, RANDOM > WHAT OPS on FMX: the operators of the part's patch, as the opsix's randomizer: ratios from the musical
 * ones, the modulators' levels, the envelopes, now and then a wave; the carriers' levels and the routing's shape kept,
 * its amounts moved. AMT how far */
UI_SMALL static void syn_rnd_fmx(int32_t amt)
{
    static const uint8_t RAT[12] = {1, 1, 1, 2, 2, 3, 4, 5, 6, 7, 8, 14};
    static const uint8_t WV[6] = {FXW_SINE, FXW_SINE, FXW_SINE, FXW_TRI, FXW_HALF, FXW_SAW};
    fmx_patch_t p = fmx_cur[0];
    uint32_t k, j;
    for (k = 0; k < FMX_NOP; k++) {
        fmx_op_t *o = &p.op[k];
        int carrier = p.out[k] != 0;
        if (!(o->mode & 4u) && (int32_t)(syn_rnd() % 128u) < amt)
            o->coarse = RAT[syn_rnd() % 12u];
        if ((int32_t)(syn_rnd() % 128u) < amt / 2)
            o->fine = (uint8_t)((int32_t)(syn_rnd() % 128u) < amt / 3 ? syn_rnd() % 100u : 0u);
        if (!carrier && o->level)
            o->level = (uint8_t)clamp(o->level + ((40 + (int32_t)(syn_rnd() % 76u) - o->level) * amt) / 127, 1, 127);
        for (j = 0; j < 4u; j++) {
            int32_t lo = j == 0 ? 0 : 10, hi = j == 0 ? (carrier ? 40 : 70) : j == 2 ? 127 : 100;
            int32_t u = lo + (int32_t)(syn_rnd() % (uint32_t)(hi - lo + 1));
            o->adsr[j] = (uint8_t)clamp(o->adsr[j] + ((u - o->adsr[j]) * amt) / 127, 0, 127);
        }
        if ((int32_t)(syn_rnd() % 384u) < amt)
            o->wave = WV[syn_rnd() % 6u];
        for (j = 0; j < FMX_NOP; j++)                    /* the routing: where there is a connection */
            if (p.mod[k][j])
                p.mod[k][j] = (uint8_t)clamp(p.mod[k][j] + ((20 + (int32_t)(syn_rnd() % 108u) - p.mod[k][j]) * amt) / 127, 1, 127);
    }
    p.alg = 0;                                           /* (no template any more: the patch as it is) */
    fmx_sanitize(&p);
    fm1_irq_off();
    fmx_cur[0] = p;
    fmx_dirty[0] = 1;
    fm1_irq_on();
}
UI_SMALL static void syn_randomize(void)
{
    track_t *t = &trk[0];
    int32_t amt = xv[X_RNDAMT];
    uint32_t i, what = (uint32_t)xv[X_RNDWHAT];
    snap_take(&syn_back, t);
    sound_fade_begin(t);
    syn_seed ^= fm1_ms * 2654435761u;
    for (i = 0; i < P_COUNT; i++) {
        const param_desc_t *d = syn_pdesc(t->eng_req, i);
        int32_t lo, hi, v = t->p[i], u;
        if (!syn_rnd_in(i, what))
            continue;
        syn_rnd_range(i, d, &lo, &hi);
        if (hi <= lo)
            continue;
        u = lo + (int32_t)(syn_rnd() % (uint32_t)(hi - lo + 1));
        if (syn_switch(d)) {
            if ((int32_t)(syn_rnd() % 128u) < amt)
                v = u;
        } else {
            v += (u - v) * amt / 127;
        }
        t->p[i] = (int16_t)clamp(v, d->min, d->max);
    }
    if (what == 2u || what == 5u)                       /* (26.1) the effects in the slots: which they are stays */
        for (i = 0; i < 4u * FX_SLOTS; i++) {
            uint32_t id = G_FXT(i / 4u) + 1u + i % 4u;
            const param_desc_t *d = gdesc(id);
            int32_t hi;
            if (song.g[G_FXT(i / 4u)] == FT_OFF || !d || d->max <= d->min)
                continue;
            hi = i % 4u == 0u && fx_mix_def(song.g[G_FXT(i / 4u)]) < 127 ? 90 : d->max;
            hi = d->min + (int32_t)(syn_rnd() % (uint32_t)(hi - d->min + 1));
            if (syn_switch(d))
                hi = (int32_t)(syn_rnd() % 128u) < amt ? hi : song.g[id];
            else
                hi = song.g[id] + (hi - song.g[id]) * amt / 127;
            song.g[id] = (int16_t)clamp(hi, d->min, d->max);
        }
    if (what == 6u && t->eng_req == ENGI_FMX)
        syn_rnd_fmx(amt);                               /* (0.7) the operators */
    t->user = 0;
    ui.force = 1;
}

/* ---- the layer: its sound by the place in the preset list (as PRESETS: factory by kind, then the user's) */
UI_SMALL static uint32_t layer_pos(uint32_t *total)
{
    const track_t *t = &trk[1];
    uint32_t i, cur = 0;
    if (!bank_ready)
        bank_resolve();
    for (i = 0; i < NBANK; i++)
        if (BANK[i].e == t->eng_req && bank_pi[i] == t->preset)
            cur = i;
    if (t->user && t->user <= UP_SLOTS && up_used(t->user - 1u))
        cur = NBANK + up_rank(t->user - 1u);
    *total = NBANK + up_count();
    return cur;
}
UI_SMALL static void layer_load(uint32_t n)
{
    uint32_t k, e = base_at(n, &k);                     /* (0.7: the list without the favourites) */
    track_t *t = &trk[1];
    if (e == NENGINES) {
        up_load_to(t, k);
        return;
    }
    if (e != t->eng_req)
        set_engine_of(t, e);
    apply_preset_to(t, k);
    ui.force = 1;
}
/* 26.1: what the loop holds keeps the sound it was recorded with. Three parts can be lent to it: trk[1] while the player uses no
 * layer (LY_LOOP), trk[3], which is the loop's alone, and last trk[2] while no pads are played (PD_LOOP; its drums come back when the loop needs it no more: loop_tidy) */
static struct { uint8_t ok; int16_t lev, pan, flt; } pads_mix;   /* the pads' mix meanwhile */
UI_SMALL static int loop_uses(uint32_t k)                      /* notes of part k in the loop (the undone tracks' too) */
{
    uint32_t i;
    for (i = 0; i < lp_cnt; i++)
        if (lp_part(&lp_ev[i]) == k)
            return 1;
    return 0;
}
static int loop_lent(uint32_t k) { return k == 3u ? NPART > 3 : k == 1u ? trk[1].p[P_LYMODE] == LY_LOOP : k == 2u && PADS->p[P_PDMODE] == PD_LOOP; }
UI_SMALL static uint32_t loop_room1(void)                      /* a part for one more sound, 0: none */
{
    if ((trk[1].p[P_LYMODE] == LY_OFF || trk[1].p[P_LYMODE] == LY_LOOP) && !loop_uses(1))
        return 1;
    if (NPART > 3 && !loop_uses(3))
        return 3;
    return !loop_uses(2) && (loop_lent(2) || !pads_used) ? 2u : 0u;
}
UI_SMALL static uint32_t loop_room(void)                       /* .. with none, the undone tracks give theirs up */
{
    uint32_t k = loop_room1();
    return k || !lp_n || !lp_forget() ? k : loop_room1();
}
UI_SMALL static int loop_same(const track_t *a, uint32_t k)     /* part k is the sound of a */
{
    const track_t *b = &trk[k];
    uint32_t i, f = (uint32_t)(a - trk);
    if (a->eng_req != b->eng_req || memcmp(a->ms, b->ms, sizeof a->ms))
        return 0;
    for (i = 0; i < P_COUNT; i++)
        if ((i >= P_E0 || !param_kept(i) || i == P_LEVEL || i == P_PAN || i == P_TFLT) && a->p[i] != b->p[i])
            return 0;
    return (a->eng_req != ENGI_HYBRID || !memcmp(&hy_cur[f], &hy_cur[k], sizeof hy_cur[0])) &&
           (a->eng_req != ENGI_FMX || !memcmp(&fmx_cur[f], &fmx_cur[k], sizeof fmx_cur[0]));
}
UI_SMALL static void loop_lend(uint32_t f, uint32_t k)          /* part k gets the sound of part f, edits and all */
{
    track_t *a = &trk[f], *b = &trk[k];
    syn_snap_t s;
    uint32_t i;
    snap_take(&s, a);
    part_let_go(k);
    fm1_irq_off();
    if (k == 2u && b->p[P_PDMODE] != PD_LOOP) {
        pads_mix.ok = 1, pads_mix.lev = b->p[P_LEVEL], pads_mix.pan = b->p[P_PAN], pads_mix.flt = b->p[P_TFLT];
        b->p[P_SDIV] = b->p[P_PDMODE] == PD_OFF ? PD_OFF : PD_ON;   /* (what it goes back to: loop_tidy) */
        b->p[P_SLEN] = (int16_t)(b->preset < 63u ? b->preset + 1 : 1);
    }
    b->eng_req = s.eng;
    for (i = 0; i < P_COUNT; i++)
        if (i >= P_E0 || !param_kept(i) || i == P_LEVEL || i == P_PAN || i == P_TFLT)
            b->p[i] = s.p[i];
    if (k < 3u)
        b->p[k == 1u ? P_LYMODE : P_PDMODE] = k == 1u ? LY_LOOP : PD_LOOP;
    b->preset = s.preset;
    b->user = s.user;
    memcpy(b->ms, s.ms, sizeof b->ms);
    hy_in[k] = hy_cur[f];                             /* HYBRID, FMX: the patch with its edits */
    hy_gen[k]++;
    fmx_cur[k] = fmx_cur[f];
    fmx_slot_seen[k] = fmx_slot_seen[f];
    fmx_reload &= (uint8_t)~(1u << k);
    fmx_dirty[k] = 1;
    fm1_irq_on();
    fm6_track_loaded(b);
}
/* the notes of part f go to part k: of track l, or (l = LP_LAYERS) of every one */
UI_SMALL static void loop_move(uint32_t f, uint32_t k, uint32_t l)
{
    uint32_t i, j;
    int ring = trk[k].p[P_SUS] > 0;                   /* what the loop holds now goes on, where a new start is not heard as a hit */
    fm1_irq_off();
    for (i = 0; i < LP_ACT; i++) {
        uint32_t n = lp_act[i].note, vel = 0;
        lp_ev_t e = {0};
        if (!lp_act[i].on || (n >> 7 & 3u) != f || (l < LP_LAYERS && lp_act[i].lay != l))
            continue;
        for (j = 0; j < lp_cnt; j++)
            if (lp_ev[j].lay == lp_act[i].lay && lp_key(&lp_ev[j]) == n)
                vel = lp_ev[j].vel;
        lp_off(&trk[0], i);
        e.note = (uint8_t)n;
        lp_to(&e, k);
        if (!ring || !vel || lp_has(lp_key(&e)))
            continue;
        lp_act[i].note = (uint16_t)lp_key(&e);
        lp_act[i].on = 1;
        lay_tag = (uint8_t)(lp_act[i].lay + 1u);
        trk_note_on1(&trk[k], n & 127u, vel);
        lay_tag = 0;
    }
    for (i = 0; i < lp_cnt; i++)                      /* (the undone tracks' too: redo) */
        if (lp_part(&lp_ev[i]) == f && (l == LP_LAYERS || lp_ev[i].lay == l)) {
            if (lp_ev[i].d == LP_OPEN)                /* (a key still down: its note ends here) */
                lp_end(&lp_ev[i], ft_on ? ft_t : lp_clock());
            lp_to(&lp_ev[i], k);
        }
    fm1_irq_on();
}
/* called before the instrument gets another sound: the one it has, edits and all, goes to a part of the loop's, and the loop's notes
 * with it. With every part taken they go on with the new sound. Nothing happens while the player uses the layer (LAYER,
 * SPLIT, MULTI) or SOUND is NEW */
UI_SMALL static void loop_keep(void)
{
    static uint8_t told;
    uint32_t k;
    if (lp_follow || !loop_uses(0) || (trk[1].p[P_LYMODE] != LY_OFF && trk[1].p[P_LYMODE] != LY_LOOP))
        return;
    for (k = 1; k < NPART && !(loop_lent(k) && loop_uses(k) && loop_same(&trk[0], k)); k++)
        ;                                             /* (the same sound again: with the tracks that have it) */
    if (k == NPART) {
        k = loop_room();
        if (!k) {
            if (!told)
                ui_message("LOOP: NO SYNTH LEFT");
            told = 1;
            return;
        }
        loop_lend(0, k);
    }
    told = 0;
    loop_move(0, k, LP_LAYERS);
}
/* the pads' part back to its drums when the loop holds nothing for it (once a frame) */
UI_SMALL static void loop_tidy(void)
{
    int16_t kit, was;
    if (!loop_lent(2) || loop_uses(2))
        return;
    kit = PADS->p[P_SLEN], was = PADS->p[P_SDIV];
    part_let_go(2);
    if (!mod_missing(ENGI_DRUMS)) {
        set_engine_of(PADS, ENGI_DRUMS);
        apply_preset_to(PADS, (uint32_t)clamp(kit - 1, 0, 63));
    }
    PADS->p[P_LEVEL] = pads_mix.ok ? pads_mix.lev : TP[P_LEVEL].def;
    PADS->p[P_PAN] = pads_mix.ok ? pads_mix.pan : 0;
    PADS->p[P_TFLT] = pads_mix.ok ? pads_mix.flt : 0;
    pads_mix.ok = 0;
    PADS->p[P_PDMODE] = mod_missing(ENGI_DRUMS) ? PD_NEW : was == PD_OFF ? PD_OFF : PD_ON;
}

/* ---- the LOOP page's track (ALGORITHM): KNOB 1 its level, KNOB 4 its synth, PRESETS its sound */
static uint32_t loop_state(void);                      /* ui_frame.c */
static uint32_t loop_sel(void) { return lp_sel <= lp_n && lp_len && !lp_first && !ft_on ? lp_sel : 0u; }
static int loop_track_page(void) { return !ui.home && cur_page()->graph == GR_LOOP && cur_page()->id[1] == X_LPMUTE; }   /* (always about a track) */
static int loop_page(void) { return !ui.home && !ui.brw_t && !ui.menu && cur_page()->graph == GR_LOOP; }
UI_SMALL static uint32_t loop_track_part(uint32_t l)           /* the part track l plays */
{
    uint32_t i;
    for (i = 0; i < lp_cnt; i++)
        if (lp_ev[i].lay == l)
            return lp_part(&lp_ev[i]);
    return 0;
}
static track_t *loop_trk(void) { return &trk[loop_sel() ? loop_track_part(loop_sel() - 1u) : 0u]; }
UI_SMALL static track_t *loop_own(void)                        /* the chosen track's part, for it alone; 0: none left */
{
    uint32_t l = loop_sel() - 1u, i, p = loop_track_part(l), k, shared = p == 0u;
    for (i = 0; i < lp_cnt; i++)
        shared |= lp_ev[i].lay != l && lp_ev[i].lay < lp_top && lp_part(&lp_ev[i]) == p;
    if (p && !loop_lent(p)) {
        ui_message(p == 2u ? "THE PADS: EDIT, PADS" : "THE LAYER: EDIT, LAYER");
        return 0;
    }
    if (!shared)
        return &trk[p];
    k = loop_room();
    if (!k) {
        ui_message("LOOP: NO SYNTH LEFT");
        return 0;
    }
    loop_lend(p, k);
    loop_move(p, k, l);
    return &trk[k];
}
UI_SMALL static void loop_sound(int32_t s)                     /* PRESETS: the next sound of its synth, round */
{
    track_t *t = loop_own();
    int32_t n = t ? (int32_t)ENGINES[t->eng_req % NENGINES]->npresets : 0;
    if (n)
        apply_preset_to(t, (uint32_t)((((int32_t)t->preset < n ? (int32_t)t->preset : s > 0 ? n - 1 : 0) + s % n + n) % n));
    ui.force = 1;
}
UI_SMALL static void loop_swap(void)
{
    uint32_t i;
    if (trk[1].p[P_LYMODE] != LY_LOOP)
        return;
    fm1_irq_off();
    lp_end_all(ft_on ? ft_t : lp_clock());
    lp_release(&trk[0]);
    for (i = 0; i < lp_cnt; i++)
        if (lp_part(&lp_ev[i]) < 2u)
            lp_to(&lp_ev[i], !lp_part(&lp_ev[i]));
    fm1_irq_on();
}
/* track 1 and track 2 trade their sounds (each keeps its mix, its pattern and the layer's settings) */
UI_SMALL static void layer_swap(void)
{
    track_t *a = &trk[0], *b = &trk[1];
    syn_snap_t sa, sb;
    snap_take(&sa, a);
    snap_take(&sb, b);
    loop_swap();
    sound_fade_begin(a);
    sound_fade_begin(b);
    trk_all_off(a);
    fm1_irq_off();
    a->eng_req = sb.eng, b->eng_req = sa.eng;
    {
        uint32_t i;
        for (i = 0; i < P_COUNT; i++)
            if (i >= P_E0 || !param_kept(i)) {
                a->p[i] = sb.p[i];
                b->p[i] = sa.p[i];
            }
    }
    a->preset = sb.preset, b->preset = sa.preset;
    a->user = sb.user, b->user = sa.user;
    memcpy(a->ms, sb.ms, sizeof a->ms);               /* (0.8) the MOD SEQs trade places too */
    memcpy(b->ms, sa.ms, sizeof b->ms);
    hy_slot_seen[0] = hy_slot_seen[1] = 0;            /* HYBRID: each part its patch again */
    fm1_irq_on();
    fm6_track_loaded(a);
    fm6_track_loaded(b);
    {   /* FMX (0.6): the two parts' patches trade places too, edits and all */
        fmx_patch_t x = fmx_cur[0];
        int16_t s = fmx_slot_seen[0];
        fm1_irq_off();
        fmx_cur[0] = fmx_cur[1], fmx_cur[1] = x;
        fmx_slot_seen[0] = fmx_slot_seen[1], fmx_slot_seen[1] = s;
        fmx_reload &= (uint8_t)~3u;
        fmx_dirty[0] = fmx_dirty[1] = 1;
        fm1_irq_on();
    }
    sync_reload = 1;
    ui.force = 1;
}

/* params.c page_desc: a value of the synth's pages */
static int16_t spk_eq_on(void) { return settings.lowcut != 0; }   /* (params.c page_desc: G_SPKEQ) */
UI_SMALL static const param_desc_t *syn_desc(uint32_t id, int16_t **valp)
{
    track_t *l = &trk[1];
    switch (id) {
    case X_LYMODE: *valp = &l->p[P_LYMODE]; break;
    case X_HPOS: {                                    /* 0.7: the place in the history, 0 the newest */
        static param_desc_t hd = {"UNDO", F_INT, 0, 0, 0, 0, 0};
        hd.min = (int16_t)-(int32_t)(hist_n + hist_r);
        hd.max = 0;
        xv[X_HPOS] = (int16_t)-(int32_t)hist_r;
        *valp = &xv[X_HPOS];
        return &hd;
    }
    case X_HCMP: xv[X_HCMP] = hist_cmp_on; *valp = &xv[X_HCMP]; break;
    case X_GMIDI: *valp = &song.g[G_MIDI]; break;
    case X_GTUNE: *valp = &song.g[G_TUNE]; break;
    case X_ELEV: *valp = &TSEL->p[P_LEVEL]; return &TP[P_LEVEL];
    case X_EPAN: *valp = &TSEL->p[P_PAN]; return &TP[P_PAN];
    case X_LPLEV: *valp = loop_sel() ? &lp_lvl[loop_sel() - 1u] : &lp_level; break;
    case X_LPQNT: *valp = &lp_quant; break;
    case X_LPSND: *valp = &lp_follow; break;
    case X_LPMUTE: xv[id] = loop_sel() && lp_mute >> (loop_sel() - 1u) & 1u; *valp = &xv[id]; break;
    case X_LPSOLO: xv[id] = loop_sel() && lp_solo == loop_sel(); *valp = &xv[id]; break;
    case X_LPPIT: xv[id] = loop_sel() ? lp_pit[loop_sel() - 1u] : 0; *valp = &xv[id]; break;
    case X_LPBPM: *valp = &song.g[G_BPM]; return &GP[G_BPM];
    case X_LPCLK: *valp = &song.g[G_CLOCK]; return &GP[G_CLOCK];
    case X_LPCNT: xv[id] = rec_count; *valp = &xv[id]; break;
    case X_LPAT: {                                    /* the bar it plays, or PLAY starts from (one bar: the beat) */
        static param_desc_t ad = {"PLACE", F_INT, 1, 1, 1, 0, 0};
        ad.max = (int16_t)(lp_n && lp_len ? lp_len / lp_unit() : 1u);
        xv[id] = (int16_t)(1u + (lp_n && lp_len ? lp_goes() / lp_unit() : 0u));
        *valp = &xv[id];
        return &ad;
    }
    case X_TSYS: xv[X_TSYS] = (int16_t)(tune_cfg.sys % TU_N); *valp = &xv[X_TSYS]; break;
    case X_TROOT: xv[X_TROOT] = (int16_t)(tune_cfg.root % 12u); *valp = &xv[X_TROOT]; break;
    case X_TA4: xv[X_TA4] = (int16_t)(440 + clamp(tune_cfg.a4, -40, 40)); *valp = &xv[X_TA4]; break;
    case X_MIN: xv[X_MIN] = (int16_t)(midi_in_ch % 17u); *valp = &xv[X_MIN]; break;
    case X_MOUT: xv[X_MOUT] = (int16_t)(1 + (midi_out_ch & 15u)); *valp = &xv[X_MOUT]; break;
    case X_MBEND: xv[X_MBEND] = (int16_t)(midi_bend % 26u); *valp = &xv[X_MBEND]; break;
    case X_MLOCAL: xv[X_MLOCAL] = !midi_local_off; *valp = &xv[X_MLOCAL]; break;
    case X_MPROG: xv[X_MPROG] = !midi_pc_off; *valp = &xv[X_MPROG]; break;
    case X_MCCO: xv[X_MCCO] = midi_cc_out != 0u; *valp = &xv[X_MCCO]; break;
    case X_MBRTH: xv[X_MBRTH] = (int16_t)(midi_breath % 3u); *valp = &xv[X_MBRTH]; break;
    case X_LPSYN:
    case X_ENG: {                                     /* (26.1) every synth that is there (graph_engines) */
        static param_desc_t ed = {"SYNTH", F_ENUM, 0, 0, 0, 0, 0};
        static const char *names[NENGINES];
        uint32_t i, n = 0, cur = (id == X_LPSYN ? loop_trk() : TSEL)->eng_req;
        for (i = 0; i < NENGINES; i++)
            if (eng_listed(ENG_ORDER[i], cur)) {
                if (ENG_ORDER[i] == cur)
                    xv[id] = (int16_t)n;
                names[n++] = eng_label(ENG_ORDER[i]);
            }
        ed.max = (int16_t)(n - 1u);
        ed.names = names;
        *valp = &xv[id];
        return &ed;
    }
    case X_QVAL:                                      /* (0.8) the selected step of the selected lane */
        xv[X_QVAL] = TSEL->ms[clamp(xv[X_QLANE], 1, 4) - 1][clamp(xv[X_QSTEP], 1, 16) - 1];
        *valp = &xv[X_QVAL];
        break;
    case X_LYSPLIT:
        if (layer_chan()) {                           /* 0.6, MULTI: no split; the knob is the layer's channel */
            static const param_desc_t ch = {"CH", F_INT, 1, 16, 2, 0, 0};
            *valp = &l->p[P_LYCH];
            return &ch;
        }
        *valp = &l->p[P_LYSPLIT];
        break;
    case X_LYLEVEL: *valp = &l->p[P_LEVEL]; break;
    case X_LYOCT: *valp = &l->p[P_LYOCT]; break;
    case X_LYPAN: *valp = &l->p[P_PAN]; break;
    case X_LYFILT: *valp = &l->p[P_TFLT]; break;
    case X_MSRC:
    case X_MDST:
    case X_MAMT: {                                    /* the slot's own values, the selected sound's */
        uint32_t pid = mx_pid((uint32_t)(clamp(xv[X_MSLOT], 1, (int32_t)MX_SLOTS) - 1)) + (id - X_MSRC);
        *valp = &TSEL->p[pid];
        return track_desc(TSEL, pid);
    }
    case X_FWAVE: case X_FMODE: case X_FRATIO: case X_FFINE: case X_FLEVEL: case X_FVEL: case X_FKSC: case X_FATK:
    case X_FDEC: case X_FSUS: case X_FREL: case X_FAMT: case X_FOUT: case X_FDTN: case X_FFIX: case X_FPEG:
    case X_FPTIM: {                                   /* FMX: the part's patch, the selected operator / connection */
        const fmx_patch_t *p = &fmx_cur[song.sel % NPART];
        const fmx_op_t *o = &p->op[clamp(xv[X_FOP], 1, 6) - 1];
        uint32_t to = (uint32_t)clamp(xv[X_FTO], 1, 6) - 1u, fr = (uint32_t)clamp(xv[X_FFROM], 1, 6) - 1u;
        static param_desc_t rd;
        int16_t v;
        switch (id) {
        case X_FWAVE: v = o->wave; break;
        case X_FMODE: v = (int16_t)(o->mode & 3u); break;
        case X_FRATIO: v = o->coarse; break;
        case X_FFINE: v = o->fine; break;
        case X_FLEVEL: v = o->level; break;
        case X_FVEL: v = o->vel; break;
        case X_FKSC: v = o->ksc; break;
        case X_FATK: case X_FDEC: case X_FSUS: case X_FREL: v = o->adsr[id - X_FATK]; break;
        case X_FAMT: v = p->mod[to][fr]; break;
        case X_FOUT: v = p->out[to]; break;
        case X_FDTN: v = (int16_t)((int32_t)o->dtn - 7); break;
        case X_FFIX: v = (int16_t)((o->mode & FXM_FIX) != 0u); break;
        case X_FPEG: v = (int16_t)((int32_t)p->peg - 64); break;
        default: v = p->ptime; break;
        }
        xv[id] = v;
        *valp = &xv[id];
        if (id == X_FRATIO && (o->mode & FXM_FIX)) {  /* FIX: the decade */
            rd = XD[X_FRATIO];
            rd.max = 3, rd.names = N_FFIXC;
            xv[id] = (int16_t)(o->coarse & 3u);
            return &rd;
        }
        if (id == X_FAMT && to == fr) {               /* an operator into itself: feedback */
            rd = XD[X_FAMT];
            rd.label = "FDBK";
            return &rd;
        }
        return &XD[id];
    }
    case X_PDON: xv[X_PDON] = pads_on(); *valp = &xv[X_PDON]; break;
    case X_PDCH: xv[X_PDCH] = (int16_t)pads_ch(); *valp = &xv[X_PDCH]; break;
    case X_PDLEV: *valp = &PADS->p[P_LEVEL]; break;
    case X_PDKIT: {                                   /* (its factory kits, by name) */
        static param_desc_t kd = {"KIT", F_ENUM, 0, 0, 0, 0, 0};
        static const char *names[32];
        uint32_t i, n = mod_missing(PADS->eng_req) ? 0u : ENGINES[PADS->eng_req]->npresets;
        for (i = 0; i < n && i < NELEM(names); i++)
            names[i] = preset_name(PADS->eng_req, i), names[i] += names[i][0] == 'K' && names[i][1] == 'I' && names[i][2] == 'T' && names[i][3] == ' ' ? 4u : 0u;
        if (!i)
            names[i++] = "NONE";
        kd.max = (int16_t)(i - 1u);
        kd.names = names;
        xv[X_PDKIT] = (int16_t)(PADS->preset < i ? PADS->preset : 0u);
        *valp = &xv[X_PDKIT];
        return &kd;
    }
    case X_LYSOUND: {
        uint32_t total;
        xv[X_LYSOUND] = (int16_t)layer_pos(&total);
        xd_sound.max = (int16_t)(total ? total - 1u : 0u);
        *valp = &xv[X_LYSOUND];
        return &xd_sound;
    }
    default:
        if (id >= X_COUNT) {
            *valp = 0;
            return 0;
        }
        *valp = &xv[id];
        break;
    }
    return &XD[id];
}

/* ui_input.c: a value of the synth's pages was turned to *vp */
UI_SMALL static void syn_changed(uint32_t id, int16_t *vp)
{
    switch (id) {
    case X_LYSOUND:
        layer_load((uint32_t)*vp);
        break;
    case X_LYSPLIT:
        if (layer_chan())                             /* (there it is its channel) */
            part_let_go(1);
        break;
    case X_PDON:
        if (mod_missing(PADS->eng_req)) {
            ui_message("ADD DRUM MACHINE");
            break;
        }
        if (loop_lent(2)) {
            ui_message("THE LOOP USES THEM");
            break;
        }
        part_let_go(2);
        PADS->p[P_PDMODE] = *vp ? PD_ON : PD_OFF;
        break;
    case X_PDCH:
        part_let_go(2);
        PADS->p[P_PDCH] = *vp;
        break;
    case X_PDKIT:
        if (loop_lent(2)) {
            ui_message("THE LOOP USES THEM");
            break;
        }
        apply_preset_to(PADS, (uint32_t)*vp);
        break;
    case X_LYMODE:
        part_let_go(1);                               /* (its notes came by another way: let them go) */
        ui_say("MODE ", N_LYMODE[clamp(*vp, 0, LY_LOOP)]);
        break;
    case X_LPMUTE:
        if (loop_sel()) {
            uint32_t b = 1u << (loop_sel() - 1u);
            fm1_irq_off();
            lp_mute = (uint16_t)(*vp ? lp_mute | b : lp_mute & ~b);
            lp_back |= (uint16_t)(*vp ? 0u : b);
            fm1_irq_on();
        }
        break;
    case X_LPSOLO:
        if (loop_sel()) {
            uint32_t was = lp_solo;
            fm1_irq_off();
            lp_solo = (uint8_t)(*vp ? loop_sel() : 0u);
            lp_back |= (uint16_t)(!was || was == lp_solo ? 0u : lp_solo ? 1u << (lp_solo - 1u) : ~(1u << (was - 1u)));
            fm1_irq_on();
        }
        break;
    case X_LPPIT:
        if (loop_sel())
            lp_pit[loop_sel() - 1u] = (int8_t)*vp;
        break;
    case X_LPAT:
        if (lp_n && lp_len)
            lp_seek(*vp - 1 - (int32_t)(lp_goes() / lp_unit()));
        break;
    case X_LPCNT:
        rec_count = *vp != 0;
        break;
    case X_LPSYN:
        if (loop_sel()) {
            uint32_t i, n = 0, e, at = (uint32_t)*vp;
            track_t *t = loop_own();
            for (i = 0; t && i < NENGINES; i++)
                if (eng_listed(e = ENG_ORDER[i], t->eng_req) && n++ == at) {
                    if (e != t->eng_req)
                        set_engine_of(t, e);
                    break;
                }
            ui.force = 1;
            break;
        }
        /* fall through */
    case X_ENG: {
        uint32_t i, n = 0, e;
        for (i = 0; i < NENGINES; i++)
            if (eng_listed(e = ENG_ORDER[i], TSEL->eng_req) && n++ == (uint32_t)*vp && e != TSEL->eng_req) {
                fav_at = -1;
                set_engine(e);
                break;
            }
        ui.force = 1;
        break;
    }
    case X_LYSWAP:
        if (*vp) {
            *vp = 0;
            layer_swap();
            ui_message("SOUNDS SWAPPED");
        }
        break;
    case X_MORPH:
        if (!syn_a.ok || !syn_b.ok)
            ui_message("SET A AND B FIRST");
        else if (syn_a.eng != syn_b.eng && (*vp < 64) != (trk[0].eng_req == syn_a.eng))
            ui_message("A / B: TWO ENGINES");
        syn_morph_apply(*vp);
        break;
    case X_SETA:
    case X_SETB:
        if (*vp) {
            *vp = 0;
            snap_take(id == X_SETA ? &syn_a : &syn_b, &trk[0]);
            xv[X_MORPH] = id == X_SETA ? 0 : 127;
            ui_message(id == X_SETA ? "A = THIS SOUND" : "B = THIS SOUND");
        }
        break;
    case X_MSLOT:
    case X_FOP:
    case X_FTO:
    case X_FFROM:
    case X_QLANE:
    case X_QSTEP:
        ui.force = 1;
        break;
    case X_QVAL:
        TSEL->ms[clamp(xv[X_QLANE], 1, 4) - 1][clamp(xv[X_QSTEP], 1, 16) - 1] = (int8_t)clamp(*vp, -8, 7);
        ui.force = 1;
        break;
    case X_TSYS:
    case X_TROOT:
    case X_TA4:                                       /* (0.9) the TUNING: the table again, saved with the settings */
        if (id == X_TSYS)
            tune_cfg.sys = (uint8_t)clamp(*vp, 0, TU_N - 1);
        else if (id == X_TROOT)
            tune_cfg.root = (uint8_t)clamp(*vp, 0, 11);
        else
            tune_cfg.a4 = (int8_t)clamp(*vp - 440, -40, 40);
        tune_build();
        settings_later = 1;
        break;
    case X_MIN:                                       /* (1.0) GLO > MIDI: the instrument's channels, kept with the settings */
    case X_MOUT:
        if (id == X_MIN) {
            midi_in_ch = (uint8_t)clamp(*vp, 0, 16);
            panic_req |= 1u;                          /* (notes held on the old channel(s): none stuck) */
        } else {
            midi_out_ch = (uint8_t)(clamp(*vp, 1, 16) - 1);
        }
        settings_later = 1;
        break;
    case X_MBEND:                                     /* (1.0) GLO > MIDI, MIDI 2: kept with the settings */
        midi_bend = (uint8_t)clamp(*vp, 0, 25);
        settings_later = 1;
        break;
    case X_MLOCAL:
        midi_local_off = !*vp;
        panic_req |= 1u;                              /* (a key held: none stuck) */
        settings_later = 1;
        break;
    case X_MPROG:
        midi_pc_off = !*vp;
        settings_later = 1;
        break;
    case X_MCCO:
        midi_cc_out = *vp != 0;
        settings_later = 1;
        break;
    case X_MBRTH:
        midi_breath = (uint8_t)clamp(*vp, 0, 2);
        part_ctl[0].exoff = 0;                        /* (full until the first breath; OFF: no cut left behind) */
        settings_later = 1;
        break;
    case X_QFILL:
        mseq_fill(TSEL, (uint32_t)clamp(xv[X_QLANE], 1, 4) - 1u, (uint32_t)clamp(*vp, 0, QF_N - 1));
        ui.force = 1;
        break;
    case X_FWAVE: case X_FMODE: case X_FRATIO: case X_FFINE: case X_FLEVEL: case X_FVEL: case X_FKSC: case X_FATK:
    case X_FDEC: case X_FSUS: case X_FREL: case X_FAMT: case X_FOUT: case X_FDTN: case X_FFIX: case X_FPEG:
    case X_FPTIM: {                                   /* FMX: into the part's patch (fmx_block rebuilds its own) */
        uint32_t tr = song.sel % NPART;
        fmx_patch_t *p = &fmx_cur[tr];
        fmx_op_t *o = &p->op[clamp(xv[X_FOP], 1, 6) - 1];
        uint32_t to = (uint32_t)clamp(xv[X_FTO], 1, 6) - 1u, fr = (uint32_t)clamp(xv[X_FFROM], 1, 6) - 1u;
        uint8_t u = (uint8_t)clamp(*vp, 0, 127);
        switch (id) {
        case X_FWAVE: o->wave = u; break;
        case X_FMODE: o->mode = (uint8_t)((o->mode & FXM_FIX) | (u % FXM_N)); break;
        case X_FRATIO: o->coarse = u; break;
        case X_FFINE: o->fine = u; break;
        case X_FLEVEL: o->level = u; break;
        case X_FVEL: o->vel = u; break;
        case X_FKSC: o->ksc = u; break;
        case X_FATK: case X_FDEC: case X_FSUS: case X_FREL: o->adsr[id - X_FATK] = u; break;
        case X_FAMT: p->mod[to][fr] = u; p->alg = 0; break;
        case X_FOUT: p->out[to] = u; p->alg = 0; break;
        case X_FDTN: o->dtn = (uint8_t)clamp(*vp + 7, 0, 14); break;
        case X_FFIX: o->mode = (uint8_t)((o->mode & 3u) | (*vp ? FXM_FIX : 0u)); o->coarse &= *vp ? 3u : 31u; break;
        case X_FPEG: p->peg = (uint8_t)clamp(*vp + 64, 0, 127); break;
        default: p->ptime = u; break;
        }
        if ((id == X_FAMT || id == X_FOUT) && TSEL->p[P_E1]) {   /* the routing changed: the template's off (ALG
                                                               * PAT), what it filled kept in the patch */
            uint32_t a = (uint32_t)TSEL->p[P_E1] - 1u, d, s;
            for (d = 0; d < FMX_NOP; d++) {
                for (s = 0; s < FMX_NOP; s++)
                    if (!((FMX_ALG[a][d] >> s) & 1u))
                        p->mod[d][s] = d == to && s == fr ? p->mod[d][s] : 0u;
                    else if (!p->mod[d][s] && !(d == to && s == fr))
                        p->mod[d][s] = s == d ? 60u : 100u;
                if (!(d == to && id == X_FOUT))
                    p->out[d] = (FMX_ALG[a][6] >> d) & 1u ? (p->out[d] ? p->out[d] : 100u) : 0u;
            }
            TSEL->p[P_E1] = 0;
        }
        fmx_dirty[tr] = 1;
        break;
    }
    case X_FSTORE:
        if (*vp) {
            *vp = 0;
            if (song.playing)
                ui_message("STOP THE SONG FIRST");
            else if (!fmx_bank_store)
                ui_message("NO FLASH");
            else if (fmx_bank_store((uint32_t)clamp(xv[X_FSLOT], 1, FM6_BANK_N) - 1u,
                                    (const uint8_t *)&fmx_cur[song.sel % NPART]))
                ui_message("STORE ERROR");
            else {
                char m[16];
                TSEL->p[P_E0] = (int16_t)(FMX_NFACTORY + (uint32_t)clamp(xv[X_FSLOT], 1, FM6_BANK_N) - 1u);
                fmx_slot_seen[song.sel % NPART] = (int16_t)(TSEL->p[P_E0] + 1);   /* (its patch: this one) */
                str_cpy(m, "STORED B", sizeof m);
                fmx_reload &= (uint8_t)~(1u << (song.sel % NPART));
                fmt_int(m + str_len(m), xv[X_FSLOT]);
                ui_message(m);
            }
        }
        break;
    case X_RNDGO:
        if (*vp) {
            *vp = 0;
            hist_commit();                            /* (0.7: the sound before it, a step: UNDO goes back) */
            syn_randomize();
            ui_message("RANDOM");
        }
        break;
    case X_HPOS: {                                    /* 0.7: left back, right forward */
        int32_t d = *vp - (int32_t)-(int32_t)hist_r;
        if (d)
            hist_step(d);
        ui_message(hist_r ? "UNDO" : "LATEST");
        break;
    }
    case X_HCMP:
        hist_compare(*vp != 0);
        break;
    case X_RNDBACK:
        if (*vp) {
            *vp = 0;
            if (syn_back.ok) {
                snap_put(&trk[0], &syn_back);
                ui_message("BACK");
            }
        }
        break;
    default:
        break;
    }
}

/* 26.1: a controller's transport (seq.c, CC 117..119): STOP, PLAY, REC as the FM-1's buttons, but PLAY only starts and
 * STOP only stops (<< and >>, CC 115 and 116, are PRESETS: seq.c ext_button) */
static void km_undo(int redo, int loop);
UI_SMALL static void ext_transport(void)
{
    uint32_t b;
    fm1_irq_off();
    b = ext_tr;
    ext_tr = 0;
    fm1_irq_on();
    if (!b)
        return;
    if ((b & 4u) && (song.playing || rec_wait)) {
        rec_wait = 0;
        transport_req = 2;
    } else if ((b & 8u) && !song.playing) {
        transport_req = 1;
    }
    if (b & 16u)
        rec_toggle();
    if (b & 96u)
        km_undo(b >> 6 & 1u, 1);                      /* (ui_keys.c) */
    ui.force = 1;
}

/* the pads not set up yet: the drum machine, on channel 10. A layer that was the pads (MULTI with it, before the pads had
 * a part of their own) becomes them, with what the loop holds for it */
UI_SMALL static void mpads_tick(void)
{
    track_t *l = &trk[1];
    int was = l->p[P_LYMODE] == LY_MULTI && l->eng_req == ENGI_DRUMS;
    uint32_t i;
    loop_tidy();
    if (!lp_n)                                        /* (a new loop: the keys first) */
        lp_sel = 0;
    else if (loop_track_page() && !loop_sel() && lp_n)     /* the newest, until ALGORITHM picks another */
        lp_sel = lp_n;
    if (PADS->p[P_PDMODE] != PD_NEW || mod_missing(ENGI_DRUMS))
        return;
    if (PADS->eng_req != ENGI_DRUMS)
        set_engine_of(PADS, ENGI_DRUMS);
    apply_preset_to(PADS, was && l->preset != PRESET_NONE ? l->preset : 0u);
    PADS->p[P_PDCH] = was ? (int16_t)layer_ch() : 10;
    PADS->p[P_LEVEL] = was ? l->p[P_LEVEL] : TP[P_LEVEL].def;
    PADS->p[P_PAN] = was ? l->p[P_PAN] : 0;
    PADS->p[P_TFLT] = was ? l->p[P_TFLT] : 0;
    if (was) {
        trk_all_off1(l);
        l->p[P_LYMODE] = LY_OFF;
        fm1_irq_off();
        for (i = 0; i < lp_cnt; i++)
            if (lp_part(&lp_ev[i]) == 1u)
                lp_ev[i].note &= 127u, lp_ev[i].pad = 1;
        lp_change = 1;
        fm1_irq_on();
    }
    PADS->p[P_PDMODE] = PD_ON;
}

/* once a UI frame: MIDI CC 20 moves MORPH */
UI_SMALL static void syn_tick(void)
{
    hist_poll();                                      /* (0.7) the sound's history */
    mpads_tick();
    ext_transport();
    int16_t r = syn_morph_req;
    uint32_t pc = midi_pc_req, total, b[FAV_N];
    if (pc) {                                         /* (1.0) a MIDI program change (bank: CC 0): the sound at that
                                                       * place in the PRESETS list (no favourites: the factory sounds
                                                       * in order, then the user presets) */
        midi_pc_req = 0;
        base_pos(&total);
        if (pc - 1u < total)
            preset_go(fav_list(b) + pc - 1u);
    }
    if (r >= 0) {
        syn_morph_req = -1;
        xv[X_MORPH] = r;
        syn_morph_apply(r);
    }
}

/* ui_draw.c, icons.c: a line of a list (icon < 0: none); what KNOB k (0..3) does, in a line */
UI_SMALL static void list_line(int32_t row, int lit, int32_t icon, const char *s, const char *right, int there);
UI_SMALL static void list_knob(int32_t row, uint32_t k, const char *s);
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c);
/* a track's sound as a line of a list: its synth's icon, its name, the synth */
UI_SMALL static void sound_line(int32_t row, const track_t *t, int lit, int there)
{
    const char *e = ENGINES[t->eng_req % NENGINES]->name;
    char nm[16];
    if (t->user && t->user <= UP_SLOTS && up_used(t->user - 1u))
        up_name(t->user - 1u, nm);
    else
        str_cpy(nm, preset_name(t->eng_req, t->preset), sizeof nm);
    list_line(row, lit, (int32_t)engine_icon(e), nm, e, there);
}
/* the LAYER pages: the two sounds, below them where on the keyboard each plays */
UI_SMALL static void graph_layer(void)
{
    const track_t *l = &trk[1];
    char c[16];
    uint32_t m = layer_mode(), i;
    int32_t sp = l->p[P_LYSPLIT] - 4, x;
    sound_line(0, TSEL == l ? &trk[0] : TSEL, 0, 1);
    sound_line(1, l, m != 0u, m != 0u);
    for (i = 0; i < 61u; i++) {                       /* the keys C2..C7 (36..96) */
        uint32_t note = 36u + i;
        int on2 = m == LY_LAYER || m >= LY_MULTI || (m == LY_SPLIT && (int32_t)note < sp);
        int on1 = m != LY_SPLIT || (int32_t)note >= sp;
        x = 26 + (int32_t)i * 7 / 2;
        cv_rect(x, 48, 2, 8, on1 ? C_HI : C_LINE);
        cv_rect(x, 62, 2, 8, on2 ? C_HI : C_LINE);
        if (note % 12u == 0u)
            cv_rect(x, 73, 1, 3, C_DIM);
    }
    cv_icon(6, 45, engine_icon(ENGINES[(TSEL == l ? &trk[0] : TSEL)->eng_req % NENGINES]->name), C_GRAY);
    cv_icon(6, 59, engine_icon(ENGINES[l->eng_req % NENGINES]->name), m ? C_GRAY : C_DIM);
    if (m == LY_MULTI) {                              /* 0.6: two parts, the layer on its channel */
        str_cpy(c, "MIDI CHANNEL ", sizeof c);
        fmt_int(c + str_len(c), (int32_t)layer_ch());
    }
    cv_text(6, 80, &FONT_S, m == LY_MULTI ? c : m == LY_SPLIT ? "FOR A MIDI KEYBOARD" : m == LY_LOOP ? "ONLY THE LOOP PLAYS IT" : "", C_GRAY);
}
/* the PADS page: a bank as it lies on a keyboard, each pad lit while its drum sounds */
UI_SMALL static void graph_pads(void)
{
    static const struct { const char *n; uint8_t note; } P[8] = {{"CLAP", 39}, {"HAT", 42}, {"OPEN", 46}, {"CRASH", 49}, {"KICK", 36}, {"RIM", 37}, {"SNARE", 38}, {"TOM", 45}};
    uint32_t i, k;
    char c[24];
    int on = pads_on();
    for (i = 0; i < 8u; i++) {
        int32_t x = 8 + (int32_t)(i & 3u) * 57, y = 4 + (int32_t)(i >> 2) * 44, lit = 0, w = 0;
        for (k = 0; k < NVOICE; k++)
            lit |= PADS->v[k].active && PADS->v[k].note == P[i].note;
        while (P[i].n[w])
            w++;
        cv_rr(x, y, 53, 40, on && lit ? C_HI : C_LINE);
        cv_text(x + (53 - w * 8) / 2, y + 12, &FONT_S, P[i].n, on && lit ? C_BLACK : on ? C_WHITE : C_DIM);
    }
    if (on) {
        str_cpy(c, "MIDI CHANNEL ", sizeof c);
        fmt_int(c + str_len(c), (int32_t)pads_ch());
    } else
        str_cpy(c, mod_missing(PADS->eng_req) ? "NO DRUM MACHINE" : "PADS OFF", sizeof c);
    cv_text(8, 98, &FONT_S, c, C_DIM);
}
UI_SMALL static void graph_morph(void)
{
    static const char *const AB[2] = {"A", "B"};
    uint32_t k;
    int32_t w = xv[X_MORPH] * 200 / 127;
    for (k = 0; k < 2u; k++) {
        const syn_snap_t *s = k ? &syn_b : &syn_a;
        if (!s->ok)
            list_knob((int32_t)k, k + 1u, k ? "THIS SOUND AS B" : "THIS SOUND AS A");
        else
            list_line((int32_t)k, 0, s->ok ? (int32_t)engine_icon(ENGINES[s->eng % NENGINES]->name) : -1, s->ok ? preset_name(s->eng, s->preset) : "EMPTY", AB[k], s->ok);
    }
    cv_text(6, 56, &FONT_S, "A", C_GRAY);
    cv_text(226, 56, &FONT_S, "B", C_GRAY);
    cv_rect(20, 63, 200, 2, C_LINE);
    cv_rect(20, 62, w, 4, TE_MID[0]);
    cv_rr(20 + w - 3, 53, 5, 22, C_HI);
}
/* 0.7, the graph of the UNDO page: the sound's steps, the newest on top, the one playing lit */
UI_SMALL static void graph_hist(void)
{
    uint32_t rows = 6u, k, total = hist_n + hist_r + 1u, now = hist_n;   /* index 0 the oldest; now: hist_cur */
    uint32_t top = total - 1u;
    if (hist_cmp_on) {
        list_line(0, 1, -1, "THE SOUND AS LOADED", "NOW", 1);
        list_knob(1, 1, "BACK TO YOUR EDITS");
        return;
    }
    if (top >= rows && now + rows / 2u < top)
        top = now + rows / 2u < rows - 1u ? rows - 1u : now + rows / 2u;
    for (k = 0; k < rows && k <= top; k++) {
        uint32_t i = top - k;
        const hist_t *h, *older;
        char lab[20], tag[8];
        if (i == now) {
            h = &hist_cur;
        } else if (i < now) {
            h = &hist[(hist_head + HIST_N - (now - i)) % HIST_N];
        } else {
            h = &hist[(hist_head + (i - now - 1u)) % HIST_N];
        }
        if (!i) {
            str_cpy(lab, "START", sizeof lab);
        } else {
            uint32_t j = i - 1u;
            older = j == now ? &hist_cur : j < now ? &hist[(hist_head + HIST_N - (now - j)) % HIST_N]
                                                   : &hist[(hist_head + (j - now - 1u)) % HIST_N];
            hist_label(older, h, lab, sizeof lab);
        }
        if (i == now)
            str_cpy(tag, hist_edited ? "EDITED" : "NOW", sizeof tag);
        else {
            tag[0] = i < now ? '-' : '+';
            fmt_int(tag + 1, (int32_t)(i < now ? now - i : i - now));
        }
        list_line((int32_t)k, i == now, -1, lab, tag, i <= now);
    }
}

/* the graph of the MATRIX page: the six slots, source > destination and amount, the one turned lit */
/* 0.8: a SHAPE into lane l of the MOD SEQ, over its LEN steps (SHIFT: one step to the left, INVRT: upside down) */
UI_SMALL static void mseq_fill(track_t *t, uint32_t l, uint32_t f)
{
    uint32_t i, len = (uint32_t)clamp(t->p[P_MSLEN], 1, 16);
    int8_t *q = t->ms[l % MSEQ_LANES], first = q[0];
    for (i = 0; i < len; i++) {
        int32_t v = q[i];
        switch (f) {
        case QF_UP: v = len > 1u ? -8 + (int32_t)(i * 15u / (len - 1u)) : 0; break;
        case QF_DOWN: v = len > 1u ? 7 - (int32_t)(i * 15u / (len - 1u)) : 0; break;
        case QF_TRI: {
            uint32_t h = (i * 2u * 15u + len / 2u) / len;   /* 0 .. 30 and back */
            v = (int32_t)(h <= 15u ? h : 30u - h) - 8;
            break;
        }
        case QF_SINE: v = (osc_sine(i * (0xFFFFFFFFu / len)) * 7 + 16383) / 32767; break;
        case QF_SQR: v = i < len / 2u ? 7 : -8; break;
        case QF_RND: v = (int32_t)(rng() >> 28) - 8; break;
        case QF_FLAT: v = 0; break;
        case QF_INV: v = clamp(-v, -8, 7); break;
        case QF_SHIFT: v = i + 1u < len ? q[i + 1u] : first; break;
        default: break;
        }
        q[i] = (int8_t)clamp(v, -8, 7);
    }
}
/* the MOD SEQ's pages: the selected lane large (the step being edited white, the one playing lit, past LEN dim), the
 * four lanes small below it */
UI_SMALL static void graph_mseq(void)
{
    const track_t *t = TSEL;
    uint32_t i, l, lane = (uint32_t)clamp(xv[X_QLANE], 1, 4) - 1u, st = (uint32_t)clamp(xv[X_QSTEP], 1, 16) - 1u;
    uint32_t len = (uint32_t)clamp(t->p[P_MSLEN], 1, 16), play = t->ms_step;
    int edit = cur_page()->id[0] == X_QLANE;
    cv_rect(6, 30, 228, 1, C_LINE);
    for (i = 0; i < MSEQ_STEPS; i++) {
        int32_t v = t->ms[lane][i], x = 8 + (int32_t)i * 14, h = v * 3;
        uint16_t c = i >= len ? C_DIM : i == play ? C_HI : C_GRAY;
        if (edit && i == st)
            c = C_WHITE;
        if (h >= 0)
            cv_rect(x, 30 - h, 11, h ? h : 1, c);
        else
            cv_rect(x, 31, 11, -h, c);
        if (edit && i == st)
            cv_rect(x, 56, 11, 2, C_WHITE);
    }
    for (l = 0; l < MSEQ_LANES; l++) {
        int32_t x0 = 6 + (int32_t)l * 58;
        char b[3] = {'S', (char)('1' + l), 0};
        cv_text(x0, 62, &FONT_S, b, l == lane ? C_HI : C_DIM);
        for (i = 0; i < MSEQ_STEPS; i++) {
            int32_t v = t->ms[l][i], x = x0 + 16 + (int32_t)i * 2;
            cv_rect(x, v >= 0 ? 70 - v : 71, 1, v >= 0 ? (v ? v : 1) : -v, i >= len ? C_DIM : l == lane ? C_HI : C_GRAY);
        }
    }
}
/* 26.1, FX: the four slots as they are wired: a box a slot with its number and its effect, bright when it does something. The
 * sound comes in on the left. LOOP, DUB: the yellow line is the FEEDBACK */
/* a layout's boxes: column 0..3 (in halves: 2 a column), row 0..6 (in thirds of the height, 3 the middle) */
static const uint8_t FXL_AT[FL_N][4][2] = {
    [FL_1234] = {{0, 3}, {2, 3}, {4, 3}, {6, 3}},   [FL_ALL] = {{3, 0}, {3, 2}, {3, 4}, {3, 6}},
    [FL_1_234] = {{1, 3}, {5, 1}, {5, 3}, {5, 5}},  [FL_123_4] = {{1, 1}, {1, 3}, {1, 5}, {5, 3}},
    [FL_12_34] = {{1, 1}, {5, 1}, {1, 5}, {5, 5}},  [FL_12_P34] = {{0, 3}, {3, 3}, {6, 1}, {6, 5}},
    [FL_P12_34] = {{0, 1}, {0, 5}, {3, 3}, {6, 3}}, [FL_1_P23_4] = {{0, 3}, {3, 1}, {3, 5}, {6, 3}},
    [FL_LOOP] = {{0, 3}, {2, 3}, {4, 3}, {6, 3}},   [FL_DUB] = {{0, 3}, {2, 3}, {4, 3}, {6, 3}},
};
/* who feeds whom: from slot (4: the sound) to slot (4: out), 0xFF the end */
static const uint8_t FXL_TO[FL_N][8][2] = {
    [FL_1234] = {{4, 0}, {0, 1}, {1, 2}, {2, 3}, {3, 4}, {0xFF}},
    [FL_ALL] = {{4, 0}, {4, 1}, {4, 2}, {4, 3}, {0, 4}, {1, 4}, {2, 4}, {3, 4}},
    [FL_1_234] = {{4, 0}, {0, 1}, {0, 2}, {0, 3}, {1, 4}, {2, 4}, {3, 4}, {0xFF}},
    [FL_123_4] = {{4, 0}, {4, 1}, {4, 2}, {0, 3}, {1, 3}, {2, 3}, {3, 4}, {0xFF}},
    [FL_12_34] = {{4, 0}, {4, 2}, {0, 1}, {2, 3}, {1, 4}, {3, 4}, {0xFF}},
    [FL_12_P34] = {{4, 0}, {0, 1}, {1, 2}, {1, 3}, {2, 4}, {3, 4}, {0xFF}},
    [FL_P12_34] = {{4, 0}, {4, 1}, {0, 2}, {1, 2}, {2, 3}, {3, 4}, {0xFF}},
    [FL_1_P23_4] = {{4, 0}, {0, 1}, {0, 2}, {1, 3}, {2, 3}, {3, 4}, {0xFF}},
    [FL_LOOP] = {{4, 0}, {0, 1}, {1, 2}, {2, 3}, {3, 4}, {0xFF}},
    [FL_DUB] = {{4, 0}, {0, 1}, {1, 2}, {2, 3}, {3, 4}, {0xFF}},
};
#define FXL_ROW(l) ((l) == FL_1234 || (l) == FL_LOOP || (l) == FL_DUB)   /* all four in a row: the pedals themselves */
#define FXL_W(l) (FXL_ROW(l) ? 56 : 72)
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c);   /* ui_frame.c */
static void fx_mini(uint32_t k, int32_t x, int32_t y, uint16_t c);
static void fx_mach(uint32_t k, int32_t x, int32_t y, int32_t h);     /* ui_panel.c */
UI_SMALL static void fxl_xy(uint32_t lay, uint32_t k, int32_t *x, int32_t *y)   /* the box's left, its middle row */
{
    *x = FXL_ROW(lay) ? 2 + (int32_t)k * 60 : FXL_AT[lay][k][0] * 28;
    *y = FXL_ROW(lay) ? 34 : 13 + FXL_AT[lay][k][1] * 12;
}
UI_SMALL static void graph_route(void)
{
    uint32_t lay = (uint32_t)clamp(song.g[G_FXLAY], 0, FL_N - 1), i, row = FXL_ROW(lay);
    for (i = 0; i < 8u && FXL_TO[lay][i][0] != 0xFF; i++) {   /* the cables: along, down or up in the middle, along */
        uint32_t a = FXL_TO[lay][i][0], b = FXL_TO[lay][i][1];
        int32_t x0 = 0, y0 = row ? 34 : 49, x1 = 239, y1 = y0, m;
        if (a < 4u)
            fxl_xy(lay, a, &x0, &y0), x0 += FXL_W(lay);
        if (b < 4u)
            fxl_xy(lay, b, &x1, &y1);
        m = a == 4u ? (x1 > 6 ? x1 - 5 : 0) : b == 4u ? (x0 < 233 ? x0 + 4 : 239) : (x0 + x1) / 2;
        cv_rect(x0, y0, m - x0 + 1, 2, C_GRAY);
        cv_rect(m, y0 < y1 ? y0 : y1, 2, (y0 < y1 ? y1 - y0 : y0 - y1) + 2, C_GRAY);
        cv_rect(m, y1, x1 - m, 2, C_GRAY);
    }
    if (lay == FL_LOOP || lay == FL_DUB) {            /* what goes round again */
        int32_t x0, x1, y;
        uint16_t c = song.g[G_FXFB] ? C_WHERE : C_DIM;
        fxl_xy(lay, 1, &x0, &y), fxl_xy(lay, lay == FL_LOOP ? 2 : 3, &x1, &y);
        x0 -= 3, x1 += 57;
        x1 = x1 > 238 ? 238 : x1;
        cv_rect(x0, 95, x1 - x0 + 2, 2, c);
        cv_rect(x0, y, 2, 96 - y, c);
        cv_rect(x1, y, 2, 97 - y, c);
        for (i = 0; i < 4u; i++)                      /* (it goes this way) */
            cv_rect((x0 + x1) / 2 - 2 + (int32_t)i, 96 - (int32_t)i, 1, 2 * i + 1, c);
    }
    for (i = 0; i < FX_SLOTS; i++) {
        int32_t x, y, h, ty = clamp(song.g[G_FXT(i)], 0, FT_N - 1), on = ty != FT_OFF && song.g[G_FXT(i) + 1u] && song.g[G_FXM(i)] != FM_BYPASS;
        int32_t mix = song.g[G_FXT(i) + 1u], hot = i == ui.hot_col && ui.hot_t;
        const char *s = N_FXT[ty];
        uint16_t ink = on ? C_BLACK : C_GRAY;
        fxl_xy(lay, i, &x, &y);
        if (row) {                                    /* the pedal with its knobs as they stand, its name, its MIX */
            if (ty == FT_OFF) {
                cv_rr(x + 5, 0, 46, 68, C_LINE), cv_rr(x + 6, 1, 44, 66, C_BLACK);
                cv_rect(x + 20, 33, 16, 2, C_DIM), cv_rect(x + 27, 26, 2, 16, C_DIM);
                s = "EMPTY";
            } else {
                cv_rect(x, 0, 56, 68, C_BLACK);
                fx_mach(i, x, 0, 68);
            }
            cv_text(x + 28 - text_w(&FONT_S, s) / 2, 69, &FONT_S, s, hot ? C_WHITE : on ? C_HI : C_DIM);
            if (ty != FT_OFF) {
                cv_rr(x + 4, 87, 48, 4, C_LINE);
                if (mix)
                    cv_rr(x + 4, 87, mix * 48 / 127, 4, hot ? C_WHITE : on ? C_HI : C_DIM);
            }
            continue;
        }
        h = lay == FL_ALL || lay == FL_1_234 || lay == FL_123_4 ? 22 : 40;   /* a small one: its colour, two knobs, its lamp, its name */
        cv_rr(x, y - h / 2 + 1, 72, h, hot ? C_WHITE : on ? TE_MID[0] : C_LINE);
        if (hot && on)                                /* (being turned: framed) */
            cv_rr(x + 1, y - h / 2 + 2, 70, h - 2, TE_MID[0]);
        if (ty == FT_OFF)
            cv_rr(x + 1, y - h / 2 + 2, 70, h - 2, C_BLACK);
        if (ty == FT_OFF)
            cv_rect(x + 31, y, 10, 2, C_DIM), cv_rect(x + 35, y - 4, 2, 10, C_DIM);
        else
            cv_text(x + 36 - text_w(&FONT_S, s) / 2, y + h / 2 - 16, &FONT_S, s, ink);
        cv_disc(x + 66, y - h / 2 + 6, 2, ty == FT_OFF ? C_BLACK : on ? C_HI : C_DIM);
        if (h == 40 && ty != FT_OFF)
            fx_mini(i, x + 20, y - 8, ink);
        cv_rect(x + 5, y + h / 2 - 2, 62, 2, C_BLACK);
        cv_rect(x + 5, y + h / 2 - 2, mix * 62 / 127, 2, hot ? C_WHITE : on ? C_HI : C_DIM);
    }
}
UI_SMALL static void graph_matrix(void)
{
    const track_t *t = TSEL;
    uint32_t k, sel = (uint32_t)clamp(xv[X_MSLOT], 1, (int32_t)MX_SLOTS) - 1u, k0 = sel / 6u * 6u;   /* (1.0: the six
                                                         * of the selected one: 1..6 or 7..12) */
    for (k = k0; k < k0 + 6u; k++) {
        uint32_t id = mx_pid(k);
        int32_t sr = clamp(t->p[id], 0, MS_NSRC - 1), ds = clamp(t->p[id + 1u], 0, MT_COUNT - 1), a = t->p[id + 2u];
        const param_desc_t *dd = track_desc(t, id + 1u);
        int on = sr && ds && a;
        uint16_t c = k == sel ? C_WHITE : on ? C_GRAY : C_DIM;
        char nb[3] = {k >= 9u ? '1' : (char)('1' + k), k >= 9u ? (char)('0' + k - 9u) : 0, 0}, val[12];
        const char *unit = 0;
        int32_t y = 2 + (int32_t)(k - k0) * 14;
        cv_text(k >= 9u ? 2 : 10, y, &FONT_S, nb, k == sel ? C_HI : C_DIM);   /* (1.0: 10..12 right-aligned) */
        cv_text(28, y, &FONT_S, N_MSRC[sr], c);
        cv_text(84, y, &FONT_S, ">", C_DIM);
        cv_text(98, y, &FONT_S, dd->names[ds], c);
        param_format(&TP[id + 2u], a, val, &unit);
        cv_text(176, y, &FONT_S, val, c);
        if (on) {                                     /* the amount as a bar from the middle */
            int32_t w = a * 24 / 64;
            cv_rect(w < 0 ? 228 + w : 228, y + 4, w < 0 ? -w : (w ? w : 1), 3, k == sel ? C_HI : C_GRAY);
        }
        cv_rect(228, y + 2, 1, 7, C_LINE);
    }
}
/* FMX's pages: the routing as a grid (rows: TO, columns: FROM; a square's size its amount; the diagonal feedback),
 * the output column, the operators' waves and ratios; the operator / connection being edited white */
UI_SMALL static void graph_fmx(void)
{
    const fmx_patch_t *p = &fmx_cur[song.sel % NPART];
    const fmx_eff_t *f = &fmx_eff[song.sel % NPART];
    uint32_t d, s, op = (uint32_t)clamp(xv[X_FOP], 1, 6) - 1u;
    uint32_t to = (uint32_t)clamp(xv[X_FTO], 1, 6) - 1u, fr = (uint32_t)clamp(xv[X_FFROM], 1, 6) - 1u;
    int route = cur_page()->id[0] == X_FTO;
    char b[8];
    for (s = 0; s < FMX_NOP; s++) {
        b[0] = (char)('1' + s), b[1] = 0;
        cv_text(26 + (int32_t)s * 12, 0, &FONT_S, b, route && s == fr ? C_WHITE : C_DIM);
    }
    cv_text(102, 0, &FONT_S, "OUT", C_DIM);
    for (d = 0; d < FMX_NOP; d++) {
        int32_t y = 13 + (int32_t)d * 12, a;
        const fmx_op_t *o = &p->op[d];
        uint16_t rc = (route ? d == to : d == op) ? C_WHITE : C_GRAY;
        b[0] = (char)('1' + d), b[1] = 0;
        cv_text(8, y - 1, &FONT_S, b, rc);
        for (s = 0; s < FMX_NOP; s++) {
            int32_t x = 26 + (int32_t)s * 12;
            uint32_t j, used = 0;
            a = 0;
            for (j = 0; j < f->n[d]; j++)             /* (what plays: the template if ALG is on) */
                if (f->src[d][j] == s)
                    used = 1, a = f->amt[d][j];
            cv_rect(x + 4, y + 4, 1, 1, C_LINE);
            if (used) {
                int32_t w = 2 + clamp(a, 0, 127) * 7 / 127;
                cv_rect(x + 5 - w / 2, y + 5 - w / 2, w, w, s == d ? TE_COL[1] : C_HI);
            }
            if (route && d == to && s == fr)
                cv_rect(x, y, 11, 1, C_WHITE), cv_rect(x, y + 10, 11, 1, C_WHITE), cv_rect(x, y, 1, 11, C_WHITE),
                    cv_rect(x + 10, y, 1, 11, C_WHITE);
        }
        a = (f->carriers >> d) & 1u ? f->outg[d] / 258 : 0;
        if (a)
            cv_rect(102, y + 3, 1 + a * 24 / 127, 5, route && d == to ? C_WHITE : C_HI);
        cv_text(136, y - 1, &FONT_S, N_FMX_WAVE[o->wave % FMX_NWAVE], rc);
        str_cpy(b, o->mode & FXM_FIX ? "F" : N_FRATIO[o->coarse & 31u], sizeof b);
        cv_text(186, y - 1, &FONT_S, b, rc);
        cv_text(214, y - 1, &FONT_S, N_FMX_MODE[(o->mode & 3u) % FXM_N], (o->mode & 3u) ? C_HI : C_DIM);
    }
}
UI_SMALL static uint32_t fmx_sig(void)
{
    const uint8_t *b = (const uint8_t *)&fmx_cur[song.sel % NPART];
    uint32_t i, h = 2166136261u;
    for (i = 0; i < sizeof(fmx_patch_t); i++)
        h = (h ^ b[i]) * 16777619u;
    return h ^ (uint32_t)xv[X_FOP] * 31u ^ (uint32_t)xv[X_FTO] * 37u ^ (uint32_t)xv[X_FFROM] * 41u;
}
UI_SMALL static uint32_t fxs_sig(void)
{
    uint32_t i, h = 0;
    for (i = 0; i < FXS_N; i++)
        h = h * 131u + (uint32_t)song.g[G_FXLAY + i];
    for (i = 0; i < FX_SLOTS; i++)
        h = h * 131u + (uint32_t)song.g[G_FXM(i)];
    return h;
}
UI_SMALL static uint32_t syn_sig(void)
{
    const track_t *l = &trk[1];
    return fxs_sig() * 37u +
           fmx_sig() + (uint32_t)l->eng_req * 131u + l->preset * 7u + l->user * 3u + (uint32_t)l->p[P_LYMODE] * 17u +
           (uint32_t)l->p[P_LYSPLIT] * 257u + (uint32_t)xv[X_MORPH] * 65537u + syn_a.ok * 11u + syn_b.ok * 13u +
           syn_a.eng * 101u + syn_b.eng * 103u + syn_a.preset * 107u + syn_b.preset * 109u + (uint32_t)xv[X_MSLOT] * 6007u +
           (hist_n * 31u + hist_r * 977u + hist_cmp_on * 7919u + hist_edited * 104729u + hist_head) * 2654435761u;
}
