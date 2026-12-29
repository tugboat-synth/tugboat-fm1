#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Starts the desktop app's test build (tools/app.sh --drive) with start.js in its page: run.py PROGRAM VERSION"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

cmd = [str(Path(sys.argv[1] + (".exe" if os.name == "nt" else "")).resolve())]
if sys.platform == "linux" and not os.environ.get("DISPLAY") and shutil.which("xvfb-run"):
    cmd = ["xvfb-run", "-a", *cmd]
try:
    out = subprocess.run(cmd, env={**os.environ, "TUGBOAT_DRIVE": str(Path(__file__).with_name("start.js"))},
                         stdout=subprocess.PIPE, timeout=90).stdout.decode()
except subprocess.TimeoutExpired as e:
    out = (e.stdout or b"").decode() + "FAILED: no end after 90 s\n"
print(out)
lines = out.splitlines()
sys.exit(sum(x.startswith("ok: ") for x in lines) != 3 or any(x.startswith("FAILED") for x in lines))
