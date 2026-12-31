/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
#include <stdint.h>
static unsigned char tx[65536]; static unsigned tx_n;
#define ED_RX_BYTE(b) do { if (tx_n < sizeof tx) tx[tx_n++] = (b); } while (0)
#include "editor_host.c"
static float rec[2][FS*4]; static uint32_t N;
static void go(uint32_t ms){int32_t o[2*CTL];uint32_t n=FS/1000*ms/CTL,i;while(n--){mix_block(o,CTL);fm6_poll();for(i=0;i<CTL&&N<FS*4;i++,N++)rec[0][N]=o[2*i],rec[1][N]=o[2*i+1];}}
static double jmp(uint32_t a,uint32_t b){double m=0;uint32_t c,i;for(c=0;c<2;c++)for(i=a<3?3:a;i<b;i++){double d=fabs(rec[c][i]-3.*rec[c][i-1]+3.*rec[c][i-2]-rec[c][i-3]);m=d>m?d:m;}return m;}
static double db(uint32_t a,uint32_t b){double s=0;uint32_t i;for(i=a;i<b;i++){double x=(rec[0][i]+rec[1][i])/2;s+=x*x;}return 10*log10(s/(b-a)+1e-3);}
static double top(uint32_t a,uint32_t b){double m=-99;uint32_t w=FS/10;for(;a+w<=b;a+=w/2){double d=db(a,a+w);m=d>m?d:m;}return m;}
static void no_(int n,int v){midi_in_q[mi_w%MQ]=(v?0x9u:0x8u)|(v?0x90u:0x80u)<<8|(uint32_t)n<<16|(uint32_t)v<<24;mi_w++;}
static void ld(uint32_t i){ uint32_t b[FAV_N]; preset_go(fav_list(b)+i); if(TSEL->preset!=bank_pi[i]) printf("BAD %u\n",i); }
/* Every sound to every kind of next one, a chord held through the change and struck again after it, and one struck in the very
 * block of the change, as the keys come in: no click, nothing lost, nothing silent. argv: which part of how many (run side by
 * side), 0 the next in PRESETS, 1 the one before, 2 one anywhere */
int main(int argc, char **argv)
{
    uint32_t i, me = argc > 1 ? (uint32_t)atoi(argv[1]) : 0, nn = argc > 2 ? (uint32_t)atoi(argv[2]) : 1, way = argc > 3 ? (uint32_t)atoi(argv[3]) : 0;
    uint32_t k, m, a, b, d, from, n = 0, bad = 0;
    harness_init();
    settings.magic = SETTINGS_MAGIC;
    go_home(), ui_frame(), bank_resolve();
    if (!me && !way) {                                /* favourites kept by 26.1-beta15 (its list: without BANK_NEW) stay on their sounds */
        static side2_t r;
        uint32_t old = 0;
        side_fill(&r);
        r.a.magic = CLIP_SIDE_B15;
        for (i = 0; i < NBANK; i++) {
            for (k = 0; k < NELEM(BANK_NEW) && !str_eq(BANK[i].name, BANK_NEW[k]); k++)
                ;
            if (k < NELEM(BANK_NEW))
                continue;
            r.a.fav[0] = (uint16_t)old++, r.a.fav[1] = FAV_USER | 3u, r.a.fav[2] = FAV_NONE;
            r.a.crc = st_crc32(&r.a, sizeof r.a - 4u);
            side_take(&r);
            if (fav[0] != i || fav[1] != (FAV_USER | 3u) || fav[2] != FAV_NONE)
                bad++, printf("  favourite %s moved to %u FAIL\n", BANK[i].name, fav[0]);
        }
        printf("favourites of beta 15: %u places checked\n", old);
        for (i = 0; i < FAV_N; i++)
            fav[i] = FAV_NONE;
    }
    for (i = 0; i < NBANK; i++) {
        int bass = BANK[i].kind == BK_BASS, dr = BANK[i].kind == BK_DRUM, nt[3] = {dr ? 36 : bass ? 36 : 60, dr ? 38 : 64, dr ? 42 : 67};
        double own, sw, l1, l2;
        from = way == 0 ? (i + NBANK - 1u) % NBANK : way == 1 ? (i + 1u) % NBANK : (i * 97u + 41u) % NBANK;
        if (i % nn != me || from == i)
            continue;
        m = bass ? 1 : 3;
        song.master_q12 = 512;
        ld(from);
        for (k = 0; k < 40; k++)
            N = 0, go(20);
        N = 0;
        for (k = 0; k < m; k++)
            no_(nt[k], 100);
        go(500), a = N;
        ld(i), go(40), b = N;
        for (k = 0; k < m; k++)
            no_(nt[k], 0);
        go(60), d = N;
        for (k = 0; k < m; k++)
            no_(nt[k], 100);
        go(500), l1 = top(d, N);
        if (str_eq(ENGINES[BANK[from].e]->name, ENG_DRAWBAR.name))
            own = 80;                                 /* (its key click at the release, as on the real thing) */
        else
            own = 0;
        own = jmp(0, a) > own ? jmp(0, a) : own, sw = jmp(d, N), own = sw > own ? sw : own, sw = jmp(a, b);
        for (k = 0; k < m; k++)
            no_(nt[k], 0);
        go(50), ld(from);
        for (k = 0; k < 30; k++)
            N = 0, go(20);
        N = 0, ld(i);
        for (k = 0; k < m; k++)
            no_(nt[k], 100);
        go(500), l2 = top(0, N);
        for (k = 0; k < m; k++)
            no_(nt[k], 0);
        go(50), n++;
        if (l1 < 30 || l2 < l1 - 6 || (sw > 60 && sw > 1.5 * own))
            bad++, printf("  %s -> %s: click %.0f (their own %.0f), loudness %.1f, struck in the change %.1f FAIL\n", BANK[from].name,
                          BANK[i].name, sw, own, l1, l2);
    }
    printf("sound change: %u changes, way %u, part %u of %u, %u bad\n", n, way, me + 1u, nn, bad);
    return bad != 0;
}
