/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* The sound over USB is at full level whatever the volume knob says, also at 0, and with settings from before 26.1-beta33
 * that said MASTER */
#include "editor_host.c"
static int32_t peak(uint32_t vol, int32_t *dac)
{
    int32_t o[2 * CTL], p = 0;
    uint32_t i, k;
    song.master_q12 = vol, master_cur = (int32_t)vol;
    panic_req = 0xFF;
    for (k = 0; k < 4000u; k++) mix_block(o, CTL);
    trk_note_on(&trk[0], 60, 110);
    usb_full_now = (uint8_t)(usb_full && 1);            /* (audio.c, as the computer records) */
    for (*dac = 0, k = 0; k < 1500u; k++) {
        mix_block(o, CTL);
        for (i = 0; i < 2u * CTL; i++) {
            int32_t u = abs((usb_full_now ? usb_out : o)[i]);
            p = u > p ? u : p, *dac = abs(o[i]) > *dac ? abs(o[i]) : *dac;
        }
    }
    trk_note_off(&trk[0], 60);
    return p;
}
int main(void)
{
    int32_t a, b, c, da, db, dc;
    harness_init();
    lights_from_word(lights_word() & ~(1u << 11));      /* (a free-running oscillator: 2 dB either way) MASTER, as stored by an older one */
    a = peak(4096, &da), b = peak(500, &db), c = peak(0, &dc);
    printf("usb: volume full %d, low %d, 0 %d; the speaker %d, %d, %d\n", a, b, c, da, db, dc);
    a = a > 1000 && abs(a - b) * 4 < a && abs(a - c) * 4 < a && db * 4 < da && !dc;
    printf("usb: always at full level, the speaker follows the knob    %s\n", a ? "ok" : "FAIL");
    return !a;
}
