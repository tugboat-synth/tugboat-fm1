/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The loop (looper.c) kept over a power-off. Included by project.c, after the autosave.
 *
 * What is kept: the layers that play (not the undone ones), LEVEL, QUANT and the tempo. It comes back stopped, PLAY
 * starts it. A cleared loop is a record without layers, so it stays cleared.
 *
 * Where: the free sectors of LOOPS (fm1_flash_map.h FM_LOOP_SEC: never FMV_UNIT), used round and round. A record is a
 * 32-byte header and 6 bytes a note, from the start of a 256-byte page, whole in one sector. The next one goes after the
 * last page that is not blank; when it does not fit, the next sector is erased. The sector with the last good record is
 * therefore never erased, and the header's page is written last: a cut at any point leaves the loop before. At
 * power-on the valid record with the highest number wins. Anything else in there (an older firmware's) is erased when
 * its sector's turn comes.
 *
 * When: like the autosave (transport stopped, no input for 2.5 s, no voice), and the output is silent too: an erase
 * stops the sound for about 50 ms, a reverb's tail would show it. */
#define LS_MAGIC 0x31504F4Cu                         /* "LOP1" */
#define LS_PAGE 256u
#define LS_PAGES (ST_SECTOR / LS_PAGE)
#define LS_GAP 5000u                                 /* ms before a failed save is tried again */
#define LS_QUIET 8                                   /* the output at most this (of 32767): silent */
typedef struct {
    uint32_t magic, seq;
    uint16_t n, len;                                 /* notes; the loop in ticks */
    uint8_t layers, level, quant, rsv;
    uint16_t bpm, rsv2;
    uint32_t crc, rsv3, hcrc;                        /* the notes'; this header's */
} ls_hdr_t;
_Static_assert(sizeof(ls_hdr_t) == 32u && sizeof(ls_hdr_t) + 6u * LP_MAX <= ST_PAYLOAD_MAX, "a loop fits a sector (and st_buf)");
_Static_assert(LP_MAXBARS * LP_BAR < 1u << 14 && LP_LAYERS <= 16u, "a note's 6 bytes");
static uint32_t ls_seq, ls_sig, ls_ms, ls_checked;   /* the highest number seen; what is stored: its CRC; the last save */
static int8_t ls_good = -1, ls_at = -1;              /* the sector of the last good record; of the last write */
static uint8_t ls_next;                              /* the last write there failed: go on to the next sector */

/* the loop as it is now into st_buf, its header (but number and CRC of itself) into *h; the size */
UI_SMALL static uint32_t ls_pack(ls_hdr_t *h)
{
    uint8_t *b = st_buf + sizeof *h;
    uint32_t i, n = 0;
    memset(h, 0, sizeof *h);
    h->magic = LS_MAGIC;
    fm1_irq_off();
    if (lp_n && lp_len) {
        for (i = 0; i < lp_cnt && i < LP_MAX; i++) {
            const lp_ev_t *e = &lp_ev[i];
            uint32_t w = e->t | (uint32_t)e->d << 14 | (uint32_t)e->lay << 28, v = (e->note & 127u) | (uint32_t)e->vel << 7 | (e->pad ? 3u : (uint32_t)(e->note >> 7) | (uint32_t)e->own << 1) << 14;
            if (e->lay >= lp_n || e->d == LP_OPEN)
                continue;
            b[0] = (uint8_t)w, b[1] = (uint8_t)(w >> 8), b[2] = (uint8_t)(w >> 16), b[3] = (uint8_t)(w >> 24);
            b[4] = (uint8_t)v, b[5] = (uint8_t)(v >> 8);
            b += 6;
            n++;
        }
        h->layers = lp_n;
        h->len = (uint16_t)lp_len;
        h->level = (uint8_t)lp_level;
        h->quant = (uint8_t)lp_quant;
        h->bpm = (uint16_t)song.g[G_BPM];
    }
    fm1_irq_on();
    h->n = (uint16_t)n;
    h->crc = st_crc32(st_buf + sizeof *h, 6u * n);
    return sizeof *h + 6u * n;
}

UI_SMALL static int ls_head(uint32_t off, ls_hdr_t *h)        /* a header at off: 0 */
{
    if (st_read(off, h, 4) || h->magic != LS_MAGIC || st_read(off, h, sizeof *h))
        return -1;
    return h->n > LP_MAX || h->hcrc != st_crc32(h, sizeof *h - 4u) ? -1 : 0;
}
UI_SMALL static int ls_ok(const ls_hdr_t *h, const uint8_t *b)   /* its notes b, each as the looper makes them: 0 */
{
    uint32_t i;
    if (st_crc32(b, 6u * h->n) != h->crc)
        return -1;
    if (!h->layers)
        return h->n || h->len ? -1 : 0;
    if (h->layers > LP_LAYERS || !h->len || h->len % LP_BAR || h->len > LP_MAXBARS * LP_BAR || h->level > 127u ||
        h->quant >= sizeof LP_Q || (int32_t)h->bpm < GP[G_BPM].min || (int32_t)h->bpm > GP[G_BPM].max)
        return -1;
    for (i = 0; i < h->n; i++, b += 6) {
        uint32_t t = (b[0] | (uint32_t)b[1] << 8) & 0x3FFFu, d = ((uint32_t)b[1] >> 6 | (uint32_t)b[2] << 2 | (uint32_t)b[3] << 10) & 0x3FFFu;
        if (t >= h->len || !d || d > h->len || (uint32_t)(b[3] >> 4) >= h->layers || !((b[4] >> 7 | b[5] << 1) & 127u))
            return -1;
    }
    return 0;
}
UI_SMALL static int ls_body(uint32_t off, const ls_hdr_t *h)  /* its notes into st_buf, checked: 0 */
{
    return st_read(off + sizeof *h, st_buf, 6u * h->n) || ls_ok(h, st_buf) ? -1 : 0;
}
UI_SMALL static void loop_set(const ls_hdr_t *h, const uint8_t *b)   /* a checked record is the loop now, stopped */
{
    uint32_t p;
    lp_drop();
    lp_cleared = 0;
    if (!h->layers)
        return;
    for (p = 0; p < h->n; p++, b += 6) {
        lp_ev_t *e = &lp_ev[p];
        memset(e, 0, sizeof *e);
        e->t = (uint16_t)((b[0] | (uint32_t)b[1] << 8) & 0x3FFFu);
        e->d = (uint16_t)(((uint32_t)b[1] >> 6 | (uint32_t)b[2] << 2 | (uint32_t)b[3] << 10) & 0x3FFFu);
        e->lay = (uint8_t)(b[3] >> 4);
        e->pad = b[5] >> 6 == 3u;                            /* (bits 14, 15: LP_PART, own; both: LP_PAD) */
        e->note = (uint8_t)((b[4] & 127u) | (e->pad ? 0u : (b[5] & 0x40u) << 1));
        e->own = b[5] >> 7 && !e->pad;
        e->vel = (uint8_t)((b[4] >> 7 | b[5] << 1) & 127u);
    }
    lp_cnt = h->n;
    lp_level = h->level;
    lp_quant = h->quant;
    song.g[G_BPM] = (int16_t)h->bpm;
    lp_len = h->len;
    lp_top = h->layers;
    lp_n = h->layers;
    lp_start();
}

UI_SMALL static void loop_resume(void)                        /* power-on, after autosave_resume */
{
    ls_hdr_t h, best = {0};
    uint32_t s, p, at = 0;
    ls_good = ls_at = -1, ls_next = 0, ls_seq = 0;
    (void)ls_pack(&h);
    ls_sig = st_crc32(&h, sizeof h);                          /* (no loop: nothing to store) */
    if (!flash_ok)
        return;
    for (s = 0; s < FM_LOOP_N; s++)
        for (p = 0; p < LS_PAGES; p++) {
            uint32_t off = FM_LOOP_SEC(s) + p * LS_PAGE, size;
            if (ls_head(off, &h))
                continue;
            size = sizeof h + 6u * h.n;
            if (p * LS_PAGE + size > ST_SECTOR)
                continue;
            if ((ls_good < 0 || h.seq > best.seq) && ls_body(off, &h) == 0)
                best = h, at = off, ls_good = (int8_t)s;
            if (h.seq > ls_seq)
                ls_seq = h.seq;
            p += (size - 1u) / LS_PAGE;
        }
    ls_at = ls_good;
    if (ls_good < 0 || ls_body(at, &best))
        return;
    loop_set(&best, st_buf);
    best.seq = best.hcrc = 0;
    ls_sig = st_crc32(&best, sizeof best);
}

/* the loop into flash when it is not what is there; nothing sounds. 0: stored, or nothing to do */
UI_SMALL static int loop_save(void)
{
    uint8_t c[LS_PAGE];
    ls_hdr_t h;
    uint32_t size = ls_pack(&h), sig = st_crc32(&h, sizeof h), pages = (size + LS_PAGE - 1u) / LS_PAGE, s, p = LS_PAGES, i;
    uint32_t base;
    if (sig == ls_sig || !flash_ok)
        return 0;
    h.seq = ++ls_seq;
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    memcpy(st_buf, &h, sizeof h);
    s = (uint32_t)(ls_at < 0 ? 0 : ls_at);
    if (ls_at >= 0 && !ls_next)                               /* after the last page that is not blank */
        for (; p; p--) {
            if (st_read(FM_LOOP_SEC(s) + (p - 1u) * LS_PAGE, c, sizeof c))
                return -1;
            for (i = 0; i < sizeof c && c[i] == 0xFFu; i++)
                ;
            if (i < sizeof c)
                break;
        }
    base = FM_LOOP_SEC(s) + p * LS_PAGE;
    ls_next = 1;                                              /* (until it is written) */
    if (p + pages > LS_PAGES) {
        if (ls_at >= 0)
            s = (s + 1u) % FM_LOOP_N;
        if ((int32_t)s == ls_good)
            s = (s + 1u) % FM_LOOP_N;
        ls_at = (int8_t)s;
        base = FM_LOOP_SEC(s);
        if (st_erase(base))
            return -1;
    }
    for (i = pages; i--;)                                     /* the header's page last */
        if (st_prog(base + i * LS_PAGE, st_buf + i * LS_PAGE, size - i * LS_PAGE < LS_PAGE ? size - i * LS_PAGE : LS_PAGE))
            return -1;
    for (i = 0; i < size; i += LS_PAGE) {
        uint32_t n = size - i < LS_PAGE ? size - i : LS_PAGE;
        if (st_read(base + i, c, n) || memcmp(c, st_buf + i, n))
            return -1;
    }
    ls_next = 0;
    ls_good = ls_at;
    ls_sig = sig;
    return 0;
}

/* the loop in a backup (editor.c, object 15): a record as in flash, its number 0. Its size (0: no loop), in st_buf */
UI_SMALL static uint32_t loop_backup(void)
{
    ls_hdr_t h;
    uint32_t n = ls_pack(&h);
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    memcpy(st_buf, &h, sizeof h);
    return h.layers ? n : 0u;
}
UI_SMALL static uint32_t loop_restore(const uint8_t *raw, uint32_t n)   /* 0, or an rc of BK_PUT; loop_tick stores it */
{
    ls_hdr_t h = {0};
    if (song.playing || transport_req || rec_wait || ft_on)
        return 3;
    if (n) {
        if (n < sizeof h)
            return 2;
        memcpy(&h, raw, sizeof h);
        if (h.magic != LS_MAGIC || h.n > LP_MAX || n != sizeof h + 6u * h.n || h.hcrc != st_crc32(&h, sizeof h - 4u) ||
            ls_ok(&h, raw + sizeof h))
            return 2;
    }
    loop_set(&h, raw + sizeof h);
    return 0;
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
        now - ls_ms < LS_GAP || now - ls_checked < 500u || !audio_quiet())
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
