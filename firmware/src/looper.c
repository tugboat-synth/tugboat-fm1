/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: the looper, as a loop pedal works; it keeps the notes, not the sound (a loop plays the sound chosen now).
 *   REC           stopped, no loop: armed; the first note starts the take, REC on the next "one" closes it: its length
 *                 is the loop and sets the tempo (1, 2, 4 or 8 bars). While the clock runs (PLAY, MIDI clock): the take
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
#define LP_MAX 512u                          /* notes */
#define LP_LAYERS 16u                        /* (the last one takes what comes after) */
#define LP_MAXBARS 16u
#define LP_ACT 16u
#define LP_PART 0x80u                        /* in a note: the MULTI layer plays it (trk[1]), not the instrument */
#define LP_PAD 0x100u                        /* .. the pads (trk[2]) */
#define LP_OTHER (LP_PART | LP_PAD)
#define LP_OPEN 0xFFFFu                      /* its key is still down */
typedef struct {
    uint16_t t, d;                           /* start and length, in ticks */
    uint16_t born;                           /* recorded at (lp_clock) */
    uint8_t note, vel, lay;
    uint8_t fresh : 1, own : 1, pad : 1;     /* pad: LP_PAD (lp_key); fresh: heard live just now, not again before the next time round; own: from
                                              * the FM-1's own keys (voice.c own_key) */
} lp_ev_t;
static lp_ev_t lp_ev[LP_MAX];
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
static struct { uint16_t note, left; uint8_t on; } lp_act[LP_ACT];
static uint32_t lp_key(const lp_ev_t *e) { return e->note | (e->pad ? LP_PAD : 0u); }
static int16_t lp_level = 127, lp_quant;     /* the LOOP page: LEVEL; QUANT (LP_Q) */
static const uint8_t LP_Q[] = {0, 96, 64, 48, 32, 24};   /* OFF 1/8 8T 1/16 16T 1/32 */

static uint32_t lay_live[2][4];              /* the notes held now on the layer's channel, on the pads' */
static int lay_has(uint32_t note) { return (lay_live[note & LP_PAD ? 1 : 0][(note >> 5) & 3u] >> (note & 31u)) & 1u; }
static track_t *lp_trk(uint32_t note) { return &trk[note & LP_PAD ? 2 : 1]; }

static int lp_empty(void) { return !lp_n; }
static uint32_t lp_clock(void) { return clk_beat * LP_TPB + clk_pos * LP_TPB / BEAT_U; }
static uint32_t lp_lat(void) { return REC_LAT * (uint32_t)song.g[G_BPM] / (BEAT_U / LP_TPB); }
static uint32_t lp_pos(void) { return lp_len ? (lp_clock() - lp_a0) % lp_len : 0u; }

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
static void lp_play(track_t *t, const lp_ev_t *e)
{
    uint32_t i, k = 0, vel = (uint32_t)e->vel * (uint32_t)lp_level / 127u, note = lp_key(e);
    if (!vel || (note & LP_OTHER ? !(note & LP_PAD ? pads_on() : layer_multi()) || lay_has(note) : live_has(t, note)))   /* (off: their notes rest) */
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
    lp_act[k].left = e->d;
    lp_act[k].on = 1;
    if (note & LP_OTHER) {
        trk_note_on1(lp_trk(note), note & 127u, vel);
        return;
    }
    own_key = e->own;
    trk_note_on(t, e->note, vel);
    own_key = 0;
    seq_out_on(t, e->note, vel);
}

/* ---- recording ---- */
static void lp_layer(void)                   /* a new layer: the undone ones are gone */
{
    uint32_t i, k = 0;
    for (i = 0; i < lp_cnt; i++)
        if (lp_ev[i].lay < lp_n)
            lp_ev[k++] = lp_ev[i];
    lp_cnt = k;
    if (lp_n < LP_LAYERS)
        lp_n++;
    lp_top = lp_n;
    lp_cleared = 0;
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
    e = &lp_ev[lp_cnt];
    e->t = (uint16_t)(at < 0 ? 0 : at);
    e->d = LP_OPEN;
    e->born = (uint16_t)c;
    e->note = (uint8_t)note;
    e->vel = (uint8_t)(vel ? vel : 1u);
    e->lay = (uint8_t)(lp_n - 1u);
    e->fresh = 1;
    e->pad = (note & LP_PAD) != 0u;
    e->own = own_key && !(note & LP_OTHER);
    lp_cnt++;
}
static void lp_end(lp_ev_t *e, uint32_t c)   /* its key came up at c */
{
    uint32_t d = (uint16_t)(c - e->born);
    if (lp_len && d > lp_len)
        d = lp_len;
    e->d = (uint16_t)(d < 1u ? 1u : d >= LP_OPEN ? LP_OPEN - 1u : d);
}
static void lp_note_off(uint32_t note)
{
    uint32_t i = lp_cnt, c = ft_on ? ft_t : lp_clock();
    while (i--)
        if (lp_ev[i].d == LP_OPEN && lp_key(&lp_ev[i]) == note)
            lp_end(&lp_ev[i], c);
}
static void lp_end_all(uint32_t c)
{
    uint32_t i;
    for (i = 0; i < lp_cnt; i++)
        if (lp_ev[i].d == LP_OPEN)
            lp_end(&lp_ev[i], c);
}

/* the free take ends here, T blocks long: the loop */
static void lp_close_free(uint32_t T, uint32_t bars)
{
    uint32_t i, len = bars * LP_BAR;
    lp_end_all(T);
    for (i = 0; i < lp_cnt; i++) {
        uint32_t d = lp_ev[i].d * len / T;
        lp_ev[i].t = (uint16_t)(lp_ev[i].t * len / T % len);
        lp_ev[i].d = (uint16_t)(d ? d : 1u);
        lp_ev[i].fresh = 0;
    }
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
}
/* the take on the clock ends: whole bars, the nearest (REC a little late or early: the same loop) */
static void lp_close_bars(uint32_t c)
{
    uint32_t i, T = (int32_t)(c - lp_a0) > 0 ? c - lp_a0 : 0u, bars = (T + LP_BAR / 2u) / LP_BAR;   /* (0: before its first bar) */
    bars = bars < 1u ? 1u : bars > LP_MAXBARS ? LP_MAXBARS : bars;
    lp_end_all(c);
    lp_len = bars * LP_BAR;
    for (i = 0; i < lp_cnt; i++) {
        lp_ev[i].t = (uint16_t)(lp_ev[i].t % lp_len);
        if (lp_ev[i].d > lp_len)
            lp_ev[i].d = (uint16_t)lp_len;
    }
    lp_first = 0;
    lp_dub = 0;
    ft_bars = (uint8_t)bars;
}
/* the transport stopped (the clock still where it was) */
static void lp_stop(track_t *t)
{
    if (lp_first)
        lp_close_bars(lp_clock());
    lp_end_all(lp_clock());
    lp_dub = 0;
    lp_release(t);
}
static void lp_start(void)                   /* .. starts: the loop from its top */
{
    lp_a0 = 0;
    lp_last = 0xFFFFFFFFu;
}

/* once a block */
static void lp_block(track_t *t)
{
    uint32_t c, i, a, q = LP_Q[(uint32_t)lp_quant % sizeof LP_Q];
    if (lp_change) {
        lp_change = 0;
        lp_release(t);
    }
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
    if (c - lp_last > LP_TPB)                /* (a start, a jump of the clock) */
        lp_last = c - 1u;
    for (a = lp_last + 1u; (int32_t)(c - a) >= 0; a++) {
        uint32_t pos = (a + lp_len - lp_a0 % lp_len) % lp_len, from;
        for (i = 0; i < LP_ACT; i++)
            if (lp_act[i].on && !--lp_act[i].left)
                lp_off(t, i);
        if (q) {                             /* a line of the grid .. */
            uint32_t k = pos / q, r = pos - k * q;
            if (r)
                continue;
            from = (k * q + lp_len - q / 2u) % lp_len;   /* .. and the notes nearest to it */
        } else
            from = pos;
        for (i = 0; i < lp_cnt; i++) {
            lp_ev_t *e = &lp_ev[i];
            uint32_t d = e->t >= from ? e->t - from : e->t + lp_len - from;
            if (d >= (q ? q : 1u) || e->lay >= lp_n || e->d == LP_OPEN)
                continue;
            if (e->fresh) {                  /* (QUANT may move it on by half a step: not twice) */
                if ((uint16_t)(a - e->born) < lp_len / 2u)
                    continue;
                e->fresh = 0;
            }
            lp_play(t, e);
        }
    }
    lp_last = c;
}

/* ---- the UI ---- */
static int lp_undo(void)                     /* the last layer goes */
{
    if (!lp_n)
        return 0;
    fm1_irq_off();
    song.rec = 0;
    if (lp_first)
        lp_close_bars(lp_clock());
    lp_end_all(lp_clock());
    lp_dub = 0;
    lp_n--;
    lp_cleared = 0;
    lp_change = 1;
    fm1_irq_on();
    return 1;
}
static int lp_redo(void)
{
    if (lp_n >= lp_top || lp_dub)
        return 0;
    lp_n = lp_cleared ? lp_cleared : (uint8_t)(lp_n + 1u);
    lp_cleared = 0;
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
