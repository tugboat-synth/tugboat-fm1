#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
# Build Tugboat on macOS or Linux (see docs/building.md).
#   ./build.sh [--release X.Y]
#   TOOLCHAIN        jieli (default) or llvm (the pi32v2 LLVM, native: no Docker)
#   JIELI_TOOLCHAIN  JieLi Linux toolchain (default: ~/.jieli/toolchain)
#   PI32V2_LLVM      pi32v2 LLVM (default: ~/.pi32v2-llvm/toolchain; tools/get_llvm.sh)
#   AC79_SDK         JieLi AC79 SDK checkout (default: ~/fw-AC79_AIoT_SDK)
set -e
cd "$(dirname "$0")"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
PY="${PYTHON:-python3}"                 # the generators need Python 3 alone, no packages
[ -f "$AC79_SDK/cpu/wl82/tools/uboot.boot" ] || { echo "build.sh: no JieLi AC79 SDK in $AC79_SDK (run tools/setup.sh)"; exit 1; }
if [ "${TOOLCHAIN:-jieli}" = llvm ]; then
    export PI32V2_LLVM="${PI32V2_LLVM:-$HOME/.pi32v2-llvm/toolchain}"
    [ -x "$PI32V2_LLVM/bin/clang" ] || { echo "build.sh: no pi32v2 LLVM in $PI32V2_LLVM (run tools/get_llvm.sh)"; exit 1; }
else
    [ -x "$JIELI_TOOLCHAIN/pi32v2/bin/clang" ] || { echo "build.sh: no toolchain in $JIELI_TOOLCHAIN (run tools/setup.sh)"; exit 1; }
    if [ "$(uname -s)" != Linux ] || [ "$(uname -m)" != x86_64 ]; then
        docker info >/dev/null 2>&1 || { echo "build.sh: Docker is not running"; exit 1; }
    fi
fi
"$PY" tools/build.py "$@"
# the synths and effects that are modules, made for this very firmware (the editor puts them on the FM-1)
[ "${FELUCCA_MODULES:-1}" = 0 ] || "$PY" tools/build_module.py
