/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* 26.1: a button and a key, one rule for all of them: hold a button and the white keys are its menu, named on the screen
 * four over four keys, in their order. A key acts at once; the knobs are those of the button's page; OCT- / OCT+ are undo /
 * redo. Let go: back where you were, or on the page a key picked. A tap opens the button's first page, as ever.
 *   FX ENV LFO EDIT   their pages. EDIT's black keys do what is printed on them (km_black_name)
 *   HOME              its groups of four; a knob turned: the value turned last goes there (ui_input.c home_assign)
 *   GLO               its pages, TAP the tempo
 *   ARP               the 16 modes
 *   SEL               the key: any key of the keybed is the root
 *   SAVE              the 16 favourites; an empty place takes the sound now
 *   SEQ               the 16 steps (ui_layers.c), the black keys move the pattern
 * The keys come from the audio ISR in order (seq.c lk_q). */
#ifndef UI_SMALL
#define UI_SMALL                                   /* (gfx.c: minsize on the device; a test alone: nothing) */
#endif
static uint8_t km_page;                              /* 1: a key of this hold opened a page: it stays when let go */
static int8_t km_at = -1;                            /* the white key pressed last in this hold */
UI_SMALL static uint32_t km_fam(uint32_t layer)
{
    static const uint8_t F[LY_COUNT] = {FAM_HOME, FAM_FX, FAM_EDIT, FAM_ARP, FAM_SEQ, FAM_SCL, FAM_GLO, FAM_SAVE, FAM_ENV, FAM_LFO, FAM_HOME};
    return F[layer % LY_COUNT];
}
UI_SMALL static int km_layer(uint32_t layer) { return TUGBOAT_SYNTH && layer != LY_PLAY && layer < LY_COUNT; }

/* a page's name in the six letters a key has: the button's name off its front, then the spaces, then its middle */
UI_SMALL static void km_short(char *b, const char *fam, const char *t)
{
    uint32_t i, n = 0, f = str_len(fam);
    for (i = 0; i < f && t[i] == fam[i]; i++)
        ;
    if (i == f && t[f] == ' ' && t[f + 1u] > '9')
        t += f + 1u;
    if (str_len(t) > 6u && t[0] == 'M' && t[4] == 'S' && t[5] == 'E')
        t += 4;                                          /* MOD SEQ (2): SEQ (2) */
    if (str_len(t) <= 6u) {
        str_cpy(b, t, 7);
        return;
    }
    for (; *t; t++)
        if (*t != ' ' && *t != '+' && *t != '/')
            b[n < 6u ? n++ : 5u] = *t;
        else if (n >= 6u)
            n = 5;                                       /* (a digit after a gap stays: "MODSE2") */
    b[n] = 0;
}
#define KM_TAP 11u                                   /* GLO: after its pages, the tempo */
/* a button's pages in the order of its keys. EDIT: the same on every sound, an FMX sound's ROUTE FMX STORE after them (its OP
 * pages: the black keys, and SELECT) */
UI_SMALL static uint32_t km_pages(uint32_t layer, uint8_t *idx, uint32_t *at)
{
    uint8_t all[24];
    uint32_t i, k, own, n = fam_pages(km_fam(layer), all, NELEM(all), &k), m = 0;
    *at = 0xFFu;
    for (own = 0; own < 2u; own++)
        for (i = 0; i < n && m < 16u; i++) {
            const page_t *pg = &PAGES[all[i]];
            if ((pg->graph == GR_FMX) != own || (own && pg->id[0] < X_FTO))
                continue;
            if (i == k)
                *at = m;
            idx[m++] = all[i];
        }
    return m;
}
/* the name on white key w, "" none; *on: it is the one in force */
UI_SMALL static void km_name(uint32_t layer, uint32_t w, char *b, int *on)
{
    uint8_t idx[16];
    uint32_t at, n;
    b[0] = 0;
    *on = 0;
    switch (layer) {
    case LY_ROLL:
        if (w < NELEM(N_AMODE))
            str_cpy(b, N_AMODE[w], 7);
        *on = (uint32_t)TSEL->p[P_AMODE] == w;
        return;
    case LY_STEP:
        return;
    case LY_SCALE: {
        uint32_t pc = (53u + key_of_white(w)) % 12u;
        str_cpy(b, N_NOTE[pc], 4);
        *on = pc == (uint32_t)TSEL->p[P_ROOT] % 12u;
        return;
    }
    case LY_HOME: {
        uint8_t id[4];
        const char *nm = "";
        if (w >= home_groups(w, id, &nm) || is_drum(TSEL))
            return;
        str_cpy(b, w ? nm : "MAIN", 8);
        *on = ui.home && home_group() == w;
        return;
    }
    case LY_SONG: {
        uint32_t l[FAV_N], nf = fav_list(l), k, e;
        if (w >= nf)
            return;
        e = base_at(l[w], &k);
        if (e == NENGINES)
            up_name(k, b);
        else
            str_cpy(b, preset_name(e, k), 13);
        *on = fav_at == (int8_t)w;
        return;
    }
    default:
        break;
    }
    if (layer == LY_MIX && w == KM_TAP) {
        str_cpy(b, "TAP", 8), *on = song.playing && clk_pos < BEAT_U / 4u;
        return;
    }
    n = km_pages(layer, idx, &at);
    if (w < n) {
        km_short(b, FAM_NAME[km_fam(layer)], page_name(&PAGES[idx[w]]));
        *on = !ui.home && at == w;
    }
}

static const char *km_black_name(uint32_t layer, uint32_t i, int *on);
UI_SMALL static uint32_t km_mask(uint32_t layer, uint32_t *on)  /* the keys that do something; *on those in force */
{
    char b[14];
    uint32_t i, m = 0;
    int o;
    *on = 0;
    for (i = 0; i < 16u; i++) {
        km_name(layer, i, b, &o);
        if (b[0])
            m |= 1u << key_of_white(i);
        if (o)
            *on |= 1u << key_of_white(i);
    }
    for (i = 0; i < 11u; i++) {
        if (km_black_name(layer, i, &o)[0])
            m |= 1u << KM_BLACK[i];
        if (o)
            *on |= 1u << KM_BLACK[i];
    }
    return m;
}
UI_SMALL static void km_begin(void) { km_page = 0, km_at = -1; }
UI_SMALL static void loop_say(const char *what)             /* "LAYER OFF: 2 LEFT" */
{
    char b[24];
    str_cpy(b, what, sizeof b);
    fmt_int(b + str_len(b), lp_n);
    str_cpy(b + str_len(b), " PLAY", sizeof b - str_len(b));
    ui_message(b);
}
UI_SMALL static void loop_del(uint32_t l)                   /* the LOOP page's track l goes, 1 .. */
{
    char b[14] = "TRACK ";
    if (!lp_take_off(l - 1u))
        return;
    fmt_int(b + 6, (int32_t)l);
    str_cpy(b + str_len(b), " OFF: ", sizeof b - str_len(b));
    lp_sel = 0;
    loop_say(b);
}
/* undo what was done last: a layer of the loop, or a change of the sound; redo the one undone last. SEQ held: the loop's */
UI_SMALL static void km_undo(int redo, int loop)
{
    static uint8_t last;                                 /* undone last: 1 a layer, 2 the sound */
    if (redo) {
        if ((loop || last == 1u || !hist_r) && lp_redo()) {
            if (lp_ins) {                                /* (ui_input.c: a track taken out of the middle) */
                char b[16] = "TRACK ";
                fmt_int(b + 6, lp_ins);
                str_cpy(b + str_len(b), " BACK: ", sizeof b - str_len(b));
                loop_say(b);
                if (!ui.home && cur_page()->graph == GR_LOOP)
                    lp_sel = lp_ins;
            } else {
                loop_say("LAYER BACK: ");
            }
        } else if (hist_r && !loop) {
            hist_step(1);
            ui_message("REDO");
        } else {
            ui_message("NOTHING TO REDO");
        }
        return;
    }
    if (!loop)
        hist_commit();
    if ((loop || !hist_n || (int32_t)(lp_ms - hist_t0) > 0) && lp_undo()) {
        last = 1;
        loop_say("LAYER OFF: ");
    } else if (hist_n && !loop) {
        hist_step(-1);
        last = 2;
        ui_message("UNDO");
    } else {
        ui_message("NOTHING TO UNDO");
    }
}
UI_SMALL static void km_open(uint32_t page)
{
    ui.page = (uint8_t)page;
    ui.home = 0;
    page_entered();
    km_page = 1;
}
UI_SMALL static void km_open_id(uint32_t fam, uint32_t scope, uint32_t id)   /* the page of fam with parameter id */
{
    uint32_t i, k;
    for (i = 0; i < NPAGES; i++)
        for (k = 0; k < 4u; k++)
            if (PAGES[i].fam == fam && PAGES[i].scope == scope && PAGES[i].id[k] == id && !page_hidden(i)) {
                km_open(i);
                return;
            }
}
UI_SMALL static int32_t km_black(uint32_t k)
{
    int32_t i;
    for (i = 0; i < 11; i++)
        if (KM_BLACK[i] == k)
            return i;
    return -1;
}
/* EDIT held, the black keys as the panel prints them: OP1..OP6 an FMX sound's operators, PIT its pitch (FMX: the pitch
 * envelope; else glide), GLO the sound's level and pan, MONO, POLY the voice mode at once. The last one has no print.
 * What is drawn on black key i: the operator's number, a space (lit, the print names it), "" nothing; *on: in force */
enum { KB_PIT = 6, KB_GLO, KB_MONO, KB_POLY };
UI_SMALL static const char *km_black_name(uint32_t layer, uint32_t i, int *on)
{
    static const char *const OPS[6] = {"1", "2", "3", "4", "5", "6"};
    *on = 0;
    if (layer != LY_ERASE || i > KB_POLY)
        return "";
    if (i < 6u) {
        *on = !ui.home && cur_page()->graph == GR_FMX && cur_page()->id[0] < X_FTO && xv[X_FOP] == (int16_t)(i + 1u);
        return TSEL->eng_req == ENGI_FMX ? OPS[i] : "";
    }
    *on = (i == KB_MONO && TSEL->p[P_VOICE] == V_MONO) || (i == KB_POLY && TSEL->p[P_VOICE] == V_POLY);
    return " ";
}
UI_SMALL static void km_key(uint32_t layer, uint32_t k, uint32_t down)
{
    int32_t w = punch_key(k), i;
    int o;
    uint8_t idx[16];
    uint32_t at, n;
    if (!down || layer == LY_STEP)                      /* (SEQ: the loop has no keys) */
        return;
    if (layer == LY_SCALE) {                            /* any key: the root */
        uint32_t root = (53u + k) % 12u;
        for (i = 0; i < (int32_t)NPART; i++)
            trk[i].p[P_ROOT] = (int16_t)root;
        ui_say("KEY ", N_NOTE[root]);
        return;
    }
    if (w < 0) {
        i = km_black(k);
        if (layer != LY_ERASE || i < 0 || !km_black_name(layer, (uint32_t)i, &o)[0])
            return;
        ui.force = 1;
        if (i == KB_MONO || i == KB_POLY) {
            TSEL->p[P_VOICE] = i == KB_MONO ? V_MONO : V_POLY;
            ui_say("VOICE ", N_VOICE[TSEL->p[P_VOICE]]);
            return;
        }
        if (i == KB_GLO) {
            km_open_id(FAM_EDIT, SC_SYN, X_ELEV);
            return;
        }
        if (i == KB_PIT) {
            if (TSEL->eng_req == ENGI_FMX)
                km_open_id(FAM_EDIT, SC_SYN, X_FPEG);
            else
                km_open_id(FAM_EDIT, SC_TRACK, P_GLIDE);
            return;
        }
        xv[X_FOP] = (int16_t)(i + 1);
        if (ui.home || cur_page()->graph != GR_FMX || cur_page()->id[0] >= X_FTO)
            km_open_id(FAM_EDIT, SC_SYN, X_FWAVE);
        return;
    }
    km_at = (int8_t)w;
    switch (layer) {
    case LY_ROLL:
        if ((uint32_t)w < NELEM(N_AMODE))
            TSEL->p[P_AMODE] = (int16_t)w;
        return;
    case LY_HOME: {
        uint8_t id[4];
        const char *nm;
        if (is_drum(TSEL) || (uint32_t)w >= home_groups(255u, id, &nm))
            return;
        go_home();
        hg_n = (uint8_t)w, hg_eng = (uint8_t)home_eng();
        ui.force = 1;
        return;
    }
    case LY_SONG: {
        uint32_t l[FAV_N];
        if ((uint32_t)w < fav_list(l))
            preset_go((uint32_t)w);                      /* (the list starts with the favourites) */
        else
            fav_toggle(1);
        return;
    }
    default:
        break;
    }
    if (layer == LY_MIX && w == (int32_t)KM_TAP) {
        tap_tempo();
        return;
    }
    n = km_pages(layer, idx, &at);
    if ((uint32_t)w < n)
        km_open(idx[w]);
}

/* run with the button's page as the one shown: the one a key picked or already open, else its first */
UI_SMALL static void km_with_page(uint32_t layer, uint32_t *keep)
{
    *keep = (uint32_t)ui.page | (uint32_t)ui.home << 8;
    if (layer == LY_HOME)
        ui.home = 1;
    else if (ui.home || cur_page()->fam != km_fam(layer))
        ui.page = (uint8_t)page_first(km_fam(layer)), ui.home = 0;
}
UI_SMALL static void km_restore(uint32_t keep) { ui.page = (uint8_t)keep, ui.home = (uint8_t)(keep >> 8); }

UI_SMALL static void km_knobs(uint32_t layer)
{
    uint32_t keep, k, turned = 0;
    int32_t s;
    if (layer == LY_HOME)                                /* (ui_input.c home_assign has had them) */
        return;
    km_with_page(layer, &keep);
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0) {
            ui.hot_col = (uint8_t)k, ui.hot_t = 40, ui.layer_used = 1;
            edit_param(k, s);
            turned = 1;
        }
    if (turned && layer == LY_SONG)                     /* (SAVE's knobs load sounds: stay on its page) */
        km_page = 1;
    if (!km_page)
        km_restore(keep);
}

/* a key's number, 1 to 16, narrow enough for a key: thin segments, 6 x 11, a 1 one line */
UI_SMALL static void km_num(int32_t x, int32_t y, uint32_t n, uint16_t c)
{
    static const uint8_t SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};   /* top, right 2, bottom, left 2, middle */
    static const uint8_t AT[7][4] = {{0, 0, 6, 1}, {5, 0, 1, 6}, {5, 5, 1, 6}, {0, 10, 6, 1}, {0, 5, 1, 6}, {0, 0, 1, 6}, {0, 5, 6, 1}};
    uint32_t i;
    if (n > 9u) {
        cv_rect(x, y, 1, 11, c);
        x += 3, n -= 10u;
    }
    for (i = 0; i < 7u; i++)
        if ((SEG[n] >> i) & 1u)
            cv_rect(x + AT[i][0] - (n == 1u ? 5 : 0), y + AT[i][1], AT[i][2], AT[i][3], c);
}
/* the keybed: 16 white keys 15 apart, 11 black; lit: a mask of the white keys that do something */
UI_SMALL static void km_keybed(int32_t y, uint32_t lit, uint32_t on, uint32_t layer)
{
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        uint32_t held = (fm1_in.notes >> key_of_white(i)) & 1u;
        cv_key((int32_t)i * 15, y, 14, 42, held ? C_WHITE : (on >> i) & 1u ? C_WHERE : (lit >> i) & 1u ? TE_COL[0] : TE_G2);
    }
    for (i = 0; i < 11u; i++) {
        int32_t x = KB_BLACK_AT[i] * 15 - 6;
        int in = 0;
        const char *n = km_black_name(layer, i, &in);
        uint32_t held = (fm1_in.notes >> KM_BLACK[i]) & 1u, pc = (53u + KM_BLACK[i]) % 12u;
        int root = layer == LY_SCALE && pc == (uint32_t)TSEL->p[P_ROOT] % 12u;
        cv_rect(x - 1, y, 13, 26, C_BLACK);
        cv_key(x, y, 11, 24, held ? C_WHITE : root || in ? C_WHERE : n[0] || layer == LY_SCALE ? TE_DIM[0] : TE_G1);
        if (n[0])
            cv_text(x + 2, y + 5, &FONT_S, n, held ? C_BLACK : C_HI);
    }
}
/* the loop, while SEQ is held, or REC waits / takes: over the page that was open */
UI_SMALL static void loop_screen(const char *title, const char *hint)
{
    static uint32_t seen;
    uint32_t keep, sig, n, at;
    uint8_t idx[4];
    layer_enter(2u);
    if (ui.force)
        draw_frame();
    km_with_page(LY_STEP, &keep);
    frame_head(title, PAGES[ui.page].title);
    draw_columns();
    n = fam_pages(FAM_SEQ, idx, NELEM(idx), &at);
    km_restore(keep);
    sig = loop_sig();
    if (ui.force || sig != seen) {
        seen = sig;
        cv_begin(240, H_GRAPH, C_BLACK);
        graph_loop();
        cv_blit(0, Y_GRAPH);
    }
    frame_foot(n, at, page_tabs(idx, n), at < n ? tab_name(&PAGES[idx[at]]) : "", hint);
}
UI_SMALL static void km_draw(uint32_t layer)
{
    static uint32_t seen;
    char nm[16][14], foot[32];
    uint32_t i, lit = 0, on = 0, keep, sig = 2166136261u, wide = layer == LY_SONG, at, n;
    uint8_t idx[24];
    static const char *const CAP[LY_COUNT] = {"", "PICK PAGE", "PICK PAGE", "PICK MODE", "", "PICK KEY", "PICK", "PICK ONE",
                                              "PICK PAGE", "PICK PAGE", "PICK PAGE"};
    if (layer == LY_STEP) {
        loop_screen("SEQ", loop_state() >= 3u ? "~P MOVE  ~-~+ UNDO" : "~- UNDO  ~+ REDO");
        return;
    }
    layer_enter(16u + layer);
    if (ui.force)
        draw_frame();
    frame_head(FAM_NAME[km_fam(layer)], CAP[layer % LY_COUNT]);
    km_with_page(layer, &keep);
    draw_columns();
    n = fam_pages(km_fam(layer), idx, NELEM(idx), &at);
    km_restore(keep);
    str_cpy(foot, layer == LY_SONG ? "EMPTY KEY: KEEP THIS SOUND" : "~- UNDO  ~+ REDO", sizeof foot);
    if (layer == LY_HOME && home_last) {                 /* (what a knob would take now) */
        str_cpy(foot, "~1~2~3~4 MAKE IT ", sizeof foot);
        str_cpy(foot + str_len(foot), home_name(home_last), 8);
    }
    for (i = 0; i < 16u; i++) {
        int o;
        km_name(layer, i, nm[i], &o);
        lit |= (uint32_t)(nm[i][0] != 0) << i;
        on |= (uint32_t)(o != 0) << i;
        sig = str_hash(sig ^ i, nm[i]);
    }
    sig ^= on * 2654435761u + fm1_in.notes * 40503u + layer + (uint32_t)TSEL->p[P_ROOT] * 7919u + (uint32_t)TSEL->p[P_SCALE] * 104729u + 1u;
    if (ui.force || sig != seen) {
        seen = sig;
        int32_t col = lit >> 12 ? 60 : 80;               /* (up to twelve: room between them) */
        cv_begin(240, H_GRAPH, C_BLACK);
        for (i = 0; i < 16u && layer != LY_SCALE; i++) {   /* four names over their four keys, in the keys' order */
            int32_t x = wide ? (i < 8u ? 0 : 121) : (int32_t)(i / 4u) * col, y = wide ? (int32_t)(i % 8u) * 15 : 6 + (int32_t)(i % 4u) * 16;
            int o = (on >> i) & 1u;
            if (!wide && !nm[i][0])
                continue;
            if (o)
                cv_rr(x, y, wide ? 118 : col - 1, 15, C_WHERE);
            km_num(x + (i == 0u || i == 10u ? 3 : 1), y + 2, i + 1u, o ? C_BLACK : C_DIM);
            cv_text(x + (wide ? 18 : col == 80 ? 15 : i < 9u ? 9 : 12), y, &FONT_S, nm[i][0] ? nm[i] : wide ? "-" : "", o ? C_BLACK : nm[i][0] ? C_HI : C_DIM);
        }
        if (layer == LY_SCALE) {
            cv_text(4, 6, &FONT_S, "KEY", C_GRAY);
            i = (uint32_t)cv_text(4, 20, &FONT_L, N_NOTE[(uint32_t)TSEL->p[P_ROOT] % 12u], C_WHITE);
            cv_text((int32_t)i + 10, 34, &FONT_S, N_SCALE[clamp(TSEL->p[P_SCALE], 0, NSCALES - 1)], C_HI);
        }
        if (!wide) {
            for (i = 0; i < 4u && layer != LY_SCALE; i++)
                cv_rect((int32_t)i * 60, 74, 58, 1, C_DIM);
            km_keybed(78, layer == LY_SCALE ? 0xFFFFu : lit, on, layer);
            for (i = 0; i < 16u; i++) {                  /* the number, or the note, on its key */
                if (layer == LY_SCALE)
                    cv_text((int32_t)i * 15 + 3, 104, &FONT_S, nm[i], C_BLACK);
                else if ((lit >> i) & 1u)
                    km_num((int32_t)i * 15 + (i == 0u ? 7 : i == 10u ? 5 : i < 9u ? 4 : 3), 106, i + 1u, C_BLACK);
            }
        }
        cv_blit(0, Y_GRAPH);
    }
    if (layer == LY_HOME)
        home_foot(foot);
    else
        frame_foot(n, at, page_tabs(idx, n), at < n ? tab_name(&PAGES[idx[at]]) : "", foot);
}
