/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The loop (looper.c) kept over a power-off. Included by project.c, after the autosave.
 *
 * What is kept: the layers that play (not the undone ones), LEVEL, QUANT and the tempo. It comes back stopped, PLAY
 * starts it. A cleared loop is a record without layers, so it stays cleared.
 *
 * Where: the free sectors of LOOPS (fm1_flash_map.h FM_LOOP_SEC: never FMV_UNIT), used round and round as one ring of
 * 256-byte pages. A record is a 32-byte header, the tracks' levels and 7 bytes a note, from the start of a page, over as
 * many sectors as it needs (1920 notes: 4). The next one goes after the last page that is not blank; a sector it comes to is
 * erased first. The sectors of the last good record are never erased, and the header's page is written last: a cut at any point
 * leaves the loop before. At power-on the valid record with the highest number wins. Anything else in there (an older
 * firmware's) is erased when its sector's turn comes. The records of 26.1-beta4 .. beta20 (LOP1) are read too.
 *
 * When: like the autosave (transport stopped, no input for 2.5 s, no voice), and the output is silent too: an erase
 * stops the sound for about 50 ms, a reverb's tail would show it. */
#define LS_MAGIC1 0x31504F4Cu                        /* "LOP1" */
#define LS_MAGIC 0x32504F4Cu                         /* "LOP2" */
#define LS_PAGE 256u
#define LS_PAGES (ST_SECTOR / LS_PAGE)
#define LS_RING (FM_LOOP_N * LS_PAGES)
#define LS_GAP 5000u                                 /* ms before a failed save is tried again */
#define LS_QUIET 8                                   /* the output at most this (of 32767): silent */
typedef struct {
    uint32_t magic, seq;
    uint16_t n, len;                                 /* notes; the loop in bars (LOP1: in ticks) */
    uint8_t layers, level, quant, follow;            /* (follow: 0 in an older one) */
    uint16_t bpm, more;                              /* more: LS_LENT (LOP1: LS_LVL, LS_OWN too) */
    uint32_t crc, rsv3, hcrc;                        /* the levels' and notes'; this header's */
} ls_hdr_t;
#define LS_LVL 1u                                    /* LOP1: the tracks' levels follow the notes, LP_LAYERS bytes */
#define LS_LENT 2u                                   /* the pads' part is a sound of the loop's (PD_LOOP) */
#define LS_OWN 4u                                    /* LOP1: after them a bit a note: it is the loop's own part's (trk[3]) */
#define LS_MIX 8u                                    /* after the notes a byte a track: MUTE (bit 7), PITCH + 64 */
#define LS_KEEP 16u                                  /* a song: every track through its own effects, a new sound leaves them (G_FXKEEP) */
#define LS_MAX (sizeof(ls_hdr_t) + LP_LAYERS + 7u * LP_MAX + LP_LAYERS)
_Static_assert(sizeof(ls_hdr_t) == 32u && LP_LAYERS == 16u, "a record");
_Static_assert((LS_MAX / ST_SECTOR + 2u) * 3u <= FM_LOOP_N, "the good record, one being restored and one being written");
static uint32_t ls_seq, ls_sig, ls_ms, ls_checked;   /* the highest number seen; what is stored: its CRC; the last save */
static int8_t ls_good = -1, ls_at = -1;              /* the sector the last good record starts in; the last write */
static uint8_t ls_good_n;                            /* the sectors it is in */
static int16_t ls_pos = -1;                          /* the page the next one may start at */
static uint32_t ls_put_at;                           /* a record that comes from the editor in parts: its first page */

static uint32_t ls_body_n(const ls_hdr_t *h)
{
    if (h->magic == LS_MAGIC)
        return h->layers ? LP_LAYERS + 7u * h->n + (h->more & LS_MIX ? LP_LAYERS : 0u) : 0u;
    return 6u * h->n + (h->more & LS_LVL ? LP_LAYERS : 0u) + (h->more & LS_OWN ? (h->n + 7u) / 8u : 0u);
}
static uint32_t ls_addr(uint32_t page) { page %= LS_RING; return FM_LOOP_SEC(page / LS_PAGES) + page % LS_PAGES * LS_PAGE; }

/* bytes off .. off + n - 1 of a record: in RAM, or in flash from page at (ram 0). 0: read */
UI_SMALL static int ls_read(const uint8_t *ram, uint32_t at, uint32_t off, void *dst, uint32_t n)
{
    uint8_t *d = dst;
    if (ram) {
        memcpy(dst, ram + off, n);
        return 0;
    }
    while (n) {
        uint32_t k = LS_PAGE - off % LS_PAGE;
        k = k < n ? k : n;
        if (st_read(ls_addr(at + off / LS_PAGE) + off % LS_PAGE, d, k))
            return -1;
        d += k, off += k, n -= k;
    }
    return 0;
}

/* the loop as it is now, as a record: bytes off .. off + n - 1 (h: ls_pack's) */
UI_SMALL static void ls_fill(const ls_hdr_t *h, uint32_t off, uint8_t *dst, uint32_t n)
{
    static uint32_t at_k, at_i;                      /* note at_k of the record is lp_ev[at_i] */
    uint8_t b[7];
    uint32_t have = ~0u;
    for (; n--; off++) {
        uint32_t k;
        if (off < sizeof *h + LP_LAYERS) {
            *dst++ = off < sizeof *h ? ((const uint8_t *)h)[off] : (uint8_t)(off - sizeof *h < lp_n ? lp_lvl[off - sizeof *h] : 127);
            continue;
        }
        k = (off - sizeof *h - LP_LAYERS) / 7u;
        if (off >= sizeof *h + LP_LAYERS + 7u * h->n) {
            k = (off - sizeof *h - LP_LAYERS - 7u * h->n) % LP_LAYERS;
            *dst++ = (uint8_t)(k < lp_n ? (lp_mute >> k & 1u) << 7 | (uint32_t)(lp_pit[k] + 64) : 64u);
            continue;
        }
        if (k != have) {
            lp_ev_t e = {0};
            uint32_t w, v;
            if (!k || k < at_k)
                at_k = at_i = 0;
            else if (k > at_k)
                at_i++, at_k++;
            for (;; at_i++) {
                if (at_i >= lp_cnt || at_i >= LP_MAX)
                    break;
                if (lp_ev[at_i].lay >= lp_n || lp_ev[at_i].d == LP_OPEN)
                    continue;
                if (at_k == k) {
                    e = lp_ev[at_i];
                    break;
                }
                at_k++;
            }
            at_k = k;
            w = e.t | (uint32_t)e.d << 17, v = e.note | (uint32_t)e.vel << 8 | (uint32_t)e.lay << 15 | (uint32_t)e.pad << 19 | (uint32_t)e.own << 20;
            b[0] = (uint8_t)w, b[1] = (uint8_t)(w >> 8), b[2] = (uint8_t)(w >> 16), b[3] = (uint8_t)(w >> 24);
            b[4] = (uint8_t)v, b[5] = (uint8_t)(v >> 8), b[6] = (uint8_t)(v >> 16);
            have = k;
        }
        *dst++ = b[(off - sizeof *h - LP_LAYERS) % 7u];
    }
}
/* its header (but number and CRC of itself) into *h; the record's size */
UI_SMALL static uint32_t ls_pack(ls_hdr_t *h)
{
    uint8_t b[LS_PAGE];
    uint32_t i, n = 0, size;
    memset(h, 0, sizeof *h);
    h->magic = LS_MAGIC;
    if (lp_n && lp_len) {
        for (i = 0; i < lp_cnt && i < LP_MAX; i++)
            n += lp_ev[i].lay < lp_n && lp_ev[i].d != LP_OPEN;
        h->layers = lp_n;
        h->len = (uint16_t)(lp_len / LP_BAR);
        h->level = (uint8_t)lp_level;
        h->quant = (uint8_t)lp_quant;
        h->follow = (uint8_t)lp_follow;
        h->bpm = (uint16_t)song.g[G_BPM];
#if TUGBOAT_SYNTH
        h->more = (PADS->p[P_PDMODE] == PD_LOOP ? LS_LENT : 0u) | (song.g[G_FXKEEP] ? LS_KEEP : 0u);
#endif
        for (i = 0; i < lp_n; i++)
            if (lp_pit[i] || lp_mute >> i & 1u)
                h->more |= LS_MIX;
    }
    h->n = (uint16_t)n;
    size = sizeof *h + ls_body_n(h);
    for (i = sizeof *h; i < size; i += n) {
        n = size - i < sizeof b ? size - i : sizeof b;
        ls_fill(h, i, b, n);
        h->crc = st_crc32_more(h->crc, b, n);
    }
    return size;
}

UI_SMALL static int ls_head(uint32_t off, ls_hdr_t *h)        /* a header at off: 0 */
{
    if (st_read(off, h, 4) || (h->magic != LS_MAGIC && h->magic != LS_MAGIC1) || st_read(off, h, sizeof *h))
        return -1;
    return h->n > LP_MAX || h->hcrc != st_crc32(h, sizeof *h - 4u) ? -1 : 0;
}
/* note k of a record; 0: as the looper makes them */
UI_SMALL static int ls_note(const ls_hdr_t *h, const uint8_t *b, lp_ev_t *e)
{
    uint32_t w = b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24, v = b[4] | (uint32_t)b[5] << 8;
    uint32_t len = h->magic == LS_MAGIC ? h->len * LP_BAR : h->len;
    memset(e, 0, sizeof *e);
    if (h->magic == LS_MAGIC) {
        v |= (uint32_t)b[6] << 16;
        e->t = w & 0x1FFFFu;
        e->d = w >> 17 & 0x3FFFu;
        e->note = v & 255u;
        e->vel = v >> 8 & 127u;
        e->lay = v >> 15 & 15u;
        e->pad = v >> 19 & 1u;
        e->own = v >> 20 & 1u && !lp_part(e);
    } else {
        e->t = w & 0x3FFFu;
        lp_dur_set(e, w >> 14 & 0x3FFFu);
        if (!(w >> 14 & 0x3FFFu))
            e->d = 0;
        e->lay = w >> 28;
        e->pad = v >> 14 == 3u;                              /* (bits 14, 15: LP_PART, own; both: LP_PAD) */
        e->note = (v & 127u) | (e->pad ? 0u : (v & 0x4000u) >> 7);
        e->own = v >> 15 && !e->pad;
        e->vel = v >> 7 & 127u;
    }
    return e->t >= len || !e->d || e->d == LP_OPEN || lp_dur(e) > len || e->lay >= h->layers || !e->vel ? -1 : 0;
}
/* a record's levels and notes, in RAM or in flash from page at: checked, or (set; checked before) the loop's now. 0: good */
UI_SMALL static int ls_body(const uint8_t *ram, uint32_t at, const ls_hdr_t *h, int set)
{
    uint8_t b[LS_PAGE - 4u];
    uint32_t v2 = h->magic == LS_MAGIC, rec = v2 ? 7u : 6u, notes = sizeof *h + (v2 ? LP_LAYERS : 0u), size = ls_body_n(h), i, k, c = 0;
    uint32_t lvl = v2 ? sizeof *h : notes + 6u * h->n;
    if (!set) {
        for (i = 0; i < size; i += k) {
            k = size - i < sizeof b ? size - i : sizeof b;
            if (ls_read(ram, at, sizeof *h + i, b, k))
                return -1;
            c = st_crc32_more(c, b, k);
        }
        if (c != h->crc)
            return -1;
        if (!h->layers)
            return h->n || h->len ? -1 : 0;
        if (h->layers > LP_LAYERS || !h->len || (v2 ? h->len > LP_MAXBARS : h->len % LP_BAR || h->len > 16u * LP_BAR) || h->level > 127u ||
            h->quant >= sizeof LP_Q || (int32_t)h->bpm < GP[G_BPM].min || (int32_t)h->bpm > GP[G_BPM].max)
            return -1;
    }
    if (v2 || h->more & LS_LVL) {
        if (ls_read(ram, at, lvl, b, LP_LAYERS))
            return -1;
        for (i = 0; i < LP_LAYERS; i++)
            if (set)
                lp_lvl[i] = b[i];
            else if (b[i] > 127u)
                return -1;
    } else if (set)
        for (i = 0; i < LP_LAYERS; i++)
            lp_lvl[i] = 127;
    if (v2 && h->more & LS_MIX && ls_read(ram, at, notes + 7u * h->n, b, LP_LAYERS))
        return -1;
    if (set)
        lp_mute = 0, lp_solo = 0;
    for (i = 0; i < LP_LAYERS; i++) {
        k = v2 && h->more & LS_MIX ? b[i] : 64u;
        if ((k & 127u) < 64u - LP_PITMAX || (k & 127u) > 64u + LP_PITMAX)
            return -1;
        if (set)
            lp_pit[i] = (int8_t)((int32_t)(k & 127u) - 64), lp_mute |= (uint16_t)(k >> 7 << i);
    }
    for (i = 0; i < h->n; i++) {
        lp_ev_t e;
        k = i % 36u;
        if (!k && ls_read(ram, at, notes + i * rec, b, rec * (h->n - i < 36u ? h->n - i : 36u)))
            return -1;
        if (ls_note(h, b + k * rec, &e))
            return -1;
        if (!set)
            continue;
        if (!v2 && h->more & LS_OWN) {
            uint8_t own = 0;
            (void)ls_read(ram, at, lvl + (h->more & LS_LVL ? LP_LAYERS : 0u) + (i >> 3), &own, 1);
            if (own >> (i & 7u) & 1u)
                lp_to(&e, 3u);
        }
        if ((lp_part(&e) == 3u && NPART < 4) ||
            (lp_part(&e) == 2u && h->more & LS_LENT && PADS->p[P_PDMODE] != PD_LOOP))
            lp_to(&e, 0);                                    /* (the parts as they are now, not as when it was stored: heard with the
                                                              * instrument's sound, not as drums) */
        lp_ev[i] = e;
    }
    return 0;
}
UI_SMALL static void loop_set(const uint8_t *ram, uint32_t at, const ls_hdr_t *h)   /* a checked record is the loop now, stopped */
{
    lp_drop();
    lp_cleared = 0;
#if TUGBOAT_SYNTH
    song.g[G_FXKEEP] = h->layers && h->more & LS_KEEP ? 1 : 0;
#endif
    if (!h->layers || ls_body(ram, at, h, 1))
        return;
    lp_cnt = h->n;
    lp_level = h->level;
    lp_quant = h->quant;
    lp_follow = h->follow == 1u;
    song.g[G_BPM] = (int16_t)h->bpm;
    lp_link();
    lp_len = h->magic == LS_MAGIC ? h->len * LP_BAR : h->len;
    lp_top = h->layers;
    lp_n = h->layers;
    lp_start();
}

UI_SMALL static void loop_resume(void)                        /* power-on, after autosave_resume */
{
    ls_hdr_t h, best = {0};
    uint32_t p, at = 0;
    ls_good = ls_at = -1, ls_pos = -1, ls_seq = 0;
    (void)ls_pack(&h);
    ls_sig = st_crc32(&h, sizeof h);                          /* (no loop: nothing to store) */
    if (!flash_ok)
        return;
    for (p = 0; p < LS_RING; p++) {                           /* (every page: a new record may start inside an old one's length) */
        if (ls_head(ls_addr(p), &h))
            continue;
        if ((ls_good < 0 || h.seq > best.seq) && !ls_body(0, p, &h, 0))
            best = h, at = p, ls_good = (int8_t)(p / LS_PAGES);
        if (h.seq > ls_seq)
            ls_seq = h.seq;
    }
    ls_at = ls_good;
    if (ls_good < 0)
        return;
    p = at + (sizeof best + ls_body_n(&best) + LS_PAGE - 1u) / LS_PAGE;
    ls_good_n = (uint8_t)((p - 1u) / LS_PAGES - at / LS_PAGES + 1u);
    ls_pos = (int16_t)(p % LS_RING);
    loop_set(0, at, &best);
#if TUGBOAT_SYNTH
    if (trk[1].p[P_LYMODE] == LY_OFF)                         /* (switched off after the loop was stored and before its own sound */
        for (p = 0; p < lp_cnt; p++)                          /* was: heard with the instrument's, not silent) */
            if (lp_part(&lp_ev[p]) == 1u)
                lp_to(&lp_ev[p], 0);
#endif
    best.seq = best.hcrc = 0;
    ls_sig = st_crc32(&best, sizeof best);
}

/* room for a record: its first page, the sectors it comes to erased; -1: the flash refused (the next one goes further on) */
UI_SMALL static int32_t ls_room(uint32_t pages)
{
    uint8_t c[LS_PAGE];
    uint32_t p = ls_pos < 0 ? 0u : (uint32_t)ls_pos, s, i, k;
    if (p % LS_PAGES) {                                       /* after the last page that is not blank */
        for (k = LS_PAGES; k > p % LS_PAGES; k--) {
            if (st_read(ls_addr(p / LS_PAGES * LS_PAGES + k - 1u), c, sizeof c))
                return -1;
            for (i = 0; i < sizeof c && c[i] == 0xFFu; i++)
                ;
            if (i < sizeof c)
                break;
        }
        p = p / LS_PAGES * LS_PAGES + k;
    }
    for (s = (p + LS_PAGES - 1u) / LS_PAGES; ls_good >= 0 && s * LS_PAGES < p + pages; s++)
        if ((s + FM_LOOP_N - (uint32_t)ls_good) % FM_LOOP_N < ls_good_n) {   /* (round to the good one: after it) */
            p = ((uint32_t)ls_good + ls_good_n) * LS_PAGES;
            break;
        }
    p %= LS_RING;
    ls_at = (int8_t)(p / LS_PAGES);
    ls_pos = (int16_t)((p / LS_PAGES + 1u) % FM_LOOP_N * LS_PAGES);
    for (s = (p + LS_PAGES - 1u) / LS_PAGES; s * LS_PAGES < p + pages; s++) {
        ls_pos = (int16_t)((s + 1u) % FM_LOOP_N * LS_PAGES);
        if (st_erase(ls_addr(s * LS_PAGES)))
            return -1;
        fm1_wdt_feed();
    }
    return (int32_t)p;
}
/* the loop into flash when it is not what is there; nothing sounds. 0: stored, or nothing to do */
UI_SMALL static int loop_save(void)
{
    uint8_t b[LS_PAGE], c[LS_PAGE];
    ls_hdr_t h;
    uint32_t size = ls_pack(&h), sig = st_crc32(&h, sizeof h), pages = (size + LS_PAGE - 1u) / LS_PAGE, i;
    int32_t p;
    if (sig == ls_sig || !flash_ok)
        return 0;
    h.seq = ++ls_seq;
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    p = ls_room(pages);
    if (p < 0)
        return -1;
    for (i = 1; i <= pages; i++) {                            /* the header's page last */
        uint32_t k = i % pages, off = k * LS_PAGE, n = size - off < LS_PAGE ? size - off : LS_PAGE;
        ls_fill(&h, off, b, n);
        if (st_prog(ls_addr((uint32_t)p + k), b, n) || st_read(ls_addr((uint32_t)p + k), c, n) || memcmp(b, c, n))
            return -1;
        fm1_wdt_feed();
    }
    if (ls_body(0, (uint32_t)p, &h, 0))                       /* (the loop changed meanwhile) */
        return -1;
    ls_good = ls_at;
    ls_good_n = (uint8_t)(((uint32_t)p + pages - 1u) / LS_PAGES - (uint32_t)p / LS_PAGES + 1u);
    ls_pos = (int16_t)(((uint32_t)p + pages) % LS_RING);
    ls_sig = sig;
    return 0;
}

/* the loop in a backup (editor.c, object 15): a record as in flash, its number 0. Its size (0: no loop); loop_part: its bytes */
UI_SMALL static uint32_t loop_backup(ls_hdr_t *h)
{
    uint32_t n = ls_pack(h);
    h->hcrc = st_crc32(h, sizeof *h - 4u);
    return h->layers ? n : 0u;
}
static int loop_busy(void) { return song.playing || transport_req || rec_wait || ft_on; }
UI_SMALL static uint32_t loop_take(const uint8_t *ram, uint32_t at, uint32_t n)
{
    ls_hdr_t h = {0};
    if (loop_busy())
        return 3;
    if (n) {
        if (n < sizeof h || ls_read(ram, at, 0, &h, sizeof h) || (h.magic != LS_MAGIC && h.magic != LS_MAGIC1) || h.n > LP_MAX ||
            n != sizeof h + ls_body_n(&h) || h.hcrc != st_crc32(&h, sizeof h - 4u) || ls_body(ram, at, &h, 0))
            return 2;
    }
    loop_set(ram, at, &h);
    return 0;
}
UI_SMALL static uint32_t loop_restore(const uint8_t *raw, uint32_t n) { return loop_take(raw, 0, n); }   /* 0, or an rc of BK_PUT; loop_tick stores it */
/* one that is too long for the staging RAM goes through the ring: begin, parts in order, end */
UI_SMALL static uint32_t loop_put_begin(uint32_t n)
{
    int32_t p;
    if (loop_busy())
        return 3;
    p = n > LS_MAX ? -1 : ls_room((n + LS_PAGE - 1u) / LS_PAGE);
    ls_put_at = (uint32_t)p;
    return p < 0 ? 4u : 0u;
}
UI_SMALL static uint32_t loop_put(uint32_t off, const uint8_t *b, uint32_t n)
{
    while (n) {
        uint32_t k = LS_PAGE - off % LS_PAGE;
        k = k < n ? k : n;
        if (st_prog(ls_addr(ls_put_at + off / LS_PAGE) + off % LS_PAGE, b, k))
            return 4;
        b += k, off += k, n -= k;
    }
    return 0;
}
UI_SMALL static uint32_t loop_put_end(uint32_t n, uint32_t crc)
{
    uint8_t b[LS_PAGE];
    uint32_t i, c = 0;
    for (i = 0; i < n; i += LS_PAGE) {
        uint32_t k = n - i < LS_PAGE ? n - i : LS_PAGE;
        if (ls_read(0, ls_put_at, i, b, k))
            return 4;
        c = st_crc32_more(c, b, k);
    }
    return c != crc ? 2u : loop_take(0, ls_put_at, n);
}

UI_SMALL static int out_quiet(void)                           /* the mix, MASTER all the way up, at 32 calls in a row (0.5 s) */
{
    static uint8_t calm;
    uint32_t i;
    for (i = 0; i < 2u * CTL; i++)
        if (vis_tap[i] > LS_QUIET || vis_tap[i] < -LS_QUIET)
            calm = 0;
    if (calm < 32u)
        calm++;
    return calm == 32u;
}
UI_SMALL static void loop_tick(void)                          /* main loop */
{
    uint32_t now = fm1_ms;
    int calm = out_quiet();
    if (!calm || !flash_ok || song.playing || transport_req || rec_wait || ft_on || ui.menu || now - ui_input_ms < AUTOSAVE_IDLE ||
        now - ls_ms < LS_GAP || now - ls_checked < 500u || !still())
        return;
    ls_checked = now;
    if (loop_save())
        ls_ms = fm1_ms;                                       /* (a failed write: again in 5 s, in the next sector) */
}
UI_SMALL static int loop_erase(void)                          /* FACTORY RESET: 0 */
{
    uint32_t s;
    int bad = 0;
    for (s = 0; s < FM_LOOP_N; s++) {
        bad |= st_erase(FM_LOOP_SEC(s)) != 0;
        fm1_wdt_feed();
    }
    return bad;
}
