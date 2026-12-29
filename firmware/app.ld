/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca memory map.
 * Code + constants execute in place from XIP (app.bin offset 0 = 0x02000120).
 * RAMTEXT, right below the stacks: .ram_text (code that must run while the flash is busy: the flash driver),
 * .c1_text (the second core's waiting loop, fm1_cpu1.h), .fast_text (the sound's code, in RAM for speed) and the
 * modules' window. Up here because a call reaches 4 MB: from 0x01C00000 it does not get to the flash. One window for the guard's PC limits.
 * LOWRAM, 0x01C00000..0x01C07F00: .lowram, buffers and the second core's stacks. crt0.S writes the SPL's state at
 * 0x01C07F20: the region stops at 0x01C07F00. main.c proves and zeroes it at boot.
 * With FELUCCA_MODULES the modules' table (src/module.h mod_host_t) lies at 0x02000200 (tools/build.py checks).
 * RAM  : .data/.bss (96 KiB)
 * POOL : big zero-initialised buffers (FX lines, canvases), section .pool
 * STACKS with 256-byte guard bands; NOINIT survives resets and UBOOT entry.
 * 0x01C7FD50.. is reserved: boot_info, boot-state mailbox, vector table. */
MEMORY
{
    XIP    (rx)  : ORIGIN = 0x02000120, LENGTH = 0x8DFBC
    LOWRAM (rw)  : ORIGIN = 0x01C00000, LENGTH = 0x7F00
    RAM    (rwx) : ORIGIN = 0x01C08000, LENGTH = 96K
    POOL   (rw)  : ORIGIN = 0x01C20000, LENGTH = 0x4A800
    RAMTEXT (rwx): ORIGIN = 0x01C6A800, LENGTH = 0x9800
    NOINIT (rw)  : ORIGIN = 0x01C7C000, LENGTH = 0x3D50
}
SECTIONS
{
    /* what runs every block of sound (32 samples): in flash the sound, the effects and the modules together are more than
     * the instruction cache holds, and every block fetched part of them again. First here, so that .text's *(.text*)
     * does not take them; in flash they lie after .c1_text. Functions the compiler put into others need no line */
    .fast_text : AT(_fast_load) { . = ALIGN(4); _rt_start = .; _fast_start = .;
        *(.text.fm1_alnk0_irq) *(.text.mix_part1) *(.text.mix_part) *(.text.vs_job) *(.text.vrender)
        *(.text.vs_one) *(.text.cpu1_next) *(.text.vs_order) *(.text.fs_run)
        *(.text.fs_run1) *(.text.fs_module) *(.text.fs_join) *(.text.fs_lerp) *(.text.fs_par) *(.text.lim_block)
        *(.text.env_tick) *(.text.mx_sum) *(.text.lfo_wave_n) *(.text.osc_tri) *(.text.osc_sine) *(.text.rng)
        *(.text.memcpy) *(.text.memset) *(.text.fs_add) *(.text.fs_vals) *(.text.part_pending) *(.text.jc_run)
        *(.text.ins_run) *(.text.ins_drive) *(.text.ins_swept) *(.text.djf_run)
        . = ALIGN(4); _fast_end = .; } > RAMTEXT
    .text : { KEEP(*(.text.crt0)) . = DEFINED(mod_host) ? ALIGN(256) : .; KEEP(*(.modhost)) *(.text*) *(.rodata*) . = ALIGN(4); _etext = .; } > XIP
    .ram_text : { _rs_start = .; KEEP(*(.ram_text*)) . = ALIGN(4); } > RAMTEXT AT > XIP
    _rt_load = LOADADDR(.ram_text);
    .c1_text : { _c1_start = .; KEEP(*(.c1_text*)) . = ALIGN(4); _c1_end = .; } > RAMTEXT AT > XIP
    _c1_load = LOADADDR(.c1_text);
    _fast_load = _c1_load + SIZEOF(.c1_text);
    _rt_end = _c1_end;                  /* the guard's RAM code window covers all of it (fm1_cpu1.h) */
    /* modules that run from RAM (src/module.c, only with FELUCCA_MODULES): right after the RAM code, one PC window */
    .modram (NOLOAD) : { *(.modram) } > RAMTEXT
    /* section(".lowram") buffers and the second core's stacks (fm1_cpu1.S .bss.c1stack); zeroed at boot as .pool is
     * (main.c lowram_test) */
    .lowram (NOLOAD) : { . = ALIGN(8); _lr_start = .; *(.bss.c1stack) *(.lowram*) . = ALIGN(4); _lr_end = .; } > LOWRAM
    .data : AT(_fast_load + SIZEOF(.fast_text)) { . = ALIGN(4); _data_start = .; *(.data*) *(.sdata*) . = ALIGN(4); _data_end = .; } > RAM
    _data_load = LOADADDR(.data);
    .bss (NOLOAD) : { _bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); _bss_end = .; } > RAM
    .pool (NOLOAD) : { _pool_start = .; *(.pool*) . = ALIGN(4); _pool_end = .; } > POOL
    /* (SLOOP 2.8.3) .noinit.c1bar (fm1_cpu1.h, one core until power-off) after the others: none of them moves; then the
     * radio's breadcrumb (fm1_ble_rf.h) */
    .noinit (NOLOAD) : { *(.noinit) *(.noinit.c1bar) *(.noinit.*) } > NOINIT
    _guard0 = 0x01C74000; _ustack_lo = 0x01C74100; _ustack_top = 0x01C7A000;
    _guard1 = 0x01C7A000; _sstack_lo = 0x01C7A100; _sstack_top = 0x01C7C000;
    /DISCARD/ : { *(.comment) *(.note*) }
}
