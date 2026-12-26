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
    printf("[");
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
            printf("]");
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
            if (layer == LY_SCALE || layer == LY_SONG || layer == LY_STEP || (layer != LY_ROLL && i < n))
                break;
            km_name(layer, i, nm, &on);
            if (nm[0]) {
                printf("%s[%u, ", q++ ? ", " : "", i + 1u);
                str(nm);
                printf("]");
            }
        }
        for (i = n; layer == LY_MIX && i < 16u; i++) {   /* (GLO: its other keys) */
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
    printf("\n]\n");
    return 0;
}
