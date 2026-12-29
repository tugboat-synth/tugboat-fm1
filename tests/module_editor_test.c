/* SPDX-License-Identifier: GPL-3.0-only */
/* Installing modules over the editor protocol (firmware/src/editor_mod.c) on the host harness (tests/editor_host.c): every
 * command, right and wrong, and the power cut at every write. The modules are made here, with this host's structs; the
 * FM-1's own files go through tests/module_web_test.py.
 *   module_editor_test [SEED]      (built by tests/run_tests.sh, plain and with the sanitizers) */
#define FELUCCA_MODULES 1
#define MOD_LEFT MOD_LEFT_RACK                       /* (all that can leave left out: their numbers are free) */
#include <stddef.h>
#include "editor_host.c"

static uint32_t cases, fails;
static void expect(const char *what, long got, long want)
{
    cases++;
    if (got != want && fails++ < 40)
        printf("   FAIL %s: %ld, not %ld\n", what, got, want);
}
static uint32_t seed = 1;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }

/* ---- frames */
static uint8_t fa[700];
static uint32_t fn;
static void w1(uint32_t v) { fa[fn++] = (uint8_t)(v & 127u); }
static void w2(uint32_t v) { w1(v), w1(v >> 7); }
static void w5(uint32_t v) { uint32_t i; for (i = 0; i < 5u; i++) w1(v >> 7u * i); }
static void w7(const uint8_t *p, uint32_t n)
{
    while (n) {
        uint32_t k = n > 7u ? 7u : n, m = 0, i;
        for (i = 0; i < k; i++) m |= (uint32_t)(p[i] >> 7) << i;
        w1(m);
        for (i = 0; i < k; i++) w1(p[i]);
        p += k, n -= k;
    }
}
static uint32_t rat;
static uint32_t r1(void) { return rat < rx_n ? rx_last[rat++] : 0xFFFFu; }
static uint32_t r2(void) { uint32_t a = r1(); return a | r1() << 7; }
static uint32_t r5(void) { uint32_t v = 0, i; for (i = 0; i < 5u; i++) v |= r1() << 7u * i; return v; }
static void begin_frame(void) { fn = 0; }
static uint32_t send(uint32_t cmd)                      /* the first byte after the command */
{
    uint8_t f[720];
    f[0] = ED_HDR0, f[1] = ED_HDR1, f[2] = ED_HDR2, f[3] = (uint8_t)cmd;
    memcpy(f + 4, fa, fn);
    usb_sysex(f, 4u + fn);
    expect("a reply to every frame", rx_n >= 6u && rx_last[4] == cmd && rx_last[rx_n - 1u] == 0xF7, 1);
    rat = 5;
    return r1();
}
static uint32_t link_at, place_at;
static uint32_t c_begin(uint32_t kind, uint32_t id, uint32_t size, uint32_t ram, uint32_t flags)
{
    uint32_t rc;
    begin_frame(), w1(kind), w1(id), w5(size), w5(ram), w1(flags);
    rc = send(ED_MOD_BEGIN), place_at = r2(), link_at = r5();
    return rc;
}
static uint32_t c_data_crc(uint32_t page, uint32_t off, const uint8_t *p, uint32_t n, uint32_t crc)
{
    begin_frame(), w2(page), w5(off), w5(crc), w7(p, n);
    return send(ED_MOD_DATA);
}
static uint32_t c_data(uint32_t page, uint32_t off, const uint8_t *p, uint32_t n) { return c_data_crc(page, off, p, n, mod_crc(p, n)); }
static uint32_t c_end(uint32_t page, uint32_t flags) { begin_frame(), w2(page), w1(flags); return send(ED_MOD_END); }
static uint32_t c_del(uint32_t page) { begin_frame(), w2(page); return send(ED_MOD_DEL); }
static uint32_t c_wipe(uint32_t s) { begin_frame(), w1(s); return send(ED_MOD_WIPE); }

typedef struct { uint32_t page, size, kind, id, version, ram, state, rc, runs; char name[13]; } item_t;
static item_t li[400];
static uint32_t li_n, li_free, li_run;
static void list(void)
{
    uint32_t start = 0, next, n, i;
    li_n = 0;
    do {
        begin_frame(), w2(start);
        send(ED_MOD_LIST), rat = 5;
        expect("LIST: its start", r2(), start);
        expect("LIST: the ABI", r2(), MOD_ABI);
        expect("LIST: the layout", r5() == MOD_LAYOUT, 1);
        expect("LIST: need", r5(), sizeof(mod_host_t));
        expect("LIST: the first page", r2(), 16);
        expect("LIST: pages", r2(), 512);
        li_free = r2(), li_run = r2();
        expect("LIST: an engine's state", r2(), sizeof(eng_arena_t));
        expect("LIST: an insert's state", r2(), 512);
        next = r2(), n = r1();
        while (n--) {
            item_t *t = &li[li_n++];
            t->page = r2(), t->size = r5(), t->kind = r1(), t->id = r1(), t->version = r5(), t->ram = r2();
            t->state = r1(), t->rc = r1(), t->runs = r1();
            for (i = 0; i < 12u && (t->name[i] = (char)r1()); i++) ;
            t->name[i] = 0;
        }
        expect("LIST: nothing after it", rat, rx_n - 1u);
        start = next;
    } while (next);
}
static item_t *at_page(uint32_t page)
{
    static item_t none;
    uint32_t i;
    for (i = 0; i < li_n; i++)
        if (li[i].page == page)
            return &li[i];
    memset(&none, 0xEE, sizeof none);
    return &none;
}

/* ---- modules for this host, linked for page `page` */
static uint8_t img[0x20000];
static void make(uint32_t kind, uint32_t id, uint32_t size, uint32_t page, uint32_t mark)
{
    uint8_t *run = nor + FM_MODULES + page * 256u;      /* where its pointers go */
    mod_hdr_t *h = (mod_hdr_t *)(void *)img;
    uint32_t i;
    for (i = 0; i < size; i++)
        img[i] = (uint8_t)((i * 2654435761u + mark) >> 13);
    memset(h, 0, sizeof *h);
    memcpy(img + 64, "RING\0\0\0", 8);                  /* 64: the name, 72: a label, 80: code */
    memcpy(img + 72, "AMT\0\0\0\0", 8);
    if (kind == MODK_INSERT) {
        mod_fx_t d;
        memset(&d, 0, sizeof d);
        d.name = (const char *)run + 64;
        for (i = 0; i < 3u; i++)
            d.p[i].label = (const char *)run + 72, d.p[i].fmt = F_INT, d.p[i].max = 127;
        d.run = (void (*)(void *, const int16_t *, const int32_t *, int32_t *, int32_t *, uint32_t))(void *)(run + 80);
        memcpy(img + 96, &d, sizeof d);
    } else {                                            /* an engine: 96 the description, 256 engine_t, 1024 a preset */
        static engine_t e;
        mod_engine_t d;
        preset_t p;
        e = *ENGINES[0];
        memset(&d, 0, sizeof d);
        memset(&p, 0, sizeof p);
        e.name = e.page_title[0] = e.page_title[1] = (const char *)run + 64;
        for (i = 0; i < 8u; i++) {
            param_desc_t q = {(const char *)run + 72, F_INT, 0, 127, 0, 0, 0};
            memcpy((void *)&e.edit[i], &q, sizeof q);
        }
        p.name = (const char *)run + 64;
        e.presets = (const preset_t *)(void *)(run + 1024), e.npresets = 1;
        e.note_on = (void (*)(track_t *, voice_t *))(void *)(run + 80);
        e.render = (void (*)(track_t *, voice_t *, int32_t *, uint32_t, const vmod_t *))(void *)(run + 80);
        e.amp = 0, e.desc = 0, e.block = 0, e.done = 0, e.ownenv = 0;
        d.eng = (const engine_t *)(void *)(run + 256);
        memcpy(img + 96, &d, sizeof d);
        memcpy(img + 256, &e, sizeof e);
        memcpy(img + 1024, &p, sizeof p);
    }
    h->magic = MOD_MAGIC, h->abi = MOD_ABI, h->kind = (uint8_t)kind, h->id = (uint8_t)id;
    h->layout = MOD_LAYOUT, h->need = sizeof(mod_host_t), h->size = size;
    h->link = MOD_ADDR(run), h->desc = h->link + 96, h->ram = 8, h->version = mark;
    memcpy(h->name, "TEST", 5);
    h->crc = mod_crc(img + 64, size - 64);
    h->hcrc = mod_crc(img, offsetof(mod_hdr_t, hcrc));
    h->state = MOD_ST_WRITING;
}
static void reseal(void) { mod_hdr_t *h = (mod_hdr_t *)(void *)img; h->hcrc = mod_crc(img, offsetof(mod_hdr_t, hcrc)); }
static uint32_t send_all(uint32_t page, uint32_t size)
{
    uint32_t off, rc = 0;
    for (off = 0; off < size && !rc; off += 256u)
        rc = c_data(page, off, img + off, size - off > 256u ? 256u : size - off);
    return rc;
}
/* the whole install; its result, the place in place_at */
static uint32_t install(uint32_t kind, uint32_t id, uint32_t size, uint32_t mark, uint32_t flags)
{
    uint32_t rc = c_begin(kind, id, size, 8, flags), page = place_at;
    if (rc)
        return rc;
    make(kind, id, size, page, mark);
    if ((rc = send_all(page, size)))
        return rc;
    return c_end(page, flags);
}
/* the start after a power cut: the RAM's tables empty, then mod_boot, as main.c */
static void restart(void)
{
    fl_dead = 0, fl_cut_at = fl_fail_at = -1;
    mod_off();
    mod_ram_used = 0, mod_code_hi = 0;
    memset(&mod_new, 0, sizeof mod_new);
    song.playing = 0, transport_req = 0;
    mod_boot(0, 0, 0);
}
static uint8_t was[sizeof nor];
static void keep(void) { memcpy(was, nor, sizeof nor); }
/* all of the flash as kept, but for pages [a, b) and the state words of the pages x, y (0: none) */
static int same_but(uint32_t a, uint32_t b, uint32_t x, uint32_t y)
{
    uint32_t i;
    for (i = 0; i < sizeof nor; i++)
        if (nor[i] != was[i]) {
            uint32_t pg = i >= FM_MODULES && i < FM_MODULES_END ? (i - FM_MODULES) / 256u : 0u, w = i & 255u;
            if (!(pg && pg >= a && pg < b) && !(pg && (pg == x || pg == y) && w >= 60u && w < 64u))
                return 0;
        }
    return 1;
}
static void fresh(void)                                 /* the area as the package leaves it, the rest random */
{
    uint32_t i;
    for (i = 0; i < sizeof nor; i++)
        nor[i] = (uint8_t)rnd();
    memset(nor + FM_MODULES, 0xFF, FM_MODULES_END - FM_MODULES);
    memcpy(nor + FM_MODULES, "TUGL\2\0\0\0", 8);
    restart();
}
#define NPG(n) (((n) + 255u) / 256u)

static void orders(void)
{
    uint32_t p1, p2, i;
    uint8_t zero[256] = {0};
    fresh();
    keep();
    list();
    expect("empty: no modules", li_n, 0);
    expect("empty: all free", li_free, 496);
    expect("empty: one run", li_run, 496);
    make(MODK_INSERT, 12, 700, 16, 1);
    expect("DATA without BEGIN", c_data(16, 0, img, 256), MOD_EORDER);
    expect("END without anything", c_end(16, 0), MOD_ENONE);
    expect("DEL of nothing", c_del(16), MOD_ENONE);
    expect("BEGIN", c_begin(MODK_INSERT, 12, 700, 8, 0), 0);
    expect("BEGIN: the first page", place_at, 16);
    expect("BEGIN: its address", link_at == 0x02090000u, 1);
    expect("BEGIN writes nothing", same_but(0, 0, 0, 0), 1);
    expect("END before DATA", c_end(16, 0), MOD_ENONE);
    expect("DATA: the second page first", c_data(16, 256, img + 256, 256), MOD_EORDER);
    expect("DATA: another place", c_data(17, 0, img, 256), MOD_EORDER);
    expect("DATA: place 0", c_data(0, 0, img, 256), MOD_EORDER);
    expect("DATA: past the end", c_data(16, 768, img, 256), MOD_EORDER);
    expect("DATA: an offset that wraps", c_data(16, 0xFFFFFF00u, img, 256), MOD_EORDER);
    expect("DATA: not at a page", c_data(16, 4, img, 256), MOD_EORDER);
    expect("DATA: too short", c_data(16, 0, img, 252), MOD_ESIZE);
    expect("DATA: too long", c_data(16, 0, img, 260), MOD_ESIZE);
    expect("DATA: a wrong CRC", c_data_crc(16, 0, img, 256, 1), MOD_ECRC);
    expect("DATA: no head", c_data(16, 0, zero, 256), MOD_ENONE);
#define HEADS(what, set, want) do { mod_hdr_t *h = (mod_hdr_t *)(void *)img; make(MODK_INSERT, 12, 700, 16, 1); set; reseal(); \
        expect(what, c_data(16, 0, img, 256), want); } while (0)
    HEADS("DATA: a head that is already on", h->state = MOD_ST_ON, MOD_ESTATE);
    HEADS("DATA: a head of another size", h->size = 704, MOD_ESIZE);
    HEADS("DATA: a head of another number", h->id = 13, MOD_ESIZE);
    HEADS("DATA: a head of another kind", h->kind = MODK_ENGINE, MOD_ESIZE);
    HEADS("DATA: another state size", h->ram = 12, MOD_ESIZE);
    HEADS("DATA: another ABI", h->abi++, MOD_EABI);
    HEADS("DATA: other structs", h->layout ^= 4u, MOD_EABI);
    HEADS("DATA: linked elsewhere", (h->link += 256u, h->desc += 256u), MOD_ELINK);
    HEADS("DATA: linked for the RAM window", (h->link = MOD_ADDR(mod_ram), h->desc = h->link + 96u), MOD_ELINK);
    HEADS("DATA: its description outside", h->desc = h->link + 700u, MOD_EDESC);
    make(MODK_INSERT, 12, 700, 16, 1), img[3] ^= 1u;
    expect("DATA: a damaged head", c_data(16, 0, img, 256), MOD_ENONE);
    make(MODK_INSERT, 12, 700, 16, 1), img[40] ^= 1u;
    expect("DATA: a damaged name", c_data(16, 0, img, 256), MOD_EHEAD);
    expect("nothing refused was written", same_but(0, 0, 0, 0), 1);
    make(MODK_INSERT, 12, 700, 16, 1);
    expect("DATA 1", c_data(16, 0, img, 256), 0);
    expect("DATA 1 again", c_data(16, 0, img, 256), 0);
    expect("DATA 1 again, other bytes", c_data(16, 0, zero, 256), MOD_EORDER);
    expect("END too early", c_end(16, 0), MOD_ECRC);
    expect("DATA 2", c_data(16, 256, img + 256, 256), 0);
    expect("DATA 3, a full page", c_data(16, 512, img + 512, 256), MOD_ESIZE);
    expect("DATA 3", c_data(16, 512, img + 512, 188), 0);
    expect("DATA 4", c_data(16, 768, img, 256), MOD_EORDER);
    list();
    expect("before END: being written", at_page(16)->state, 0);
    expect("before END: not started", at_page(16)->rc, MOD_ESTATE);
    restart();
    expect("before END: a start leaves it out", mod_insert(12) == 0, 1);
    expect("END, also after a restart", c_end(16, 0), 0);
    expect("END again", c_end(16, 0), 0);
    list();
    expect("after END: on", at_page(16)->state == 1 && at_page(16)->rc == 0, 1);
    expect("after END: from the next start on", at_page(16)->runs, 0);
    expect("its name", strcmp(at_page(16)->name, "TEST"), 0);
    expect("its size", at_page(16)->size, 700);
    expect("three pages are taken", li_free, 493);
    expect("only its pages changed", same_but(16, 19, 0, 0), 1);
    restart();
    list();
    expect("after a restart: it runs", at_page(16)->runs, 1);
    expect("the number is in use", c_begin(MODK_INSERT, 12, 700, 8, 0), MOD_EUSED);
    p1 = 16;
    keep();
    expect("replaced", install(MODK_INSERT, 12, 1000, 2, 1), 0);
    p2 = place_at;
    expect("replaced: behind the old one", p2, 19);
    expect("replaced: only the new pages and the old state", same_but(p2, p2 + 4, p1, 0), 1);
    list();
    expect("replaced: the old one removed", at_page(p1)->state, 2);
    expect("replaced: the old one still runs", at_page(p1)->runs, 1);
    expect("replaced: the new one on", at_page(p2)->state == 1 && at_page(p2)->rc == 0, 1);
    restart();
    list();
    expect("replaced: the new one runs", at_page(p2)->runs == 1 && at_page(p1)->runs == 0, 1);
    expect("END of a removed one", c_end(p1, 0), MOD_ESTATE);
    expect("END of a place inside a module", c_end(p2 + 1, 0), MOD_ENONE);
    keep();
    expect("DEL", c_del(p2), 0);
    expect("DEL again", c_del(p2), 0);
    expect("DEL erases nothing", same_but(0, 0, p2, 0), 1);
    list();
    expect("DEL: it runs until the next start", at_page(p2)->runs, 1);
    restart();
    expect("DEL: gone after it", mod_insert(12) == 0, 1);
    for (i = 0; i < 2; i++) {                           /* what BEGIN refuses */
        expect("kind 0", c_begin(0, 12, 700, 8, 0), MOD_EKIND);
        expect("a kind there is not", c_begin(MODK_STEREO + 1u, 12, 700, 8, 0), MOD_EKIND);
        expect("a built-in engine", c_begin(MODK_ENGINE, 12, 700, 8, 0), MOD_EID);
        expect("an engine past the table", c_begin(MODK_ENGINE, NENGINES, 700, 8, 0), MOD_EID);
        expect("a built-in insert", c_begin(MODK_INSERT, 11, 700, 8, 0), MOD_EID);
        expect("an insert past the table", c_begin(MODK_INSERT, MOD_FX_FIRST + MOD_FX_N, 700, 8, 0), MOD_EID);
        expect("size 0", c_begin(MODK_INSERT, 13, 0, 8, 0), MOD_ESIZE);
        expect("only a head", c_begin(MODK_INSERT, 13, 64, 8, 0), MOD_ESIZE);
        expect("an odd size", c_begin(MODK_INSERT, 13, 701, 8, 0), MOD_ESIZE);
        expect("larger than the area", c_begin(MODK_INSERT, 13, 0x1F004u, 8, 0), MOD_ESIZE);
        expect("2^32 - 4", c_begin(MODK_INSERT, 13, 0xFFFFFFFCu, 8, 0), MOD_ESIZE);
        expect("too much state", c_begin(MODK_INSERT, 13, 700, 513, 0), MOD_ERAM);
        expect("too much state, engine", c_begin(MODK_ENGINE, 23, 700, sizeof(eng_arena_t) + 1u, 0), MOD_ERAM);
        expect("the whole area, partly used", c_begin(MODK_INSERT, 13, 0x1F000u, 8, 0), MOD_EROOM);
        expect("DATA after a refused BEGIN", c_data(place_at, 0, img, 256), MOD_EORDER);
    }
    for (i = 0; i < 12u; i++) {                         /* frames cut short: refused, whatever is missing */
        static const uint8_t CMD[5] = {ED_MOD_BEGIN, ED_MOD_DATA, ED_MOD_GET, ED_MOD_DEL, ED_MOD_WIPE}, LEN[5] = {13, 14, 9, 2, 1};
        uint32_t c;
        for (c = 0; c < 5u; c++)
            if (i < LEN[c]) {
                begin_frame();
                while (fn < i) w1(1);
                expect("a frame cut short", send(CMD[c]), MOD_EARGS);
            }
    }
    expect("an engine: VOICE's number is free", install(MODK_ENGINE, 5, 3000, 3, 0), 0);
    p1 = place_at;
    restart();
    list();
    expect("an engine: runs", at_page(p1)->runs, 1);
    expect("an engine: in the table", ENGINES[5] != &ENG_NONE && mod_eng[5] != 0, 1);
}

static void reads(void)
{
    uint32_t off, n, i, page, bad = 0;
    fresh();
    expect("install", install(MODK_ENGINE, 24, 2600, 7, 0), 0);
    page = place_at;
    ((mod_hdr_t *)(void *)img)->state = MOD_ST_ON;
    for (off = 0; off < 2600u; off += n) {
        n = 2600u - off > 256u ? 256u : 2600u - off;
        begin_frame(), w2(page), w5(off), w2(n);
        bad += send(ED_MOD_GET) != 0;
        bad += r2() != page || r5() != off || r2() != n;
        for (i = 0; i < n; i += 7u) {
            uint32_t m = r1(), j;
            for (j = 0; j < 7u && i + j < n; j++)
                bad += (r1() | (m >> j & 1u) << 7) != img[off + i + j];
        }
        bad += rat != rx_n - 1u;
    }
    expect("GET: the module as sent", bad, 0);
#define GET(pg, off, n) (begin_frame(), w2(pg), w5(off), w2(n), send(ED_MOD_GET))
    expect("GET: none there", GET(page + 1, 0, 256), MOD_ENONE);
    expect("GET: the package's mark", GET(0, 0, 256), MOD_ENONE);
    expect("GET: past its end", GET(page, 2600, 1), MOD_ESIZE);
    expect("GET: over its end", GET(page, 2560, 41), MOD_ESIZE);
    expect("GET: wraps", GET(page, 0xFFFFFFFFu, 2), MOD_ESIZE);
    expect("GET: too much", GET(page, 0, 257), MOD_EARGS);
    expect("GET: nothing", GET(page, 0, 0), MOD_EARGS);
}

static void busy(void)
{
    uint32_t k;
    fresh();
    expect("install", install(MODK_INSERT, 12, 700, 1, 0), 0);
    expect("BEGIN", c_begin(MODK_INSERT, 13, 700, 8, 0), 0);
    make(MODK_INSERT, 13, 700, place_at, 1);
    keep();
    for (k = 0; k < 2u; k++) {
        song.playing = k == 0, transport_req = k == 1;
        expect("playing: DATA", c_data(place_at, 0, img, 256), MOD_EBUSY);
        expect("playing: END", c_end(16, 0), MOD_EBUSY);
        expect("playing: DEL", c_del(16), MOD_EBUSY);
        expect("playing: WIPE", c_wipe(1), MOD_EBUSY);
        list();
        expect("playing: LIST", at_page(16)->rc, 0);
    }
    song.playing = 0, transport_req = 0;
    expect("playing: nothing written", same_but(0, 0, 0, 0), 1);
    expect("stopped: DATA goes on", c_data(place_at, 0, img, 256), 0);
    song.playing = 1;
    expect("playing: BEGIN", c_begin(MODK_INSERT, 13, 700, 8, 0), MOD_EBUSY);
    song.playing = 0;
}

static uint32_t listed(void)                            /* how many synths EDIT > ENGINE has, JUNO among them: + 100 */
{
    int16_t *vp;
    return (uint32_t)syn_desc(X_ENG, &vp)->max + (eng_listed(ENGI_JUNO, TSEL->eng_req) ? 100u : 0u);
}
static void types(void)                                 /* the list of synths with one missing */
{
    uint32_t n;
    fresh();
    set_engine_of(&trk[0], 0), trk[0].engine = trk[0].eng_req;
    n = listed();
    expect("ENGINE: JUNO, not installed, is not in the list", n < 100u, 1);
    expect("JUNO installed", install(MODK_ENGINE, ENGI_JUNO, 3000, 3, 0), 0);
    restart();
    expect("ENGINE: now it is", listed(), n + 101u);
    set_engine_of(&trk[0], 0), trk[0].engine = trk[0].eng_req;
}

/* the first start after an update: the modules are not in yet. The working sound waits for them, and its name with it */
static void updated(void)
{
    static project_t pj;
    track_t *t = &trk[0];
    const engine_t *was0 = ENGINES[0];
    proj_x10_t *x = &proj_x10s[proj_x10_at(&pj)];
    int16_t v[P_COUNT], g[5];
    uint32_t i, k, bad = 0;
    side2_t sd;
    fresh();
    set_engine_of(t, 0), apply_preset_to(t, 3);
    t->p[P_E0] = 1080, t->p[P_E3] = 1555;              /* (as the organ's own drawbars) */
    fx_set_type(1, FT_MOD1 + 5);
    song.g[G_FXT(1) + 2u] = 77, song.g[G_FXT(1) + 3u] = 33, song.g[G_FXT(1) + 4u] = 101;
    memcpy(v, t->p, sizeof v), memcpy(g, &song.g[G_FXT(1)], sizeof g);
    proj_capture(&pj);
    ENGINES[0] = &ENG_NONE;
    for (k = 0; k < 2u; k++) {                          /* (loaded, and saved again by itself) */
        t->p[P_E0] = 5, t->preset = 0, song.g[G_FXT(1) + 2u] = 0;
        proj_apply(&pj, 1);
        expect("its synth not in: the sound as it was", memcmp(v, t->p, sizeof v), 0);
        expect("its effect not in: the values as they were", memcmp(g, &song.g[G_FXT(1)], sizeof g), 0);
        expect("its number kept", t->preset, 3);
        proj_capture(&pj);
    }
    ENGINES[0] = was0;
    pj.t[0].preset = 1;                                 /* (the sounds moved from this version to the next) */
    proj_apply(&pj, 1);
    expect("the sounds moved: found by its name", t->preset, 3);
    apply_preset_to(t, 4);
    proj_capture(&pj);
    memset(x->snd, 0, sizeof x->snd), x->chk = proj_hash(x, PROJ_X10_V1 - 4u);
    pj.t[0].preset = 1;
    proj_apply(&pj, 1);
    expect("an older version's: found by its values", t->preset, 4);
    pj.t[0].preset = 1, pj.t[0].p[PROJ_E0]++;
    proj_apply(&pj, 1);
    expect("an older version's, changed by hand: no wrong name", t->preset, PRESET_NONE);
    for (i = 0; i < ENGINES[0]->npresets; i++) {        /* the pads: another synth's sound comes back whole */
        set_engine_of(PADS, 0), apply_preset_to(PADS, i);
        memcpy(v, PADS->p, sizeof v);
        proj_capture(&pj);
        memset(&PADS->p[PROJ_E0], 0, (P_E0 - PROJ_E0) * 2u);
        proj_apply(&pj, 1);
        bad += memcmp(v, PADS->p, sizeof v) != 0;
    }
    expect("the pads' sound the same after a restart", bad, 0);
    fav[2] = FAV_USER | 4u, fav[5] = 11;
    side_fill(&sd);
    fav[2] = 1, fav[5] = 2;
    sd.a.magic = 0x37504C43u, sd.a.crc = st_crc32(&sd.a, sizeof sd.a - 4u);
    side_take(&sd);
    expect("favourites of before: the player's own stay, the factory ones are the live set", fav[2] == (FAV_USER | 4u) && fav[5] == 2, 1);
    fx_set_type(1, FT_OFF);
    set_engine_of(PADS, 0), set_engine_of(t, 0), t->engine = t->eng_req;
}

static void again(void)                                 /* RESTART: asked for here, main.c does it */
{
    fresh();
    keep();
    expect("RESTART: nobody asked", mod_restart_due(1), 0);
    song.playing = 1;
    expect("RESTART while playing", (begin_frame(), send(ED_RESTART)), MOD_EBUSY);
    song.playing = 0, transport_req = 1;
    expect("RESTART while it starts", (begin_frame(), send(ED_RESTART)), MOD_EBUSY);
    transport_req = 0;
    expect("RESTART with something after it", (begin_frame(), w1(1), send(ED_RESTART)), MOD_EARGS);
    fm1_ms += 1000u;
    expect("RESTART refused: none", mod_restart_due(1), 0);
    expect("RESTART", (begin_frame(), send(ED_RESTART)), 0);
    expect("RESTART: the reply first", mod_restart_due(1), 0);
    fm1_ms += MOD_RESTART_MIN;
    expect("RESTART: not while it sounds", mod_restart_due(0), 0);
    expect("RESTART: now", mod_restart_due(1), 1);
    expect("RESTART: once", mod_restart_due(1), 0);
    expect("RESTART", (begin_frame(), send(ED_RESTART)), 0);
    fm1_ms += MOD_RESTART_MAX;
    expect("RESTART: it never got quiet", mod_restart_due(0), 0);
    expect("RESTART: given up", mod_restart_due(1), 0);
    expect("RESTART writes no flash", same_but(0, 0, 0, 0), 1);
}

static void full(void)
{
    uint32_t i, n = 0, k, run;
    fresh();
    keep();
    expect("the whole area", install(MODK_INSERT, 12, 0x1F000u, 1, 0), 0);
    expect("the whole area: nothing outside", same_but(16, 512, 0, 0), 1);
    list();
    expect("the whole area: none free", li_free + li_run, 0);
    restart();
    list();
    expect("the whole area: it runs", at_page(16)->runs, 1);
    expect("full", c_begin(MODK_INSERT, 13, 700, 8, 0), MOD_EROOM);
    expect("full: also to replace", c_begin(MODK_INSERT, 12, 700, 8, 1), MOD_EROOM);
    expect("full: removing works", c_del(16), 0);
    expect("removed: the room is not back yet", c_begin(MODK_INSERT, 12, 700, 8, 0), MOD_EROOM);

    fresh();                                            /* many small ones: one number again and again, never tidied */
    keep();
    for (i = 0; i < 500u; i++) {
        uint32_t rc = install(MODK_INSERT, 12, 260u + 4u * (rnd() % 300u), i, 1);
        if (rc) {
            expect("until it is full", rc, MOD_EROOM);
            break;
        }
        n++;
    }
    expect("until it is full: many", n > 80u && n < 249u, 1);
    expect("until it is full: nothing outside", same_but(16, 512, 0, 0), 1);
    list();
    expect("LIST in several parts", li_n, n);
    for (i = k = 0; i < li_n; i++)
        k += li[i].state == 1u && li[i].rc == 0u;
    expect("one of them on", k, 1);
    restart();
    expect("a start with more than its list holds", mod_insert(12) != 0, 1);

    fresh();                                            /* leftovers in the area: only blank pages are taken */
    for (i = 16; i < 512u; i++)
        if (i % 7u == 0)
            nor[FM_MODULES + i * 256u + (rnd() & 255u)] = 0x7F;
    keep();
    expect("leftovers: 7 pages do not fit", c_begin(MODK_INSERT, 12, 7u * 256u, 8, 0), MOD_EROOM);
    expect("leftovers: 6 do", install(MODK_INSERT, 12, 6u * 256u, 1, 0), 0);
    expect("leftovers: between them", place_at % 7u, 1);
    expect("leftovers: nothing else written", same_but(place_at, place_at + 6u, 0, 0), 1);
    list();
    for (i = 16, run = 0; i < 512u; i++)
        run += i % 7u != 0;
    expect("leftovers: not counted as free", li_free, run - 6u);
}

/* the power goes in every single write of an install that replaces, at several bytes of it */
static void cuts(void)
{
    static const uint32_t BYTES[] = {0, 1, 40, 60, 61, 62, 63, 64, 100, 255, 256};
    uint32_t k, b, old, nb, newp, eng = 0, neu = 0, both = 0;
    for (k = 1;; k++) {
        int done = 0;
        for (b = 0; b < NELEM(BYTES); b++) {
            uint32_t rc, i, ok12 = 0;
            uint32_t s = seed;
            seed = 99;
            fresh();
            seed = s;
            install(MODK_INSERT, 12, 900, 1, 0), old = place_at;       /* the old one, and a neighbour */
            install(MODK_ENGINE, 23, 2100, 5, 0), nb = place_at;
            restart();
            keep();
            fl_cut_at = (int)k, fl_cut_bytes = BYTES[b];
            rc = install(MODK_INSERT, 12, 1300, 2, 1), newp = nb + NPG(2100u);
            done = fl_cut_at > 0;                       /* (it ended before the k-th write) */
            if (!done)
                expect("cut: the editor hears of it", rc != 0, 1);
            restart();
            expect("cut: only its pages and the old state", same_but(newp, newp + NPG(1300u), old, 0), 1);
            list();
            expect("cut: the neighbour runs", at_page(nb)->runs == 1u && at_page(nb)->rc == 0u, 1);
            for (i = 0; i < li_n; i++)
                if (li[i].kind == MODK_INSERT && li[i].runs) {
                    ok12++;
                    expect("cut: what runs is whole", li[i].rc, 0);
                    li[i].page == old ? eng++ : neu++;
                }
            expect("cut: one of the two runs", ok12, 1);
            both += at_page(old)->state == 1u && at_page(newp)->state == 1u;
            rc = install(MODK_INSERT, 12, 1300, 2, 1);  /* and it can be done again */
            expect("cut: again", rc, 0);
            newp = place_at;
            restart();
            list();
            expect("cut: again: it runs", at_page(newp)->runs, 1);
            if (done)
                break;
        }
        if (done)
            break;
    }
    expect("cut: every write was cut", k, NPG(1300u) + 2u + 1u);   /* (pages, on, the old one's state) */
    expect("cut: old and new were both seen", eng && neu && both, 1);
    /* a write that fails while the power stays: said, and the next BEGIN finds other pages */
    fresh();
    fl_fail_at = 2;
    expect("a failed write", install(MODK_INSERT, 12, 900, 1, 0), MOD_EFLASH);
    expect("then DATA is refused", c_data(16, 256, img + 256, 256), MOD_EORDER);
    expect("then it goes elsewhere", install(MODK_INSERT, 12, 900, 1, 0), 0);
    expect("elsewhere", place_at, 16 + NPG(900u));
}

static void wipes(void)
{
    uint32_t i, k;
    fresh();
    keep();
    expect("WIPE of the package's sector", c_wipe(0), MOD_EARGS);
    expect("WIPE past the area", c_wipe(32), MOD_EARGS);
    expect("WIPE far past it", c_wipe(127), MOD_EARGS);
    expect("WIPE refused: nothing erased", same_but(0, 0, 0, 0), 1);
    expect("install", install(MODK_ENGINE, 23, 5000, 1, 0), 0);
    expect("install", install(MODK_INSERT, 12, 5000, 1, 0), 0);
    restart();
    set_engine_of(&trk[0], 23);
    trk[0].engine = trk[0].eng_req, trk[0].p[P_ITYPE] = 12, trk[0].p[P_IMIX] = 100;
    expect("WIPE", c_wipe(1), 0);
    expect("WIPE: no module is left in the tables", ENGINES[23] == &ENG_NONE && mod_insert(12) == 0 && !mod_eng[23], 1);
    audio_blocks(50);                                   /* the sound that used it: silent, and nobody calls the erased code */
    ui_frame();
    for (i = 2; i < 32u; i++)
        c_wipe(i);
    expect("WIPE of all: as at first", same_but(0, 0, 0, 0), 1);
    list();
    expect("WIPE of all: free", li_free, 496);
    trk[0].p[P_ITYPE] = 0;
    for (k = 1; k < 4u; k++) {                          /* the power goes in TIDY's erases */
        fresh();
        install(MODK_ENGINE, 23, 2000, 1, 0), install(MODK_INSERT, 12, 9000, 1, 0);
        restart();
        keep();
        fl_cut_at = (int)k, fl_cut_bytes = rnd() & 255u;
        for (i = 2; i < 5u; i++)
            c_wipe(i);
        restart();
        list();
        expect("cut in WIPE: what lies before it runs", at_page(16)->runs, 1);
        expect("cut in WIPE: the rest is refused", mod_insert(12) == 0, 1);
        expect("cut in WIPE: nothing outside", same_but(32, 80, 0, 0), 1);
        for (i = 2; i < 5u; i++)
            expect("cut in WIPE: again", c_wipe(i), 0);
        expect("cut in WIPE: room again", install(MODK_INSERT, 12, 9000, 1, 0), 0);
    }
}

/* any frames: nothing outside the area changes, its first sector neither, and the driver never has to refuse */
static void any(uint32_t rounds)
{
    uint32_t i, k, n, ok = 0;
    fresh();
    keep();
    fl_bad = 0;
    for (i = 0; i < rounds; i++) {
        uint32_t cmd = ED_MOD_LIST + rnd() % 7u;
        song.playing = rnd() % 16u == 0;
        if (rnd() % 3u == 0) {                          /* a right one, so that there is something to break */
            uint32_t kind = 1u + rnd() % 2u;
            ok += install(kind, kind == 1u ? 23u + rnd() % 4u : 12u + rnd() % 2u, 1400u + 4u * (rnd() % 2000u), i, 1) == 0;
        }
        begin_frame();
        n = rnd() % 24u;
        if (cmd == ED_MOD_WIPE && rnd() % 8u)
            continue;
        for (k = 0; k < n; k++)
            w1(rnd() % 3u ? rnd() % 32u : rnd());
        if (rnd() % 2u) {                               /* the right length for the command, a likely place */
            static const uint8_t LEN[7] = {2, 13, 20, 3, 2, 9, 1};
            fn = LEN[cmd - ED_MOD_LIST];
            if (cmd >= ED_MOD_DATA && cmd <= ED_MOD_GET && cmd != ED_MOD_WIPE)
                fa[0] = (uint8_t)(place_at & 127u), fa[1] = (uint8_t)(place_at >> 7);
        }
        send(cmd);
        if (i % 50u == 0) {
            song.playing = 0;
            restart();
        }
    }
    song.playing = 0;
    expect("any frames: only the modules' sectors change", same_but(16, 512, 0, 0), 1);
    expect("any frames: the driver refused nothing", fl_bad, 0);
    expect("any frames: installs in between", ok > 20u, 1);
    restart();
    list();
}

int main(int argc, char **argv)
{
    if (argc > 1)
        seed = (uint32_t)atoi(argv[1]);
    harness_init();
    begin_frame();
    send(ED_INFO);
    expect("INFO: the protocol, then the capabilities (modules, HOME)", rx_last[rx_n - 3u] == ED_PROTO && (rx_last[rx_n - 2u] & 5u) == 5u, 1);
    orders();
    reads();
    busy();
    again();
    types();
    updated();
    full();
    cuts();
    wipes();
    any(4000);
    printf("module install: %u checks, %u wrong\n", cases, fails);
    return fails != 0;
}
