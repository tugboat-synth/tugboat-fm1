#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Tests on a real FM-1 over USB MIDI (macOS), with a test build: FELUCCA_BENCH=1 ./build.sh (firmware/src/editor_bench.c).
Usage: tools/bench.py state | loop | home | bluetooth | plainexec N | restart    (docs/hardware-tests.md)
The MIDI part is tugboat-flasher's: ../tugboat-flasher, or $TUGBOAT_FLASHER_DIR."""
import os
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(os.environ.get("TUGBOAT_FLASHER_DIR", ROOT.parent / "tugboat-flasher")) / "bench"))
from tugbench.midi import Midi                                                         # noqa: E402

NAMES = ("ms boots cpu_q8 late max_us crashes crash_pc crash_vec bt pair_s bt_have playing rec layers top notes len level "
         "quant crc seq sector sig bpm menu row page palette cpu1 cpu1_timeouts stack sstack serial rst kills shed").split()
BTN = "FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+".split()
KNOB = "SELECT ALGO PRESETS K1 K2 K3 K4".split()
BT = "OFF WAIT START VISIBLE PAIR READY".split()


def u35(v):
    return [v >> 7 * i & 127 for i in range(5)]


def r35(b, at=0):
    return sum(b[at + i] << 7 * i for i in range(5)) & 0xFFFFFFFF


class Bench:
    def __init__(self, seconds=8, name=None):
        self.midi, self.port, self.name = Midi(), None, name
        self.open(seconds)

    def open(self, seconds):
        """the port that answers BENCH (macOS may keep an old name for it)"""
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            for p in self.midi.ports():
                if self.name and self.name.lower() not in p[0].lower():
                    continue
                try:
                    self.port = self.midi.open(p)
                except OSError:
                    continue
                if self.ask(0, seconds=0.6):
                    return
                self.port.close()
            time.sleep(0.1)
        raise SystemExit("no FM-1 with a test build (FELUCCA_BENCH=1) on USB MIDI")

    def ask(self, *a, seconds=2.0, cmd=120):
        self.port.drain()
        self.port.send(bytes([0xF0, 0x7D, 0x46, 0x4C, cmd, *a, 0xF7]))
        end = time.monotonic() + seconds
        while (left := end - time.monotonic()) > 0:
            m = self.port.recv(left)
            if m and m[4] == cmd and (cmd != 120 or m[5] == a[0]):
                return m[6:-1] if cmd == 120 else m[5:-1]
        return None

    def state(self):
        b = self.ask(0) or self.ask(0)
        if not b:
            raise SystemExit("the FM-1 does not answer")
        return dict(zip(NAMES, (r35(b, i) for i in range(0, len(b), 5))))

    def hold(self, buttons="", keys=()):
        self.ask(1, *u35(sum(1 << BTN.index(x) for x in buttons.split())), *u35(sum(1 << k for k in keys)))

    def press(self, buttons="", keys=(), seconds=0.08):
        """the buttons, then the keys with them; all up again"""
        self.hold(buttons)
        if keys:
            time.sleep(0.06)
            self.hold(buttons, keys)
        time.sleep(seconds)
        self.hold(buttons)
        time.sleep(0.03 if keys else 0)
        self.hold()
        time.sleep(0.06)

    def turn(self, knob, steps):
        self.ask(2, KNOB.index(knob), 64 + steps)
        time.sleep(0.05)

    def until(self, test, seconds, every=0.05):
        end = time.monotonic() + seconds
        while True:
            s = self.state()
            if test(s) or time.monotonic() > end:
                return s
            time.sleep(every)

    def restart(self, store=0):
        self.port.send(bytes([0xF0, 0x7D, 0x46, 0x4C, 120, 3, store, 0xF7]))
        self.back()

    def back(self, seconds=15):
        """after a restart"""
        time.sleep(0.8)
        self.port.close()
        self.open(seconds)


class Report:
    bad = n = 0

    def check(self, name, ok, detail=""):
        self.n += 1
        self.bad += not ok
        print(f"  {'ok  ' if ok else 'FAIL'}  {name}{f'  ({detail})' if detail != '' else ''}", flush=True)
        return ok


def white(i):                                          # white key i (0 = F3) -> key
    return [0, 2, 4, 6, 7, 9, 11][i % 7] + 12 * (i // 7)


def show(s):
    print("  " + "  ".join(f"{k} {v:#x}" if k in ("crash_pc", "crc", "sig", "rst") else f"{k} {BT[v]}" if k == "bt" else f"{k} {v}"
                           for k, v in s.items()))


def loop(b, r):
    def same(x, y):
        return all(x[k] == y[k] for k in ("layers", "len", "notes", "crc", "bpm", "quant"))
    s = b.state()
    if s["playing"]:
        b.press("PLAY")
    b.press("REC", seconds=2.6)                                      # held: cleared
    s = b.until(lambda x: not x["layers"], 2)
    r.check("REC held clears the loop", not s["layers"], f"{s['layers']} layers")
    b.press("REC")
    t = time.monotonic()
    for k in (4, 5, 6, 8):                                           # one bar at 120
        b.press(keys=(white(k),), seconds=0.2)
        t += 0.5
        time.sleep(max(0, t - time.monotonic()))
    b.press("REC")
    s = b.until(lambda x: x["playing"], 1)
    r.check("REC, four notes, REC: it loops", s["playing"] and s["layers"] == 1 and s["notes"] == 4, f"{s['len']} ticks, {s['bpm']} BPM")
    b.press("REC")
    b.press(keys=(white(1),), seconds=0.4)
    b.press("REC")
    s = b.state()
    r.check("a second layer over it", s["layers"] == 2 and s["notes"] == 5, f"{s['layers']} layers, {s['notes']} notes")
    seq = s["seq"]
    time.sleep(3)
    r.check("nothing is written while it plays", b.state()["seq"] == seq)
    b.press("PLAY")
    t = time.monotonic()
    s = b.until(lambda x: x["seq"] != seq, 12)
    r.check("stopped: it is stored", s["seq"] != seq, f"after {time.monotonic() - t:.1f} s, sector {s['sector']}")
    time.sleep(0.3)
    before = b.state()
    b.restart()
    s = b.state()
    r.check("back after a restart without a word", same(s, before), f"{s['layers']} layers, {s['notes']} notes, {s['bpm']} BPM")
    b.press("PLAY")
    r.check("PLAY plays it", b.until(lambda x: x["playing"], 1)["playing"])
    time.sleep(1)
    b.press("PLAY")
    b.press("REC", seconds=2.6)
    seq = b.state()["seq"]
    b.until(lambda x: x["seq"] != seq, 12)
    time.sleep(0.3)
    b.restart()
    r.check("cleared stays cleared", not b.state()["layers"])


def bluetooth(b, r):
    s = b.state()
    if s["bt"]:
        b.press("GLO", (white(9),))
        b.turn("K3", -1)
        b.press("OCT-")
    s = b.until(lambda x: not x["bt"], 2)
    r.check("OFF", not s["bt"], BT[s["bt"]])
    b.restart(1)
    for i in range(3):
        b.press("GLO", (white(9),))
        s = b.state()
        r.check(f"{i + 1}: GLO + white key 10 opens it", s["menu"] and not s["bt"], f"row {s['row']}")
        b.turn("K3", 1)
        t = time.monotonic()
        s = b.until(lambda x: x["bt"] == 2, 1)
        r.check("ON: STARTING", s["bt"] == 2, BT[s["bt"]])
        while b.ask(0, seconds=0.4) and time.monotonic() - t < 10:
            time.sleep(0.05)                                         # until it goes away
        b.back()
        s = b.state()
        r.check("ON: it restarts itself", s["ms"] < 15000 and s["bt"] in (3, 4), f"{BT[s['bt']]} after {time.monotonic() - t:.1f} s")
        r.check("and shows this page", s["menu"] != 0, f"PAIR {s['pair_s']} s")
        if i < 2:
            b.turn("K3", -1)
            b.turn("K3", -1)
            b.until(lambda x: not x["bt"], 1)
            b.press("OCT-")
            b.restart(1)
            r.check("OFF is kept", not b.state()["bt"])


def home(b, r):
    """HOME's knobs: a value turned on a page put on KNOB 4 by hand, kept over a restart, the engine's own again"""
    def knobs():
        a = b.ask(0, cmd=106)
        return [tuple(a[3 + 4 * k:5 + 4 * k]) for k in range(4)], [tuple(a[5 + 4 * k:7 + 4 * k]) for k in range(4)]
    was, own = knobs()
    b.press("FX")
    b.turn("K2", 1)
    b.turn("K2", -1)                                    # (its value is as it was; it is the one turned last)
    menu = b.state()["menu"]
    b.hold("HOME")
    b.turn("K4", 1)
    r.check("HOME + KNOB 4, one step: nothing yet", knobs()[0] == was)
    b.turn("K4", 1)
    time.sleep(1.0)
    r.check("two steps: no map while HOME is held", b.state()["menu"] == menu)
    b.hold()
    now = knobs()[0]
    r.check("the value is on KNOB 4, the others stay", now[3] not in (was[3], own[3]) and now[:3] == was[:3], now)
    time.sleep(3)                                       # (written when quiet)
    b.restart()
    r.check("kept over a restart", knobs()[0] == now, knobs()[0])
    b.hold("HOME")
    b.turn("K4", -2)
    b.hold()
    r.check("to the left: the engine's own", knobs()[0][3] == own[3])
    b.ask(1, 3, *was[3], cmd=106)
    b.press("HOME")
    r.check("as it was before", knobs()[0] == was)


def main():
    what = sys.argv[1] if len(sys.argv) > 1 else "state"
    b, r = Bench(), Report()
    before = b.state()
    if what == "loop":
        loop(b, r)
    elif what == "home":
        home(b, r)
    elif what == "bluetooth":
        bluetooth(b, r)
    elif what == "restart":
        b.restart(1)
    elif what == "plainexec":
        a = b.ask(5, int(sys.argv[2]))
        print("  no answer" if not a else "  " + "  ".join(f"{k} {r35(a, 5 * i)}" for i, k in enumerate("found called wrong cold warm_1000".split())))
        if not a:
            b.back()
    s = b.state()
    show(s)
    if r.n:
        r.check("no crash", s["crashes"] == before["crashes"], s["crashes"])
        print(f"{r.n} checks, {r.bad} failed")
    return r.bad != 0


if __name__ == "__main__":
    sys.exit(main())
