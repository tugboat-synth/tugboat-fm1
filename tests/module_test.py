#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Modules (docs/modules.md): damaged ones are refused; every engine that can be a module plays sample for sample as built in.

    tests/module_test.py [--host] [--blocks N] [--only llvm|jieli]

Host: tests/module_test.c with the modules' sources linked in, against the built-in engine. Then, with the pi32v2 LLVM and
the simulator (as tests/simrender.py): the .tbm files as built, in the simulated flash; run in place and from RAM, removed,
damaged, crashed. --host: without the simulator (it is also left out when its tools are not there)."""
import argparse
import os
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

os.environ.setdefault("PI32V2_LLVM", str(Path.home() / ".pi32v2-llvm" / "toolchain"))
os.environ.setdefault("JIELI_TOOLCHAIN", str(Path.home() / ".jieli" / "toolchain"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import build  # noqa: E402
import build_module as bm  # noqa: E402
import simrender as sr  # noqa: E402

OUT = sr.SRC / "build" / "module_test"
TRIMS = (sr.SRC / "firmware/src/preset_trim_tugboat.h").read_text()     # (a line per preset of every engine)
CZ, NPRE = 2, 6
ENG = {"digital": 1, "phase": CZ, "formant": 5, "trio": 6, "drawbar": 7, "phys": 10, "acid": 14, "strings": 15,
       "juno": 21, "drums": 23,         # what MOD_LEFT_RACK leaves out (core.h), but the six that are out for good
       "phat": 24, "grand": 25, "tines": 26, "clavi": 27, "tapes": 28, "five": 29, "obie": 30, "blade": 31, "linear": 32, "super": 33, "mono1": 34, "pipes": 35, "mallet": 36}   # never in the program (eng_new.c)
ONE_CORE = {"formant", "phys", "acid"}         # (ACID could: its sounds are mono)
SIM = ("drawbar", "formant", "phys", "strings", "trio", "grand", "tines", "clavi", "mallet")     # with PHASE: the ones in the simulator (state in the arena, rng())
SIM_NPRE = 3
OK, ESTATE, ECRC, EABI, EID, EDESC, ECRASH = 0, 3, 5, 6, 8, 11, 12        # module.c MOD_*
LD = """SECTIONS {
  . = 0x02000200;
  .modhost : { KEEP(*(.modhost)) }
  .text : { *(.text*) *(.ram_text*) *(.c1_text*) }
  .rodata : { *(.rodata*) }
  _sim_etext = .;
  . = 0x03000000;
  .data : { *(.data*) *(.sdata*) *(.lowram*) }
  .bss : { *(.modram) *(.bss*) *(.sbss*) *(COMMON) *(.noinit*) *(.pool*) }
}
"""
bad = 0


def say(ok, text):
    global bad
    bad += not ok
    print(f"   {'ok  ' if ok else 'FAIL'} {text}")


def host(blocks):
    flags = ["-O2", "-DSIMRENDER_HOST", "-Ibuild/gen", "-Ifirmware/src", "-w"]
    bm.trims()
    exe = OUT / "host"
    ref = OUT / "ref"                   # every engine built in
    plain = OUT / "plain"               # .. and the library's: a base without modules
    jobs = [[*flags, "-DMOD_NATIVE", "-D__attribute__(x)=", f"-Dbootguard=bootguard_{m}", f"-Dmod_native_id=mod_native_id_{m}",
             "-c", f"firmware/modules/{m}.c", "-o", OUT / f"host_{m}.o"] for m in ("fx_ring", "fx_vowel", *ENG)]
    objs = [j[-1] for j in jobs]
    with ThreadPoolExecutor(4) as ex:
        list(ex.map(lambda j: sr.run(["cc", *j]), jobs))
        list(ex.map(lambda x: sr.run(["cc", *flags, f"-DMOD_LEFT={x[0]}", "tests/module_test.c", *objs, "-o", x[1]]),
                    (("MOD_LEFT_RACK", exe), ("0", ref))))
        sr.run(["cc", *flags, "-DMT_PLAIN", "tests/module_test.c", "-o", plain])
    code = bytes((i * 2654435761 >> 13) & 255 for i in range(2000))     # (the checks read the head and the CRC, not the code)
    (OUT / "any.tbm").write_bytes(bm.seal(bm.HEAD.pack(
        bm.MAGIC, 0, 1, CZ, 0, 0, 64 + len(code), bm.MOD_BASE, bm.MOD_BASE + 1024, 0, 1, b"ANY", 0, 0, 0, 0, bm.WRITING) + code))
    r = subprocess.run([exe, "format", OUT / "any.tbm"], capture_output=True, text=True)
    say(r.returncode == 0, "host: " + r.stdout.strip())
    npre = {m: len(re.findall(rf"/\* {e}\.\d+ ", TRIMS)) for m, e in ENG.items()}
    todo = [(m, pi, mode) for m in ENG for mode in (0, 1, 4) for pi in range(npre[m])]

    def both(x):
        return [sr.run([b, "render", ENG[x[0]], x[1], x[2], blocks]).split() for b in (plain if ENG[x[0]] > 23 else ref, exe)]
    with ThreadPoolExecutor(4) as ex:
        got = list(zip(todo, ex.map(both, todo)))
    for m in ENG:
        r = [ab for x, ab in got if x[0] == m]
        same, split, loud = sum(a == b for a, b in r), sum(int(b[1]) for _, b in r), len({a[0] for a, _ in r})
        say(same == len(r) and (split == 0) == (m in ONE_CORE) and loud > npre[m],
            f"host: {m.upper()}: {same} / {len(r)} renders the same as built in (POLY, UNISON, SPREAD; {split} voices on core 2)")
    ring, dry, missing, none, zero = (sr.run(["env", *env, exe, "render", CZ, 1, m, blocks]).split()[0]
                                for m, env in ((2, []), (16, []), (2, ["NO_RING=1"]), (0, []), (10, [])))
    vow = {sr.run(["env", f"VOWEL={a}", exe, "render", CZ, 1, 2, blocks]).split()[0] for a in ("0,64,64", "64,64,64", "127,64,64", "0,0,64", "0,64,127", "64,127,127")}
    say(len(vow) == 6 and dry not in vow and ring not in vow, "host: the insert VOWEL is heard, each of its three values changes it")
    say(ring not in (dry, none) and missing == none and zero == dry, "host: the insert RING is heard; MIX 0 as SOFT at MIX 0, its module missing as no effect at all, bit for bit")
    return ref


# ---- the simulator

def base_elf(name):
    """the base (module_test.c) for pi32v2, by the compiler `name`, linked by ld.lld"""
    build.TOOLCHAIN = name
    obj, elf = OUT / f"{name}.o", OUT / f"{name}.elf"
    build.tc("cc", "-Os", "-ffunction-sections", "-fno-builtin", "-w", "-DMOD_LEFT=MOD_LEFT_RACK", "-Ibuild/gen", "-Ifirmware/src", "-c",
             sr.SRC / "tests" / "module_test.c", "-o", obj)
    (OUT / "sim.ld").write_text(LD)
    rt = next((sr.LLVM / "lib" / "clang").glob("*/lib/pi32v2/libclang_rt.builtins.a"))
    sr.run([sr.LLVM / "bin" / "ld.lld", "-T", OUT / "sim.ld", "-e", "mt_render", obj, rt, "-o", elf])
    return elf


def sim_job(job):
    """flash: [(address, bytes)]; boot: mt_boot's arguments; render: mt_render's or None"""
    elf, flash, boot, render, link_ram = job
    for d in ("", "tools/llvm", "tools/hwtest"):
        sys.path.insert(0, str(sr.ISA / d))
    import sim
    cpu = sim.CPU()
    syms = cpu.load_elf(Path(elf).read_bytes())
    if syms["_sim_etext"] > 0x0208F000 or syms["mod_host"] != build.MOD_HOST_ADDR:
        raise RuntimeError("the base does not lie as the modules expect")

    def call(f, *a):
        return cpu.call(syms[f], list(a), limit=500_000_000)[0]
    cpu.mem.write(0x0208F000, b"\xff" * 0x24000 if not flash else b"\xff" * 0x3000)
    for at, img in flash:
        if link_ram:
            img = bm.place(img, call("mt_ram") + link_ram - 8)
        cpu.mem.write(at, img)
    n = call("mt_boot", *boot)
    rcs = [call("mt_rc", i) for i in range(n)]
    lo = [0xFFFFFFFF, 0]
    if render and flash:                # did the module's own code run, and where
        step = cpu.step
        span = [(at, at + len(img)) for at, img in flash]
        ram = call("mt_ram")

        def watched():
            pc = cpu.pc
            if any(a <= pc < b for a, b in span):
                lo[1] |= 1
            elif ram <= pc < ram + 0x5000:
                lo[1] |= 2
            step()
        cpu.step = watched
    h = call("mt_render", *render) if render else None
    return rcs, h, call("mt_there", CZ), lo[1], call("mt_split")


def simulate(name, exe, blocks, ex):
    build.TOOLCHAIN = name
    cz, ring = bm.make("phase"), bm.make("fx_ring")
    one = {m: [(bm.MOD_BASE, bm.place(bm.make(m), bm.MOD_BASE))] for m in SIM}
    rack, at = [], bm.MOD_BASE
    for img in (cz, ring, *(one[m][0][1] for m in SIM)):
        rack.append((at, bm.place(img, at)))
        at += len(img) + 255 & ~255
    elf = str(base_elf(name))
    b = bm.MOD_BASE
    at2 = b + (len(cz) + 255 & ~255)
    v, r = bm.place(cz, b), bm.place(ring, at2)
    both = [(b, v), (at2, r)]

    def head(img, **kw):
        return bm.seal(img, **kw)
    torn = bytearray(v)
    torn[len(v) // 2:] = b"\xff" * (len(v) - len(v) // 2)
    far = b + 0x300
    plain = (0, 0, 0)
    ph = [(p, m) for p in range(NPRE) for m in ((0, 1, 4)[p % 3],)]
    jobs = [("PHASE in place", (elf, both, plain, (CZ, p, m, blocks), 0), [OK, OK], (CZ, p, m), 1) for p, m in ph]
    jobs += [("PHASE from RAM", (elf, [(b, cz)], plain, (CZ, p, 0, blocks), 8), [OK], (CZ, p, 0), 2) for p in (0, 1)]
    jobs += [(f"{m.upper()} in place", (elf, one[m], plain, (e, p, (0, 1, 4)[p % 3], blocks), 0), [OK],
              (e, p, (0, 1, 4)[p % 3]), 1) for m in SIM for e in (ENG[m],) for p in range(SIM_NPRE)]
    jobs += [
        ("all of them in the flash", (elf, rack, plain, None, 0), [OK] * (2 + len(SIM)), None, 1),
        ("PHASE at another page", (elf, [(far, bm.place(cz, far))], plain, (CZ, 1, 0, blocks), 0), [OK], (CZ, 1, 0), 1),
        ("the insert RING", (elf, both, plain, (0, 1, 2, blocks), 0), [OK, OK], (0, 1, 2), 1),
        ("half written: refused, the next one there", (elf, [(b, bytes(torn)), (at2, r)], plain, None, 0), [ECRC, OK], None, 0),
        ("not finished: refused", (elf, [(b, cz)], plain, None, 0), [ESTATE], None, 0),
        ("removed: skipped", (elf, [(b, head(v, state=bm.GONE)), (at2, r)], plain, None, 0), [ESTATE, OK], None, 0),
        ("another ABI: refused", (elf, [(b, head(v, abi=1))], plain, None, 0), [EABI], None, 0),
        ("a wrong description: refused", (elf, [(b, head(v, desc=b + 64))], plain, None, 0), [EDESC], None, 0),
        ("one number twice: the first", (elf, [(b, v), (at2, bm.place(cz, at2))], plain, None, 0), [OK, EID], None, None),
        ("the last start failed: none", (elf, both, (1, 0, 0), None, 0), [ECRASH, ECRASH], None, 0),
        ("crashed in it: only that one out", (elf, both, (0, b + 0x100, 0), None, 0), [ECRASH, OK], None, 0),
        ("crashed in what it called", (elf, both, (0, 0x02000400, b + 0x100), None, 0), [ECRASH, OK], None, 0),
        ("no modules", (elf, [], plain, None, 0), [], None, 0),
    ]
    got = list(ex.map(sim_job, [j[1] for j in jobs]))
    sound = 0
    for (what, _, rcs, ref, ran), (grc, h, there, where, split) in zip(jobs, got):
        ok = grc == rcs
        text = f"{name}: {what}: {grc}"
        if ref:
            want = sr.run([exe, "render", *ref, blocks]).split()[0]
            ok &= f"{h:08x}" == want and where == ran
            text = f"{name}: {what}, preset {ref[1]} mode {ref[2]}: {h:08x}, the host's {want}, {split} voices on core 2"
            sound += ok
        elif ran is not None:
            ok &= there == ran
        say(ok, text)
    print(f"   {name}: {sound} renders of the pi32v2 modules equal the host's")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--host", action="store_true")
    p.add_argument("--blocks", type=int, default=20)
    p.add_argument("--only", choices=("llvm", "jieli"))
    a = p.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    sim = not a.host and (sr.ISA / "tools" / "llvm" / "sim.py").exists() and (sr.LLVM / "bin" / "clang").exists()
    exe = host(400)
    if sim:
        with ProcessPoolExecutor(3) as ex:
            for name in [a.only] if a.only else ["llvm", "jieli"]:
                if name == "jieli" and not (sr.JIELI / "pi32v2" / "bin" / "clang").exists():
                    print("   (jieli: no toolchain, left out)")
                    continue
                simulate(name, exe, a.blocks, ex)
    else:
        print("   (the simulator: left out)")
    print(f"modules: {'all as expected' if not bad else f'{bad} WRONG'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
