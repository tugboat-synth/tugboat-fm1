/* SPDX-License-Identifier: GPL-3.0-only */
/* Installing engine and effect modules (FELUCCA_MODULES=1; docs/modules.md, docs/editor-protocol.md). Included by editor.c.
 *
 * What keeps the rest of the flash safe:
 *   - every write goes through mod_prog or the one erase in mod_wipe, both inside MODULES and never in its first sector
 *     (FL_MOD_OK here, and again in the flash driver);
 *   - mod_prog takes blank pages only, or clears bits of a head's state word, and reads back what it wrote;
 *   - the head of a new module says "being written" until every check of the start-up has passed on what lies in flash.
 * Nothing here changes what is playing, but for mod_wipe, which ends every module first. */
enum { ED_RESTART = 98 };
enum { ED_MOD_LIST = 110, ED_MOD_BEGIN, ED_MOD_DATA, ED_MOD_END, ED_MOD_DEL, ED_MOD_GET, ED_MOD_WIPE };
/* results after module.c's MOD_* (0..12) */
enum { MOD_EARGS = 16, MOD_EBUSY, MOD_EROOM, MOD_EFLASH, MOD_EORDER, MOD_EUSED };
#define MOD_NPAGE ((FM_MODULES_END - FM_MODULES) / MOD_PAGE)   /* a place: a page of the area, 16.. (1..15: the first sector) */
#define MOD_PAGE1 ((MOD_FIRST - FM_MODULES) / MOD_PAGE)
#define MOD_AT(page) (FM_MODULES + (page) * MOD_PAGE)
#define MOD_LIST_MAX 16u         /* modules in one LIST reply (31 B each at most) */
static struct { uint32_t size, next, ram; uint16_t page; uint8_t open, kind, id; } mod_new;   /* what BEGIN started */

UI_SMALL static int mod_blank(uint32_t off, uint32_t n)
{
    const uint8_t *p = MOD_FLASH(off);
    while (n--)
        if (*p++ != 0xFFu)
            return 0;
    return 1;
}
UI_SMALL static void mod_inval(uint32_t off, uint32_t n)
{
    fm1_irq_off();
    fl_inval(off, n);
    fm1_irq_on();
}
/* n bytes from RAM to blank flash, read back */
UI_SMALL static uint32_t mod_prog(uint32_t off, const uint8_t *p, uint32_t n)
{
    if (!flash_ok || !FL_MOD_OK(off, n) || !mod_blank(off, n) || fl_write(off, p, n))
        return MOD_EFLASH;
    mod_inval(off, n);
    return memcmp(MOD_FLASH(off), p, n) ? MOD_EFLASH : MOD_OK;
}
/* the state of the module at off: bits only clear */
UI_SMALL static uint32_t mod_set_state(uint32_t off, uint32_t st)
{
    uint32_t at = off + __builtin_offsetof(mod_hdr_t, state), now;
    memcpy(&now, MOD_FLASH(at), 4);
    if ((now & st) != st)
        return MOD_ESTATE;
    if (now == st)
        return MOD_OK;
    if (!flash_ok || !FL_MOD_OK(at, 4u) || fl_write(at, (const uint8_t *)&st, 4u))
        return MOD_EFLASH;
    mod_inval(at, 4u);
    return memcmp(MOD_FLASH(at), &st, 4) ? MOD_EFLASH : MOD_OK;
}

/* the next module from flash offset *off on (its head whole, any state): 1, *off behind it, *at its place; 0: no more */
UI_SMALL static int mod_walk(uint32_t *off, uint32_t *at, mod_hdr_t *h)
{
    while (*off < FM_MODULES_END) {
        *at = *off;
        if (mod_head(MOD_FLASH(*off), FM_MODULES_END - *off, h) == MOD_OK) {
            *off += MOD_UP(h->size);
            return 1;
        }
        *off += MOD_PAGE;
    }
    return 0;
}
UI_SMALL static int mod_find(uint32_t page, mod_hdr_t *h)      /* does a module start at this page? */
{
    uint32_t off = MOD_FIRST, at;
    while (mod_walk(&off, &at, h))
        if (at == MOD_AT(page))
            return 1;
    return 0;
}
/* all the checks of the start-up on the module at off, with its head's state as it is; a module for the RAM window is
 * looked at where it runs, so only there */
UI_SMALL static uint32_t mod_test(uint32_t off, mod_hdr_t *h)
{
    uint32_t rc;
    mod_head(MOD_FLASH(off), FM_MODULES_END - off, h);
    rc = (uint32_t)mod_check(MOD_FLASH(off), off, FM_MODULES_END - off, h->state, h);
    fm1_wdt_feed();
    if (rc != MOD_OK)
        return rc;
    if (h->link != MOD_ADDR(MOD_FLASH(off)))
        return MOD_ELINK;
    return mod_desc_ok(h->kind, MOD_PTR(h->desc), h->link, h->link + h->size) ? MOD_OK : MOD_EDESC;
}
/* how many modules with this number would start (a damaged one does not count); except: a place to leave out. gone: all that
 * are on, damaged or not, removed */
UI_SMALL static uint32_t mod_used(uint32_t kind, uint32_t id, uint32_t except, int gone)
{
    uint32_t off = MOD_FIRST, at, n = 0;
    mod_hdr_t h;
    while (mod_walk(&off, &at, &h))
        if (h.state == MOD_ST_ON && h.kind == kind && h.id == id && at != except) {
            uint32_t rc = gone ? mod_set_state(at, MOD_ST_GONE) : mod_test(at, &h);
            if (gone && rc != MOD_OK)
                return MOD_NPAGE;
            n += rc == MOD_OK || rc == MOD_ELINK;       /* (ELINK: one for the RAM window, it may start) */
        }
    return n;
}
UI_SMALL static int mod_runs(const mod_hdr_t *h)               /* it is the one in the tables now */
{
    const void *d = MOD_PTR(h->desc);
    return mod_id_ok(h->kind, h->id) &&
           (h->kind == MODK_ENGINE ? (const void *)mod_eng[h->id] == d : (const void *)mod_fx[h->id - MOD_FX_FIRST] == d);
}
/* blank pages that no module holds: how many, the longest run, and the first run of want pages (0: none) */
UI_SMALL static uint32_t mod_free(uint32_t want, uint32_t *longest, uint32_t *first)
{
    uint32_t off = MOD_FIRST, page = MOD_PAGE1, at, end, n = 0, run = 0;
    mod_hdr_t h;
    int more;
    *longest = *first = 0;
    do {
        more = mod_walk(&off, &at, &h);
        end = more ? (at - FM_MODULES) / MOD_PAGE : MOD_NPAGE;
        for (run = 0; page < end; page++) {
            run = mod_blank(MOD_AT(page), MOD_PAGE) ? run + 1u : 0;
            n += run != 0;
            if (run > *longest)
                *longest = run;
            if (want && run == want && !*first)
                *first = page + 1u - want;
        }
        page = (off - FM_MODULES) / MOD_PAGE;
    } while (more);
    fm1_wdt_feed();
    return n;
}

UI_SMALL static void ed_14(uint32_t v) { ed_b(v); ed_b(v >> 7); }
UI_SMALL static uint32_t ed_r14(const uint8_t *a) { return (uint32_t)a[0] | (uint32_t)a[1] << 7; }

/* start -> start, ABI, layout, need, first page, pages, free, longest free run, state limits, next, count, modules */
UI_SMALL static void mod_list_reply(uint32_t start)
{
    uint32_t off = MOD_FIRST, at, i, k, longest, first, nfree = mod_free(0, &longest, &first), cnt, next;
    uint64_t eng = 0, fx = 0;                               /* (the numbers seen: effects go past 31) */
    mod_hdr_t h;
    ed_14(start);
    ed_14(MOD_ABI);
    ed_bk_u32(MOD_LAYOUT);
    ed_bk_u32(sizeof(mod_host_t));
    ed_14(MOD_PAGE1);
    ed_14(MOD_NPAGE);
    ed_14(nfree);
    ed_14(longest);
    ed_14(mod_ram_max(MODK_ENGINE));
    ed_14(mod_ram_max(MODK_INSERT));
    next = ed_n;
    ed_14(0);
    cnt = ed_n;
    ed_b(0);
    for (i = 0; mod_walk(&off, &at, &h); i++) {
        uint32_t rc = MOD_ESTATE;
        uint64_t *seen = h.kind == MODK_ENGINE ? &eng : &fx;
        if (h.state == MOD_ST_ON) {
            rc = mod_test(at, &h);
            if (rc == MOD_OK && (*seen >> h.id & 1u))
                rc = MOD_EID;                           /* (two with one number: the first starts) */
            if (rc == MOD_OK)
                *seen |= 1ull << h.id;
            for (k = 0; k < mod_n; k++)                 /* what only the start-up knows: a crash in it; one in RAM */
                if (mod_list[k].off == at && (mod_list[k].rc == MOD_ECRASH || rc == MOD_ELINK))
                    rc = mod_list[k].rc;
        }
        if (i < start)
            continue;
        if (i == start + MOD_LIST_MAX) {
            ed_out[next] = (uint8_t)(i & 127u), ed_out[next + 1u] = (uint8_t)(i >> 7);
            break;
        }
        ed_out[cnt]++;
        ed_14((at - FM_MODULES) / MOD_PAGE);
        ed_bk_u32(h.size);
        ed_b(h.kind > 127u ? 127u : h.kind);
        ed_b(h.id > 127u ? 127u : h.id);
        ed_bk_u32(h.version);
        ed_14(h.ram > 16383u ? 16383u : h.ram);
        ed_b(h.state == MOD_ST_ON ? 1u : h.state == MOD_ST_WRITING ? 0u : 2u);
        ed_b(rc);
        ed_b((uint32_t)mod_runs(&h));
        ed_str(h.name, 11);
    }
}

/* kind, id, size, ram, replace -> rc, page, link: the place for a module; nothing is written */
UI_SMALL static uint32_t mod_begin(const uint8_t *a, uint32_t na, uint32_t *page)
{
    uint32_t size, ram, longest;
    mod_new.open = 0;
    if (na != 13u)
        return MOD_EARGS;
    size = ed_bk_r32(a + 2), ram = ed_bk_r32(a + 7);
    if (a[0] < MODK_ENGINE || a[0] > MODK_STEREO)
        return MOD_EKIND;
    if (!mod_id_ok(a[0], a[1]))
        return MOD_EID;
    if (size <= MOD_HEAD || (size & 3u) || size > FM_MODULES_END - MOD_FIRST)
        return MOD_ESIZE;
    if (ram > mod_ram_max(a[0]))
        return MOD_ERAM;
    if (ed_flash_busy())
        return MOD_EBUSY;
    if (!(a[12] & 1u) && mod_used(a[0], a[1], 0, 0))
        return MOD_EUSED;
    mod_free(MOD_UP(size) / MOD_PAGE, &longest, page);
    if (!*page)
        return MOD_EROOM;
    mod_new.size = size, mod_new.ram = ram, mod_new.next = 0;
    mod_new.page = (uint16_t)*page, mod_new.kind = a[0], mod_new.id = a[1];
    mod_new.open = 1;
    return MOD_OK;
}

/* page, offset, CRC-32, pack7 data -> rc, page, the next offset. 256 bytes at a time, in order; the last one shorter */
UI_SMALL static uint32_t mod_data_put(const uint8_t *a, uint32_t na)
{
    uint32_t off, n, at, rc;
    if (na < 14u)
        return MOD_EARGS;
    off = ed_bk_r32(a + 2);
    if (!mod_new.open || ed_r14(a) != mod_new.page || off > mod_new.next || (off & (MOD_PAGE - 1u)) || off >= mod_new.size)
        return MOD_EORDER;
    n = mod_new.size - off > MOD_PAGE ? MOD_PAGE : mod_new.size - off;
    if (ed_unpack7(a + 12, na - 12u, ed_smp_buf, sizeof ed_smp_buf) != n || na - 12u != n + (n + 6u) / 7u)
        return MOD_ESIZE;
    if (mod_crc(ed_smp_buf, n) != ed_bk_r32(a + 7))
        return MOD_ECRC;
    at = MOD_AT(mod_new.page) + off;
    if (off < mod_new.next)                                 /* (sent again: the reply was lost) */
        return memcmp(MOD_FLASH(at), ed_smp_buf, n) ? MOD_EORDER : MOD_OK;
    if (ed_flash_busy())
        return MOD_EBUSY;
    if (!off) {                                             /* the head: what BEGIN was told, and fit for this base */
        mod_hdr_t h;
        rc = (uint32_t)mod_head(ed_smp_buf, mod_new.size, &h);
        if (rc != MOD_OK)
            return rc;
        if (h.state != MOD_ST_WRITING)
            return MOD_ESTATE;
        if (h.size != mod_new.size || h.kind != mod_new.kind || h.id != mod_new.id || h.ram != mod_new.ram)
            return MOD_ESIZE;
        rc = (uint32_t)mod_fits(&h, at);
        if (rc != MOD_OK)
            return rc;
        if (h.link != MOD_ADDR(MOD_FLASH(at)))
            return MOD_ELINK;                               /* (for the RAM window: BEGIN did not say so) */
    }
    rc = mod_prog(at, ed_smp_buf, n);
    if (rc != MOD_OK)
        mod_new.open = 0;                                   /* these pages are lost until TIDY: BEGIN finds others */
    else
        mod_new.next = off + n;
    return rc;
}

/* page, replace -> rc: checked as at a start-up, then on; then the others with its number removed. In this order: a cut in
 * between leaves two, of which one starts. The same again is harmless */
UI_SMALL static uint32_t mod_end(const uint8_t *a, uint32_t na)
{
    uint32_t rc, off;
    mod_hdr_t h;
    if (na != 3u)
        return MOD_EARGS;
    if (ed_flash_busy())
        return MOD_EBUSY;
    if (!mod_find(ed_r14(a), &h))
        return MOD_ENONE;
    off = MOD_AT(ed_r14(a));
    if ((h.state & MOD_ST_ON) != MOD_ST_ON)
        return MOD_ESTATE;                                  /* (removed) */
    rc = mod_test(off, &h);
    if (rc != MOD_OK)
        return rc;
    if (!(a[2] & 1u) && mod_used(h.kind, h.id, off, 0))
        return MOD_EUSED;
    rc = mod_set_state(off, MOD_ST_ON);
    if (rc != MOD_OK)
        return rc;
    mod_new.open = 0;
    return mod_used(h.kind, h.id, off, 1) >= MOD_NPAGE ? MOD_EFLASH : MOD_OK;
}

/* sector 1..31 of the area erased, for TIDY. It may hold code that is playing: every module ends first */
UI_SMALL static uint32_t mod_wipe(const uint8_t *a, uint32_t na)
{
    uint32_t off, took;
    if (na != 1u || !a[0] || a[0] >= (FM_MODULES_END - FM_MODULES) / 0x1000u)
        return MOD_EARGS;
    if (ed_flash_busy())
        return MOD_EBUSY;
    off = FM_MODULES + a[0] * 0x1000u;
    if (!flash_ok || !FL_MOD_OK(off, 0x1000u))
        return MOD_EFLASH;
    mod_new.open = 0;
    mod_off();
    bank_ready = 0;                                         /* (ui.c: where each factory sound is) */
    ui.force = 1;
    if (mod_blank(off, 0x1000u))
        return MOD_OK;
    if (fl_erase4k_quiet(off, &took))
        return MOD_EFLASH;
    mod_inval(off, 0x1000u);
    return mod_blank(off, 0x1000u) ? MOD_OK : MOD_EFLASH;
}

/* RESTART: the new modules start with the FM-1. Asked for here, done by the main loop (main.c) as Bluetooth's restart is,
 * once the reply is out and nothing sounds; not at all when that takes longer than MOD_RESTART_MAX */
#define MOD_RESTART_MIN 300u     /* ms */
#define MOD_RESTART_MAX 10000u
static uint8_t mod_again;
static uint32_t mod_again_ms;
UI_SMALL static int mod_restart_due(int quiet)
{
    uint32_t dt = fm1_ms - mod_again_ms;
    if (!mod_again || dt < MOD_RESTART_MIN || (!quiet && dt < MOD_RESTART_MAX))
        return 0;
    mod_again = 0;
    return quiet;
}

UI_SMALL static int ed_mod_handle(uint32_t cmd, const uint8_t *a, uint32_t na)   /* 1 = the reply is in ed_out */
{
    uint32_t page = 0, rc, off, n;
    mod_hdr_t h;
    switch (cmd) {
    case ED_MOD_LIST:
        mod_list_reply(na >= 2u ? ed_r14(a) : 0u);
        return 1;
    case ED_MOD_BEGIN:
        ed_b(mod_begin(a, na, &page));
        ed_14(page);
        ed_bk_u32(page ? MOD_ADDR(MOD_FLASH(MOD_AT(page))) : 0u);
        return 1;
    case ED_MOD_DATA:
        ed_b(mod_data_put(a, na));
        ed_14(mod_new.page);
        ed_bk_u32(mod_new.next);
        return 1;
    case ED_MOD_END:
        ed_b(mod_end(a, na));
        ed_14(na >= 2u ? ed_r14(a) : 0u);
        return 1;
    case ED_MOD_DEL:                                        /* page -> rc, page: its state 0; it plays on until the next start */
        rc = na != 2u ? MOD_EARGS : ed_flash_busy() ? MOD_EBUSY : !mod_find(ed_r14(a), &h) ? MOD_ENONE
             : mod_set_state(MOD_AT(ed_r14(a)), MOD_ST_GONE);
        if (rc == MOD_OK && ed_r14(a) == mod_new.page)
            mod_new.open = 0;
        ed_b(rc);
        ed_14(na >= 2u ? ed_r14(a) : 0u);
        return 1;
    case ED_MOD_GET:                                        /* page, offset, count -> rc, page, offset, count, data */
        off = na == 9u ? ed_bk_r32(a + 2) : 0u, n = na == 9u ? ed_r14(a + 7) : 0u;
        rc = na != 9u || !n || n > MOD_PAGE ? MOD_EARGS : !mod_find(ed_r14(a), &h) ? MOD_ENONE
             : off > h.size || n > h.size - off ? MOD_ESIZE : MOD_OK;
        ed_b(rc);
        ed_14(na >= 2u ? ed_r14(a) : 0u);
        ed_bk_u32(off);
        ed_14(rc ? 0u : n);
        if (!rc)
            ed_pack7(MOD_FLASH(MOD_AT(ed_r14(a)) + off), n);
        return 1;
    case ED_RESTART:                                        /* -> rc */
        rc = na ? MOD_EARGS : ed_flash_busy() ? MOD_EBUSY : MOD_OK;
        if (rc == MOD_OK)
            mod_again = 1, mod_again_ms = fm1_ms;
        ed_b(rc);
        return 1;
    case ED_MOD_WIPE:
        ed_b(mod_wipe(a, na));
        ed_b(na ? a[0] : 0u);
        return 1;
    default:
        return 0;
    }
}
