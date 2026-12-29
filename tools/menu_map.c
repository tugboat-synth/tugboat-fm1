/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Tugboat) */
/* The menus as the firmware has them (params.c PAGES, ui_keys.c), as JSON: tools/gen_menu_map.py writes the guide's table
 * and the website's map from it. A button: its pages (title, the key that opens it, the four values, ALGORITHM's) and what
 * its keys do when it is no page list */
#define UI_PAGES_HARNESS_ONLY
#include "../tests/ui_pages_test.c"
static void str(const char *s)
{
    putchar('"');
    for (; *s; s++) {
        if (*s == '"' || *s == '\\')
            putchar('\\');
        putchar(*s);
    }
    putchar('"');
}
/* a knob in full: its name, then its list, or its lowest and highest as the screen shows them */
static void knob_full(const param_desc_t *d)
{
    char a[16];
    const char *u;
    int32_t v;
    printf("[");
    str(d->label);
    if (d->fmt == F_ENUM && d->names) {
        printf(", [");
        for (v = d->min; v <= d->max; v++) {
            printf("%s", v > d->min ? ", " : "");
            str(d->names[v] ? d->names[v] : "-");
        }
        printf("]");
    } else {
        for (v = 0; v < 2; v++) {
            char t[32];
            param_format(d, v ? d->max : d->min, a, &u);
            snprintf(t, sizeof t, "%s%s%s", a, u && u[0] ? " " : "", u ? u : "");
            printf(", ");
            str(t);
        }
    }
    printf("]");
}
/* page pg's knobs in full */
static void knobs_full(const page_t *pg)
{
    uint32_t k, q = 0;
    int16_t *vp;
    printf("[");
    for (k = 0; k < 4u; k++) {
        const param_desc_t *d = page_desc(pg, k, &vp);
        if (d && d->label && d->label[0] && d->label[0] != '-') {
            printf("%s", q++ ? ", " : "");
            knob_full(d);
        }
    }
    printf("]");
}
/* HOME and EDIT of every synth, every effect's knobs, the settings */
static void more(void)
{
    uint32_t e, i, k, n, first = 1;
    printf(",\n\"synths\": [");
    for (e = 0; e < NENGINES; e++) {
        uint8_t id[4];
        const char *nm = "";
        if (is_drum(TSEL))
            return;
        set_engine_of(&trk[0], e);
        apply_preset_to(&trk[0], 0);
        trk[0].engine = trk[0].eng_req;
        printf("%s\n {\"name\": ", first ? "" : ",");
        first = 0;
        str(ENGINES[e]->name);
        printf(", \"home\": [");
        ui.home = 1;
        hg_eng = (uint8_t)home_eng();
        n = home_groups(255u, id, &nm);
        for (i = 0; i < n; i++) {
            int16_t *vp;
            uint32_t q = 0;
            home_groups(i, id, &nm);
            hg_n = (uint8_t)i;
            printf("%s[", i ? ", " : "");
            str(nm);
            printf(", [");
            for (k = 0; k < 4u; k++) {
                const param_desc_t *d = home_param(k, &vp);
                if (d && d->label && d->label[0]) {
                    printf("%s", q++ ? ", " : "");
                    str(d->label);
                }
            }
            printf("]]");
        }
        hg_n = 0;
        ui.home = 0;
        printf("], \"edit\": [");
        for (i = 0, k = 0; i < NPAGES; i++)
            if (PAGES[i].scope == SC_ENGINE && PAGES[i].fam == FAM_EDIT) {
                printf("%s[", k++ ? ", " : "");
                str(page_name(&PAGES[i]));
                printf(", ");
                knobs_full(&PAGES[i]);
                printf("]");
            }
        printf("], \"filter\": ");                    /* (FX > FILTER: by what the synth has) */
        for (i = 0; i < NPAGES && !(PAGES[i].fam == FAM_FX && str_eq(PAGES[i].title, "FILTER")); i++)
            ;
        knobs_full(&PAGES[i]);
        printf("}");
    }
    printf("],\n\"effects\": [");
    for (i = 0; i < NPAGES && !str_eq(PAGES[i].title, "FX 1"); i++)
        ;
    for (e = 1, first = 1; e < FT_N; e++) {
        if (N_FXT[e][0] == '-')
            continue;
        fx_set_type(0, e);
        printf("%s\n [", first ? "" : ",");
        first = 0;
        str(N_FXT[e]);
        printf(", ");
        knobs_full(&PAGES[i]);
        printf("]");
    }
    printf("],\n\"settings\": [");
    for (e = 0; e < MS_COUNT; e++) {
        printf("%s[", e ? ", " : "");
        str(MS_NAME[e]);
        printf(", [");
        for (i = MS_FIRST[e]; i < MS_FIRST[e + 1u]; i++) {
            printf("%s", i > MS_FIRST[e] ? ", " : "");
            str(MI_NAME[i]);
        }
        printf("]]");
    }
    printf("]");
}
int main(void)
{
    uint32_t i, k, b, q;
    bank_resolve();
    panel = PANEL_DEFAULT;
    layers_init();
    host_tracks_init();
    set_engine_of(&trk[0], ENGI_FMX);                    /* (the one engine with pages of its own) */
    apply_preset_to(&trk[0], 0);
    fx_set_type(0, FT_DRIVE), fx_set_type(1, FT_CHORUS), fx_set_type(2, FT_DELAY), fx_set_type(3, FT_ROOM);   /* (the FX pages with the usual four) */
    trk[0].engine = trk[0].eng_req;
    printf("{\"menus\": [");
    for (b = 1; b < 10u; b++) {
        uint32_t layer = MAP_LAYER[b], fam = km_fam(layer), at, n, first = 1;
        uint8_t idx[16];
        n = km_pages(layer, idx, &at);
        printf("%s\n {\"button\": ", b > 1u ? "," : "");
        str(FAM_NAME[fam]);
        printf(", \"pages\": [");
        for (i = 0; i < NPAGES; i++) {
            const page_t *pg = &PAGES[i];
            int16_t *vp;
            uint32_t id = 0, key = 0;
            const param_desc_t *d;
            if (pg->fam != fam || page_hidden(i))
                continue;
            for (q = 0; q < n; q++)
                if (idx[q] == i)
                    key = q + 1u;
            if (layer == LY_MIX && key > KM_SET)
                key = 0;                                /* (from there on the keys are the settings') */
            if (layer == LY_ROLL || layer == LY_SCALE || layer == LY_SONG || layer == LY_STEP)
                key = 0;
            printf("%s\n  {\"title\": ", first ? "" : ",");
            first = 0;
            str(pg->title);
            printf(", \"key\": %u, \"fmx\": %d, \"knobs\": [", key, pg->graph == GR_FMX);
            for (k = 0, q = 0; k < 4u && pg->scope != SC_ENGINE; k++) {
                d = page_desc(pg, k, &vp);
                if (d && d->label && d->label[0] != '-') {
                    printf("%s", q++ ? ", " : "");
                    str(d->label);
                }
            }
            printf("], \"full\": ");
            if (pg->scope == SC_ENGINE)
                printf("[]");
            else
                knobs_full(pg);
            d = pg->scope == SC_ENGINE ? 0 : page_alg(pg, &vp, &id);
            if (d) {
                printf(", \"algorithm\": [");
                for (k = 0; d->names && (int32_t)k <= d->max - d->min; k++) {
                    printf("%s", k ? ", " : "");
                    str(d->names[k]);
                }
                printf("]");
            }
            printf("}");
        }
        printf("], \"keys\": [");
        for (i = 0, q = 0; i < 16u; i++) {
            char nm[14];
            int on;
            if (layer == LY_SCALE || layer == LY_SONG || layer == LY_STEP || layer == LY_MIX || (layer != LY_ROLL && i < n))
                break;
            km_name(layer, i, nm, &on);
            if (nm[0]) {
                printf("%s[%u, ", q++ ? ", " : "", i + 1u);
                str(nm);
                printf("]");
            }
        }
        for (i = n < KM_SET ? n : KM_SET; layer == LY_MIX && i < 16u; i++) {   /* (GLO: its other keys) */
            char nm[14];
            int on;
            km_name(layer, i, nm, &on);
            if (nm[0]) {
                printf("%s[%u, ", q++ ? ", " : "", i + 1u);
                str(nm);
                printf("]");
            }
        }
        printf("]}");
    }
    printf("\n]");
    more();
    printf("}\n");
    return 0;
}
