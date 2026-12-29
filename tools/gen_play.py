#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The firmware as WebAssembly for the website's demo (web/play/play.c), after ./build.sh (it needs build/gen).

  tools/gen_play.py [OUT]     -> build/fm1.wasm
  tools/gen_play.py --check   can it be built here?

It needs a clang that knows wasm32 (Apple's does) and wasm-ld: from LLVM (lld) or inside a Rust toolchain (rustup).
WASM_CC and WASM_LD name others. Without them it says so and leaves with 3: the site is then made without the demo."""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXPORTS = ["init", "buttons", "keys", "turn", "rx", "sysex", "frame", "pcm", "pcm_frames", "screen", "lights", "tx", "tx_take"]


def tools():
    llvm = [f"{p}/bin" for p in ("/opt/homebrew/opt/llvm", "/usr/local/opt/llvm", "/opt/homebrew/opt/lld", "/usr/local/opt/lld")]
    cc = None
    for c in filter(None, [os.environ.get("WASM_CC"), shutil.which("clang"), *(shutil.which("clang", path=p) for p in llvm)]):
        t = subprocess.run([c, "--print-targets"], capture_output=True, text=True)
        if t.returncode == 0 and "wasm32" in t.stdout:
            cc = c
            break
    rust = sorted((Path.home() / ".rustup" / "toolchains").glob("*/lib/rustlib/*/bin/gcc-ld/wasm-ld"))
    ld = os.environ.get("WASM_LD") or shutil.which("wasm-ld") or next(filter(None, (shutil.which("wasm-ld", path=p) for p in llvm)), None) \
        or (str(rust[-1]) if rust else None)
    return cc, ld


def main(out):
    cc, ld = tools()
    if not cc or not ld:
        print(f"play: no {'wasm-ld' if cc else 'clang with wasm32'}: the demo is left out (brew install llvm lld / apt install clang lld)",
              file=sys.stderr)
        return 3
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        obj = Path(tmp) / "play.o"
        subprocess.run([cc, "--target=wasm32", "-O2", "-w", "-ffreestanding", "-fno-builtin-memset", "-fno-builtin-memcpy", "-msimd128",
                        "-ffunction-sections", "-fdata-sections", "-DTUGBOAT_SYNTH=1", "-DENG_GONE=0x470808u",
                        "-Iweb/play/include", "-Ibuild/gen",
                        "-Ifirmware/src", "-Ifirmware/hal", "-c", "web/play/play.c", "-o", obj], cwd=ROOT, check=True)
        subprocess.run([ld, "--no-entry", "--gc-sections", "--strip-all", "-z", "stack-size=262144", "--allow-undefined",
                        *(f"--export=play_{e}" for e in EXPORTS), obj, "-o", out], cwd=ROOT, check=True)
    print(f"play: {out.stat().st_size} B -> {out}")
    return 0


if __name__ == "__main__":
    if "--check" in sys.argv:                      # (tools/setup.sh: can it be built here?)
        sys.exit(0 if all(tools()) else 3)
    sys.exit(main(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build" / "fm1.wasm"))
