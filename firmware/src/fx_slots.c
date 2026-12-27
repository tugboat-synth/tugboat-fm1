/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Tugboat 26.1: the effects of the sound: four slots, any effect in any of them, wired by a LAYOUT (the idea: the FX
 * routings of the synths with four effects, as the DeepMind 12's). Included by fx.c (the effects themselves).
 *
 * They run on the mix of the instrument and its layer, stereo, after LEVEL and PAN, before the master bus.
 * A slot gives its wet signal W and how much of what came in stays, d (Q15). The ones that ring (chorus, delay, reverb) have
 * MIX as the level sent in: turned down, what rings goes on ringing. The others (drives, swept ones, FILTER ..) cross inside
 * by MIX as INSERT (d = 0), as SEND their wet alone comes out.
 *   one after the other:  x = x d + W
 *   side by side:         x = x (d1 d2 ..) + (W1 + W2 ..), the replacing ones shared out (two filters: half and half)
 *   LOOP, DUB:            the first of the loop hears x and the FEEDBACK; the next ones only what it adds; what comes out,
 *                         through a high-pass (27 Hz) and a soft clip at full scale, goes round again a block later
 *                         (0.7 ms): past 1 a loop sings, it never runs away
 * Each slot has its MODE: INSERT crosses from what came in to its wet by MIX (d = 1 - MIX), SEND adds the wet at MIX to all of
 * what came in (d = 1), BYPASS lets it pass. Every change of a TYPE, a MODE or the LAYOUT fades (5.8 ms) out and in: no crack */

typedef struct {
    uint8_t type;                       /* FT_*: the one running */
    uint8_t rest;                       /* nothing came in for a while: its state is cleared, the sound passes */
    uint8_t mode;                       /* FM_INSERT, FM_SEND: how it runs (BYPASS: how it ran) */
    uint16_t quiet;                     /* blocks of silence so far */
    int32_t e;                          /* how far it is in, Q15 (a change of TYPE fades out, then in) */
    int32_t mix;                        /* MIX of the last block, x 258 (it glides) */
    int32_t dw;                         /* a ringing one: 1 - d of the last block */
    int32_t sg;                         /* the side's gain after a mono effect */
    int32_t dr_d, dr_hp, dr_1, dr_2;    /* DRIVE */
    int16_t v[4];                       /* MIX A B C of this block (fs_vals) */
    int32_t fw;                         /* FILTER: its wet share */
    djf_t f;
    ins_t s;
} fxsl_t;
static fxsl_t fs[FX_SLOTS];
static jc_t fs_jc;                      /* the JUNO chorus of a slot (there is one) */
#define FS_STEP 4096                    /* a fade: 8 blocks */
#define FS_REST 320u                    /* 232 ms without a sound: an insert rests */
#define FS_IDLE 5600u                   /* 4 s without a sound in or out: nothing runs */
static int32_t fs_w[FX_SLOTS][2][CTL], fs_d0[FX_SLOTS], fs_d1[FX_SLOTS];
static int32_t fs_x[2][CTL], fs_t[2][CTL];              /* the chain's signal; a scratch pair */
static int32_t fs_fb[2][CTL], fs_fbhp[2], fs_fbg;       /* what goes round again; its high-passes; FEEDBACK now */
static uint8_t fs_lay, fs_fb_on;
static int32_t fs_e = 32768, fs_in0 = 32768, fs_in1 = 32768;   /* the whole of it in (a new LAYOUT); this block's */
static uint32_t fs_still = FS_IDLE;                     /* blocks of silence in and out */
static int32_t fs_lvl = 4096;                           /* the sound's LEVEL and trim, Q12 (fs_ins) */
#define FSQ(x, g) ((int32_t)(((int64_t)(x) * (g)) >> 15))

/* the lines of the chorus, the delay and the room, cleared a piece a block once nothing uses them (64 KB at once would take
 * too long): until then no slot can take them again */
static struct { uint32_t at; uint8_t dirty; } fs_cl[3];
static int fs_clean(uint32_t c)                         /* 1: clean */
{
    static const struct { int16_t *b; uint32_t n; } L[3] = {{cho_buf, NELEM(cho_buf)}, {dly_buf, NELEM(dly_buf)}, {rev_line, NELEM(rev_line)}};
    uint32_t k = L[c].n - fs_cl[c].at;
    if (!fs_cl[c].dirty)
        return 1;
    if (k > 1024u)
        k = 1024u;
    memset(L[c].b + fs_cl[c].at, 0, k * sizeof(int16_t));
    fs_cl[c].at += k;
    if (fs_cl[c].at >= L[c].n) {
        fs_cl[c].at = fs_cl[c].dirty = 0;
        if (c == 1u)
            fx.dly_lp = fx.dly_acc = 0;
        if (c == 2u)
            memset(rev_ap, 0, sizeof rev_ap), memset(fx.line_lp, 0, sizeof fx.line_lp);
        return 1;
    }
    return 0;
}
/* a value for this block: the knob's and what the matrix adds (voice.c mx_fx: the sound's, the layer's when it plays) */
static int32_t fs_val(uint32_t id, uint32_t mt)
{
    const param_desc_t *d = gdesc(id);
    int32_t v = song.g[id];
    if (mt) {
        int32_t m = trk[0].mm_on ? trk[0].mm[mt - MT_FX] : 0;
        if (trk[1].mm_on && trk[1].p[P_LYMODE] != LY_OFF)
            m += trk[1].mm[mt - MT_FX];
        v += d && d->min < 0 ? m / 2 : m;               /* (FILTER's CUT: half the range a side) */
    }
    return d ? clamp(v, d->min, d->max) : 0;
}

/* slot k's MIX A B C. A slot that has been given another TYPE plays the old one's last values till it has faded out; a jump
 * of A or B (a square LFO on them) takes a few blocks */
static void fs_vals(fxsl_t *s, uint32_t k, int fresh)
{
    uint32_t id = G_FXT(k), j;
    if (song.g[id] != s->type)
        return;
    s->v[0] = (int16_t)fs_val(id + 1u, MT_FXM + k);
    s->v[3] = (int16_t)fs_val(id + 4u, 0);
    for (j = 1; j < 3u; j++) {
        int32_t v = fs_val(id + 1u + j, (j == 1u ? MT_FXA : MT_FXB) + k);
        s->v[j] = (int16_t)(fresh || fx_class(s->type) == 2u ? v : s->v[j] + clamp(v - s->v[j], -4, 4));
    }
}

/* ---- the three with a line in the pool: m, the mono input at MIX; l r their wet */
static void bus_chorus(const int32_t *m, int32_t *l, int32_t *r, uint32_t n, int32_t rate, int32_t depth, int fresh)
{
    int32_t cdep0, to = depth * 6, ca0, ca1, cb0, cb1, dca, dcb, s0 = osc_sine(fx.cho_ph), s1;
    uint32_t i;
    if (fresh)
        fx.cdep = to;
    cdep0 = fx.cdep;                                    /* (0.9) DEPTH glides: ~60 ms over its range */
    fx.cdep += clamp(to - fx.cdep, -10, 10);
    fx.cho_ph += LFO_INC[rate & 127];
    s1 = osc_sine(fx.cho_ph);
    ca0 = (400 << 8) + ((s0 + 32768) * cdep0 >> 8), ca1 = (400 << 8) + ((s1 + 32768) * fx.cdep >> 8);
    cb0 = (400 << 8) + ((32767 - s0) * cdep0 >> 8), cb1 = (400 << 8) + ((32767 - s1) * fx.cdep >> 8);
    dca = (ca1 - ca0) >> CTL_LOG2, dcb = (cb1 - cb0) >> CTL_LOG2;
    for (i = 0; i < n; i++) {                           /* two modulated short delays, 5..15 ms, half a turn apart */
        int32_t r0 = ca0 + dca * (int32_t)i, r1 = cb0 + dcb * (int32_t)i;
        uint32_t i0 = (uint32_t)r0 >> 8, i1 = (uint32_t)r1 >> 8;
        int32_t c0, c1, d0, d1;
        cho_buf[fx.cho_w & (CHO_LEN - 1u)] = (int16_t)clamp(m[i] >> 1, -32768, 32767);
        c0 = cho_buf[(fx.cho_w - i0) & (CHO_LEN - 1u)], c1 = cho_buf[(fx.cho_w - i0 - 1u) & (CHO_LEN - 1u)];
        d0 = cho_buf[(fx.cho_w - i1) & (CHO_LEN - 1u)], d1 = cho_buf[(fx.cho_w - i1 - 1u) & (CHO_LEN - 1u)];
        l[i] = (c0 + (((c1 - c0) * (r0 & 255)) >> 8)) << 1;
        r[i] = (d0 + (((d1 - d0) * (r1 & 255)) >> 8)) << 1;
        fx.cho_w++;
    }
}
/* the delay, its line at half the rate: an entry is the mean of two samples. MONO one tap in the middle; PING the echoes
 * left (TIME) and right (2 x TIME), the feedback from the right; TAPE the tap swung by wow and flutter, the feedback
 * saturating. A new TIME: the old tap fades out as the new one fades in (DL_XF) */
static void bus_delay(const int32_t *m, int32_t *l, int32_t *r, uint32_t n, uint32_t mode, uint32_t time, int32_t fdbk,
                      int32_t color, int fresh)
{
    uint32_t i, dl = dly_samples(time);
    int32_t fb = fdbk * 230, col = 2000 + color * 240, dw, t1;
    dl = dl < 16u ? 16u : dl >= DLY_SPAN - 4u ? DLY_SPAN - 4u : dl;
    if (!fx.dl_cur || fresh)
        fx.dl_cur = dl, fx.dl_x = DL_XF;
    if (dl != fx.dl_cur && fx.dl_x >= DL_XF)
        fx.dl_old = fx.dl_cur, fx.dl_cur = dl, fx.dl_x = 0;
    dl = fx.dl_cur;
    dw = (int32_t)((dl * 197u) >> 8) + 1536;            /* (wow: 0.3 % of TIME + 6 samples; flutter: 2) */
    fx.tp0 = dw + 512 + ((dw * osc_sine(fx.tw_ph)) >> 15) + ((512 * osc_sine(fx.tf_ph)) >> 15);
    fx.tw_ph += TW_INC, fx.tf_ph += TF_INC;
    t1 = dw + 512 + ((dw * osc_sine(fx.tw_ph)) >> 15) + ((512 * osc_sine(fx.tf_ph)) >> 15);
    fx.tpd = (t1 - fx.tp0) >> CTL_LOG2;
    for (i = 0; i < n; i++) {
        int32_t xl, xr, xf, v, ol, or_, of;
        dly_taps(mode, dl, i, &xl, &xr, &xf);
        if (fx.dl_x < DL_XF) {
            dly_taps(mode, fx.dl_old, i, &ol, &or_, &of);
            xl = ol + (((xl - ol) * (int32_t)fx.dl_x) >> 10);
            xr = or_ + (((xr - or_) * (int32_t)fx.dl_x) >> 10);
            xf = of + (((xf - of) * (int32_t)fx.dl_x) >> 10);
            fx.dl_x++;
        }
        fx.dly_lp += mulq15(xf - fx.dly_lp, col);
        v = (m[i] >> 1) + mulq15(fx.dly_lp, fb);
        if (mode == DM_TAPE)
            v = softclip(v);
        if (fx.dly_w & 1u)
            dly_buf[(fx.dly_w >> 1) & (DLY_LEN - 1u)] = (int16_t)clamp((fx.dly_acc + v) >> 1, -32768, 32767);
        else
            fx.dly_acc = clamp(v, -65536, 65535);
        fx.dly_w++;
        l[i] = xl << 1, r[i] = xr << 1;
    }
}
/* the reverb: ROOM two diffusers, then four lines; the others the plate's tank (plate_run) */
static void bus_reverb(const int32_t *m, int32_t *l, int32_t *r, uint32_t n, uint32_t type, int32_t size, int32_t damp, int32_t pre)
{
    const uint32_t L0 = REV_LINE[0] + REV_MOD + 2u, B1 = L0, B2 = B1 + REV_LINE[1], B3 = B2 + REV_LINE[2];
    int32_t g = 17000 + size * 104, lpk = 32767 - damp * 200, m0 = osc_sine(fx.rev_ph), m1, ma, mb;
    uint32_t i, k;
    fx.rev_ph += LFO_INC[30];
    if (type >= RT_PLATE) {
        for (i = 0; i < n; i++)
            l[i] = r[i] = 0;
        plate_run(m, l, r, n, (int32_t)type, size, damp, pre);
        return;
    }
    m1 = osc_sine(fx.rev_ph);
    ma = (REV_MOD << 8) + ((m0 * REV_MOD) >> 7), mb = (REV_MOD << 8) + ((m1 * REV_MOD) >> 7);
    for (i = 0; i < n; i++) {
        int32_t a = mulq15r(clamp(m[i], -150000, 150000), 13000), o0, o1, o2, o3, s0, s1, d0, d1;
        int16_t *c = rev_ap;
        for (k = 0; k < 2u; k++) {
            int32_t b = c[fx.ap_i[k]], v = a + b / 2;
            c[fx.ap_i[k]] = (int16_t)clamp(v, -32768, 32767);
            a = b - v / 2;
            if (++fx.ap_i[k] >= REV_AP[k])
                fx.ap_i[k] = 0;
            c += REV_AP[k];
        }
        c = rev_line;
        {
            int32_t q = ma + (((mb - ma) * (int32_t)i) >> CTL_LOG2);   /* (between the two: never below 0) */
            uint32_t ri = fx.line_i[0] + ((uint32_t)q >> 8), rj;
            if (ri >= L0)                               /* (the oldest sample is at line_i: reading */
                ri -= L0;                               /* past it shortens line 0 by 0..2 REV_MOD) */
            rj = ri + 1u >= L0 ? 0u : ri + 1u;
            o0 = c[ri] + (((c[rj] - c[ri]) * (q & 255) + 128) >> 8);
        }
        o1 = c[B1 + fx.line_i[1]];
        o2 = c[B2 + fx.line_i[2]];
        o3 = c[B3 + fx.line_i[3]];
        s0 = o0 + o1, d0 = o0 - o1, s1 = o2 + o3, d1 = o2 - o3;   /* Hadamard / 2: each feeds all four */
        fx.line_lp[0] += lp_step((s0 + s1) / 2 - fx.line_lp[0], lpk);   /* (rounded, not floored: no DC, #32) */
        fx.line_lp[1] += lp_step((d0 + d1) / 2 - fx.line_lp[1], lpk);
        fx.line_lp[2] += lp_step((s0 - s1) / 2 - fx.line_lp[2], lpk);
        fx.line_lp[3] += lp_step((d0 - d1) / 2 - fx.line_lp[3], lpk);
        c[fx.line_i[0]] = (int16_t)clamp(mulq15r(fx.line_lp[0], g) + a, -32768, 32767);
        c[B1 + fx.line_i[1]] = (int16_t)clamp(mulq15r(fx.line_lp[1], g) - a, -32768, 32767);
        c[B2 + fx.line_i[2]] = (int16_t)clamp(mulq15r(fx.line_lp[2], g) + a, -32768, 32767);
        c[B3 + fx.line_i[3]] = (int16_t)clamp(mulq15r(fx.line_lp[3], g) - a, -32768, 32767);
        if (++fx.line_i[0] >= L0) fx.line_i[0] = 0;
        if (++fx.line_i[1] >= REV_LINE[1]) fx.line_i[1] = 0;
        if (++fx.line_i[2] >= REV_LINE[2]) fx.line_i[2] = 0;
        if (++fx.line_i[3] >= REV_LINE[3]) fx.line_i[3] = 0;
        l[i] = o0 + o2, r[i] = o1 - o3;
    }
}

/* ---- the ones that replace the sound: on the middle b, in place */
/* DRIVE: low cut -> drive (1x .. ~9x) -> asymmetric soft clip (a little bias: even harmonics) -> a tone low-pass that closes
 * with the drive -> make-up. The amount glides through the block */
static void fs_drive(fxsl_t *s, int32_t d, int32_t *b, uint32_t n, int32_t tw, int fresh)
{
    int32_t e = fresh ? d : s->dr_d, i, w = fresh ? tw : s->s.w, bias = 2400, b0 = softclip(bias);
    int32_t g0 = 4096 + e * e * 2, k0 = 32000 - e * 95, m0 = 30000 - e * 120;
    int32_t dg = (d * d - e * e) * 2, dk = (e - d) * 95, dm = (e - d) * 120;
    s->dr_d = d;
    if (fresh)
        s->dr_hp = b[0], s->dr_1 = s->dr_2 = 0;         /* (no thump) */
    for (i = 0; i < (int32_t)n; i++) {
        int32_t x = b[i], y, k = k0 + ((dk * (i + 1)) >> CTL_LOG2);
        s->dr_hp += (x - s->dr_hp + 64) >> 7;           /* ~55 Hz low cut: keep the bass out of it */
        y = clamp(x - s->dr_hp, -230000, 230000);
        y = softclip(MULQ12R(y, g0 + ((dg * (i + 1)) >> CTL_LOG2), 2) + bias) - b0;
        s->dr_1 += mulq15(y - s->dr_1, k);              /* two poles: tames the fizz */
        s->dr_2 += mulq15(s->dr_1 - s->dr_2, k);
        y = mulq15(s->dr_2, m0 + ((dm * (i + 1)) >> CTL_LOG2));
        w += clamp(tw - w, -SL_SLOPE, SL_SLOPE);
        b[i] = w == 32768 ? y : x + FSQ(y - x, w);
    }
    s->s.w = w;
}
/* FILTER: a low-pass (CUT < 0) or a high-pass (> 0), RES. Coming on and going off it crosses over the block: even open it is
 * a little late */
static void fs_filter(fxsl_t *s, int32_t v, int32_t res, int32_t *b, int32_t *side, uint32_t n, int32_t mix, int fresh)
{
    tsvf_t fc;
    int32_t was = s->f.mode, w0 = s->fw, w1, dry;
    uint32_t i, c;
    int on = djf_block(&s->f, v, &fc);
    w1 = on ? mix : 0;
    if (fresh)
        w0 = w1;
    s->fw = w1;
    if (!on && !was)
        return;
    if (!on)
        s->f.mode = (int8_t)was;                        /* just off: one block more */
    tsvf_coef(&fc, s->f.cut, res);
    for (c = 0; c < 2u; c++) {
        int32_t *x = c ? side : b, y[CTL];
        memcpy(y, x, n * sizeof *x);
        tflt_run(&s->f, &fc, y, n, c);
        for (i = 0; i < n; i++) {
            dry = x[i];
            x[i] = w0 == 32768 && w1 == 32768 ? y[i] : dry + FSQ(y[i] - dry, w0 + (((w1 - w0) * (int32_t)(i + 1u)) >> CTL_LOG2));
        }
    }
    if (!on)
        s->f.mode = 0;
}
static uint32_t lvl_sum(const int32_t *b, uint32_t n)
{
    uint32_t i, s = 0;
    for (i = 0; i < n; i++)
        s += (uint32_t)(b[i] < 0 ? -(b[i] >> 6) : b[i] >> 6);
    return s;
}
/* an effect that replaces the sound, on b (the middle) and side. How hard it is driven does not follow the sound's LEVEL
 * (nor its trim): turned up to full before, down again after */
static void fs_ins(fxsl_t *s, int32_t *b, int32_t *side, uint32_t n, int32_t mix, int fresh)
{
    uint32_t i;
    int32_t a = s->v[1], bb = s->v[2], c = s->v[3];
    if (s->type == FT_FILTER) {
        fs_filter(s, a, bb, b, side, n, mix, fresh);
        return;
    }
    if (s->type >= FT_JUNO1 && s->type <= FT_JUNO12) {
        if (fresh)
            memset(&fs_jc, 0, sizeof fs_jc), fs_jc.idle = 1;
        if (jc_run(&fs_jc, s->type - FT_JUNO1 + 1, mix, a, bb, c, b, n))
            for (i = 0; i < n; i++)
                side[i] += jc_side[i];
        return;
    }
    {
        int32_t lv = fs_lvl, up = (int32_t)((4096u << 12) / (uint32_t)lv), sa = 0, sb;
        uint32_t wide = 0;
        for (i = 0; i < n; i++)
            wide |= (uint32_t)side[i];
        if (wide)
            sa = (int32_t)lvl_sum(b, n);
        if (lv != 4096)
            for (i = 0; i < n; i++)
                b[i] = (int32_t)(((int64_t)b[i] * up + 2048) >> 12);
        if (s->type == FT_DRIVE) {
            fs_drive(s, a, b, n, mix, fresh);
        } else {
            int16_t q[5];
            q[0] = (int16_t)(s->type >= FT_MOD1 ? s->type - FT_MOD1 + 12 : s->type - FT_SOFT + 1);   /* (P_ITYPE's numbers) */
            q[1] = (int16_t)a, q[2] = (int16_t)bb, q[3] = (int16_t)c, q[4] = (int16_t)(mix >= 32768 ? 127 : mix / 258);
            ins_run(&s->s, q, b, n, fresh && s->e == 32768);   /* (put in under a sound: its line fills first) */
        }
        if (lv != 4096)
            for (i = 0; i < n; i++)
                b[i] = (int32_t)(((int64_t)b[i] * lv + 2048) >> 12);
        if (sa) {                                       /* the side as loud as the effect left the middle */
            int32_t g, g0 = s->sg && !fresh ? s->sg : 32768;
            sb = (int32_t)lvl_sum(b, n);
            while (sb > 65535 || sa > 65535)
                sb >>= 1, sa >>= 1;
            g = clamp((int32_t)(((uint32_t)sb << 15) / (uint32_t)(sa + 1)), 0, 65535);
            s->sg = g;
            for (i = 0; i < n; i++)
                side[i] = FSQ(side[i], g0 + (((g - g0) * (int32_t)i) >> CTL_LOG2));
        } else {
            s->sg = 0;
        }
    }
}

/* the TYPE slot k is to run: none when its module is not there, or an earlier slot has the one delay .. */
static uint32_t fs_want(uint32_t k)
{
    int32_t ty = song.g[G_FXT(k)];
    uint32_t c = fx_class(ty), i;
    if (!fx_have(ty))
        return FT_OFF;
    for (i = 0; c && i < k; i++)
        if (fx_class(song.g[G_FXT(i)]) == c)
            return FT_OFF;
    return (uint32_t)ty;
}
/* slot k's TYPE, once a block; now: nothing sounds, at once */
static void fs_sync(uint32_t k, int now)
{
    fxsl_t *s = &fs[k];
    uint32_t want = fs_want(k), c, i, md = (uint32_t)song.g[G_FXM(k)];
    if (md < FM_BYPASS && (now || !s->e || s->rest))
        s->mode = (uint8_t)md;                          /* (else it fades out first, fs_run) */
    else if (md == FM_BYPASS && now)
        s->e = 0;
    if (s->type == want)
        return;
    if (s->e && !now)
        return;                                         /* (slot_run fades it out first) */
    c = fx_class((int32_t)want);
    if (c && fx_class(s->type) != c) {
        for (i = 0; i < FX_SLOTS; i++)
            if (i != k && fx_class(fs[i].type) == c)
                return;                                 /* another slot still fades it out */
        if (c < 4u && !fs_clean(c - 1u))
            return;
    }
    if (fx_class(s->type) == 3u && (s->type == FT_ROOM) != (want == FT_ROOM)) {   /* (the room's and the tank's lines) */
        if (s->type == FT_ROOM)
            fs_cl[2].dirty = 1;
        else
            pl.ready = 0;
    }
    if (want == FT_ROOM && !fs_clean(2u))
        return;
    if (want == FT_SHIMMER)
        memset(ps_buf, 0, sizeof ps_buf), ps.lp = 0;
    c = fx_class(s->type);
    if (c && c < 3u && c != fx_class((int32_t)want))
        fs_cl[c - 1u].dirty = 1;
    i = s->mode;
    memset(s, 0, sizeof *s);
    s->type = (uint8_t)want, s->mode = (uint8_t)i;
    s->rest = 1;                                        /* (from rest: the first block starts it) */
    s->e = now && want && md != FM_BYPASS ? 32768 : 0;   /* (an empty slot has nothing to fade out) */
}
/* slot k on l r: its wet into fs_w[k], what stays into fs_d0 fs_d1; 0: it does nothing (all of it stays) */
static int fs_run(uint32_t k, const int32_t *l, const int32_t *r, uint32_t n)
{
    fxsl_t *s = &fs[k];
    int32_t *wl = fs_w[k][0], *wr = fs_w[k][1], m[CTL], e0 = s->e, e1, to, mx, pk = 0;
    uint32_t i, c = fx_class(s->type);
    int fresh, bus = c && c < 4u;
    fs_d0[k] = fs_d1[k] = 32768;
    if (!s->type)
        return 0;
    fs_vals(s, k, s->rest);
    mx = s->v[0];
    if (c == 2u || c == 3u)                             /* SPACE: more reverb and delay */
        mx = clamp(mx + clamp(trk[0].p[P_MAC4], 0, 127) / (c == 2u ? 2 : 1), 0, 127);
    for (i = 0; i < n; i++)
        pk |= (l[i] < 0 ? -l[i] : l[i]) | (r[i] < 0 ? -r[i] : r[i]);
    s->quiet = pk > 3 ? 0 : s->quiet < 65535u ? (uint16_t)(s->quiet + 1u) : s->quiet;
    to = fs_want(k) == s->type && song.g[G_FXM(k)] == s->mode && (bus || s->quiet < FS_REST) ? 32768 : 0;
    if (!bus && !e0 && !s->rest && song.g[G_FXM(k)] == FM_BYPASS) {   /* out: nothing to run (one that rings runs dry) */
        i = s->type, c = s->mode;
        memset(s, 0, sizeof *s);
        s->type = (uint8_t)i, s->mode = (uint8_t)c, s->rest = 1;
    }
    if (s->rest && !bus && song.g[G_FXM(k)] == FM_BYPASS)
        return 0;
    fresh = s->rest;
    if (s->rest) {
        if (!bus && s->quiet)
            return 0;                                   /* (nothing to do it to) */
        s->rest = 0;
        if (!bus && s->sg < 0)
            e0 = 32768;                                 /* (it rested: the sound begins now, no fade) */
        s->sg = 0;
        s->mix = bus || s->mode == FM_SEND ? mx * 258 : ins_mixq(mx);
        s->dw = -1;
    }
    e1 = s->e = e0 + clamp(to - e0, -FS_STEP, FS_STEP);
    if (bus) {
        int32_t c0 = s->mix, c1, dc, xm, d0, d1;
        c1 = s->mix = mix_glide(c0, mx * 258);
        c0 = FSQ(FSQ(c0, fs_in0), e0), c1 = FSQ(FSQ(c1, fs_in1), e1);   /* (a new LAYOUT or TYPE: no step into the lines) */
        dc = c1 - c0;
        xm = 0x7FFFFFFF / ((c0 > c1 ? c0 : c1) | 1);
        for (i = 0; i < n; i++)
            m[i] = mulq15(clamp((l[i] + r[i]) >> 1, -xm, xm), c0 + ((dc * (int32_t)i) >> CTL_LOG2));
        if (c == 1u)
            bus_chorus(m, wl, wr, n, s->v[1], s->v[2], fresh);
        else if (c == 2u)
            bus_delay(m, wl, wr, n, s->type - FT_DELAY, (uint32_t)s->v[1], s->v[2],
                      s->v[3], fresh);
        else
            bus_reverb(m, wl, wr, n, s->type - FT_ROOM, s->v[1], s->v[2], s->v[3]);
        d1 = s->mode == FM_INSERT ? (s->mix > 32766 ? 32768 : s->mix) : 0;   /* what of the sound it takes away */
        d0 = s->dw < 0 ? d1 : s->dw;
        s->dw = d1;
        fs_d0[k] = 32768 - FSQ(d0, e0), fs_d1[k] = 32768 - FSQ(d1, e1);
    } else {
        for (i = 0; i < n; i++)
            wl[i] = (l[i] + r[i]) >> 1, wr[i] = (l[i] - r[i]) >> 1;
        fs_ins(s, wl, wr, n, s->mode == FM_SEND ? 32768 : ins_mixq(mx), fresh);
        for (i = 0; i < n; i++) {
            int32_t a = wl[i];
            wl[i] = a + wr[i], wr[i] = a - wr[i];
        }
        if (s->mode == FM_SEND) {                       /* its wet alone, at MIX */
            int32_t c0 = s->mix, c1 = s->mix = mix_glide(c0, mx * 258);
            for (i = 0; i < n; i++) {
                int32_t g = c0 + (((c1 - c0) * (int32_t)i) >> CTL_LOG2);
                wl[i] = FSQ(wl[i], g), wr[i] = FSQ(wr[i], g);
            }
        } else {
            fs_d0[k] = 32768 - e0, fs_d1[k] = 32768 - e1;
        }
        if (!e1 && s->quiet >= FS_REST) {               /* faded out into the silence: at rest */
            uint8_t ty = s->type, md = s->mode;
            uint16_t q = s->quiet;
            memset(s, 0, sizeof *s);
            s->type = ty, s->mode = md, s->quiet = q, s->rest = 1, s->sg = -1;
        }
    }
    if (e0 != 32768 || e1 != 32768)
        for (i = 0; i < n; i++) {
            int32_t e = e0 + (((e1 - e0) * (int32_t)i) >> CTL_LOG2);
            wl[i] = FSQ(wl[i], e), wr[i] = FSQ(wr[i], e);
        }
    return 1;
}

static void fs_lerp(int32_t *x, int32_t d0, int32_t d1, uint32_t n)    /* x times d0 .. d1 */
{
    uint32_t i;
    if (d0 == 32768 && d1 == 32768)
        return;
    for (i = 0; i < n; i++)
        x[i] = !d0 && !d1 ? 0 : FSQ(x[i], d0 + (((d1 - d0) * (int32_t)i) >> CTL_LOG2));
}
static void fs_add(int32_t *x, const int32_t *w, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        x[i] += w[i];
}
/* the slots of mask side by side on x (their wets in fs_w, on the bits that ran) */
static void fs_join(uint32_t on, int32_t x[2][CTL], uint32_t n)
{
    int32_t d0 = 32768, d1 = 32768, t0 = 0, t1 = 0, g0, g1;
    uint32_t k, c;
    for (k = 0; k < FX_SLOTS; k++)
        if ((on >> k) & 1u)
            d0 = FSQ(d0, fs_d0[k]), d1 = FSQ(d1, fs_d1[k]), t0 += 32768 - fs_d0[k], t1 += 32768 - fs_d1[k];
    g0 = t0 > 32768 ? (int32_t)((32768u << 15) / (uint32_t)t0) : 32768;   /* two that replace the sound: half and half */
    g1 = t1 > 32768 ? (int32_t)((32768u << 15) / (uint32_t)t1) : 32768;
    for (c = 0; c < 2u; c++) {
        fs_lerp(x[c], d0, d1, n);
        for (k = 0; k < FX_SLOTS; k++)
            if ((on >> k) & 1u) {
                if (fs_d0[k] != 32768 || fs_d1[k] != 32768)
                    fs_lerp(fs_w[k][c], g0, g1, n);
                fs_add(x[c], fs_w[k][c], n);
            }
    }
}
static void fs_par(uint32_t mask, uint32_t n)
{
    uint32_t k, on = 0;
    for (k = 0; k < FX_SLOTS; k++)
        if ((mask >> k) & 1u)
            on |= (uint32_t)fs_run(k, fs_x[0], fs_x[1], n) << k;
    if (on)
        fs_join(on, fs_x, n);
}
/* slots a, then b, as one: its wet and what stays in a's place; 1: it does something */
static int fs_pair(uint32_t a, uint32_t b, uint32_t n)
{
    uint32_t c;
    int ra = fs_run(a, fs_x[0], fs_x[1], n), rb;
    for (c = 0; c < 2u; c++) {
        memcpy(fs_t[c], fs_x[c], n * sizeof fs_t[c][0]);
        fs_lerp(fs_t[c], fs_d0[a], fs_d1[a], n);
        if (ra)
            fs_add(fs_t[c], fs_w[a][c], n);
        else
            memset(fs_w[a][c], 0, sizeof fs_w[a][c]);
    }
    rb = fs_run(b, fs_t[0], fs_t[1], n);
    if (rb)
        for (c = 0; c < 2u; c++) {
            fs_lerp(fs_w[a][c], fs_d0[b], fs_d1[b], n);
            fs_add(fs_w[a][c], fs_w[b][c], n);
        }
    fs_d0[a] = FSQ(fs_d0[a], fs_d0[b]), fs_d1[a] = FSQ(fs_d1[a], fs_d1[b]);
    return ra | rb;
}
/* slots a .. b in a loop */
static void fs_loop(uint32_t a, uint32_t b, uint32_t n)
{
    int32_t f0 = fs_fbg, f1, R[2][CTL];
    uint32_t c, i, k;
    int any = 0;
    f1 = clamp(song.g[G_FXFB] + (trk[0].mm_on ? trk[0].mm[MT_FXFB - MT_FX] : 0), 0, 127) * 258;
    fs_fbg = f1 = mix_glide(f0, f1);
    for (c = 0; c < 2u; c++) {
        memcpy(fs_t[c], fs_x[c], n * sizeof fs_t[c][0]);
        if (fs_fb_on && (f0 | f1))
            for (i = 0; i < n; i++)
                fs_t[c][i] += FSQ(fs_fb[c][i], f0 + (((f1 - f0) * (int32_t)i) >> CTL_LOG2));
    }
    for (k = a; k <= b; k++) {
        if (!fs_run(k, any ? R[0] : fs_t[0], any ? R[1] : fs_t[1], n))
            continue;
        for (c = 0; c < 2u; c++) {
            if (!any) {                                 /* the first: all of what it adds goes round */
                fs_lerp(fs_x[c], fs_d0[k], fs_d1[k], n);
                memcpy(R[c], fs_w[k][c], n * sizeof R[c][0]);
            } else {
                fs_lerp(R[c], fs_d0[k], fs_d1[k], n);
                fs_add(R[c], fs_w[k][c], n);
            }
        }
        any = 1;
    }
    fs_fb_on = (uint8_t)(any && (f0 | f1));
    for (c = 0; c < 2u; c++) {
        if (any)
            fs_add(fs_x[c], R[c], n);
        if (!fs_fb_on) {
            fs_fbhp[c] = 0;
            continue;
        }
        for (i = 0; i < n; i++) {
            int32_t x = clamp(R[c][i], -150000, 150000);
            fs_fbhp[c] += ((x << 8) - fs_fbhp[c]) >> 8;
            fs_fb[c][i] = softclip(x - (fs_fbhp[c] >> 8));
        }
    }
}

/* the whole of it on the mix l r (mix_block) */
static void fx_slots(int32_t *l, int32_t *r, uint32_t n)
{
    uint32_t i, k, types = 0;
    int32_t pk = 0, e0, e1, lv, sp = clamp(trk[0].p[P_MAC4], 0, 127);
    int now;
    if (n > CTL)
        return;
    if (!fx_hold)
        fx_from_old();                                  /* (a sound of before 26.1) */
    if (sp && !fx_space_seen && fx_find(3u) < 0)
        fx_place(FT_ROOM, 0);                           /* SPACE turned up: a reverb to have more of */
    fx_space_seen = sp != 0;
    lv = LEVEL_Q12[trk[0].p[P_LEVEL] ? clamp(trk[0].p[P_LEVEL] + trk[0].p[P_ED_FX], 1, 127) : 0];
    lv = lv < 64 ? 64 : lv;
    for (i = 0; i < n; i++)
        pk |= (l[i] < 0 ? -l[i] : l[i]) | (r[i] < 0 ? -r[i] : r[i]);
    if (pk > 3)
        fs_still = 0;
    now = fs_still >= FS_IDLE || (!pk && !fs[0].type && !fs[1].type && !fs[2].type && !fs[3].type);
    fs_lvl = now ? lv : mix_glide(fs_lvl, lv);
    for (k = 0; k < 3u; k++)
        fs_clean(k);
    for (k = 0; k < FX_SLOTS; k++) {
        fs_sync(k, now);
        types |= fs[k].type;
    }
    /* a new LAYOUT: out, then it, then in */
    e0 = fs_e;
    if (fs_lay != song.g[G_FXLAY]) {
        if (!e0 || now || !types) {
            fs_lay = (uint8_t)clamp(song.g[G_FXLAY], 0, FL_N - 1);
            fs_fb_on = 0;
            e1 = now || !types ? 32768 : FS_STEP;
        } else {
            e1 = e0 > FS_STEP ? e0 - FS_STEP : 0;
        }
    } else {
        e1 = e0 < 32768 - FS_STEP ? e0 + FS_STEP : 32768;
    }
    if (now)
        e0 = e1;
    fs_e = e1, fs_in0 = e0, fs_in1 = e1;
    if (!types || fs_still >= FS_IDLE) {                /* (the LFOs turn on: a note finds them anywhere, as before) */
        fx.cho_ph += LFO_INC[40], fx.rev_ph += LFO_INC[30];
        return;
    }
    memcpy(fs_x[0], l, n * sizeof *l), memcpy(fs_x[1], r, n * sizeof *r);
    switch (fs_lay) {
    default:         fs_par(1, n), fs_par(2, n), fs_par(4, n), fs_par(8, n); break;
    case FL_ALL:     fs_par(15, n); break;
    case FL_1_234:   fs_par(1, n), fs_par(14, n); break;
    case FL_123_4:   fs_par(7, n), fs_par(8, n); break;
    case FL_12_34: {
        uint32_t on = (uint32_t)fs_pair(0, 1, n);
        on |= (uint32_t)fs_pair(2, 3, n) << 2;
        if (on)
            fs_join(on, fs_x, n);
        break;
    }
    case FL_12_P34:  fs_par(1, n), fs_par(2, n), fs_par(12, n); break;
    case FL_P12_34:  fs_par(3, n), fs_par(4, n), fs_par(8, n); break;
    case FL_1_P23_4: fs_par(1, n), fs_par(6, n), fs_par(8, n); break;
    case FL_LOOP:    fs_par(1, n), fs_loop(1, 2, n), fs_par(8, n); break;
    case FL_DUB:     fs_par(1, n), fs_loop(1, 3, n); break;
    }
    pk = 0;
    for (i = 0; i < n; i++) {
        int32_t a = fs_x[0][i], b = fs_x[1][i];
        pk |= (a < 0 ? -a : a) | (b < 0 ? -b : b);
        if (e0 == 32768 && e1 == 32768) {
            l[i] = a, r[i] = b;
        } else {
            int32_t e = e0 + (((e1 - e0) * (int32_t)i) >> CTL_LOG2);
            l[i] += FSQ(a - l[i], e), r[i] += FSQ(b - r[i], e);
        }
    }
    fs_still = pk > 7 ? 0 : fs_still + 1u;
}
