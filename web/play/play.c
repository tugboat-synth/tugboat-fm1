/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 in the browser: the firmware's own synth, UI, storage and editor protocol (tests/editor_host.c: the harness
 * the protocol tests use) as WebAssembly. tools/gen_play.py builds it; web/play/play_worker.js runs it.
 * play_frame() is one UI pass (22 audio blocks, about 16 ms) with the controls as the page last set them. */
#include <stdint.h>
static uint8_t tx[65536];                              /* SysEx to the page, F0..F7 one after the other */
static uint32_t tx_n;
#define ED_RX_BYTE(b) do { if (tx_n < sizeof tx) tx[tx_n++] = (b); } while (0)
#include "../../tests/editor_host.c"

/* the FM-1's wiring (hal/fm1_input.h), for the lights */
static const int8_t FM1_KEYMAP[5][16] = {
#define N5 -1, -1, -1, -1, -1
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, N5},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1, N5},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12, N5},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, N5},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22, N5},
};
#define BLOCKS 22u
static int16_t pcm[BLOCKS * CTL * 2];
static uint32_t lights[2];

/* the libc the compiler itself calls */
void *memset(void *d, int c, size_t n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }
void *memmove(void *d, const void *s, size_t n)
{
    uint8_t *p = d; const uint8_t *q = s;
    if (p < q) while (n--) *p++ = *q++;
    else while (n--) p[n] = q[n];
    return d;
}
int memcmp(const void *a, const void *b, size_t n)
{
    const uint8_t *p = a, *q = b;
    for (; n--; p++, q++) if (*p != *q) return *p - *q;
    return 0;
}

void play_init(void)
{
    harness_init();
    scr_fast = 1;                                      /* (pages slide) */
    fav_live();                                        /* (the FM-1: persist_boot) */
    song.g[G_BPM] = 120;
    go_home();
    ui.force = 1;
}
void play_buttons(uint32_t down)                       /* bit n: button n of panel.c (B_FX..) */
{
    uint32_t k, now = 0;
    for (k = 0; k < NB; k++) if (down >> k & 1u) now |= 1u << panel.btn[k];
    edges_btn |= now & ~fm1_in.buttons;
    fm1_in.buttons = now;
}
void play_keys(uint32_t down) { fm1_in.notes = down; }  /* bit 0: F3 */
void play_turn(uint32_t e, int32_t d) { if (e < NE) encs[panel.enc[e]] += d; }
uint8_t *play_rx(void) { static uint8_t rx[1024]; return rx; }
void play_sysex(uint32_t n)                            /* a frame in play_rx(), F0..F7, or a short message */
{
    const uint8_t *f = play_rx();
    uint32_t i;
    if (n && n <= 3u && f[0] >= 0x80u && f[0] < 0xF0u) {   /* a note or a control of a controller (the editor's Controllers page) */
        midi_in_event((uint32_t)f[0] >> 4 | (uint32_t)f[0] << 8 | (n > 1u ? (uint32_t)f[1] << 16 : 0) | (n > 2u ? (uint32_t)f[2] << 24 : 0));
        return;
    }
    for (i = 0; i < n; i += 3) {
        uint32_t k = n - i >= 3 ? 3 : n - i, cin = i + k < n ? 4u : 4u + k;
        midi_in_event(cin | (uint32_t)f[i] << 8 | (k > 1 ? (uint32_t)f[i + 1] << 16 : 0) | (k > 2 ? (uint32_t)f[i + 2] << 24 : 0));
    }
    ed_service();
    rx_take();
    sx_ready = 0;
}
void play_frame(void)
{
    static int32_t o[CTL * 2];
    uint32_t q, i, c, r, k;
    for (q = 0; q < BLOCKS; q++) {
        mix_block(o, CTL);
        for (i = 0; i < 2u * CTL; i++) {
            int32_t a = o[i];
            pcm[q * 2u * CTL + i] = (int16_t)(a > 32767 ? 32767 : a < -32768 ? -32768 : a);
        }
        for (i = 1; i < CTL; i += 2u) {
            scope_bufr[scope_w & (SCOPE_N - 1u)] = vis_tap[2u * i + 1u];
            scope_buf[scope_w++ & (SCOPE_N - 1u)] = vis_tap[2u * i];
        }
    }
    ed_service();
    ui_input(); ui_leds(); ui_draw();
    autosave_tick();
    sections_flush();
    rx_take();
    fm1_ms += 16;
    lights[0] = lights[1] = 0;
    for (c = 0; c < FM1_NCOL; c++)
        for (r = 1; r < 5u; r++)
            if ((fm1_led[c] >> r & 1u) && FM1_KEYMAP[r][c] >= 0) {
                uint32_t id = (uint32_t)FM1_KEYMAP[r][c];
                for (k = 0; k < NB; k++)
                    if (id < 14u && panel.btn[k] == id) { id = k; break; }
                lights[id >> 5] |= 1u << (id & 31u);
            }
}
const int16_t *play_pcm(void) { return pcm; }
uint32_t play_pcm_frames(void) { return BLOCKS * CTL; }
const uint16_t *play_screen(void) { return screen; }   /* 240 x 240 RGB565, big endian */
const uint32_t *play_lights(void) { return lights; }   /* bits 0..13 buttons, 14..40 keys */
const uint8_t *play_tx(void) { return tx; }
uint32_t play_tx_take(void) { uint32_t n = tx_n; tx_n = 0; return n; }
