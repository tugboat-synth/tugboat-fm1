#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The desktop app's icon for Windows (tools/app.sh): app_ico.py icon.svg icon.ico. Needs rsvg-convert."""
import struct
import subprocess
import sys

png = subprocess.run(["rsvg-convert", "-w", "256", "-h", "256", sys.argv[1]], check=True, capture_output=True).stdout
with open(sys.argv[2], "wb") as f:                       # a header, then the PNG as it is
    f.write(struct.pack("<3H4B2H2I", 0, 1, 1, 0, 0, 0, 0, 1, 32, len(png), 22) + png)
