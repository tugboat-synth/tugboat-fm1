#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
"""FM6 factory patches (firmware/src/eng_fm6.c) -> a C header of packed 128-byte voices.

  tools/gen_fm6_patches.py OUT.h

Felucca 1.0's own patches (ported into SLOOP 2.4 with the FM6 engine) (no factory ROM data of any instrument): written here as readable
operator settings, packed in the generic 128-byte 6-operator voice layout (the 32-voice bank's record).
Operators are listed as OP1..OP6; the packed record starts with OP6, as the format does.
"""
import sys
from pathlib import Path


def op(r=(99, 99, 99, 99), l=(99, 99, 99, 0), ol=0, fc=1, ff=0, det=7, mode=0, kvs=0, ams=0, rs=0,
       bp=39, ld=0, rd=0, lc=0, rc=0):
    return dict(r=r, l=l, ol=ol, fc=fc, ff=ff, det=det, mode=mode, kvs=kvs, ams=ams, rs=rs, bp=bp, ld=ld, rd=rd,
                lc=lc, rc=rc)


def voice(name, alg, ops, fb=0, oks=1, pr=(99, 99, 99, 99), pl=(50, 50, 50, 50), lfs=35, lfd=0, lpmd=0, lamd=0,
          lks=1, lfw=0, lpms=3, trnsp=24):
    """the 155-byte single-voice layout (OP6 first); alg 1..32"""
    assert len(ops) == 6 and 1 <= alg <= 32 and len(name) <= 10
    v = []
    for o in reversed(ops):                        # OP6 .. OP1
        v += list(o["r"]) + list(o["l"]) + [o["bp"], o["ld"], o["rd"], o["lc"], o["rc"], o["rs"], o["ams"],
                                            o["kvs"], o["ol"], o["mode"], o["fc"], o["ff"], o["det"]]
    v += list(pr) + list(pl) + [alg - 1, fb, oks, lfs, lfd, lpmd, lamd, lks, lfw, lpms, trnsp]
    v += [ord(c) for c in name.ljust(10)]
    assert len(v) == 155
    return v


def pack(v):
    """155 -> the 128-byte record (the C side: eng_fm6.c fm6_pack)"""
    b = []
    for k in range(6):
        o = v[k * 21:k * 21 + 21]
        b += o[0:11]
        b += [(o[11] & 3) | (o[12] & 3) << 2, (o[13] & 7) | (o[20] & 15) << 3, (o[14] & 3) | (o[15] & 7) << 2,
              o[16], (o[17] & 1) | (o[18] & 31) << 1, o[19]]
    b += v[126:135]
    b += [(v[135] & 7) | (v[136] & 1) << 3]
    b += v[137:141]
    b += [(v[141] & 1) | (v[142] & 7) << 1 | (v[143] & 7) << 4, v[144]]
    b += v[145:155]
    assert len(b) == 128 and all(0 <= x < 128 for x in b)
    return b


INIT = voice("INIT VOICE", 1, [op(ol=99)] + [op() for _ in range(5)], lpms=3)

# OP1..OP6. Algorithm 5 = three pairs (1<-2, 3<-4, 5<-6 with the feedback), 32 = six carriers.
PATCHES = [
    ("TINE EP", voice("TINE EP", 5, [
        op(r=(96, 25, 25, 67), l=(99, 75, 0, 0), ol=98, kvs=2, rs=3),
        op(r=(95, 50, 35, 78), l=(99, 75, 0, 0), ol=58, kvs=7, rs=3),
        op(r=(95, 20, 20, 50), l=(99, 95, 0, 0), ol=90, kvs=2, det=8, rs=2),
        op(r=(97, 62, 40, 60), l=(99, 60, 0, 0), ol=68, fc=14, kvs=6, rs=3),
        op(r=(95, 30, 20, 60), l=(99, 90, 0, 0), ol=78, det=6, kvs=1),
        op(r=(95, 40, 30, 60), l=(99, 80, 0, 0), ol=52, kvs=3)],
        fb=3, lfs=34, lfd=33, lfw=4, lpms=2)),
    ("BELL", voice("GLASS BELL", 5, [
        op(r=(99, 40, 25, 35), l=(99, 80, 0, 0), ol=96, kvs=1),
        op(r=(99, 35, 25, 35), l=(99, 70, 0, 0), ol=78, fc=3, ff=50, kvs=3),
        op(r=(99, 45, 30, 40), l=(99, 70, 0, 0), ol=84, fc=2, ff=38, det=9, kvs=1),
        op(r=(99, 50, 30, 40), l=(99, 60, 0, 0), ol=70, fc=5, kvs=3),
        op(r=(99, 60, 40, 45), l=(99, 50, 0, 0), ol=78, fc=5, ff=40, det=5),
        op(r=(99, 60, 40, 45), l=(99, 50, 0, 0), ol=60)],
        fb=0, lpms=0)),
    ("FM BASS", voice("ROUND BASS", 5, [
        op(r=(99, 40, 30, 75), l=(99, 85, 70, 0), ol=99, kvs=2),
        op(r=(99, 60, 40, 75), l=(99, 72, 55, 0), ol=80, kvs=5),
        op(r=(99, 55, 40, 75), l=(99, 70, 50, 0), ol=80, det=8, kvs=1),
        op(r=(99, 72, 50, 75), l=(99, 65, 40, 0), ol=78, fc=2, kvs=6),
        op(ol=0),
        op(ol=0)],
        fb=0, lpms=0)),
    ("BRASS", voice("BRASS SECT", 5, [
        op(r=(65, 50, 40, 60), l=(99, 92, 90, 0), ol=98, kvs=1),
        op(r=(55, 50, 40, 60), l=(99, 88, 85, 0), ol=80, kvs=3),
        op(r=(62, 50, 40, 60), l=(99, 92, 90, 0), ol=92, det=9, kvs=1),
        op(r=(50, 50, 40, 60), l=(99, 88, 85, 0), ol=78, kvs=3),
        op(r=(62, 50, 40, 60), l=(99, 92, 90, 0), ol=88, det=5, kvs=1),
        op(r=(52, 50, 40, 60), l=(99, 85, 82, 0), ol=72, kvs=2)],
        fb=5, pr=(80, 60, 99, 60), pl=(46, 50, 50, 50), lfs=33, lfd=50, lpmd=6, lfw=4, lpms=3)),
    ("PAD", voice("SOFT PAD", 5, [
        op(r=(45, 30, 40, 40), l=(99, 95, 90, 0), ol=92, det=5),
        op(r=(40, 30, 40, 40), l=(85, 90, 80, 0), ol=60, kvs=1),
        op(r=(45, 30, 40, 40), l=(99, 95, 90, 0), ol=92, det=10),
        op(r=(35, 25, 40, 40), l=(80, 90, 85, 0), ol=55, fc=2, kvs=1),
        op(r=(43, 30, 40, 40), l=(99, 95, 90, 0), ol=80, fc=2),
        op(r=(40, 30, 40, 40), l=(85, 90, 85, 0), ol=50)],
        fb=2, lfs=30, lfd=60, lpmd=4, lfw=4, lpms=2)),
    ("MARIMBA", voice("WOOD BARS", 5, [
        op(r=(99, 52, 40, 55), l=(99, 0, 0, 0), ol=99, kvs=2, rs=2),
        op(r=(99, 75, 50, 60), l=(99, 0, 0, 0), ol=70, fc=4, kvs=5, rs=3),
        op(r=(99, 70, 50, 60), l=(99, 0, 0, 0), ol=72, fc=4, kvs=3, rs=3),
        op(r=(99, 80, 50, 60), l=(99, 0, 0, 0), ol=45, kvs=3, rs=3),
        op(ol=0),
        op(ol=0)],
        fb=0, lpms=0)),
    ("ORGAN", voice("DRAWBARS", 32, [
        op(r=(99, 99, 99, 85), l=(99, 99, 99, 0), ol=90),
        op(r=(99, 99, 99, 85), l=(99, 99, 99, 0), ol=84, fc=0),
        op(r=(99, 99, 99, 85), l=(99, 99, 99, 0), ol=86, fc=2),
        op(r=(99, 99, 99, 85), l=(99, 99, 99, 0), ol=76, fc=3),
        op(r=(99, 99, 99, 85), l=(99, 99, 99, 0), ol=78, fc=4),
        op(r=(99, 99, 99, 85), l=(99, 99, 99, 0), ol=72, fc=1, ff=50)],
        fb=0, lfs=60, lpmd=3, lfw=4, lpms=3)),
    ("PLUCK", voice("NYLON PICK", 5, [
        op(r=(99, 45, 30, 60), l=(99, 60, 0, 0), ol=98, kvs=2, rs=2),
        op(r=(99, 70, 40, 60), l=(99, 40, 0, 0), ol=76, fc=3, kvs=4, rs=2),
        op(r=(99, 60, 40, 60), l=(99, 30, 0, 0), ol=74, fc=2, det=8, kvs=2, rs=2),
        op(r=(99, 75, 40, 60), l=(99, 30, 0, 0), ol=68, kvs=3, rs=2),
        op(ol=0),
        op(ol=0)],
        fb=0, lpms=0)),
]

# Tugboat 26.1: 16 more of our own. They follow the bank in PTCH (F9..F24 after B1..B27), so that a stored PTCH keeps its
# meaning. Algorithms: 1, 2 = 1<-2, 3<-4<-5<-6; 5 = three pairs; 16 = 1<-(2, 3<-4, 5<-6); 18 = 1<-(2, 3, 4<-5<-6);
# 22 = 1<-2, (3, 4, 5)<-6; 31 = 1, 2, 3, 4, 5<-6; 32 = six carriers.
MORE = [
    ("HARBOR EP", voice("HARBOR EP", 5, [
        op(r=(96, 28, 22, 62), l=(99, 80, 0, 0), ol=99, kvs=2, rs=3, det=6),
        op(r=(96, 40, 28, 62), l=(99, 70, 0, 0), ol=74, kvs=6, rs=3, bp=48, rd=20),
        op(r=(96, 26, 20, 58), l=(99, 85, 0, 0), ol=94, kvs=2, rs=2, det=9),
        op(r=(98, 38, 28, 58), l=(99, 68, 0, 0), ol=67, kvs=5, rs=3, bp=48, rd=20),
        op(r=(98, 58, 40, 65), l=(99, 55, 0, 0), ol=76, fc=1, det=7, kvs=4, rs=4),
        op(r=(99, 70, 45, 65), l=(99, 40, 0, 0), ol=80, fc=11, kvs=6, rs=4, bp=60, rd=40)],
        fb=4, lfs=30, lfd=40, lpms=1)),
    ("REED KEYS", voice("REED KEYS", 5, [
        op(r=(94, 34, 26, 68), l=(99, 86, 0, 0), ol=99, kvs=2, rs=2),
        op(r=(94, 36, 28, 68), l=(99, 84, 0, 0), ol=77, fc=2, kvs=6, rs=2, bp=48, rd=25),
        op(r=(94, 36, 26, 68), l=(99, 80, 0, 0), ol=86, det=9, kvs=2, rs=2),
        op(r=(96, 48, 32, 68), l=(99, 70, 0, 0), ol=73, fc=3, kvs=6, rs=3, bp=48, rd=30),
        op(r=(99, 72, 60, 70), l=(99, 0, 0, 0), ol=70, kvs=3, rs=3),
        op(r=(99, 76, 60, 70), l=(99, 0, 0, 0), ol=68, fc=5, kvs=5, rs=3)],
        fb=3, lfs=38, lamd=0, lpms=1)),
    ("CLAV PICK", voice("CLAV PICK", 5, [
        op(r=(99, 50, 32, 82), l=(99, 82, 0, 0), ol=98, kvs=2, rs=3),
        op(r=(99, 44, 34, 82), l=(99, 82, 0, 0), ol=80, fc=3, kvs=3, rs=3, bp=48, rd=30),
        op(r=(99, 52, 34, 82), l=(99, 78, 0, 0), ol=92, kvs=2, rs=3, det=8),
        op(r=(99, 52, 36, 82), l=(99, 76, 0, 0), ol=78, fc=5, kvs=4, rs=3, bp=48, rd=40),
        op(r=(99, 80, 60, 82), l=(99, 0, 0, 0), ol=78, fc=2, kvs=4, rs=3),
        op(r=(99, 84, 60, 82), l=(99, 0, 0, 0), ol=76, fc=7, kvs=5, rs=3)],
        fb=5, lpms=0)),
    ("CABIN PNO", voice("CABIN PNO", 2, [
        op(r=(98, 32, 22, 60), l=(99, 82, 0, 0), ol=99, kvs=2, rs=3),
        op(r=(98, 40, 26, 60), l=(99, 74, 0, 0), ol=80, kvs=4, rs=3, bp=48, ld=0, rd=25),
        op(r=(98, 34, 24, 60), l=(99, 78, 0, 0), ol=94, kvs=2, rs=3, det=9),
        op(r=(98, 44, 28, 60), l=(99, 70, 0, 0), ol=74, fc=2, kvs=4, rs=3, bp=48, rd=30),
        op(r=(98, 54, 32, 60), l=(99, 60, 0, 0), ol=70, fc=3, kvs=4, rs=3, bp=48, rd=35),
        op(r=(99, 66, 40, 60), l=(99, 40, 0, 0), ol=68, fc=7, kvs=4, rs=3, bp=48, rd=40)],
        fb=3, lpms=0)),
    ("SLAP BASS", voice("SLAP BASS", 16, [
        op(r=(99, 42, 30, 80), l=(99, 88, 40, 0), ol=99, kvs=2, rs=2),
        op(r=(99, 58, 36, 80), l=(99, 78, 40, 0), ol=84, fc=1, kvs=4, rs=2),
        op(r=(99, 70, 50, 80), l=(99, 50, 0, 0), ol=80, fc=2, kvs=6, rs=2),
        op(r=(99, 74, 50, 80), l=(99, 40, 0, 0), ol=74, fc=3, kvs=6),
        op(r=(99, 82, 60, 80), l=(99, 0, 0, 0), ol=78, fc=5, kvs=7),
        op(r=(99, 84, 60, 80), l=(99, 0, 0, 0), ol=74, fc=9, kvs=6)],
        fb=5, lpms=0)),
    ("ANCHOR BASS", voice("ANCHORBASS", 18, [
        op(r=(99, 38, 30, 78), l=(99, 94, 84, 0), ol=99, kvs=1),
        op(r=(99, 50, 34, 78), l=(99, 80, 62, 0), ol=84, fc=0, kvs=3),
        op(r=(99, 60, 38, 78), l=(99, 72, 50, 0), ol=82, kvs=4),
        op(r=(99, 64, 40, 78), l=(99, 64, 40, 0), ol=80, fc=2, kvs=4),
        op(ol=0),
        op(ol=0)],
        fb=4, lpms=0)),
    ("SAIL LEAD", voice("SAIL LEAD", 2, [
        op(r=(90, 50, 40, 70), l=(99, 96, 94, 0), ol=99, kvs=1),
        op(r=(88, 45, 40, 70), l=(99, 90, 86, 0), ol=83, kvs=3, bp=55, rd=30),
        op(r=(90, 50, 40, 70), l=(99, 96, 94, 0), ol=93, det=10, kvs=1),
        op(r=(88, 45, 40, 70), l=(99, 88, 84, 0), ol=80, kvs=3, bp=55, rd=30),
        op(r=(92, 55, 40, 70), l=(99, 80, 72, 0), ol=60, fc=2, kvs=3, bp=55, rd=40),
        op(ol=0)],
        fb=6, lfs=36, lfd=45, lpmd=9, lfw=4, lpms=3)),
    ("FOG HORN", voice("FOG HORN", 18, [
        op(r=(52, 40, 40, 48), l=(99, 97, 95, 0), ol=99, kvs=1),
        op(r=(46, 40, 40, 48), l=(99, 92, 88, 0), ol=82, fc=1, kvs=2, bp=40, rd=25),
        op(r=(44, 40, 40, 48), l=(99, 90, 86, 0), ol=82, fc=0, det=9, kvs=2, bp=40, rd=25),
        op(r=(48, 40, 40, 48), l=(99, 86, 80, 0), ol=74, fc=1, det=5, kvs=3, bp=40, rd=30),
        op(ol=0),
        op(ol=0)],
        fb=5, pr=(50, 60, 99, 40), pl=(47, 50, 50, 48), lfs=28, lfd=60, lpmd=3, lfw=4, lpms=3)),
    ("SEA STRINGS", voice("SEASTRINGS", 5, [
        op(r=(48, 32, 40, 42), l=(99, 95, 93, 0), ol=94, det=3, kvs=1),
        op(r=(46, 32, 40, 42), l=(94, 92, 90, 0), ol=79, kvs=2, bp=55, rd=25),
        op(r=(46, 32, 40, 42), l=(99, 95, 93, 0), ol=94, det=11, kvs=1),
        op(r=(44, 32, 40, 42), l=(94, 92, 90, 0), ol=78, kvs=2, bp=55, rd=25),
        op(r=(50, 32, 40, 42), l=(99, 95, 93, 0), ol=84, fc=2, det=8, kvs=1),
        op(r=(48, 32, 40, 42), l=(94, 92, 90, 0), ol=74, fc=2, kvs=2, bp=55, rd=30)],
        fb=6, lfs=35, lfd=40, lpmd=5, lfw=4, lpms=3)),
    ("MIST PAD", voice("MIST PAD", 22, [
        op(r=(44, 28, 30, 34), l=(99, 95, 92, 0), ol=96, det=4),
        op(r=(38, 24, 30, 34), l=(92, 86, 80, 0), ol=75, fc=1, kvs=1, bp=55, rd=25),
        op(r=(46, 28, 30, 34), l=(99, 95, 92, 0), ol=94, det=10),
        op(r=(40, 28, 30, 34), l=(99, 92, 90, 0), ol=78, fc=2, det=6),
        op(r=(36, 28, 30, 34), l=(99, 90, 86, 0), ol=68, fc=3, det=8),
        op(r=(36, 22, 30, 34), l=(90, 88, 84, 0), ol=72, fc=1, kvs=1, bp=55, rd=30)],
        fb=3, lfs=22, lfd=50, lpmd=5, lfw=0, lpms=2)),
    ("BOSUN PIPE", voice("BOSUN PIPE", 5, [
        op(r=(76, 50, 40, 66), l=(99, 95, 94, 0), ol=99, kvs=1),
        op(r=(82, 58, 40, 66), l=(99, 70, 62, 0), ol=60, fc=2, kvs=3),
        op(r=(70, 50, 40, 66), l=(99, 90, 88, 0), ol=70, fc=2, det=8, kvs=1),
        op(ol=0),
        op(r=(92, 66, 40, 70), l=(99, 62, 50, 0), ol=62, fc=3, kvs=3),
        op(r=(94, 66, 40, 70), l=(99, 90, 86, 0), ol=88, fc=7, ff=31)],
        fb=7, pr=(88, 70, 99, 60), pl=(48, 50, 50, 50), lfs=37, lfd=50, lpmd=8, lfw=4, lpms=3)),
    ("SHIP BELL", voice("SHIP BELL", 5, [
        op(r=(99, 30, 20, 30), l=(99, 82, 0, 0), ol=96, kvs=2),
        op(r=(99, 28, 20, 30), l=(99, 76, 0, 0), ol=74, fc=1, ff=41, kvs=3, bp=60, rd=30),
        op(r=(99, 36, 24, 34), l=(99, 74, 0, 0), ol=88, fc=2, det=9, kvs=2),
        op(r=(99, 36, 24, 34), l=(99, 68, 0, 0), ol=72, fc=5, ff=19, kvs=3, bp=60, rd=40),
        op(r=(99, 52, 34, 40), l=(99, 50, 0, 0), ol=80, fc=4, ff=20, det=5, kvs=3),
        op(r=(99, 56, 34, 40), l=(99, 50, 0, 0), ol=66, fc=7, kvs=4, bp=60, rd=50)],
        fb=2, lpms=0)),
    ("TIN KALIMBA", voice("TINKALIMBA", 5, [
        op(r=(99, 44, 32, 50), l=(99, 40, 0, 0), ol=99, kvs=2, rs=2),
        op(r=(99, 66, 44, 50), l=(99, 0, 0, 0), ol=68, fc=5, ff=40, kvs=5, rs=3, bp=60, rd=30),
        op(r=(99, 58, 40, 55), l=(99, 0, 0, 0), ol=74, fc=6, ff=5, kvs=4, rs=3),
        op(r=(99, 76, 50, 55), l=(99, 0, 0, 0), ol=44, fc=1, kvs=4, rs=3),
        op(r=(99, 80, 60, 60), l=(99, 0, 0, 0), ol=68, fc=1, kvs=4, rs=3),
        op(r=(99, 82, 60, 60), l=(99, 0, 0, 0), ol=70, fc=9, kvs=5, rs=3)],
        fb=0, lpms=0)),
    ("DECK VIBES", voice("DECK VIBES", 5, [
        op(r=(99, 32, 24, 45), l=(99, 78, 0, 0), ol=98, ams=2, kvs=2, rs=2),
        op(r=(99, 62, 40, 50), l=(99, 30, 0, 0), ol=62, fc=4, kvs=5, rs=3),
        op(r=(99, 46, 30, 45), l=(99, 50, 0, 0), ol=74, fc=4, ams=1, kvs=3, rs=2),
        op(ol=0),
        op(r=(99, 76, 60, 60), l=(99, 0, 0, 0), ol=66, fc=1, kvs=4, rs=3),
        op(r=(99, 78, 60, 60), l=(99, 0, 0, 0), ol=66, fc=6, kvs=5, rs=3)],
        fb=0, lfs=34, lamd=55, lks=0, lfw=4, lpms=0)),
    ("DOCK ORGAN", voice("DOCK ORGAN", 22, [
        op(r=(92, 60, 60, 80), l=(99, 99, 99, 0), ol=94),
        op(r=(92, 60, 60, 80), l=(99, 96, 95, 0), ol=62, fc=2, kvs=1, bp=60, rd=25),
        op(r=(94, 60, 60, 80), l=(99, 99, 99, 0), ol=88, fc=0, det=8),
        op(r=(94, 60, 60, 80), l=(99, 99, 99, 0), ol=80, fc=3, det=6),
        op(r=(94, 60, 60, 80), l=(99, 99, 99, 0), ol=74, fc=4, det=8),
        op(r=(99, 74, 60, 80), l=(99, 60, 55, 0), ol=56, fc=2, kvs=2, bp=60, rd=35)],
        fb=2, lfs=58, lpmd=4, lfw=4, lks=0, lpms=3)),
    ("STEAM HARP", voice("STEAM HARP", 1, [
        op(r=(99, 40, 28, 48), l=(99, 60, 0, 0), ol=98, kvs=2, rs=3),
        op(r=(99, 54, 34, 48), l=(99, 48, 0, 0), ol=76, kvs=4, rs=3, bp=55, rd=20),
        op(r=(99, 44, 30, 48), l=(99, 55, 0, 0), ol=88, fc=2, det=9, kvs=2, rs=3),
        op(r=(99, 60, 38, 48), l=(99, 40, 0, 0), ol=68, fc=2, kvs=4, rs=3, bp=55, rd=30),
        op(r=(99, 70, 44, 50), l=(99, 20, 0, 0), ol=64, fc=3, kvs=4, rs=3, bp=55, rd=35),
        op(ol=0)],
        fb=0, lpms=0)),
]


def c_rows(b):
    return ",\n".join("     " + ", ".join(f"{x:3d}" for x in b[i:i + 16]) for i in range(0, len(b), 16))


def main(path):
    L = ["/* generated by tools/gen_fm6_patches.py: FM6's own factory patches, packed (128 bytes) */",
         "#pragma once", "#include <stdint.h>", f"#define FM6_NFACTORY {len(PATCHES)}",
         "static const uint8_t FM6_INIT[128] = {", c_rows(pack(INIT)), "};",
         f"static const uint8_t FM6_FACTORY[{len(PATCHES)}][128] = {{"]
    for name, v in PATCHES:
        L += [f"    {{/* {name} */", c_rows(pack(v)) + "},"]
    L += ["};", f"#define FM6_NMORE {len(MORE)}", f"static const uint8_t FM6_MORE[{len(MORE)}][128] = {{"]
    for name, v in MORE:
        L += [f"    {{/* {name} */", c_rows(pack(v)) + "},"]
    L += ["};"]
    Path(path).write_text("\n".join(L) + "\n")
    print(f"fm6 patches: {len(PATCHES)} -> {path}")


def js():
    """the same patches as the web editor's mock device holds them (web/editor.html FM6 INIT_PK, FACTORY_PK)"""
    a = lambda b: "[" + ",".join(str(x) for x in b) + "]"
    print("  const INIT_PK = " + a(pack(INIT)) + ";")
    print("  const FACTORY_PK = [")
    for name, v in PATCHES:
        print("    " + a(pack(v)) + ",   /* " + name + " */")
    print("  ];\n  const MORE_PK = [")
    for name, v in MORE:
        print("    " + a(pack(v)) + ",   /* " + name + " */")
    print("  ];")


if __name__ == "__main__":
    js() if sys.argv[1] == "--js" else main(sys.argv[1])
