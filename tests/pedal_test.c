/* SPDX-License-Identifier: GPL-3.0-only */
/* The sustain pedal in every VOICE mode; SEND CC never sends a CC that plays another control back; the layer's notes when its mode changes
 * over the editor's protocol are let go (part_let_go) */
#define SIMRENDER_HOST
#define main sr_main
#include "simrender.c"
#undef main
#include <stdio.h>
static uint32_t gates(const track_t *t) { uint32_t i, n = 0; for (i = 0; i < NVOICE; i++) n += t->v[i].active && t->v[i].gate; return n; }
static uint32_t bad;
static void ck(const char *w, int m, int ok) { if (!ok) printf("pedal: mode %d: %s FAIL\n", m, w); bad += !ok; }
int main(void)
{
    int m;
    uint32_t k, n = 0;
    track_t *t = &trk[0];
    for (m = TP[P_VOICE].min; m <= TP[P_VOICE].max; m++) {
        sr_setup(0, 0);
        t->p[P_VOICE] = (int16_t)m;
        sr_run(4);
        trk_note_on(t, 60, 100), sr_run(20);
        ck("a key sounds", m, gates(t) > 0);
        trk_note_off(t, 60), sr_run(20);
        ck("without the pedal it ends", m, !gates(t));
        midi_cc(t, 64, 127);
        trk_note_on(t, 60, 100), sr_run(20), trk_note_off(t, 60), sr_run(20);
        ck("the pedal holds it", m, gates(t) > 0);
        trk_note_on(t, 64, 100), sr_run(20);
        ck("the next note under the pedal sounds", m, voice_poly(m) ? gates(t) >= 2 : t->mono_note == 64);
        midi_cc(t, 64, 0), sr_run(20);
        ck("the pedal up: the key still held plays on", m, gates(t) > 0);
        trk_note_off(t, 64), sr_run(20);
        ck("all let go", m, !gates(t));
        n++;
    }
    for (k = 0; k < NENGINES; k++) {                    /* what SEND CC may send of this synth comes back to the same knob */
        static const uint8_t CC[] = {71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 85};
        uint32_t c, i;
        if (k == ENGI_DRUMS || !ENGINES[k])
            continue;
        sr_setup(k, 0);
        for (c = 0; c < NELEM(CC); c++) {
            int16_t was[P_COUNT], *slot = 0;
            const param_desc_t *d = cc_target(t, CC[c], &slot);
            if (!d || ctl_takes(t, CC[c]) || slot < t->p || slot >= t->p + P_COUNT)
                continue;
            for (i = 0; i < 2u; i++) {
                memcpy(was, t->p, sizeof was);
                midi_cc(t, CC[c], i ? 127 : 0);
                was[slot - t->p] = t->p[slot - t->p];
                if (memcmp(was, t->p, sizeof was)) {
                    printf("pedal: %s CC %u moves another control FAIL\n", ENGINES[k]->name, CC[c]), bad++;
                    break;
                }
            }
        }
    }
    printf("pedal: %u voice modes, %u synths, %u failed\n", n, (uint32_t)NENGINES, bad);
    return bad != 0;
}
