/* SPDX-License-Identifier: GPL-3.0-only */
/* The firmware's module commands as WebAssembly, for tests/module_web_test.mjs: the editor's own code installs the FM-1's own
 * module files. The flash image lies where the FM-1's CPU sees its flash, and pointers have 32 bits, so every address in a
 * module means the same as on the FM-1. The modules' code is for another CPU: found and checked, never run. */
#define FELUCCA_MODULES 1
#define MOD_LEFT MOD_LEFT_RACK                       /* (all that can leave left out: their numbers are free) */
#define NOR_AT 0x01FFC000u
#define MOD_ADDR(p) ((uint32_t)(uintptr_t)(p))
#define MOD_PTR(a) ((const void *)(uintptr_t)(a))
#include "../web/play/play.c"

void play_restart(void)                                /* a power-on: the tables empty, then the scan of the flash */
{
    fl_dead = 0, fl_cut_at = -1;
    mod_off();
    mod_ram_used = 0, mod_code_hi = 0;
    memset(&mod_new, 0, sizeof mod_new);
    mod_boot(0, 0, 0);
}
void play_start(void)
{
    mod_off();                                         /* (harness_init blanks the flash they lie in) */
    harness_init();
    memset(nor + FM_MODULES, 0xFF, FM_MODULES_END - FM_MODULES);
    memcpy(nor + FM_MODULES, "TUGL\2\0\0\0", 8);
    play_restart();
}
uint8_t *play_nor(void) { return nor; }
void play_cut(int32_t n, uint32_t bytes) { fl_cut_at = n, fl_cut_bytes = bytes; }
uint32_t play_dead(void) { return (uint32_t)fl_dead; }
void play_song(uint32_t on) { song.playing = (uint8_t)on; }
