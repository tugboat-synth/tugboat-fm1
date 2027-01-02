/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: the looper, as a loop pedal works; it keeps the notes, not the sound (a loop plays its
 * part: the instrument, or the sound it was recorded with, kept on trk[1], trk[3] or trk[2]: lp_part, ui_synth.c loop_keep).
 *   REC           stopped, no loop: armed; the first note starts the take, REC on the next "one" closes it: its length
 *                 is the loop and sets the tempo (seq.c ft_fit; up to LP_MAXBARS bars, 5 minutes). While the clock runs (PLAY, MIDI clock): the take
 *                 is whole bars at that tempo.
 *                 a loop: layers on top of it, until REC again. Every time is a layer.
 *   PLAY          the loop starts from its top / stops
 *   the pads, and MULTI's layer: what plays their channels is in the loop too, for them (LP_PAD, LP_PART)
 *   undo / redo   the last layer; a cleared loop comes back whole
 * loop_store.c keeps the loop over a power-off.
 * Included by seq.c (the audio side runs lp_block once a block); the UI reads, and asks through the functions at the end.
 * Time: LP_TPB ticks a beat; a free take counts blocks until it is closed. */
#define LP_TPB 192u
#define LP_BAR (4u * LP_TPB)
#define LP_MAX 1920u                         /* notes (project.c: 15 KB) */
#define LP_LAYERS 16u                        /* (the last one takes what comes after) */
#define LP_MAXBARS 160u                      /* 5 minutes at 128 BPM */
#define LP_ACT 16u
#define LP_PART 0x80u                        /* in a note: the MULTI layer plays it (trk[1]), not the instrument */
#define LP_PAD 0x100u                        /* .. the pads (trk[2]) */
#define LP_OTHER (LP_PART | LP_PAD)           /* .. both: the loop's own part (trk[3]) */
#define LP_OPEN 0x3FFFu                      /* d: its key is still down */
#define LP_END 0x7FFu                        /* next: the last of its beat */
typedef struct {                             /* 8 bytes */
    uint32_t t : 17, d : 14, fresh : 1;      /* start and length (lp_dur), in ticks; fresh: heard live just now, not again before the next time round */
    uint32_t note : 8, vel : 7, lay : 4, pad : 1, own : 1, next : 11;   /* pad: LP_PAD (lp_key); own: from the FM-1's own keys (voice.c
                                              * own_key); next: another note of the same beat (lp_head) */
} lp_ev_t;
_Static_assert(sizeof(lp_ev_t) == 8u && LP_MAX <= LP_END && LP_MAXBARS * LP_BAR < 1u << 17, "a note's 8 bytes");
#if defined(__PI32V2__)
extern lp_ev_t lp_ev[LP_MAX];                /* (project.c: where the projects were; not zeroed: lp_cnt says what there is) */
#else
static lp_ev_t lp_ev[LP_MAX];
#endif
#define LP_BEATS (LP_MAXBARS * 4u)
static uint16_t lp_head[LP_BEATS];           /* the first note of each beat of the loop, LP_END: none (lp_link) */
#define LP_OPENS 24u
static struct { uint32_t born; uint16_t i; } lp_open[LP_OPENS];   /* the notes whose key is down: when it went down (lp_clock, ft_t) */
static uint32_t lp_opens;
static uint32_t lp_fresh_at;                 /* the last note was recorded at */
static uint32_t ft_sh;                       /* a free take's times are in blocks >> this: 95 s and more fit 17 bits */
static volatile uint32_t lp_cnt;             /* events, the undone layers' too */
static volatile uint32_t lp_len;             /* the loop in ticks */
static volatile uint8_t lp_n, lp_top;        /* layers playing; layers kept (the ones above lp_n: undone) */
static volatile uint8_t lp_cleared;          /* layers a clear took away (redo) */
static volatile uint8_t lp_first;            /* the first take runs on the clock (not a free one: ft_on) */
static volatile uint8_t lp_full;             /* no room for more notes (the UI says so) */
static volatile uint8_t lp_change;           /* undo, redo, clear: end what the loop holds */
static volatile uint32_t lp_ms;              /* when the last layer was played (undo: the loop or the sound) */
static uint8_t lp_dub;                       /* this overdub has its layer already */
static uint32_t lp_a0, lp_last;              /* the clock at the loop's top; the last tick played */
static struct { uint32_t left; uint16_t note; uint8_t on, lay; } lp_act[LP_ACT];
/* a length: to the tick up to 42 beats, then to 16 ticks */
static uint32_t lp_dur(const lp_ev_t *e) { return e->d < 8192u ? e->d : 8192u + (e->d - 8192u) * 16u; }
static void lp_dur_set(lp_ev_t *e, uint32_t d)
{
    d = d < 1u ? 1u : d < 8192u ? d : 8192u + (d - 8192u) / 16u;
    e->d = d < LP_OPEN ? d : LP_OPEN - 1u;
}
static uint32_t lp_key(const lp_ev_t *e) { return e->note | (e->pad ? LP_PAD : 0u); }
static int16_t lp_lvl[LP_LAYERS] = {[0 ... LP_LAYERS - 1u] = 127};   /* each track's own level (LEVEL with the track chosen) */
#define LP_PITMAX 24u
static uint16_t lp_mute;                     /* the TRACK page: a bit a track: silent */
static int8_t lp_pit[LP_LAYERS];             /* .. each track's PITCH, in semitones */
static uint8_t lp_solo;                      /* .. SOLO: the track heard alone, 1 .. ; 0: all (not kept) */
static volatile uint16_t lp_back;            /* tracks heard again: what sounds there now starts (lp_block) */
static int32_t lp_lev(uint32_t l) { l %= LP_LAYERS; return lp_mute >> l & 1u || (lp_solo && lp_solo != l + 1u) ? 0 : lp_lvl[l]; }
static uint8_t lp_sel;                       /* the LOOP page: the track chosen (ALGORITHM), 1 .. lp_n; 0: the keys, LEVEL the whole loop's */
static uint8_t pads_used;                    /* a pad was played since power-on: that part is not lent to the loop */
static int16_t lp_level = 127, lp_quant;     /* the LOOP page: LEVEL; QUANT (LP_Q) */
static int16_t lp_follow;                    /* .. SOUND: 0 KEEP, what is recorded keeps its sound when another is chosen (ui_synth.c loop_keep); 1 NEW */
static const uint8_t LP_Q[] = {0, 96, 64, 48, 32, 24};   /* OFF 1/8 8T 1/16 16T 1/32 */

static uint32_t lay_live[2][4];              /* the notes held now on the layer's channel, on the pads' */
static int lay_has(uint32_t note) { return (note & LP_OTHER) != LP_OTHER && (lay_live[note & LP_PAD ? 1 : 0][(note >> 5) & 3u] >> (note & 31u)) & 1u; }
static track_t *lp_trk(uint32_t note) { return &trk[(note >> 7 & 3u) % NTRK]; }

/* which part plays a note: 0 the instrument, 1 trk[1], 2 trk[2], 3 trk[3] */
static uint32_t lp_part(const lp_ev_t *e) { return (e->pad ? 2u : 0u) + (e->note >> 7); }
static void lp_to(lp_ev_t *e, uint32_t k)
{
    e->note = (uint8_t)((e->note & 127u) | (k & 1u ? LP_PART : 0u));
    e->pad = k >> 1;
    if (k)
        e->own = 0;                          /* (loop_store.c: own with LP_PART is LP_PAD) */
}
_Static_assert(LP_LAYERS < LAY_N, "a gain a track");
static void lp_gains(int now)                /* once a block: the levels, glided (no zipper) */
{
    uint32_t i;
    for (i = 0; i < LP_LAYERS; i++) {
        int32_t to = (int32_t)lp_level * lp_lev(i) * 32767 / (127 * 127), d = to - lay_gain[i + 1u];
        lay_gain[i + 1u] = now || (d < 16 && d > -16) ? to : lay_gain[i + 1u] + d / 8;
    }
}

static int lp_empty(void) { return !lp_n; }
static uint32_t lp_clock(void) { return clk_beat * LP_TPB + clk_pos * LP_TPB / BEAT_U; }
static uint32_t lp_lat(void) { return REC_LAT * (uint32_t)song.g[G_BPM] / (BEAT_U / LP_TPB); }
static volatile uint32_t lp_from;            /* stopped: where PLAY starts (lp_seek); 0: the top */
static volatile int32_t lp_jump;             /* playing: ticks to go on (back: below 0), in time (lp_block) */
static uint32_t lp_pos(void)
{
    if (!lp_len)
        return 0;
    return song.playing ? (lp_clock() + lp_len - lp_a0 % lp_len) % lp_len : lp_from % lp_len;
}

static int lp_has(uint32_t note)             /* the loop holds this note now */
{
    uint32_t i;
    for (i = 0; i < LP_ACT; i++)
        if (lp_act[i].on && lp_act[i].note == note)
            return 1;
    return 0;
}
static void lp_off(track_t *t, uint32_t i)
{
    uint32_t n = lp_act[i].note;
    lp_act[i].on = 0;
    if (lp_has(n))
        return;
    if (n & LP_OTHER) {
        if (!lay_has(n))
            trk_note_off1(lp_trk(n), n & 127u);
        return;
    }
    if (!live_has(t, n))                     /* (a note a player holds goes on) */
        trk_note_off(t, n);
    seq_out_off(t, n);
}
static void lp_release(track_t *t)
{
    uint32_t i;
    for (i = 0; i < LP_ACT; i++)
        if (lp_act[i].on)
            lp_off(t, i);
}
static int lp_quiet(uint32_t note)           /* the part of a note is off now, or a player holds it there: it rests */
{
    uint32_t k = note >> 7 & 3u;
    return k == 3u ? 0 : lay_has(note) || !(k == 2u ? pads_on() || PADS->p[P_PDMODE] == PD_LOOP : layer_multi());
}
static uint32_t lp_pitched(const lp_ev_t *e)  /* its key with the track's PITCH: a drum stays, past the ends by octaves */
{
    int32_t k = (e->note & 127) + lp_pit[e->lay % LP_LAYERS];
    if (lp_part(e) == 2u && (PADS->p[P_PDMODE] != PD_LOOP || PADS->engine == ENGI_DRUMS))
        return e->note & 127u;
    while (k < 0)
        k += 12;
    while (k > 127)
        k -= 12;
    return (uint32_t)k;
}
static void lp_play(track_t *t, const lp_ev_t *e, uint32_t left)   /* left: how long it goes on */
{
    uint32_t i, k = 0, vel = lp_level && lp_lev(e->lay) ? e->vel : 0u, note = lp_key(e), key = lp_pitched(e);
    note = (note & ~127u) | key;
    if (!vel || (note & LP_OTHER ? lp_quiet(note) : live_has(t, note)))
        return;
    for (i = 0; i < LP_ACT; i++) {           /* the same note again, a free place, or the one that ends first */
        if (lp_act[i].on && lp_act[i].note == note) {
            k = i;
            break;
        }
        if (!lp_act[i].on ? lp_act[k].on : lp_act[k].on && lp_act[i].left < lp_act[k].left)
            k = i;
    }
    if (lp_act[k].on)
        lp_off(t, k);
    lp_act[k].note = (uint16_t)note;
    lp_act[k].left = left;
    lp_act[k].on = 1;
    lp_act[k].lay = e->lay;
    lay_tag = (uint8_t)(e->lay + 1u);
    if (note & LP_OTHER) {
        trk_note_on1(lp_trk(note), note & 127u, vel);
        lay_tag = 0;
        return;
    }
    own_key = e->own;
    trk_note_on(t, key, vel);
    own_key = 0;
    lay_tag = 0;
    vel = vel * (uint32_t)lp_level * (uint32_t)lp_lev(e->lay) / (127u * 127u);   /* (outside, a level is a velocity) */
    seq_out_on(t, key, vel ? vel : 1u);
}

/* ---- recording ---- */
static void lp_link1(uint32_t i)             /* note i into its beat */
{
    uint32_t b = lp_ev[i].t / LP_TPB % LP_BEATS;
    lp_ev[i].next = lp_head[b];
    lp_head[b] = (uint16_t)i;
}
static void lp_link(void)                    /* all of them (the loop has its length, or the notes moved) */
{
    uint32_t i;
    for (i = 0; i < LP_BEATS; i++)
        lp_head[i] = LP_END;
    for (i = lp_cnt; i--;)                   /* (each beat in the order they were played) */
        lp_link1(i);
}
static void lp_mix0(uint32_t l)              /* a new track: as played, and heard */
{
    lp_mute &= (uint16_t)~(1u << l);
    lp_pit[l] = 0;
    lp_solo = 0;
}
#if TUGBOAT_SYNTH
static int fx_kept(void)                     /* a song is on: a new sound leaves the effects alone. Cleared: its hold on them ends */
{
    if (!lp_n)
        song.g[G_FXKEEP] = 0;
    return song.g[G_FXKEEP];
}
#endif
static void lp_layer(void)                   /* a new layer: the undone ones are gone */
{
    uint32_t i, k = 0;
#if TUGBOAT_SYNTH
    (void)fx_kept();
#endif
    for (i = 0; i < lp_cnt; i++)
        if (lp_ev[i].lay < lp_n)
            lp_ev[k++] = lp_ev[i];
    if (lp_cnt != k) {
        lp_cnt = k;
        lp_link();
    }
    if (lp_n < LP_LAYERS)
        lp_mix0(lp_n), lp_lvl[lp_n++] = 127;
    lp_top = lp_n;
    lp_cleared = 0;
}
static void lp_end(lp_ev_t *e, uint32_t c)   /* its key came up at c */
{
    uint32_t i, d = 1;
    for (i = 0; i < lp_opens; i++)
        if (&lp_ev[lp_open[i].i] == e) {
            d = (c - lp_open[i].born) >> (ft_on ? ft_sh : 0u);
            for (lp_opens--; i < lp_opens; i++)   /* (the oldest stays first) */
                lp_open[i] = lp_open[i + 1u];
            break;
        }
    lp_dur_set(e, lp_len && d > lp_len ? lp_len : d);
}
static int lp_recording(void) { return ft_on || (song.rec && song.playing); }
static void lp_note_on(uint32_t note, uint32_t vel)
{
    lp_ev_t *e;
    uint32_t c = ft_on ? ft_t : lp_clock();
    int32_t at;
    if (!lp_recording())
        return;
    if (!lp_dub) {
        lp_dub = 1;
        if (!lp_n) {                         /* the first take */
            lp_len = 0;
            if (!ft_on) {                    /* on the clock: from the top of this bar */
                lp_first = 1;
                lp_a0 = c < lp_lat() ? 0u : (c - lp_lat() + LP_BAR / 8u) / LP_BAR * LP_BAR;
            }
        }
        lp_layer();
    }
    lp_ms = fm1_ms;
    if (lp_cnt >= LP_MAX) {
        lp_full = 1;
        return;
    }
    at = ft_on ? (int32_t)c : (int32_t)(c - lp_a0) - (int32_t)lp_lat();
    if (at < 0 && c < lp_lat())
        at = 0;                              /* (the note that started the loop: its top) */
    if (lp_len)
        at = (at + (int32_t)lp_len) % (int32_t)lp_len;
    if (at < 0)
        at = 0;
    if (ft_on) {
        while ((uint32_t)at >> ft_sh > 0x1FFFFu) {   /* a long take: every time in steps twice as wide */
            uint32_t i;
            for (i = 0; i < lp_cnt; i++) {
                lp_ev[i].t >>= 1;
                if (lp_ev[i].d != LP_OPEN)
                    lp_dur_set(&lp_ev[i], lp_dur(&lp_ev[i]) / 2u);
            }
            ft_sh++;
        }
        at >>= ft_sh;
    }
    if (lp_opens == LP_OPENS)                /* (more keys than hands) */
        lp_end(&lp_ev[lp_open[0].i], c);
    lp_open[lp_opens].born = c;
    lp_open[lp_opens++].i = (uint16_t)lp_cnt;
    lp_fresh_at = c;
    e = &lp_ev[lp_cnt];
    e->t = (uint32_t)at & 0x1FFFFu;
    e->d = LP_OPEN;
    e->note = note & 255u;
    e->vel = vel ? vel & 127u : 1u;
    e->lay = (lp_n - 1u) & 15u;
    e->fresh = 1;
    e->pad = (note & LP_PAD) != 0u;
    e->own = own_key && !(note & LP_OTHER);
    if (lp_len)
        lp_link1(lp_cnt);
    lp_cnt++;
}
static void lp_note_off(uint32_t note)
{
    uint32_t i = lp_opens, c = ft_on ? ft_t : lp_clock();
    while (i--)
        if (i < lp_opens && lp_key(&lp_ev[lp_open[i].i]) == note)
            lp_end(&lp_ev[lp_open[i].i], c);
}
static void lp_end_all(uint32_t c)
{
    while (lp_opens)
        lp_end(&lp_ev[lp_open[lp_opens - 1u].i], c);
}

/* the free take ends here, T blocks long: the loop */
static void lp_close_free(uint32_t T, uint32_t bars)
{
    uint32_t i, len = bars * LP_BAR, k;
    lp_end_all(T);
    k = (uint32_t)((((uint64_t)len << 28) + (T >> ft_sh) - 1u) / (T >> ft_sh));   /* ticks a step (at most 2.3), rounded up: a note on a tick stays on it */
    for (i = 0; i < lp_cnt; i++) {
        uint32_t t = (uint32_t)((uint64_t)lp_ev[i].t * k >> 28), d = (uint32_t)((uint64_t)lp_dur(&lp_ev[i]) * k >> 28);
        lp_ev[i].t = t < len ? t : 0u;       /* (played as REC was pressed: the top) */
        lp_dur_set(&lp_ev[i], d < len ? d : len);
        lp_ev[i].fresh = 0;
    }
    lp_link();
    lp_len = len;
    lp_a0 = 0;
    lp_dub = 0;
}
static void lp_drop(void)                    /* a take that was no loop */
{
    lp_cnt = 0;
    lp_n = lp_top = 0;
    lp_len = 0;
    lp_dub = lp_first = 0;
    lp_opens = ft_sh = 0;
    lp_from = 0;
    lp_jump = 0;
}
/* the take on the clock ends: whole bars, the nearest (REC a little late or early: the same loop) */
static void lp_close_bars(uint32_t c)
{
    uint32_t i, T = (int32_t)(c - lp_a0) > 0 ? c - lp_a0 : 0u, bars = (T + LP_BAR / 2u) / LP_BAR;   /* (0: before its first bar) */
    bars = bars < 1u ? 1u : bars > LP_MAXBARS ? LP_MAXBARS : bars;
    lp_end_all(c);
    lp_len = bars * LP_BAR;
    for (i = 0; i < lp_cnt; i++) {
        lp_ev[i].fresh = (int32_t)(T - lp_lat() - lp_ev[i].t) < (int32_t)(lp_len / 2u);   /* (long ago: it plays when its time comes round) */
        lp_ev[i].t = lp_ev[i].t % lp_len;
        if (lp_dur(&lp_ev[i]) > lp_len)
            lp_dur_set(&lp_ev[i], lp_len);
    }
    lp_link();
    lp_first = 0;
    lp_dub = 0;
    ft_bars = (uint8_t)bars;
}
/* the transport stopped (the clock still where it was) */
static void lp_stop(track_t *t)
{
    lp_from = 0;
    lp_jump = 0;
    if (lp_first)
        lp_close_bars(lp_clock());
    lp_end_all(lp_clock());
    lp_dub = 0;
    lp_release(t);
}
static uint8_t lp_chase;                     /* PLAY from inside the loop: lp_catch first */
static void lp_start(void)                   /* .. starts: the loop from its top */
{
    uint32_t i;
    for (i = 0; i < lp_cnt; i++)
        lp_ev[i].fresh = 0;
    lp_a0 = lp_len ? (lp_len - lp_from % lp_len) % lp_len : 0u;
    lp_last = 0xFFFFFFFFu;
    lp_chase = lp_from != 0u;
    lp_from = 0;
}
/* the loop goes on somewhere else: the notes that sound there, as long as they still have */
static void lp_catch(track_t *t, uint32_t pos, uint32_t which)   /* which: a bit a track */
{
    uint32_t i;
    for (i = 0; i < lp_cnt; i++) {
        const lp_ev_t *e = &lp_ev[i];
        uint32_t d = pos >= e->t ? pos - e->t : pos + lp_len - e->t, n = lp_dur(e);
        if (e->lay < lp_n && which >> e->lay & 1u && !e->fresh && e->d != LP_OPEN && d && n > d + LP_TPB / 4u)
            lp_play(t, e, n - d);
    }
}

/* once a block */
static void lp_block(track_t *t)
{
    uint32_t c, i, a, k, q = LP_Q[(uint32_t)lp_quant % sizeof LP_Q];
    if (lp_change) {
        lp_change = 0;
        lp_release(t);
    }
    lp_gains(0);
    if (!song.playing)
        return;
    c = lp_clock();
    if (lp_first && (!song.rec || (int32_t)(c - lp_a0) >= (int32_t)(LP_MAXBARS * LP_BAR)))   /* (the first note a little early: its bar is still to come) */ {
        lp_close_bars(c);
        song.rec = 0;
    } else if (!song.rec && lp_dub) {        /* REC again: the layer is done */
        lp_end_all(c);
        lp_dub = 0;
    }
    if (!lp_len || lp_first) {
        lp_last = c;
        return;
    }
    if (lp_jump) {                           /* (whole bars, or beats: it stays in time) */
        int32_t j = lp_jump % (int32_t)lp_len;
        lp_jump = 0;
        lp_release(t);
        lp_end_all(c);
        for (i = 0; i < lp_cnt; i++)
            lp_ev[i].fresh = 0;
        lp_a0 = (lp_a0 % lp_len + lp_len + lp_len - (uint32_t)(j + (int32_t)lp_len)) % lp_len;
        lp_chase = 1;
    }
    if (lp_chase) {
        lp_chase = 0;
        lp_back = 0;
        lp_catch(t, lp_pos(), ~0u);
    } else if (lp_back) {
        k = lp_back;
        lp_back = 0;
        lp_catch(t, lp_pos(), k);
    }
    if (c - lp_last > LP_TPB)                /* (a start, a jump of the clock) */
        lp_last = c - 1u;
    for (a = lp_last + 1u; (int32_t)(c - a) >= 0; a++) {
        uint32_t pos = (a + lp_len - lp_a0 % lp_len) % lp_len, from, n;
        for (i = 0; i < LP_ACT; i++)
            if (lp_act[i].on && !--lp_act[i].left)
                lp_off(t, i);
        if ((int32_t)(a - lp_fresh_at) <= (int32_t)lp_len) {   /* half the loop after a note was played: from now on it is the loop's */
            uint32_t h = (pos + lp_len / 2u) % lp_len;
            for (i = lp_head[h / LP_TPB]; i != LP_END; i = lp_ev[i].next)
                if (lp_ev[i].t == h)
                    lp_ev[i].fresh = 0;
        }
        if (q) {                             /* a line of the grid .. */
            uint32_t line = pos / q, r = pos - line * q;
            if (r)
                continue;
            from = (line * q + lp_len - q / 2u) % lp_len;   /* .. and the notes nearest to it */
        } else
            from = pos;
        n = from / LP_TPB;                   /* the beat they are in, and the next when they reach over its end (q: at most half a beat) */
        for (k = 0; k < 2u; k++) {
            for (i = lp_head[n]; i != LP_END; i = lp_ev[i].next) {
                lp_ev_t *e = &lp_ev[i];
                uint32_t d = e->t >= from ? e->t - from : e->t + lp_len - from;
                if (d >= (q ? q : 1u) || e->lay >= lp_n || e->d == LP_OPEN || e->fresh)   /* (QUANT may move it on by half a step: not twice) */
                    continue;
                lp_play(t, e, lp_dur(e));
            }
            if (from % LP_TPB + (q ? q : 1u) <= LP_TPB)
                break;
            n = (n + 1u) % (lp_len / LP_TPB);
        }
    }
    lp_last = c;
}

/* ---- the UI ---- */
static uint32_t lp_unit(void) { return lp_len > LP_BAR ? LP_BAR : LP_TPB; }
static uint32_t lp_goes(void)                /* where it is, a jump still to come counted */
{
    int32_t len = (int32_t)lp_len;
    return lp_len ? (uint32_t)((((int32_t)lp_pos() + (song.playing ? lp_jump : 0)) % len + len) % len) : 0u;
}
static int lp_seek(int32_t n)                /* n steps on: bars, or beats in a loop of one */
{
    int32_t st = (int32_t)lp_unit(), len = (int32_t)lp_len, p;
    if (!lp_len || !lp_n || lp_first || ft_on)
        return 0;
    if (song.playing) {
        fm1_irq_off();
        lp_jump = (lp_jump + n * st) % len;
        fm1_irq_on();
    } else {
        p = ((int32_t)lp_from / st + n) * st % len;
        lp_from = (uint32_t)(p < 0 ? p + len : p);
    }
    return 1;
}
#define LP_WAS_SOLO 0x80u                    /* lp_home: it was heard alone */
static uint8_t lp_home[LP_LAYERS];           /* an undone layer's place before it went, 0 .. */
static uint8_t lp_ins;                       /* the last redo put a layer back before others: its number, 1 ..; 0: no */
/* layer l becomes z (l < z), those between go one down; up: z becomes l, those between go one up */
static void lp_shift(uint32_t l, uint32_t z, int up)
{
    uint32_t i, k, from = up ? z : l, to = up ? l : z, mute = lp_mute, solo = lp_solo;
    int16_t lvl = lp_lvl[from];
    int8_t pit = lp_pit[from];
    for (i = 0; i < lp_cnt; i++) {
        k = lp_ev[i].lay;
        if (k >= l && k <= z)
            lp_ev[i].lay = (k == from ? to : up ? k + 1u : k - 1u) & 15u;
    }
    for (k = from; k != to; k = up ? k - 1u : k + 1u) {
        uint32_t n = up ? k - 1u : k + 1u;
        lp_lvl[k] = lp_lvl[n], lp_pit[k] = lp_pit[n];
        mute = (mute & ~(1u << k)) | ((uint32_t)lp_mute >> n & 1u) << k;
        if (lp_solo == n + 1u)
            solo = k + 1u;
    }
    lp_lvl[to] = lvl, lp_pit[to] = pit;
    lp_mute = (uint16_t)((mute & ~(1u << to)) | ((uint32_t)lp_mute >> from & 1u) << to);
    lp_solo = (uint8_t)(lp_solo == from + 1u ? 0u : solo);
    lp_change = 1;                           /* (what sounds has the old numbers: it starts again with the new) */
    lp_back = 0xFFFFu;
}
static int lp_take_off(uint32_t l)           /* layer l goes: it becomes the last, and that is undone */
{
    uint32_t n = lp_n, alone = lp_solo == l + 1u;
    if (l >= n)
        return 0;
    fm1_irq_off();
    song.rec = 0;
    if (lp_first)
        lp_close_bars(lp_clock());
    lp_end_all(lp_clock());
    lp_dub = 0;
    if (l + 1u < n)
        lp_shift(l, n - 1u, 0);
    lp_home[n - 1u] = (uint8_t)(l | (alone ? LP_WAS_SOLO : 0u));
    if (alone)                               /* (or nothing would be heard) */
        lp_solo = 0, lp_back = 0xFFFFu;
    lp_n--;
    lp_cleared = 0;
    lp_change = 1;
    fm1_irq_on();
    return 1;
}
static int lp_undo(void) { return lp_n && lp_take_off(lp_n - 1u); }   /* the last layer goes */
static int lp_forget(void)                   /* the undone layers are gone: their sounds are needed */
{
    uint32_t i, k = 0;
    if (lp_top <= lp_n || lp_recording())
        return 0;
    fm1_irq_off();
    for (i = 0; i < lp_cnt; i++)
        if (lp_ev[i].lay < lp_n)
            lp_ev[k++] = lp_ev[i];
    lp_cnt = k;
    lp_link();
    lp_top = lp_n;
    lp_cleared = 0;
    fm1_irq_on();
    return 1;
}
static int lp_redo(void)
{
    uint32_t l = lp_cleared ? lp_cleared - 1u : lp_n, to = l;
    lp_ins = 0;
    if (lp_n >= lp_top || lp_dub)
        return 0;
    fm1_irq_off();
    if (!lp_cleared && (lp_home[l] & 15u) < l) {
        to = lp_home[l] & 15u;
        lp_shift(to, l, 1);
        lp_ins = (uint8_t)(to + 1u);
    }
    lp_n = (uint8_t)(l + 1u);
    if (lp_home[l] & LP_WAS_SOLO && !lp_solo)   /* (another one soloed meanwhile stays) */
        lp_solo = (uint8_t)(to + 1u);
    lp_cleared = 0;
    fm1_irq_on();
    return 1;
}
static void lp_clear(void)
{
    uint8_t n = lp_n;
    if (!n)
        return;
    lp_undo();
    fm1_irq_off();
    lp_n = 0;
    lp_cleared = n;
    fm1_irq_on();
}
