/* SPDX-License-Identifier: GPL-3.0-only */
/* Modules (firmware/src/module.c, docs/modules.md): the base with FELUCCA_MODULES=1, for the host and for pi32v2 in the
 * simulator (tests/module_test.py builds and runs both). The synth is simrender.c's.
 *   host:  module_test format FILE.tbm    the checks against damaged modules, and damaged descriptions
 *          module_test render E PI MODE BLOCKS    a phrase's hash; the modules are linked in (MOD_NATIVE). With MOD_LEFT=0
 *          it is the reference: every engine built in, as in the default firmware
 *          MT_PLAIN: a base without modules, the reference for the synths that are never in the program (eng_new.c)
 *   pi32v2: the modules lie in the simulated flash as built; mt_boot loads them as the FM-1 does */
#ifndef MT_PLAIN
#define FELUCCA_MODULES 1
#endif
#define MOD_RAM_LEN 0x5000u
#include <stdint.h>
#include "../firmware/hal/fm1_flash_map.h"
#ifdef SIMRENDER_HOST
#include <stddef.h>
static uint8_t mt_flash[FM_MODULES_END - FM_MODULES];
static uint8_t mod_ram[];
static uint32_t mt_addr(const void *p);
static const void *mt_ptr(uint32_t a);
#define MOD_FLASH(off) (&mt_flash[(off) - FM_MODULES])
#define MOD_ADDR(p) mt_addr((const void *)(p))
#define MOD_PTR(a) mt_ptr(a)
#else
#define MOD_FLASH(off) ((const uint8_t *)(0x02000000u + (off) - 0x4000u))
#endif
#define main simrender_main
#include "simrender.c"
#undef main

/* MODE: bit 0 UNISON, bit 1 the insert module (P_ITYPE), bit 2 SPREAD, bit 3 the insert's MIX at 0, bit 4 SOFT at MIX 0 */
uint32_t mt_render(uint32_t e, uint32_t pi, uint32_t mode, uint32_t nb)
{
    static const uint8_t NOTES[5] = {48, 55, 60, 64, 91};
    track_t *t = &trk[0];
    uint32_t i;
    sr_setup(e, pi);
    if (t->p[P_ITYPE] >= MOD_FX_FIRST)              /* (TUBE BASS, ROCK GUITAR: their effect is a module this test does not have; */
        t->p[P_ITYPE] = 0;                          /* it compares the synths) */
    if (mode & 1u)
        t->p[P_VOICE] = V_UNISON;
    if (mode & 2u)
        t->p[P_ITYPE] = MOD_FX_FIRST, t->p[P_IA] = 50, t->p[P_IB] = 110, t->p[P_IC] = 100, t->p[P_IMIX] = mode & 8u ? 0 : 100;
#ifdef SIMRENDER_HOST
    if ((mode & 2u) && getenv("VOWEL")) {           /* (the other insert module, with these A,B,C) */
        int a = 0, b = 0, c = 0;
        sscanf(getenv("VOWEL"), "%d,%d,%d", &a, &b, &c);
        t->p[P_ITYPE] = MOD_FX_FIRST + 1, t->p[P_IA] = (int16_t)a, t->p[P_IB] = (int16_t)b, t->p[P_IC] = (int16_t)c;
    }
#endif
    if (mode & 16u)                                 /* (a built-in insert at MIX 0: any TYPE lengthens the part's tail) */
        t->p[P_ITYPE] = IT_SOFT, t->p[P_IMIX] = 0;
    if (mode & 4u)
        t->p[P_SPREAD] = 100;
    for (i = 0; i < 5u; i++) {                      /* (UNISON and a mono sound: each retriggers the one before) */
        sr_note(NOTES[i], 40u + 20u * i);
        sr_run(nb / 10u);
    }
    sr_note(60, 80);                                /* the same note again, under its sounding voice */
    sr_run(nb / 10u);
    for (i = 0; i < 5u; i++)
        sr_note(NOTES[i], 0);
    return sr_run(nb - 6u * (nb / 10u));
}
uint32_t mt_split(void) { return vs_split; }       /* voices rendered by the second core's job */
#ifdef MT_PLAIN
int main(int argc, char **argv)
{
    if (argc < 6)
        return 2;
    printf("%08x ", mt_render((uint32_t)atoi(argv[2]), (uint32_t)atoi(argv[3]), (uint32_t)atoi(argv[4]), (uint32_t)atoi(argv[5])));
    printf("%u\n", mt_split());
    return 0;
}
#else
uint32_t mt_boot(uint32_t skip, uint32_t pc, uint32_t rets) { mod_boot((int)skip, pc, rets); return mod_n; }
uint32_t mt_rc(uint32_t i) { return i < mod_n ? mod_list[i].rc : 0xFFu; }
uint32_t mt_there(uint32_t e) { return ENGINES[e] != &ENG_NONE; }
uint32_t mt_ram(void) { return (uint32_t)(uintptr_t)mod_ram; }
uint32_t mt_code_hi(void) { return mod_code_hi; }

#ifdef SIMRENDER_HOST
#define MT_FLASH 0x0208F000u
#define MT_RAM 0x01C00C00u
static uint32_t mt_addr(const void *p)
{
    const uint8_t *b = p;
    if (b >= mt_flash && b <= mt_flash + sizeof mt_flash)
        return MT_FLASH + (uint32_t)(b - mt_flash);
    if (b >= mod_ram && b <= mod_ram + MOD_RAM_LEN)
        return MT_RAM + (uint32_t)(b - mod_ram);
    return (uint32_t)(uintptr_t)p;
}
static const void *mt_ptr(uint32_t a)
{
    return a - MT_FLASH < sizeof mt_flash ? mt_flash + (a - MT_FLASH) : mod_ram + (a - MT_RAM);
}
extern const mod_engine_t mod_desc_digital, mod_desc_phase, mod_desc_formant, mod_desc_trio, mod_desc_drawbar,
    mod_desc_phys, mod_desc_acid, mod_desc_strings, mod_desc_juno,
    mod_desc_drums, mod_desc_phat, mod_desc_grand, mod_desc_tines, mod_desc_clavi, mod_desc_tapes, mod_desc_five, mod_desc_obie, mod_desc_blade, mod_desc_linear, mod_desc_super, mod_desc_mono1, mod_desc_pipes, mod_desc_mallet;
static const mod_engine_t *const DESC[NENGINES] = {
    [1] = &mod_desc_digital, &mod_desc_phase, [5] = &mod_desc_formant, &mod_desc_trio, &mod_desc_drawbar,
    [10] = &mod_desc_phys, [14] = &mod_desc_acid, &mod_desc_strings, [21] = &mod_desc_juno, [23] = &mod_desc_drums,
    &mod_desc_phat, &mod_desc_grand, &mod_desc_tines, &mod_desc_clavi, &mod_desc_tapes, &mod_desc_five, &mod_desc_obie, &mod_desc_blade, &mod_desc_linear, &mod_desc_super, &mod_desc_mono1, &mod_desc_pipes, &mod_desc_mallet};
extern const mod_fx_t mod_desc_ring, mod_desc_vowel;

/* LOFI NOISE MACRO VPS TERRAIN VECTOR: their numbers stay, nothing has them (26.1) */
#define GONE (1u << 3 | 1u << ENGI_NOISE | 1u << ENGI_MACRO | 1u << ENGI_VPS | 1u << ENGI_TERRAIN | 1u << ENGI_VECTOR)
static uint32_t cases, fails;
static void expect(const char *what, int got, int want)
{
    cases++;
    if (got != want)
        fails++, printf("   FAIL %s: %d, not %d\n", what, got, want);
}
static uint8_t good[0x8000];
static uint32_t good_n;
static void reseal(uint8_t *m)
{
    mod_hdr_t h;
    memcpy(&h, m, sizeof h);
    if (h.size > MOD_HEAD && h.size <= sizeof good)
        h.crc = mod_crc(m + MOD_HEAD, h.size - MOD_HEAD);
    memcpy(m, &h, sizeof h);
    h.hcrc = mod_crc(m, offsetof(mod_hdr_t, hcrc));
    memcpy(m, &h, sizeof h);
}
static int check_at(uint32_t off, uint32_t room)
{
    mod_hdr_t h;
    return mod_check(MOD_FLASH(off), off, room, MOD_ST_ON, &h);
}
static mod_hdr_t *put(void)                         /* the good module in blank flash */
{
    memset(mt_flash, 0xFF, sizeof mt_flash);
    memcpy(mt_flash + 0x1000, good, good_n);
    return (mod_hdr_t *)(void *)(mt_flash + 0x1000);
}
#define ROOM (FM_MODULES_END - MOD_FIRST)
#define FIELD(what, set, want) do { mod_hdr_t *h = put(); set; reseal(mt_flash + 0x1000); \
        expect(what, check_at(MOD_FIRST, ROOM), want); } while (0)

static int format_test(const char *path)
{
    FILE *f = fopen(path, "rb");
    mod_hdr_t *h;
    uint32_t i, k, seed = 1;
    if (!f || (good_n = (uint32_t)fread(good, 1, sizeof good, f)) < 256u)
        return printf("cannot read %s\n", path), 1;
    fclose(f);
    h = (mod_hdr_t *)(void *)good;
    h->layout = MOD_LAYOUT, h->need = sizeof(mod_host_t);   /* (this host's structs are not the FM-1's) */
    h->state = MOD_ST_ON;
    reseal(good);
    put();
    expect("a good module", check_at(MOD_FIRST, ROOM), MOD_OK);
    for (i = 0; i < good_n * 8u; i++) {             /* one bit wrong, anywhere */
        put();
        mt_flash[0x1000 + i / 8u] ^= (uint8_t)(1u << (i % 8u));
        if (check_at(MOD_FIRST, ROOM) == MOD_OK)
            expect("one wrong bit", (int)i, -1);
        cases++;
    }
    for (i = 0; i < good_n; i += 4u) {              /* the write cut off: the rest blank; with and without its last step */
        put();
        memset(mt_flash + 0x1000 + i, 0xFF, good_n - i);
        ((mod_hdr_t *)(void *)(mt_flash + 0x1000))->state = MOD_ST_ON;
        if (check_at(MOD_FIRST, ROOM) == MOD_OK)
            expect("a write cut off", (int)i, -1);
        cases++;
    }
    FIELD("not marked as written", h->state = MOD_ST_WRITING, MOD_ESTATE);
    FIELD("removed", h->state = MOD_ST_GONE, MOD_ESTATE);
    FIELD("another ABI", h->abi++, MOD_EABI);
    FIELD("other structs", h->layout ^= 1u, MOD_EABI);
    FIELD("needs a newer base", h->need += 4u, MOD_EABI);
    FIELD("no kind", h->kind = 0, MOD_EKIND);
    FIELD("a kind of a later base", h->kind = MODK_STEREO + 1u, MOD_EKIND);
    FIELD("a built-in engine's number", h->id = 12, MOD_EID);
    FIELD("a number past the table", h->id = NENGINES, MOD_EID);
    FIELD("linked elsewhere in flash", h->link += 0x100u, MOD_ELINK);
    FIELD("linked into the synth's RAM", h->link = 0x01C08000u, MOD_ELINK);
    FIELD("linked past the modules' RAM", h->link = MT_RAM + MOD_RAM_LEN - 8u, MOD_ELINK);
    FIELD("a link that wraps", h->link = 0xFFFFFFF8u, MOD_ELINK);
    FIELD("the description in the head", h->desc = h->link, MOD_EDESC);
    FIELD("the description past the end", h->desc = h->link + h->size - 4u, MOD_EDESC);
    FIELD("the description elsewhere", h->desc = 0xFFFFFFFCu, MOD_EDESC);
    FIELD("too much state", h->ram = sizeof(eng_arena_t) + 1u, MOD_ERAM);
    FIELD("size 0", h->size = 0, MOD_ESIZE);
    FIELD("size odd", h->size = good_n - 1u, MOD_ESIZE);
    FIELD("size past the area", h->size = ROOM + 4u, MOD_ESIZE);
    FIELD("size 2^32 - 4", h->size = 0xFFFFFFFCu, MOD_ESIZE);
    FIELD("more relocations than bytes", h->nrel = 0xFFFFu, MOD_ESIZE);
    FIELD("a name without an end", memset(h->name, 'A', 12), MOD_ESIZE);
    put();
    expect("no room for a head", check_at(MOD_FIRST, 60u), MOD_ENONE);
    expect("no room for it all", check_at(MOD_FIRST, good_n - 4u), MOD_ESIZE);
    for (k = 0; k < 200u; k++) {                    /* an area full of anything: nothing starts, the scan ends */
        for (i = 0; i < sizeof mt_flash; i++)
            seed = seed * 1664525u + 1013904223u, mt_flash[i] = (uint8_t)(seed >> 24);
        for (i = 0; i < 64u; i++) {                 /* (with heads that look right but for their CRC) */
            memcpy(mt_flash + 0x1000 + i * 0x600u, good, 4u + (seed >> 5) % 52u);
            seed = seed * 1664525u + 1013904223u;
        }
        mod_n = 0;
        mod_boot(0, 0, 0);
        for (i = 0; i < mod_n; i++)
            if (mod_list[i].rc == MOD_OK)
                expect("random bytes", (int)mod_list[i].off, 0);
        cases++;
    }
    /* descriptions: a good one, then one thing wrong at a time */
    expect("PHASE's description", (mod_lo = 0, mod_hi = 0xFFFFFFFFu, mod_engine_ok(&mod_desc_phase)), 1);
    expect("RING's description", mod_fx_ok(&mod_desc_ring), 1);
    expect("a free INSERT number has no name", TP[P_ITYPE].names[MOD_FX_FIRST + 1][0] == '-', 1);
    expect("VOWEL registers", mod_register(MODK_INSERT, MOD_FX_FIRST + 1, 32, &mod_desc_vowel, 0, 0xFFFFFFFFu), MOD_OK);
    expect("the INSERT shows its name", !strcmp(TP[P_ITYPE].names[MOD_FX_FIRST + 1], "VOWEL"), 1);
    mod_off();
    expect("and after it is gone, none", TP[P_ITYPE].names[MOD_FX_FIRST + 1][0] == '-', 1);
    mod_lo = 0, mod_hi = 0xFFFFFFFFu;
    expect("VOWEL's description", mod_fx_ok(&mod_desc_vowel), 1);
    for (i = 0; i < NENGINES; i++) {
        expect("an engine that can leave has a module", DESC[i] != 0, i < ENGI_MOD ? (MOD_LEFT_RACK & ~GONE) >> i & 1u : i < ENGI_MOD + ENG_NEW);
        if (GONE >> i & 1u)
            expect("one that is out for good is not in the base either", ENGINES[i] == &ENG_NONE, 1);
        if (DESC[i]) {
            expect("its description", mod_engine_ok(DESC[i]), 1);
            expect("it is not in the base", ENGINES[i] == &ENG_NONE, 1);
        }
    }
    expect("PHASE registers", mod_register(MODK_ENGINE, 2, 0, &mod_desc_phase, 0, 0xFFFFFFFFu), MOD_OK);
    expect("in the list: PHASE, which is there, and not ACID", eng_listed(2, 0) && !eng_listed(ENGI_ACID, 0), 1);
    expect("but the one playing is, even so", eng_listed(ENGI_ACID, ENGI_ACID), 1);
    mod_off();
    mod_lo = 0, mod_hi = 0xFFFFFFFFu;
#define BAD(what, set) do { mod_engine_t d = mod_desc_phase; engine_t e = *d.eng; d.eng = &e; set; \
        expect(what, mod_engine_ok(&d), 0); } while (0)
    {
        static const char LONG[] = "A NAME THAT IS TOO LONG";
        static const mod_page_t PG = {"BARS", MODW_BARS, MODKEY_PICK, 6, 3, 0}, PG2 = {"BARS", MODW_N, 0, 0, 8, 0};
        static const mod_ui_t U = {&PG, 1}, U2 = {&PG2, 1}, U3 = {&PG, 9};
        preset_t p = mod_desc_phase.eng->presets[0];
        BAD("no render", e.render = 0; mod_lo = 1);
        mod_lo = 0;
        BAD("an odd code address", e.render = (void (*)(track_t *, voice_t *, int32_t *, uint32_t, const vmod_t *))((uintptr_t)e.render + 1u));
        BAD("a long name", e.name = LONG);
        BAD("no presets", e.npresets = 0);
        BAD("a default out of range", e.edit[3].def = 128);
        BAD("a range upside down", e.edit[3].min = 127; e.edit[3].max = 0);
        BAD("a list without names", e.edit[3].fmt = F_ENUM);
        BAD("a format of a later base", e.edit[3].fmt = F_SPLIT + 1);
        BAD("a preset's value out of range", p.e[0] = -1; e.presets = &p; e.npresets = 1);
        BAD("a macro past the parameters", e.macro[2] = 255);
        BAD("its own envelope without done()", e.ownenv = 1; e.done = 0);
        BAD("more voices than there are", e.poly = NVOICE + 1);
        BAD("a page past its values", d.ui = &U);
        BAD("a widget of a later base", d.ui = &U2);
        BAD("too many pages", d.ui = &U3);
    }
    {   /* a sound whose module is not there: silent, its values left as they are */
        static const int16_t OWN[8] = {-128, 127, -1, 0, 1, 63, 100, -77};
        track_t *t = &trk[0];
        uint32_t b;
        int loud = 0;
        sr_setup(ENGI_MOD, 0);
        memcpy(&t->p[P_E0], OWN, sizeof OWN);
        sr_note(60, 100);
        for (b = 0; b < 300u; b++) {
            sr_run(1);
            for (i = 0; i < 2u * CTL; i++)
                loud |= sr_out[i] != 0;
        }
        expect("a missing module is silent", loud, 0);
        expect("a missing module's sound keeps its values", memcmp(&t->p[P_E0], OWN, sizeof OWN), 0);
        for (i = 0; i < 8u; i++)
            expect("a missing module's ranges hold any stored value", ENGINES[ENGI_MOD]->edit[i].min == -128 && ENGINES[ENGI_MOD]->edit[i].max == 127, 1);
    }
    printf("module format: %u cases, %u wrong\n", cases, fails);
    return fails != 0;
}

int main(int argc, char **argv)
{
    uint32_t i;
    if (argc == 3 && !strcmp(argv[1], "format"))
        return format_test(argv[2]);
    if (argc < 6)
        return 2;
    i = (uint32_t)atoi(argv[2]);
    if (mod_place(i) &&                             /* (as linked by the host: nothing to check the addresses against) */
        mod_register(MODK_ENGINE, i, 0, DESC[i], 0, 0xFFFFFFFFu) != MOD_OK)
        return 3;
    if ((atoi(argv[4]) & 2) && !getenv("NO_RING") && mod_register(MODK_INSERT, MOD_FX_FIRST, 8, &mod_desc_ring, 0, 0xFFFFFFFFu) != MOD_OK)
        return 3;
    if (getenv("VOWEL") && mod_register(MODK_INSERT, MOD_FX_FIRST + 1, 32, &mod_desc_vowel, 0, 0xFFFFFFFFu) != MOD_OK)
        return 3;
    printf("%08x ", mt_render((uint32_t)atoi(argv[2]), (uint32_t)atoi(argv[3]), (uint32_t)atoi(argv[4]), (uint32_t)atoi(argv[5])));
    printf("%u\n", mt_split());
    return 0;
}
#endif
#endif
