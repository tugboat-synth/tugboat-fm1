/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 The Tugboat authors */
/* 26.1: the four effects of a sound (fx_slots.c), the matrix on them, NEXT (TUGBOAT_SYNTH 1).
 *   MATRIX    every effect destination changes the sound and comes back to it bit for bit when its AMT is 0 again;
 *             the knobs' own values untouched; NEXT: the wheel at 0 leaves the next slot nothing, at 127 all of it;
 *             ATK from the velocity; LFO 1's rate; the feedback still moves after the note is gone
 *   TYPES     every effect in every slot: heard, bounded, no DC; its tail ends; OFF is the dry sound bit for bit
 *   LAYOUTS   ten layouts, ten sounds; the same for one effect alone; MODE; everything up: it dies away; a loop at full
 *             FEEDBACK sings, stays bounded and ends when it is turned down
 *   CLICKS    types, layouts, modes, mixes changed under a held chord, a fast LFO on each destination: no crack
 *   OLD       a sound of before (DRIVE, INSERT, FILTER, the sends) becomes slots; MIDI's sends; SPACE
 *   STORES    all of it kept by a project and a user preset; as an older version reads them: its new slots OFF */
#define main hostsim_main
#include <stddef.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "hostsim.c"
#undef main
#define PROJ_HOST 1
static const uint8_t TRK_DEF[NPART][2] = {{ENGI_HYBRID, 0}, {1, 0}, {4, 5}};
static uint32_t trk_def_engine(uint32_t i) { return i < NPART ? TRK_DEF[i][0] : 0u; }
#include "../firmware/src/project.c"
#define UP_HOST 1
#include "../firmware/src/upreset.c"

static int fails;
static void ok(int c, const char *what)
{
    printf("fx slots: %-100s %s\n", what, c ? "ok" : "FAIL");
    fails += !c;
}
#define NCAP (CTL * 3000u)
/* each render in a process of its own, from the same start (random phases, tails, the mixer's glides): what it leaves is
 * in memory they share */
static struct shared {
    int32_t l[NCAP], r[NCAP], ref[NCAP], snd[6][CTL * 400];
    uint32_t n;
    double v[4];
} *sh;
#define cl sh->l
#define cr sh->r
#define ref_l sh->ref
#define ncap sh->n
#define ALONE(...) do { pid_t pid_; int st_ = 0; fflush(stdout); pid_ = fork(); \
    if (!pid_) { __VA_ARGS__; fflush(stdout); _exit(0); } \
    if (pid_ < 0 || waitpid(pid_, &st_, 0) != pid_ || st_) ok(0, "a render that crashed"); } while (0)
static void run(uint32_t nb)
{
    static int32_t o[CTL * 2];
    uint32_t b, i;
    ncap = 0;
    for (b = 0; b < nb; b++) {
        mix_block(o, CTL);
        for (i = 0; i < CTL && ncap < NCAP; i++)
            cl[ncap] = o[2 * i], cr[ncap++] = o[2 * i + 1];
    }
}
static double rms(uint32_t a, uint32_t n)
{
    double e = 0;
    uint32_t i;
    for (i = a; i < a + n && i < ncap; i++)
        e += (double)cl[i] * cl[i] + (double)cr[i] * cr[i];
    return sqrt(e / (2.0 * n));
}
static int32_t peak(void)
{
    int32_t m = 0;
    uint32_t i;
    for (i = 0; i < ncap; i++) {
        int32_t a = abs(cl[i]), b = abs(cr[i]);
        m = a > m ? a : m, m = b > m ? b : m;
    }
    return m;
}
static int32_t d2max(void)                           /* what a click leaves (tests/clean_test.c) */
{
    int32_t mx = 0;
    uint32_t i;
    for (i = 2; i < ncap; i++) {
        int32_t a = abs(cl[i] - 2 * cl[i - 1] + cl[i - 2]), b = abs(cr[i] - 2 * cr[i - 1] + cr[i - 2]);
        mx = a > mx ? a : mx, mx = b > mx ? b : mx;
    }
    return mx;
}
static void clear_tails(void)
{
    memset(&fx, 0, sizeof fx);
    memset(cho_buf, 0, sizeof cho_buf), memset(dly_buf, 0, sizeof dly_buf);
    memset(rev_line, 0, sizeof rev_line), memset(rev_ap, 0, sizeof rev_ap);
    memset(fs, 0, sizeof fs), memset(fs_cl, 0, sizeof fs_cl), memset(&fs_jc, 0, sizeof fs_jc);
    fs_e = 32768, fs_still = FS_IDLE, fs_fb_on = 0, fs_lay = 0, fs_fbg = 0;
    memset(jc, 0, sizeof jc);
    memset(&lim_dac, 0, sizeof lim_dac), lim_dac.env = LIM_T, lim_dac.g = 32768;
    pl.ready = 0;
}
static void put(uint32_t k, int ty, int mix)         /* effect ty in slot k + 1, its values as they come */
{
    fx_set_type(k, ty);
    if (mix >= 0)
        song.g[G_FXT(k) + 1u] = (int16_t)mix;
}
static track_t *fresh(void)                          /* ANALOG, plain, dry */
{
    track_t *t = &trk[0];
    uint32_t i;
    host_tracks_init();
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (i = 0; i < NPART; i++)
        memset(trk[i].mm, 0, sizeof trk[i].mm), trk[i].mm_on = 0;
    clear_tails();
    memset(part_ctl, 0, sizeof part_ctl);
    host_preset(t, 0, 0);
    fxs_put(0);
    for (i = 0; i < P_E0; i++)
        t->p[i] = TP[i].def;
    t->p[P_SUS] = 127, t->p[P_REL] = 30;
    t->p[P_MWDST] = MD_OFF, t->p[P_ATDST] = MD_OFF;     /* (the wheel: only the matrix's) */
    return t;
}
static void slot(track_t *t, uint32_t k, int s, int d, int a)
{
    uint32_t id = mx_pid(k);
    t->p[id] = (int16_t)s, t->p[id + 1u] = (int16_t)d, t->p[id + 2u] = (int16_t)a;
}
static void chord(track_t *t) { trk_note_on(t, 48, 100), trk_note_on(t, 55, 100), trk_note_on(t, 64, 100); }
static double differs(void)                          /* the capture against ref_l */
{
    double d = 0;
    uint32_t i;
    for (i = 0; i < ncap; i++)
        d += fabs((double)cl[i] - ref_l[i]);
    return d / ncap;
}

static void fx_on(void)                               /* four of them on, half way */
{
    put(0, FT_FLANGER, 60), song.g[G_FX1A] = 60, song.g[G_FX1B] = 60;
    put(1, FT_FILTER, 60), song.g[G_FX2A] = -20;
    put(2, FT_CHORUS, 50);
    put(3, FT_DELAY, 50), song.g[G_FX4A] = 2, song.g[G_FXLAY] = FL_DUB, song.g[G_FXFB] = 40;
}
#define REF() memcpy(ref_l, cl, sizeof ref_l)
static int same_knobs(const int16_t *keep, const track_t *t) { return !memcmp(keep, t->p, sizeof t->p); }
static void test_dest(void)
{
    uint32_t d;
    char b[120];
    ALONE(track_t *t = fresh(); fx_on(); chord(t); run(2400); REF());
    ALONE(track_t *t = fresh(); fx_on(); chord(t); run(2400));
    ok(differs() == 0, "(the same sound twice: the same samples)");
    ALONE(track_t *t = fresh(); fx_on(); slot(t, 0, MS_MW, MT_FXM, 0); slot(t, 1, MS_LFO1, MT_FXM + 3, 0);
          part_ctl[0].mw = 100; chord(t); run(2400));
    ok(differs() == 0, "MATRIX > the effects with AMT 0: as no slot, bit for bit");
    for (d = MT_FX; d < MT_COUNT; d++) {
        ALONE(track_t *t = fresh(); int16_t keep[P_COUNT]; fx_on();
              slot(t, 0, MS_MW, (int)d, d == MT_FXM + 3 ? 63 : -63), part_ctl[0].mw = 100;
              memcpy(keep, t->p, sizeof keep); chord(t); run(2400); sh->v[0] = same_knobs(keep, t));
        snprintf(b, sizeof b, "MATRIX > %s: heard (a mean of %.0f), bounded, the knobs as they were", N_MDST[d], differs());
        ok(differs() > 20 && peak() <= 32767 && sh->v[0], b);
    }
    ALONE(track_t *t = fresh(); fx_on(); slot(t, 0, MS_MW, MT_FXM, 63); part_ctl[0].mw = 127; chord(t); run(300);
          ok(t->mm_on && t->mm[MT_FXM - MT_FX] > 100, "MATRIX > FX1MX: the wheel up: all of it");
          sh->v[0] = fails; slot(t, 0, 0, 0, 0); run(60);
          ok(!t->mm_on && !t->mm[MT_FXM - MT_FX], "MATRIX > FX1MX: the slot off: back to the knob, nothing runs");
          sh->v[0] = fails);
    fails = (int)sh->v[0];
    ALONE(track_t *t = fresh(); put(0, FT_DELAY, 100); slot(t, 0, MS_MW, MT_FXB, 63);
          trk_note_on(t, 60, 100); run(200); trk_all_off(t); run(600); part_ctl[0].mw = 127; run(30);
          sh->v[0] = t->mm[MT_FXB - MT_FX]);
    ok(sh->v[0] > 100, "MATRIX > FDBK: moved by the wheel with no note sounding");
}
static void next_case(int ks, int kd, int wheel)     /* the wheel > NEXT in slot ks (-1: none), LFO 2 > PITCH in kd (-1) */
{
    ALONE(track_t *t = fresh(); t->p[P_L2RATE] = 80; part_ctl[0].mw = (uint8_t)wheel;
          if (ks >= 0) slot(t, (uint32_t)ks, MS_MW, MT_NEXT, 63);
          if (kd >= 0) slot(t, (uint32_t)kd, MS_LFO2, MT_PITCH, 30);
          chord(t); run(600));
}
static void test_next(void)
{
    double full, plain;
    next_case(-1, -1, 0), REF();
    next_case(2, 3, 0);
    ok(differs() == 0, "NEXT, the wheel at 0: the next slot gives nothing, bit for bit");
    next_case(5, 6, 0);
    ok(differs() == 0, "NEXT from slot 6 to slot 7 (the two halves of the matrix)");
    next_case(2, 4, 0);
    ok(differs() > 100, "NEXT before an empty slot: scales nothing else");
    next_case(-1, 3, 127), plain = differs();
    next_case(2, 3, 127), full = differs();
    ok(full > plain * 0.8 && plain > 100, "NEXT, the wheel up: the next slot gives all of it");
    next_case(11, -1, 127);
    ok(differs() == 0, "NEXT in the last slot: nothing after it");
}
static void rate_case(int lfo3, int wheel)
{
    ALONE(track_t *t = fresh(); uint32_t *ph = lfo3 ? &t->l3ph : &t->lfo_ph; uint32_t p0;
          t->p[lfo3 ? P_L3RATE : P_LRATE] = 40; slot(t, lfo3 ? 7 : 0, MS_MW, lfo3 ? MT_L3RATE : MT_L1RATE, 63);
          part_ctl[0].mw = (uint8_t)wheel; trk_note_on(t, 60, 100); run(1); p0 = *ph; run(50); sh->v[wheel != 0] = *ph - p0);
}
static void test_times(void)
{
    uint32_t v;
    for (v = 0; v < 4u; v++)                           /* soft, hard; without and with the slot */
        ALONE(track_t *t = fresh(); if (v & 2u) slot(t, 0, MS_VEL, MT_ATK, -64); t->p[P_ATK] = 80;
              trk_note_on(t, 60, v & 1u ? 127 : 20); run(60); sh->v[v] = rms(0, 60 * CTL); if (t->p[P_ATK] != 80) sh->v[v] = 0);
    ok(sh->v[3] / sh->v[1] > 1.5 * sh->v[2] / sh->v[0] && sh->v[2] > 0,
       "MATRIX > ATK from the velocity: a hard note comes in faster, the knob as it was");
    rate_case(0, 0), rate_case(0, 100);
    ok(sh->v[1] > 2 * sh->v[0], "MATRIX > LFO1: its rate up with the wheel");
    rate_case(1, 0), rate_case(1, 100);
    ok(sh->v[1] > 2 * sh->v[0], "MATRIX > LFO3: its rate up with the wheel");
}
static double dc(void)
{
    double a = 0;
    uint32_t i;
    for (i = 0; i < ncap; i++)
        a += cl[i] + cr[i];
    return fabs(a / (2.0 * ncap));
}
static void modes(int m) { uint32_t k; for (k = 0; k < FX_SLOTS; k++) song.g[G_FXM(k)] = (int16_t)m; }
static int is_bus(int ty) { uint32_t c = fx_class(ty); return c && c < 4u; }
static void test_types(void)
{
    uint32_t k;
    int ty;
    char b[140];
    ALONE(track_t *t = fresh(); run(5); chord(t); run(1200); REF());
    ALONE(track_t *t = fresh(); song.g[G_FXLAY] = FL_DUB, song.g[G_FXFB] = 127, modes(FM_SEND); run(5); chord(t); run(1200));
    ok(differs() == 0, "four empty slots: the dry sound bit for bit, whatever the LAYOUT, MODE and FDBK");
    ALONE(track_t *t = fresh(); put(0, FT_DRIVE, -1), put(1, FT_HALL, -1); modes(FM_BYPASS); run(5); chord(t); run(1200));
    ok(differs() == 0, "BYPASS: the dry sound bit for bit");
    for (ty = FT_OFF + 1; ty < FT_MOD1; ty++) {
        double d, e = 0, quiet = 0, off = 0;
        int32_t pk = 0;
        for (k = 0; k < FX_SLOTS; k++) {
            ALONE(track_t *t = fresh(); uint32_t j; put(k, ty, is_bus(ty) ? 90 : 127); if (ty == FT_FILTER) song.g[G_FXT(k) + 2u] = -30;
                  t->p[P_REL] = 0; chord(t); run(1200); trk_all_off(t); sh->v[0] = dc();
                  sh->v[2] = differs();
                  for (j = 0; j < 8u; j++) run(3000);
                  sh->v[1] = rms(2000 * CTL, 900 * CTL); sh->v[3] = peak());
            ALONE(track_t *t = fresh(); put(k, ty, is_bus(ty) ? 90 : 127); if (ty == FT_FILTER) song.g[G_FXT(k) + 2u] = -30; chord(t); run(1200));
            d = differs(), pk = peak() > pk ? peak() : pk;
            e = !k || d < e ? d : e, quiet = sh->v[1] > quiet ? sh->v[1] : quiet, off = sh->v[0] > off ? sh->v[0] : off;
        }
        snprintf(b, sizeof b, "%s in each slot: heard (%.0f), bounded, no DC (%.1f), then silence (%.2f)", N_FXT[ty], e, off, quiet);
        ok(e > 20 && pk <= 32767 && quiet < 1.5 && off < 60 + e / 50, b);
    }
    ALONE(track_t *t = fresh(); put(1, FT_PLATE, -1), put(2, FT_ROOM, -1); chord(t); run(400); sh->v[0] = fs[1].type, sh->v[1] = fs[2].type);
    ok(sh->v[0] == FT_PLATE && sh->v[1] == FT_OFF, "two reverbs asked for: the first one plays");
    fresh();
    put(0, FT_TAPE, -1);
    ok(!fx_free(1, FT_DELAY) && fx_free(0, FT_PING) && fx_free(1, FT_DRIVE) && fx_free(1, FT_MOD1) && !fx_free(1, FT_N), "ALGORITHM passes what another slot has, and one that is not there");
}
static void four(void) { put(0, FT_FOLD, 90), put(1, FT_DELAY, 70), put(2, FT_FILTER, 127), song.g[G_FX3A] = -30, put(3, FT_ROOM, 60); }
/* each slot's own MODE: INSERT at full MIX leaves nothing of what came in, SEND all of it; one slot's leaves the others alone */
static void test_modes(void)
{
#define QUIET t->p[P_LEVEL] = 40
    static int32_t dry[CTL * 800u];
    uint32_t i;
    int ty;
    char b[160];
    ALONE(track_t *t = fresh(); QUIET; run(5); chord(t); run(800));
    memcpy(dry, cl, sizeof dry);
    for (ty = FT_OFF + 1; ty < FT_MOD1; ty++) {
        double ins, send, half = 0, sum = 0;
        ALONE(track_t *t = fresh(); QUIET; put(1, ty, 127); if (ty == FT_FILTER) song.g[G_FX2A] = -30; song.g[G_FX2S] = FM_INSERT; run(5); chord(t); run(800); REF());
        ALONE(track_t *t = fresh(); QUIET; put(1, ty, 127); if (ty == FT_FILTER) song.g[G_FX2A] = -30; song.g[G_FX2S] = FM_SEND; run(5); chord(t); run(800));
        ins = differs(), send = peak();
        for (i = 0; i < 100u * CTL; i++) {              /* too quiet for the limiter: SEND - INSERT is the dry sound */
            double d = (double)cl[i] - ref_l[i] - dry[i];
            half += d * d, sum += (double)dry[i] * dry[i];
        }
        snprintf(b, sizeof b, "%s: SEND is INSERT and the dry sound (off by %.3f of it), bounded", N_FXT[ty], sqrt(half / (sum + 1)));
        ok(ins > 1 && send <= 32767 && (half < sum * 0.05), b);
    }
    ALONE(track_t *t = fresh(); put(0, FT_FOLD, 90), put(3, FT_ROOM, 60); run(5); chord(t); run(800); REF());
    ALONE(track_t *t = fresh(); four(); song.g[G_FX2S] = song.g[G_FX3S] = FM_BYPASS; run(5); chord(t); run(800));
    snprintf(b, sizeof b, "two of four on BYPASS: as if they were not there (%.2f)", differs());
    ok(differs() < 1, b);
}
static void test_layouts(void)
{
    static int32_t snd[FL_N][CTL * 800u];
    uint32_t l, q, m, rt;
    char b[160];
    for (m = 0; m < 2u; m++) {
        uint32_t same = 0;
        int32_t pk = 0;
        for (l = 0; l < FL_N; l++) {
            ALONE(track_t *t = fresh(); four(); song.g[G_FXLAY] = (int16_t)l, modes((int)m), song.g[G_FXFB] = 70; chord(t); run(800));
            pk = peak() > pk ? peak() : pk;
            memcpy(snd[l], cl, sizeof snd[l]);
            for (q = 0; q < l; q++)
                same += !memcmp(snd[q], snd[l], sizeof snd[l]);
        }
        snprintf(b, sizeof b, "%s: ten layouts, ten sounds (%u alike), bounded", N_FXMODE[m], (unsigned)same);
        ok(!same && pk <= 32767, b);
    }
    for (q = 0; q < FX_SLOTS; q++) {
        uint32_t same = 0;
        for (l = 0; l < FL_N; l++) {
            ALONE(track_t *t = fresh(); put(q, q & 1u ? FT_DRIVE : FT_PLATE, 100); song.g[G_FXLAY] = (int16_t)l; run(5); chord(t); run(600); if (!l) REF());
            same += differs() < 1;
            if (differs() >= 1) printf("  slot %u %s: %.1f\n", (unsigned)q + 1u, N_FXLAY[l], differs());
        }
        snprintf(b, sizeof b, "one effect alone in slot %u: the same in every layout", (unsigned)q + 1u);
        ok(same == FL_N, b);
    }
    {   /* two alike side by side are not louder than one */
        double one, two;
        ALONE(track_t *t = fresh(); put(0, FT_SOFT, -1); chord(t); run(600)); one = rms(200 * CTL, 300 * CTL);
        ALONE(track_t *t = fresh(); put(0, FT_SOFT, -1), put(1, FT_SOFT, -1); song.g[G_FXLAY] = FL_ALL; chord(t); run(600)); two = rms(200 * CTL, 300 * CTL);
        snprintf(b, sizeof b, "two alike side by side: as loud as one (%.0f, %.0f)", two, one);
        ok(fabs(two / one - 1) < 0.02, b);
    }
    for (l = 0; l < FL_N; l++)
        for (rt = FT_ROOM; rt <= FT_SHIMMER; rt++) {   /* everything up but the loop: it must die away */
            if (l != FL_LOOP && l != FL_DUB && rt != FT_ROOM && rt != FT_SHIMMER)
                continue;
            ALONE(track_t *t = fresh(); put(0, FT_FUZZ, 127), put(1, FT_TAPE, 127), put(2, (int)rt, 127), put(3, FT_CHORUS, 127);
                  song.g[G_FX2B] = 100, song.g[G_FX2C] = 127, song.g[G_FX3A] = 127, song.g[G_FX3B] = 0; song.g[G_FXLAY] = (int16_t)l;
                  t->p[P_REL] = 0; chord(t); run(1500); trk_all_off(t); run(1500); sh->v[0] = rms(100 * CTL, 700 * CTL);
                  run(3000); run(3000); run(3000); run(3000); sh->v[1] = rms(2000 * CTL, 700 * CTL));
            snprintf(b, sizeof b, "%s, %s, everything up: dies away (%.0f then %.0f)", N_FXLAY[l], N_FXT[rt], sh->v[0], sh->v[1]);
            ok(peak() <= 32767 && sh->v[1] < sh->v[0] * 0.5 + 5, b);
        }
    for (l = FL_LOOP; l <= FL_DUB; l++) {
        double t0, t1;
        ALONE(track_t *t = fresh(); four(); t->p[P_REL] = 0; song.g[G_FXLAY] = (int16_t)l; chord(t); run(300); trk_all_off(t); run(1200)); t0 = rms(600 * CTL, 500 * CTL);
        ALONE(track_t *t = fresh(); four(); t->p[P_REL] = 0; song.g[G_FXLAY] = (int16_t)l; song.g[G_FXFB] = 80; chord(t); run(300); trk_all_off(t); run(1200)); t1 = rms(600 * CTL, 500 * CTL);
        snprintf(b, sizeof b, "%s: FDBK makes the tail longer (%.0f, %.0f)", N_FXLAY[l], t0, t1);
        ok(t1 > t0 * 1.2, b);
        ALONE(track_t *t = fresh(); uint32_t j; put(0, FT_DRIVE, 127), put(1, FT_DELAY, 127), put(2, FT_FUZZ, 127), put(3, FT_HALL, 127);
              song.g[G_FX2B] = 120, song.g[G_FXLAY] = (int16_t)l, song.g[G_FXFB] = 127, t->p[P_REL] = 0;
              chord(t); run(1500); trk_all_off(t); run(3000); run(3000); sh->v[0] = rms(0, 3000 * CTL), sh->v[1] = dc();
              song.g[G_FXFB] = 0, song.g[G_FX2B] = 30, song.g[G_FX3T] = FT_OFF;
              for (j = 0; j < 8u; j++) run(3000);
              sh->v[2] = rms(2000 * CTL, 700 * CTL));
        snprintf(b, sizeof b, "%s, FDBK full through a FUZZ: it sings (%.0f), bounded, no DC (%.0f); turned down it ends (%.1f)", N_FXLAY[l], sh->v[0], sh->v[1], sh->v[2]);
        ok(sh->v[0] > 100 && peak() <= 32767 && sh->v[1] < 150 && sh->v[2] < 3, b);
    }
}
/* a chord held; X done every 100 blocks (j its count): the worst corner against the steady sounds' base */
#define TURN(what, base, setup, X) do { \
    ALONE(track_t *t = fresh(); uint32_t j; (void)t; setup; chord(t); run(700); sh->v[0] = 0; \
          for (j = 0; j < 40u; j++) { X; run(100); sh->v[0] = d2max() > sh->v[0] ? d2max() : sh->v[0]; }); \
    snprintf(b, sizeof b, "%s under a chord: no crack (%d, the steady sound %d)", what, (int)sh->v[0], (int)(base)); \
    ok(sh->v[0] < 2 * (base) + 400, b); } while (0)
static void test_clicks(void)
{
    uint32_t i, k, end;
    int32_t base = 0, a, dry;
    char b[200], w[60];
    ALONE(track_t *t = fresh(); chord(t); run(600); run(1200));
    dry = d2max();
    for (i = 0; i < 3u * FL_N; i++) {                  /* each one's own sound, settled */
        ALONE(track_t *t = fresh(); put(0, FT_SOFT, 90), put(1, FT_DELAY, 70), put(2, FT_FILTER, 127), song.g[G_FX3A] = -30, put(3, FT_ROOM, 60);
              song.g[G_FXLAY] = (int16_t)(i % FL_N), modes((int)(i / FL_N)); chord(t); run(600); run(1200));
        base = d2max() > base ? d2max() : base;
    }
#define SOFTFOUR put(0, FT_SOFT, 90), put(1, FT_DELAY, 70), put(2, FT_FILTER, 127), song.g[G_FX3A] = -30, put(3, FT_ROOM, 60)
    TURN("LAYOUT", base, SOFTFOUR, song.g[G_FXLAY] = (int16_t)((j * 3u + 1u) % FL_N));
    TURN("MODE", base, SOFTFOUR, modes((int)((j + 1u) % 3u)));
    TURN("MIX from one end to the other", base, SOFTFOUR, for (i = 0; i < 4u; i++) song.g[G_FXT(i) + 1u] = j & 1u ? 127 : 0);
    {   /* the drives, each alone: their dry sound waits for the wet (fx.c ins_wait) */
        static const struct { uint8_t t; const char *n; } D[] = {{FT_DRIVE, "DRIVE"}, {FT_FUZZ, "FUZZ"}, {FT_MOD1 + 47u - 12u, "VALVE"}, {FT_MOD1 + 18u - 12u, "AMP"}};
        uint32_t q;
        for (q = 0; q < 4u; q++) {
            int32_t own;
            ALONE(track_t *t = fresh(); put(0, D[q].t, 127); chord(t); run(600); run(1200));
            own = d2max() > dry ? d2max() : dry;
            snprintf(w, sizeof w, "%s, MIX from one end to the other", D[q].n);
            TURN(w, own, put(0, D[q].t, 127), song.g[G_FXT(0) + 1u] = j & 1u ? 127 : 0);
        }
    }
    TURN("FILTER through the middle", dry, put(0, FT_FILTER, 127), song.g[G_FX1A] = (int16_t)(j & 1u ? -6 : 5));
    for (k = FT_OFF + 1; k < FT_MOD1; k++) {
        char w[40];
        ALONE(track_t *t = fresh(); put(0, (int)k, -1); chord(t); run(700); run(1500));
        a = d2max() > dry ? d2max() : dry;
        snprintf(w, sizeof w, "%s on and off", N_FXT[k]);
        TURN(w, a, (void)0, if (j & 1u) put(0, FT_OFF, -1); else put(0, (int)k, -1));
    }
    TURN("a slot from one reverb or delay to the next", base, (void)0, put(0, (int)(FT_DELAY + (j * 3u) % 7u), -1));
    for (k = MT_FX; k < MT_COUNT; k++) {               /* a square LFO: the hardest edge there is, against its two ends */
        for (end = 0, base = 0; end < 3u; end++) {     /* (2: FILTER goes through open) */
            ALONE(track_t *t = fresh(); fx_on(); if (end < 2u) slot(t, 0, MS_VEL, (int)k, end ? 30 : -30); else song.g[G_FX2A] = 0;
                  chord(t); run(1000); run(900));
            a = d2max(), base = a > base ? a : base;
        }
        ALONE(track_t *t = fresh(); int z; fx_on(); t->p[P_L2RATE] = 70;
              for (z = 0; z < 5 && strcmp(N_LWAVE[z], "SQR"); z++) ;
              t->p[P_L2WAVE] = (int16_t)z; slot(t, 0, MS_LFO2, (int)k, 24); chord(t); run(1000); run(1500));
        a = d2max();
        snprintf(b, sizeof b, "MATRIX > %s from a square LFO: no crack (%d, the steady sound %d)", N_MDST[k], (int)a, (int)base);
        ok(a < 2 * base + 400, b);
    }
}
static void test_old(void)
{
    track_t *t = fresh();
    int16_t *g = song.g;
    uint32_t i, k;
    t->p[P_DIST] = 33, t->p[P_ITYPE] = 7, t->p[P_IA] = 11, t->p[P_IB] = 22, t->p[P_IC] = 44, t->p[P_IMIX] = 55, t->p[P_TFLT] = -12, t->p[P_CHOR] = 66;
    t->p[P_FXORD] = FO_FID, g[G_CRATE] = 71, g[G_CDEPTH] = 72;
    fx_adopt();
    ok(g[G_FX1T] == FT_FILTER && g[G_FX1A] == -12 && g[G_FX2T] == FT_FLANGER && g[G_FX2M] == 55 && g[G_FX2A] == 11 && g[G_FX2B] == 22 &&
       g[G_FX2C] == 44 && g[G_FX3T] == FT_DRIVE && g[G_FX3A] == 33 && g[G_FX4T] == FT_CHORUS && g[G_FX4M] == 66 && g[G_FX4A] == 71 &&
       g[G_FX4B] == 72, "a sound of before: FILTER, INSERT, DRIVE in its ORDER, then the chorus, in the four slots");
    ok(!t->p[P_DIST] && !t->p[P_ITYPE] && !t->p[P_TFLT] && !t->p[P_CHOR] && !t->p[P_FXORD], ".. and nowhere else any more");
    t = fresh();
    t->p[P_DLY] = 100, t->p[P_REV] = 50, g[G_DMIX] = 64, g[G_DMODE] = DM_PING, g[G_DTIME] = 5, g[G_RTYPE] = RT_HALL, g[G_RPRE] = 40;
    fx_adopt();
    ok(g[G_FX1T] == FT_PING && g[G_FX1M] == 50 && g[G_FX1A] == 5 && g[G_FX2T] == FT_HALL && g[G_FX2M] == 50 && g[G_FX2C] == 40,
       "its delay and reverb as the project had them");
    for (i = 1, k = 0; i < 9u; i++) {
        t = fresh(), t->p[P_ITYPE] = (int16_t)i, fx_adopt();
        k += !!strcmp(N_FXT[g[G_FX1T]], i == 8u ? "MCHOR" : N_ITYPE[i]);
    }
    for (i = 9; i < 12u; i++)
        t = fresh(), t->p[P_ITYPE] = (int16_t)i, fx_adopt(), k += !!strcmp(N_FXT[g[G_FX1T]], N_ITYPE[i]);
    ok(!k, "every INSERT is the same effect in a slot");
    fresh();
    fx_send(3, 0);
    ok(g[G_FX1T] == FT_OFF, "CC 91 at 0 with no reverb: nothing");
    fx_send(3, 40), fx_send(1, 20), fx_send(3, 0);
    ok(g[G_FX1T] == FT_ROOM && g[G_FX1M] == 0 && g[G_FX2T] == FT_CHORUS && g[G_FX2M] == 20, "CC 91 and 93: a reverb and a chorus placed, their MIX set");
    ALONE(track_t *q = fresh(); run(5); q->p[P_MAC4] = 80; chord(q); run(900); sh->v[0] = fx_find(3u); sh->v[1] = fs[0].mix; put(0, FT_OFF, -1); run(20); sh->v[2] = fx_find(3u));
    ok(sh->v[0] == 0 && sh->v[1] > 70 * 258 && sh->v[2] == -1, "SPACE turned up: a reverb is there and heard; taken out, it stays out");
}
static void put_new(track_t *t)
{
    slot(t, 0, MS_MW, MT_NEXT, 63), slot(t, 1, MS_LFO2, MT_FXFB, -20), slot(t, 2, MS_VEL, MT_E1 + 3, 11);
    slot(t, 5, MS_MAC2, MT_FXM + 1, 5), slot(t, 6, MS_LFO3, MT_FXB + 3, 33), slot(t, 11, MS_SEQ1, MT_CUT, -7);
}
static void test_stores(void)
{
    static project_t pj;
    static int16_t gw[G_COUNT];
    static int16_t want[2][P_COUNT], got[P_COUNT], def[P_COUNT];
    uint32_t i, k, old_ok = 1;
    up_rec_t r;
    track_t *t = fresh();
    ok(P_COUNT <= 127 && P_COUNT == 127 && P_E0 == 119 && P_FXORD == 118 && G_FXLAY == 34 && G_FXKEEP == 35 && G_FXFB == 36 && G_FX1T == 37 &&
       G_FX4C == 56 && G_FX1S == 57 && G_COUNT == 61, "the numbers of the editor protocol: P_E0 119, LAYOUT global 34, slot 1's TYPE 37");
    put_new(t), put_new(&trk[1]), slot(&trk[1], 3, MS_AT, MT_FXM + 3, 9);
    four(), song.g[G_FXLAY] = FL_DUB, song.g[G_FXFB] = 99, song.g[G_FX1S] = FM_BYPASS, song.g[G_FX2S] = FM_INSERT, song.g[G_FX3S] = FM_SEND;
    memcpy(gw, song.g, sizeof gw);
    memcpy(want[0], trk[0].p, sizeof want[0]), memcpy(want[1], trk[1].p, sizeof want[1]);
    memset(&pj, 0, sizeof pj);
    proj_capture(&pj);
    fresh();
    proj_apply(&pj, 1);
    ok(!memcmp(want[0], trk[0].p, sizeof want[0]) && !memcmp(want[1], trk[1].p, sizeof want[1]) && !memcmp(&gw[G_FXLAY], &song.g[G_FXLAY], (FXS_N + FX_SLOTS) * 2u),
       "a project keeps the new destinations of the sound and its layer, and the four slots");
    {   /* as an older version reads it: the first 72 bytes beside it, the rest not there */
        proj_x10_t *x = &proj_x10s[proj_x10_at(&pj)];
        memset(x->e, 0xFF, sizeof *x - PROJ_X10_V1);
        proj_apply(&pj, 1);
        for (k = 0; k < MX_SLOTS; k++) {
            int32_t d = trk[0].p[mx_pid(k) + 1u], w = want[0][mx_pid(k) + 1u];
            old_ok &= d == (w > MT_OLD ? MT_OFF : w) && trk[0].p[mx_pid(k)] == want[0][mx_pid(k)] &&
                      trk[0].p[mx_pid(k) + 2u] == want[0][mx_pid(k) + 2u];
        }
        ok(old_ok && song.g[G_FX1T] == FT_OFF && song.g[G_FX4T] == FT_OFF,
           "a project as an older version reads it (and an older one here): the new slots OFF, the rest kept");
    }
    for (i = 0; i < P_COUNT; i++)
        def[i] = i < P_E0 ? TP[i].def : 0;
    memset(&r, 0, sizeof r);
    r.used = UP_USED, r.ver = UP_VER;
    up_rec_set(&r, want[0]);
    up_params(&r, got, def);
    for (i = 0, k = 0; i < P_COUNT; i++)
        k += got[i] != want[0][i];
    ok(!k, "a user preset keeps the new destinations");
    {   /* its effects, in the values' high bytes: nothing of the sound changes */
        uint8_t fx1[FXS_N], fx2[FXS_N];
        fresh();
        four(), song.g[G_FX3A] = -64, song.g[G_FX4C] = 100, song.g[G_FXLAY] = FL_LOOP, song.g[G_FXFB] = 127, song.g[G_FX4S] = FM_INSERT, song.g[G_FX2S] = FM_BYPASS;
        memcpy(gw, song.g, sizeof gw);
        fxs_take(fx1);
        ok(!up_fx_get(&r, fx2), "a user preset from before: no effects of its own");
        up_fx_put(&r, fx1);
        up_params(&r, got, def);
        for (i = 0, k = 0; i < P_COUNT; i++)
            k += got[i] != want[0][i];
        ok(!k && up_fx_get(&r, fx2) && !memcmp(fx1, fx2, sizeof fx1) && up_isfx(&r), "a user preset keeps its effects beside its values");
        fxs_put(0);
        ok(song.g[G_FX1T] == FT_OFF && song.g[G_FXLAY] == FL_1234 && song.g[G_FXFB] == 0, "no effects: four empty slots");
        fxs_put(fx2);
        ok(!memcmp(&gw[G_FXLAY], &song.g[G_FXLAY], (FXS_N + FX_SLOTS) * 2u), "and back from the preset");
        for (k = 0, i = 0; i < UP_E0V; i++)
            k += TP[i].min < -128 || TP[i].max > 127;
        ok(!k, "every value under them fits a byte");
    }
    memset(up_xn, 0, sizeof up_xn);
    up_params(&r, got, def);
    for (old_ok = 1, k = 0; k < MX_SLOTS; k++) {
        int32_t w = want[0][mx_pid(k) + 1u];
        old_ok &= got[mx_pid(k) + 1u] == (w > MT_OLD ? MT_OFF : w) && got[mx_pid(k)] == want[0][mx_pid(k)];
    }
    ok(old_ok, "a user preset as an older version reads it: the new slots OFF, the rest kept");
}
/* SPEAKER EQ (fx.c, settings): the level of one frequency before and after, no DC, bounded, and it ends */
static double eq_at(const int32_t *x, uint32_t n, double f)
{
    double a = 0, b = 0;
    uint32_t i;
    for (i = 0; i < n; i++)
        a += x[i] * cos(2 * M_PI * f * i / 44100), b += x[i] * sin(2 * M_PI * f * i / 44100);
    return 2 * sqrt(a * a + b * b) / n;
}
static void eq_tone(double f, double amp)              /* two seconds; the last one, whole periods, in cl */
{
    int32_t l[CTL], r[CTL];
    uint32_t i, k;
    memset(&spk, 0, sizeof spk);
    for (k = 0; k + CTL <= 88200u; k += CTL) {
        for (i = 0; i < CTL; i++)
            l[i] = r[i] = (int32_t)(amp * sin(2 * M_PI * f * (k + i) / 44100));
        speaker_eq(l, r, CTL);
        for (i = 0; i < CTL; i++)
            if (k + i >= 44100u)
                cl[k + i - 44100u] = l[i], cr[k + i - 44100u] = r[i];
    }
}
static void test_speaker(void)
{
    const uint32_t n = 44064;
    int32_t l[CTL], r[CTL], pk = 0;
    double dc = 0;
    uint32_t i, k;
    eq_tone(50, 8000);
    for (i = 0; i < n; i++)
        dc += cl[i];
    printf("  50 Hz at 8000: 50 Hz %.0f, 200 Hz %.0f, 250 Hz %.0f, DC %.1f\n", eq_at(cl, n, 50), eq_at(cl, n, 200), eq_at(cl, n, 250), dc / n);
    ok(eq_at(cl, n, 50) < 2500 && eq_at(cl, n, 200) > 300 && eq_at(cl, n, 250) > 300 && fabs(dc / n) < 8, "SPEAKER EQ: the deep bass goes, its overtones come, no DC");
    ok(!memcmp(cl, cr, n * sizeof *cl), "SPEAKER EQ: left and right alike");
    eq_tone(1000, 8000);
    ok(eq_at(cl, n, 1000) > 7000 && eq_at(cl, n, 1000) < 11500, "SPEAKER EQ: the middle stays as it is");
    eq_tone(60, MIX_MAX);
    for (i = 0; i < n; i++)
        pk = cl[i] > pk ? cl[i] : -cl[i] > pk ? -cl[i] : pk;
    ok(pk < 6 * MIX_MAX, "SPEAKER EQ: the loudest bass stays bounded");
    for (k = 0; k < 1400u; k++) {
        memset(l, 0, sizeof l), memset(r, 0, sizeof r);
        speaker_eq(l, r, CTL);
    }
    for (pk = 0, i = 0; i < CTL; i++)
        pk = l[i] > pk ? l[i] : -l[i] > pk ? -l[i] : pk;
    ok(pk <= 8, "SPEAKER EQ: it ends with the sound");
}
int main(void)
{
    sh = mmap(0, sizeof *sh, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    if (sh == MAP_FAILED)
        return 1;
    test_dest();
    test_next();
    test_times();
    test_types();
    test_modes();
    test_layouts();
    test_clicks();
    test_old();
    test_stores();
    test_speaker();
    printf("fx slots: %d failed\n", fails);
    return fails != 0;
}
